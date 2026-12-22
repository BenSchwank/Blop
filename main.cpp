#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QObject>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QDebug>
#include <QFileInfo>
#include <QTimer>
#ifdef Q_OS_ANDROID
#include <QAccessible>
#include <QSurfaceFormat>
#include <QSslSocket>
#include <QNetworkAccessManager>
#include <QSslConfiguration>
#endif
#include <QUrl>

// --- ANDROID WEBVIEW INCLUDE ---
// Wichtig: Das Include muss bedingt sein, da es auf Desktop oft fehlt
#ifdef Q_OS_ANDROID
#include <QtWebView/QtWebView>
#endif

#include "blop_crash_backend.h"
#include "blop_diag.h"
#include "blop_observability.h"
#include "blop_scroll.h"
#include "blop_theme.h"
#ifndef Q_OS_ANDROID
#include "src/ui/blopmotionfx.h"
#include "src/ui/blopoverlaystyle.h"
#endif
#include "bloplocale.h"
#include "mainwindow.h"
#ifndef Q_OS_ANDROID
#include "desktopdeeplink.h"
#include "lucideicons.h"
#include "moderntoolbar.h"
#endif
#include <QFont>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QPixmapCache>

int main(int argc, char *argv[]) {
  // --- ANDROID WEBVIEW INIT ---
  // Muss zwingend VOR der Erstellung der QApplication aufgerufen werden,
  // damit das native Android-Web-Backend geladen wird.
#ifdef Q_OS_ANDROID
  // Belt-and-braces: disable Qt's Android accessibility bridge before
  // QApplication is constructed. Background TalkBack-style services on
  // Android 16 (Nothing Pong et al.) hold the EGL surface lock via
  // QtAndroidAccessibility::runInObjectContext(), and any subsequent
  // top-level QWindow creation (QMenu, QDialog, ...) trips the Qt 6.10
  // deadlock protector -> qFatal -> abort. The v3.16.9 menu refactor
  // already removes the QMenu code paths; this env var prevents the
  // EGL-lock contention from arising in the first place. Cheap; no-op
  // if the env var name changes in a future Qt release.
  qputenv("QT_ANDROID_NO_ACCESSIBILITY", "1");
  qputenv("QT_ACCESSIBILITY", "0");

  QtWebView::initialize();
  
  if (qgetenv("BLOP_ANDROID_SOFTWARE_GL") == "1") {
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
  } else {
    // Make every QOpenGLWidget instance share the same low-overhead format
    // (no MSAA, vsync on, GLES). The MultiPageNoteView's GL viewport is
    // dramatically faster than the software raster engine for pan/zoom.
    QSurfaceFormat fmt;
    fmt.setSamples(0);
    fmt.setSwapInterval(1);
    fmt.setRenderableType(QSurfaceFormat::OpenGLES);
    QSurfaceFormat::setDefaultFormat(fmt);
  }
  // Share GL contexts across QOpenGLWidget / QQuickWidget so background
  // texture uploads from QML (Study) don't fight the canvas viewport.
  QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
#endif

  // --- WINDOWS + Qt WebEngine (Study / Login) ---
  // Must be set before QApplication when mixing WebEngine with other GL users.
  // Packaged installs (installer / windeployqt) often hit a black WebView without this.
#ifdef Q_OS_WIN
  // Last resort for stubborn black WebView: set BLOP_FORCE_SOFTWARE_OPENGL=1 before launch.
  if (qgetenv("BLOP_FORCE_SOFTWARE_OPENGL") == "1")
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
#  ifndef QT_DEBUG
  // Release default: prefer software GL on Windows unless explicitly overridden.
  // Symptom fixed by this path: Web content receives mouse/keyboard input but paints as black.
  if (qgetenv("BLOP_ALLOW_HARDWARE_GL") != "1")
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
#  endif
  QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
  // Chromium sandbox can fail under some AV / locked-down installs; WebView stays black.
  if (qgetenv("QTWEBENGINE_DISABLE_SANDBOX").isEmpty())
    qputenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
  // Default Chromium flags (--disable-gpu, …) must NOT run in Debug builds: Qt WebEngine
  // asserts gpu_info.IsInitialized() in content_gpu_client_qt.cpp; disabling the GPU prevents that.
  // Packaged Release: set flags here. Debug: leave unset (or set QTWEBENGINE_CHROMIUM_FLAGS yourself).
#  ifndef QT_DEBUG
  if (qgetenv("QTWEBENGINE_CHROMIUM_FLAGS").isEmpty()) {
    QByteArray flags =
        "--disable-gpu --disable-gpu-compositing "
        "--ignore-gpu-blocklist "
        "--disable-features=Vulkan "
        "--disable-backgrounding-occluded-windows "
        "--disable-renderer-backgrounding";
    qputenv("QTWEBENGINE_CHROMIUM_FLAGS", flags);
  }
#  endif
#endif

#if !defined(Q_OS_ANDROID)
  // Chromium sandbox fails in many locked-down / container desktops.
  if (qgetenv("QTWEBENGINE_DISABLE_SANDBOX").isEmpty())
    qputenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
#endif

#ifdef Q_OS_WIN
  // Must be set before the QApplication exists to take effect.
  QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
      Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

  // QApplication ist notwendig, da wir QMainWindow (Widgets) nutzen
  QApplication a(argc, argv);
  // BlopLocale reads ui/language in its constructor; touching the singleton is
  // enough (no second applyFromSettings()).
  (void)BlopLocale::instance();
#ifdef Q_OS_WIN
  // Prefer the native Schannel TLS backend: it needs no OpenSSL DLLs. The
  // OpenSSL backend aborts the process (qFatal) on the first HTTPS request
  // when the matching libssl/libcrypto are not shipped next to the exe.
  if (QSslSocket::availableBackends().contains(QStringLiteral("schannel")))
    QSslSocket::setActiveBackend(QStringLiteral("schannel"));
#endif
  BlopScroll::installApplicationWide(&a);

#ifndef Q_OS_ANDROID
  // Dev hook: BLOP_GLYPH_SHEET=<dir> renders every Lucide-mapped toolbar
  // glyph at 20/24/48 px on dark + light sheets and exits. Placed before
  // the single-instance hand-off so it works while another Blop runs.
  {
    const QString sheetDir = qEnvironmentVariable("BLOP_GLYPH_SHEET");
    if (!sheetDir.isEmpty()) {
      const QStringList names = blopLucideGlyphNames();
      const int sizes[] = {20, 24, 48};
      const int cols = 8;
      const int cellW = 150, cellH = 118, labelH = 14;
      const int rows = (names.size() + cols - 1) / cols;
      const int margin = 10;
      auto renderSheet = [&](const QColor &bg, const QColor &ink,
                             const QString &file) {
        QImage img(margin * 2 + cols * cellW, margin * 2 + rows * cellH,
                   QImage::Format_ARGB32);
        img.fill(bg);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        QFont f = p.font();
        f.setPixelSize(10);
        p.setFont(f);
        for (int i = 0; i < names.size(); ++i) {
          const int cx = margin + (i % cols) * cellW;
          const int cy = margin + (i / cols) * cellH;
          int y = cy;
          for (int sz : sizes) {
            p.save();
            p.translate(cx + 6, y);
            p.scale(double(sz) / 64.0, double(sz) / 64.0);
            blopDrawToolbarGlyph64(&p, names.at(i), ink);
            p.restore();
            y += sz + 4;
          }
          p.setPen(ink);
          p.drawText(cx + 6, cy + cellH - labelH, names.at(i));
        }
        p.end();
        QDir().mkpath(sheetDir);
        img.save(QDir(sheetDir).filePath(file));
      };
      renderSheet(QColor(0x2A, 0x2B, 0x2E), QColor(0xF5, 0xF7, 0xFA),
                  QStringLiteral("glyphs_dark.png"));
      renderSheet(QColor(0xFF, 0xFF, 0xFF), QColor(0x20, 0x20, 0x20),
                  QStringLiteral("glyphs_light.png"));
      return 0;
    }
  }
#endif

#ifdef Q_OS_ANDROID
  // Env vars alone are not enough on Android 16 / Qt 6.10+: system A11y
  // still drives QtAndroidAccessibility::runInObjectContext(), which holds
  // the EGL surface lock. Creating WebView's SurfaceView then aborts with
  // "Failed to acquire deadlock protector for eglSurface()". Force-off.
  QAccessible::setActive(false);
#endif

#ifndef Q_OS_ANDROID
  // blop://oauth/done?state=… returns from the system-browser Google bridge.
  QString deepLink = DesktopDeepLink::deepLinkFromArguments(a.arguments());
  // A note file passed on the command line (double click in Explorer) must
  // reach an already running instance instead of being dropped.
  QString fileArg;
  {
    const QStringList args = a.arguments();
    for (int i = 1; i < args.size(); ++i) {
      const QString &arg = args.at(i);
      if (arg.startsWith(QLatin1Char('-')) ||
          arg.startsWith(QStringLiteral("blop:"), Qt::CaseInsensitive))
        continue;
      fileArg = QFileInfo(arg).absoluteFilePath();
      break;
    }
  }
  QString handOff = deepLink;
  if (handOff.isEmpty() && !fileArg.isEmpty() && QFileInfo::exists(fileArg))
    handOff = QStringLiteral("OPENFILE ") + fileArg;
  // Snapshot runs beside an open Blop: no hand-off, no protocol server steal.
  const bool uiSnapshot = qEnvironmentVariableIsSet("BLOP_UI_SNAPSHOT") ||
                        qEnvironmentVariableIsSet("BLOP_UI_TOUR");
  if (!uiSnapshot &&
      DesktopDeepLink::instance().handOffToRunningInstance(
          handOff.isEmpty() ? QStringLiteral("ACTIVATE") : handOff)) {
    return 0;
  }
  if (!uiSnapshot) {
    // Only the primary instance touches the registry / sidecar DLLs.
    DesktopDeepLink::registerProtocolHandler();
    DesktopDeepLink::instance().startServer();
  }
#else
  QString deepLink;
#endif

#ifdef Q_OS_ANDROID
  // v3.18.31: Initialize TLS/SSL backend AFTER QApplication so Qt plugins can load.
  // On Android the OpenSSL backend is a Qt plugin that requires QCoreApplication.
  qDebug() << "=== SSL INITIALIZATION START ===";
  qDebug() << "QApplication created, checking SSL support:";
  qDebug() << "SSL supportsSsl() (initial):" << QSslSocket::supportsSsl();
  qDebug() << "SSL build version:" << QSslSocket::sslLibraryBuildVersionString();
  qDebug() << "SSL runtime version:" << QSslSocket::sslLibraryVersionString();
  if (!QSslSocket::supportsSsl()) {
    qDebug() << "SSL not supported yet, forcing plugin load via QNetworkAccessManager";
    QNetworkAccessManager nam;
    qDebug() << "Supported schemes after NAM:" << nam.supportedSchemes();
    qDebug() << "SSL supportsSsl() (after NAM):" << QSslSocket::supportsSsl();
    QSslConfiguration cfg = QSslConfiguration::defaultConfiguration();
    QSslConfiguration::setDefaultConfiguration(cfg);
    qDebug() << "SSL supportsSsl() (after config):" << QSslSocket::supportsSsl();
  }
  qDebug() << "=== SSL INITIALIZATION END ===";
#endif

  // v3.17.6: bump the global QPixmapCache. The default is 10240 KB on
  // desktop and 1024 KB on mobile -- our note-thumbnail workload needs
  // more headroom (a single A4 page-icon is ~46 KB and we may keep
  // hundreds of them in a long note). 16 MB keeps long-session memory
  // bounded while practically eliminating cache thrashing.
  QPixmapCache::setCacheLimit(16 * 1024);

  // Install in-app crash diagnostics (Qt msg handler + POSIX signal handler).
  // Must run as early as possible after QApplication so we capture early
  // crashes; before blopInitCrashReporting() so our async-signal-safe writer
  // is the first responder for SIGSEGV/etc.
  BlopDiag::install();

  // Read persisted theme (Dark/Light + Accent) before any widget construction
  // so that QSS bricks built during MainWindow setup see the correct tokens.
  // J/K overhaul: the Dark + Blue default now lives in BlopTheme::install()
  // as a *fallback* for first launch. Forcing setMode/setAccent here would
  // overwrite (and persist over) an explicit user choice on every start.
  BlopTheme::instance().install();
#ifndef Q_OS_ANDROID
  // App-weites QMenu-Styling (gleiche Tokens wie BlopInWindowMenu);
  // erneuert sich bei themeChanged selbst.
  BlopOverlay::installMenuStyle();
  // Globale Micro-Transitions: Press-Squash + Magnetic (Desktop only).
  BlopMotionFx::installGlobal(&a);
#endif

  blopLogObservabilityBootstrap();
  blopInitCrashReporting();
  QObject::connect(&a, &QCoreApplication::aboutToQuit, []() {
    blopShutdownCrashReporting();
  });

#ifdef Q_OS_ANDROID
  qInfo() << "[BlopDiag] Native crash capture: adb logcat -d | grep -iE "
             "\"SIGSEGV|DEBUG|AndroidRuntime|blop|Qt\" ; software GL test: "
             "BLOP_ANDROID_SOFTWARE_GL=1 before launch";
#endif

  // set global app font (Blop Study Redesign)
  QFont appFont("Segoe UI", 10);
  appFont.setStyleHint(QFont::SansSerif);
  a.setFont(appFont);

  // --- SPEICHERPFADE EINRICHTEN ---
#ifdef Q_OS_ANDROID
  QString path =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#else
  QString path =
      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
#endif

  // Sicherstellen, dass das Verzeichnis existiert
  QDir dir(path);
  if (!dir.exists())
    dir.mkpath(".");

  // App Logo als Fenster Icon setzen
  a.setWindowIcon(QIcon(":/assets/logo.jpg"));

  // --- HAUPTFENSTER STARTEN ---
  MainWindow *w = new MainWindow();

#ifndef Q_OS_ANDROID
  DesktopDeepLink::instance().setReplyHandler([w](const QString &message) {
    return w->assistantIpc(message);
  });
  QObject::connect(&DesktopDeepLink::instance(),
                   &DesktopDeepLink::messageReceived, w,
                   &MainWindow::handleDesktopDeepLinkMessage);
  if (!deepLink.isEmpty()) {
    QTimer::singleShot(0, w, [w, deepLink]() {
      w->handleDesktopDeepLinkMessage(deepLink);
    });
  }
#endif

  QCommandLineParser parser;
  parser.setApplicationDescription(QStringLiteral("Blop"));
  parser.addHelpOption();
  parser.addPositionalArgument(
      QStringLiteral("file"),
      QStringLiteral("Optional note file to open (.bnote / .blop)"),
      QStringLiteral("[file]"));
  parser.process(a);
  const QStringList pos = parser.positionalArguments();
  QString openPath;
  if (!pos.isEmpty() &&
      !pos.first().startsWith(QStringLiteral("blop:"), Qt::CaseInsensitive))
    openPath = QFileInfo(pos.first()).absoluteFilePath();

  // restoreWindowState() already shows the window. A second show() on the
  // frameless shell drops the first-run size back to the default half window.
  w->restoreWindowState();
  if (!w->isVisible())
    w->show();

  if (!openPath.isEmpty() && QFileInfo::exists(openPath)) {
    QTimer::singleShot(0, w, [w, openPath]() { w->openNotePath(openPath); });
  }

  // Starten des normalen Eventloops
  return a.exec();
}
