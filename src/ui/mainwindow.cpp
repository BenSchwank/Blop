#include "atomicfile.h"
#include "updatechecker.h"
#include "settingskeys.h"
#include "helpdialog.h"
#include "blop_version.h"
#include "atomicfile.h"
#include "mainwindow.h"
#include "UIStyles.h"
#include "canvasview.h"
#include "moderntoolbar.h"
#include "lucideicons.h"
#include "studiotoolbardebugpalette.h"
#include "notechrome.h"
#include "notechromeedge.h"
#include "toolpropertiespanel.h"
#include "tooloptionsstrip.h"
#include <QGraphicsTextItem>
#include "allpagesoverlay.h"
#include "blop_inwindow_menu.h"
#include "androidphonetoolbar.h"
#include "documenttabbar.h"
#include "blopwindowcontrols.h"
#include "focustimer.h"
#include "focustimerchip.h"
#include "librarytagspanel.h"
#include "librarydetailpanel.h"
#include "librarylistcolumns.h"
#include "librarylistheader.h"
#include "libraryexplorertree.h"
#include "librarytagstore.h"
#include "libraryorgstore.h"
#include "libraryorgbar.h"
#include "libraryiconrail.h"
#include "dashboardpage.h"
#include "calendarservice.h"
#include "notepreviewicon.h"
#include "cloudstoragestore.h"
#include "cloudlink.h"
#include "storageprefs.h"
#include "pagethumbnailsidebar.h"
#include "pagebookmarkrail.h"
#include "noteleftrail.h"
#include "radialtoolbarfab.h"
#include "notetoolbars.h"
#include "notetoolmenu.h"
#include "notetoolsettings.h"
#include "penstudiopopover.h"
#include "penpresetbar.h"
#include "newnotedialog.h"
#include "onboardingwizard.h"
#include "overlayscrollindicator.h"
#include "profileeditordialog.h"
#include "settingsdialog.h"
#include "phonelibrarynav.h"
#include "phoneshell.h"
#include "phonechrome.h"
#include "editoroverlays.h"
#include "bloommenu.h"
#include "calendardayview.h"
#include "calendareventeditor.h"
#include "dashdeskhero.h"
#include "dashrightrail.h"
#include "dashwidget.h"
#include "donetodosoverlay.h"
#include "graphaxissettingsdialog.h"
#include "graphquickactionpopup.h"
#include "notesettingspopup.h"
#include "shapescatalogpopover.h"
#include "toolpickeroverlay.h"
#include "tools/GraphCanvasItem.h"

// --- WICHTIGE ZUSÄTZLICHE INCLUDES ---
#include "Note.h"
#include "ToolMode.h"
#include "markdowneditor.h"
#include "strukturnoteeditor.h"
#include "strukturdocument.h"
#include "multipagenoteview.h"
#include "noteeditor.h"
#include "SelectionMenuIcons.h"
#include "notemanager.h"
#include "pagemanager.h"
#include "blop_scroll.h"
#include "blopshell.h"
#include "blopstyle.h"
#include "blop_dialogs.h"
#include "uiscale.h"
#include "tools/ToolManager.h"
#include "toolhotkeys.h"
#include "googleauthmanager.h"
#ifndef Q_OS_ANDROID
#include "desktopdeeplink.h"
#endif
#ifdef Q_OS_ANDROID
#include "androidcontentpicker.h"
#include "androidicons.h"
#include "androidtiledelegate.h"
#include <QAccessible>
#endif

// Tools Includes
#include "tools/EraserTool.h"
#include "tools/ImageTool.h"
#include "tools/LassoTool.h"
#include "tools/RulerTool.h"
#include "tools/ShapeTool.h"
#include "tools/FormulaTool.h"
#include "tools/DimensionTool.h"
#include "tools/TextTool.h" // Neu: TextTool
#include "tools/StickyNoteTool.h"
#include "tools/HandTool.h"
#include "tools/WritingTools.h" // Enthält PenTool, PencilTool, HighlighterTool
#include "tools/LaserTool.h"
// -------------------------------------

#include <QApplication>
#include <QColor>
#include <QMessageBox>
#include <QButtonGroup>
#include <QCheckBox>
#include <QRadioButton>
#include <QAbstractButton>
#include <QRegularExpression>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QBoxLayout>
#include <QComboBox>
#include <QTabBar>
#include <QScrollBar>
#include <QWindow>
#include <QDataStream>
#include <QDateTime>
#include <QDate>
#include <QElapsedTimer>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QHash>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QEventLoop>
#include <QQmlContext>
#include <QEvent>
#include <QContextMenuEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QtMath>
#include <QGraphicsBlurEffect>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QAction>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QEnterEvent>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPalette>
#include <QProcess>
#include <QProgressDialog>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QCursor>
#include <QScreen>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_COLOR_NONE
#define DWMWA_COLOR_NONE 0xFFFFFFFE
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif
#endif
#include <QSet>
#include <QSortFilterProxyModel>
#include <QVariant>
#include <QVariantAnimation>
#include <QSettings>
#include <QSlider>
#include <QStandardPaths>
#include <QFileDialog>
#include <QUuid>
#include <QStyle>
#include <QTimer>
#include <QtGlobal>
#include <QSignalBlocker>
#include <QToolBar>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <algorithm>
#include <functional>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <thread>
#include <utility>
#include <QCloseEvent>
#include <QShowEvent>
#include <QResizeEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QScrollArea>
#include <QUrl>
#include <QUrlQuery>
#include <QMetaObject>
#include <QGuiApplication>
#include <QClipboard>
#include <QFrame>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QKeyEvent>
#include <QShortcut>
#include <QPushButton>
#include <QSplitter>
#include <QSplitterHandle>

#include "blop_diag.h"
#include "blop_inwindow_menu.h"
#include "blop_modal.h"
#include "blopoverlaystyle.h"
#include "blop_theme.h"
#include "blopripple.h"

#ifdef Q_OS_ANDROID
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QQmlError>
#include <QSslSocket>
#include <QTemporaryFile>
#include <QWidget>
#include <QElapsedTimer>
#include <QJniEnvironment>
#include <QJniObject>
#include <QtCore/qnativeinterface.h>
#else
#ifdef BLOP_HAS_WEBENGINE
#include <QtWebEngineWidgets/QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#endif
#endif
// ============================================================================
// KONFIGURATION FÜR ANDROID SCALING & MARGINS
// ============================================================================
// Overview margins (used on both Android and desktop)
static const int MARGIN_OVERVIEW = 20;

#ifdef Q_OS_ANDROID
namespace {
void suppressAndroidAccessibilityForSurface() {
  QAccessible::setActive(false);
}

QColor androidAuthSurfaceColor() {
  // Match library paper/obsidian desk so guest cold-start is not a flat #121212 slab.
  return BlopTheme::instance().isDark() ? BlopStyle::obsidianDesk()
                                        : BlopStyle::paperBgLibrary();
}
} // namespace

static const int SIDEBAR_WIDTH = 248;
// Sidebar list only (Overview grid still uses FONT_SIZE_BASE below)
static const int ROW_HEIGHT_HEADER = 36;
static const int ROW_HEIGHT_ITEM = 46;
static const int SIDEBAR_NAV_FONT_PT = 12;
static const int FONT_SIZE_BASE = 14;
static const int FONT_SIZE_HEADER = 22;
static const int MARGIN_ANDROID_TOP = 50;
static const int MARGIN_ANDROID_SIDE = 16;
static const int FAB_SIZE_ANDROID = 56;
static const int FAB_DISTANCE_FROM_BOTTOM = 30;
#else
static const int SIDEBAR_WIDTH = 300;
static const int ROW_HEIGHT_HEADER = 26;
static const int ROW_HEIGHT_ITEM = 32;
static const int FONT_SIZE_BASE = 10;
static const int FONT_SIZE_HEADER = 18;

namespace {
/// Vertical splitter handle with a centered hairline (drag to resize panes).
class LibrarySidebarSplitterHandle : public QSplitterHandle {
public:
  LibrarySidebarSplitterHandle(Qt::Orientation ori, QSplitter *parent)
      : QSplitterHandle(ori, parent) {
    setCursor(Qt::SizeVerCursor);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_StyledBackground, true);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), BlopStyle::librarySidebar());
    const bool dark = BlopTheme::instance().isDark();
    const QColor line = dark ? QColor(255, 255, 255, 28)
                             : BlopStyle::paperBorder();
    p.setPen(QPen(line, 1));
    const int y = height() / 2;
    p.drawLine(UiScale::dp(10), y, width() - UiScale::dp(10), y);
  }
};

class LibrarySidebarSplitter : public QSplitter {
public:
  explicit LibrarySidebarSplitter(QWidget *parent = nullptr)
      : QSplitter(Qt::Vertical, parent) {
    setObjectName(QStringLiteral("LibrarySidebarSplitter"));
    setChildrenCollapsible(false);
    setHandleWidth(UiScale::dp(8));
    setOpaqueResize(true);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, BlopStyle::librarySidebar());
    pal.setColor(QPalette::Base, BlopStyle::librarySidebar());
    setPalette(pal);
  }

protected:
  QSplitterHandle *createHandle() override {
    return new LibrarySidebarSplitterHandle(orientation(), this);
  }
};
} // namespace
#endif

static const char *BLOP_VERSION = BLOP_VERSION_STR;

/// Embedded Blop Study base URL (Android QML appends "/?native=1" for embedded entry).
static const QString kBlopStudyUrl(QStringLiteral("https://www.blop-study.com"));

/// Display name the Study SPA uses for anonymous shells. Must not unlock Notes.
static bool isPlaceholderStudyUser(const QString &username) {
  const QString u = username.trimmed();
  return u.isEmpty()
      || u.compare(QLatin1String("Gast"), Qt::CaseInsensitive) == 0
      || u.compare(QLatin1String("Guest"), Qt::CaseInsensitive) == 0;
}

/// Guest mode: the user finished onboarding without a Blop/Google account.
/// Notes, dashboard and settings stay usable; only Study/cloud-share features
/// need a login. Set by the onboarding wizard, by logout, and (migration) when
/// an older install completed onboarding but never signed in.
static bool guestModeEnabled() {
  return SettingsKeys::open().value(SettingsKeys::authGuestMode(), false).toBool();
}

/// True when Notes must stay behind the login gate.
static bool isAuthLockedFor(const QString &username) {
  return isPlaceholderStudyUser(username) && !guestModeEnabled();
}

/// Screen readers announce icon-only buttons by their accessible name; reuse
/// the tooltip (or text) where none was set explicitly.
static void fillAccessibleNames(QWidget *root) {
  if (!root)
    return;
  const auto buttons = root->findChildren<QAbstractButton *>();
  for (QAbstractButton *b : buttons) {
    if (!b->accessibleName().isEmpty())
      continue;
    QString name = b->text().remove(QLatin1Char('&')).trimmed();
    if (name.isEmpty())
      name = b->toolTip().trimmed();
    if (!name.isEmpty())
      b->setAccessibleName(name);
  }
}

/// Study backend endpoints that require a session read it from `X-Session-Id`.
static void studySessionHeader(QNetworkRequest &req) {
  const QString sid =
      SettingsKeys::open().value(SettingsKeys::sessionId()).toString().trimmed();
  if (!sid.isEmpty())
    req.setRawHeader("X-Session-Id", sid.toUtf8());
}

static QUrl studyEntryUrlForSavedSession() {
  const QString user =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("username"))
          .toString();
  if (isPlaceholderStudyUser(user))
    return QUrl(kBlopStudyUrl + QStringLiteral("/login"));
  return QUrl(kBlopStudyUrl);
}

// Keep guests on /login. Loading "/" lets StudyFlow paint an empty Gast
// dashboard (navy/blob-blue pane) after a brief login flash.
static const char kStudySessionPollJs[] = R"js(
          (function() {
            window.isBlopDesktopApp = true;
            try {
              if (!window.__blopDesktopBridgeBtn) {
                var gis = document.querySelector('.g_id_signin') ||
                          document.getElementById('g_id_signin');
                if (gis && gis.parentNode) {
                  window.__blopDesktopBridgeBtn = true;
                  gis.style.display = 'none';
                  var onload = document.getElementById('g_id_onload');
                  if (onload) onload.remove();
                  var btn = document.createElement('button');
                  btn.type = 'button';
                  btn.textContent = 'Über Google anmelden';
                  btn.style.cssText =
                    'width:100%;padding:14px 16px;border-radius:10px;border:1px solid #ccc;' +
                    'background:#fff;color:#222;font:600 15px/1.2 system-ui,sans-serif;cursor:pointer;';
                  btn.onclick = function() {
                    localStorage.setItem('trigger_google_login', '1');
                  };
                  gis.parentNode.insertBefore(btn, gis);
                }
              }
            } catch (e) {}

            if (localStorage.getItem('trigger_google_login') === '1') {
                localStorage.removeItem('trigger_google_login');
                return 'TRIGGER_GOOGLE_LOGIN';
            }
            var u = (localStorage.getItem('username') || '').trim();
            var s = (localStorage.getItem('session_id') || '').trim();
            var path = (location.pathname || '').toLowerCase();
            var placeholder = !u || u.toLowerCase() === 'gast' || u.toLowerCase() === 'guest';
            var authPath = path.indexOf('/login') !== -1
                || path.indexOf('/register') !== -1
                || path.indexOf('/forgot') !== -1
                || path.indexOf('/reset') !== -1
                || path.indexOf('/datenschutz') !== -1
                || path.indexOf('/privacy') !== -1;
            var authed = !placeholder && !!s;
            if (!authed && !authPath) {
              if (!window.__blopGateLogin) {
                window.__blopGateLogin = 1;
                location.replace('/login');
              }
              return '';
            }
            window.__blopGateLogin = 0;
            return authed ? u : '';
          })();
        )js";

static QColor libraryNavTint(const QString &iconKey) {
#ifndef Q_OS_ANDROID
  // Desktop Bibliothek: one quiet ink language (readable on light + dark wells).
  const bool quiet =
      iconKey == QLatin1String("home") || iconKey == QLatin1String("star") ||
      iconKey == QLatin1String("trash") || iconKey == QLatin1String("folder") ||
      iconKey == QLatin1String("search") || iconKey == QLatin1String("add") ||
      iconKey == QLatin1String("person") || iconKey == QLatin1String("user") ||
      iconKey == QLatin1String("account") || iconKey == QLatin1String("palette") ||
      iconKey == QLatin1String("settings") || iconKey == QLatin1String("more_pill") ||
      iconKey == QLatin1String("device") || iconKey == QLatin1String("cloud");
  if (quiet) {
    return BlopTheme::instance().isDark() ? QColor(0xC8, 0xCD, 0xD8)
                                          : BlopStyle::paperInkMuted();
  }
#endif
  if (iconKey == QLatin1String("home"))
    return QColor(QStringLiteral("#A78BFA"));
  if (iconKey == QLatin1String("folder"))
    return QColor(QStringLiteral("#E8C26A"));
  if (iconKey == QLatin1String("device"))
    return QColor(QStringLiteral("#7DD3FC"));
  if (iconKey == QLatin1String("cloud"))
    return QColor(QStringLiteral("#60A5FA"));
  if (iconKey == QLatin1String("drive"))
    return QColor(QStringLiteral("#34A853"));
  if (iconKey == QLatin1String("dropbox"))
    return QColor(QStringLiteral("#0061FF"));
  if (iconKey == QLatin1String("onedrive"))
    return QColor(QStringLiteral("#0078D4"));
  return BlopTheme::textSecondary();
}

static QColor libraryPageBackground() {
  return BlopStyle::libraryMain();
}

namespace {

/// Lowercased searchable text of a .bnote (title, page titles, text boxes,
/// sticky notes), cached by path + mtime + size so typing in the library
/// search does not re-parse every note on each keystroke.
static bool noteContentContains(const QString &path, const QString &needleLower) {
  struct Entry {
    qint64 mtime{0};
    qint64 size{-1};
    QString text;
  };
  static QHash<QString, Entry> cache;
  if (!path.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive))
    return false;
  const QFileInfo fi(path);
  if (!fi.exists() || fi.size() > 32 * 1024 * 1024)
    return false;
  const qint64 mt = fi.lastModified().toMSecsSinceEpoch();
  auto it = cache.find(path);
  if (it == cache.end() || it->mtime != mt || it->size != fi.size()) {
    Entry e;
    e.mtime = mt;
    e.size = fi.size();
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
      const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
      QStringList parts;
      parts << root.value("title").toString();
      const QJsonArray pages = root.value("pages").toArray();
      for (const QJsonValue &pv : pages) {
        const QJsonObject po = pv.toObject();
        parts << po.value("title").toString();
        for (const QJsonValue &tv : po.value("texts").toArray())
          parts << tv.toObject().value("text").toString();
        for (const QJsonValue &sv : po.value("stickies").toArray())
          parts << sv.toObject().value("t").toString();
      }
      e.text = parts.join(QLatin1Char(0x0A)).toLower();
    }
    it = cache.insert(path, e);
  }
  return it->text.contains(needleLower);
}

class LibraryFilterProxy : public QSortFilterProxyModel {
public:
  enum class SmartView { All, Favorites, Recent, Untagged };
  enum class SortMode { Name, Modified, Place, Size };

  explicit LibraryFilterProxy(QObject *parent = nullptr)
      : QSortFilterProxyModel(parent) {
    setDynamicSortFilter(true);
    setSortCaseSensitivity(Qt::CaseInsensitive);
  }

  void setSearchText(const QString &text) {
    if (m_search == text)
      return;
    m_search = text.trimmed();
    refreshFilter();
  }

  void setRequiredTags(const QStringList &tags) {
    if (m_tags == tags)
      return;
    m_tags = tags;
    refreshFilter();
  }

  void setSmartView(SmartView view) {
    if (m_smartView == view)
      return;
    m_smartView = view;
    refreshFilter();
  }

  void setSortMode(SortMode mode) {
    if (m_sortMode == mode)
      return;
    m_sortMode = mode;
    invalidate();
    sort(0, m_sortOrder);
  }

  void setSortOrder(Qt::SortOrder order) {
    if (m_sortOrder == order)
      return;
    m_sortOrder = order;
    invalidate();
    sort(0, m_sortOrder);
  }

  void setSort(SortMode mode, Qt::SortOrder order) {
    const bool changed = (m_sortMode != mode) || (m_sortOrder != order);
    m_sortMode = mode;
    m_sortOrder = order;
    if (!changed)
      return;
    invalidate();
    sort(0, m_sortOrder);
  }

  SmartView smartView() const { return m_smartView; }
  SortMode sortMode() const { return m_sortMode; }
  Qt::SortOrder sortOrder() const { return m_sortOrder; }

protected:
  bool filterAcceptsRow(int sourceRow,
                        const QModelIndex &sourceParent) const override {
    const QAbstractItemModel *src = sourceModel();
    if (!src)
      return true;
    const QModelIndex idx = src->index(sourceRow, 0, sourceParent);
    if (!idx.isValid())
      return false;

    const auto *fsm = qobject_cast<const QFileSystemModel *>(src);
    const QString name = idx.data(Qt::DisplayRole).toString();
    const QString path =
        fsm ? fsm->filePath(idx) : idx.data(Qt::UserRole).toString();
    const bool isDir = fsm && fsm->isDir(idx);

    // Never show the trash folder as a normal library tile.
    if (name == QLatin1String(".Papierkorb"))
      return false;
    // Struktur-linked A4 embeds live here — keep them out of the library.
    if (name == QLatin1String(".blop-embeds"))
      return false;
    if (path.contains(QLatin1String("/.blop-embeds/")) ||
        path.contains(QLatin1String("\\.blop-embeds\\")))
      return false;

    // Favorites / Recent / Untagged: do not force every folder through.
    // Name/All still pass dirs so nested navigation stays mappable.
    const bool filterDirs =
        m_smartView == SmartView::Favorites ||
        m_smartView == SmartView::Recent ||
        m_smartView == SmartView::Untagged ||
        !m_search.isEmpty() || !m_tags.isEmpty();
    if (isDir && !filterDirs)
      return true;
    if (isDir && m_smartView == SmartView::Favorites)
      return LibraryOrgStore::isFavorite(path);
    if (isDir && filterDirs && m_smartView != SmartView::Favorites)
      return false; // hide dirs under search/recent/untagged listings

    // Library tiles are notes only — ignore Assistent settings JSON and other
    // loose files so they never appear as fake yellow "folders".
    if (!isDir) {
      const bool isNote =
          name.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive) ||
          name.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive) ||
          name.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive);
      if (!isNote)
        return false;
    }

    if (!m_search.isEmpty() && !name.contains(m_search, Qt::CaseInsensitive) &&
        !(m_search.size() >= 2 &&
          noteContentContains(path, m_search.toLower())))
      return false;

    switch (m_smartView) {
    case SmartView::Favorites:
      if (!LibraryOrgStore::isFavorite(path))
        return false;
      break;
    case SmartView::Recent: {
      const QStringList recent = LibraryOrgStore::recentPaths(24);
      if (!recent.contains(path))
        return false;
      break;
    }
    case SmartView::Untagged:
      if (!LibraryTagStore::tagsForPath(path).isEmpty())
        return false;
      break;
    case SmartView::All:
    default:
      break;
    }

    if (m_tags.isEmpty())
      return true;

    // Folders already returned above; notes must match required tags.
    const QStringList noteTags = LibraryTagStore::tagsForPath(path);
    for (const QString &need : m_tags) {
      bool hit = false;
      for (const QString &have : noteTags) {
        if (have.compare(need, Qt::CaseInsensitive) == 0) {
          hit = true;
          break;
        }
      }
      if (!hit)
        return false;
    }
    return true;
  }

  bool lessThan(const QModelIndex &left, const QModelIndex &right) const override {
    const auto *fsm = qobject_cast<const QFileSystemModel *>(sourceModel());
    if (!fsm)
      return QSortFilterProxyModel::lessThan(left, right);

    const bool leftDir = fsm->isDir(left);
    const bool rightDir = fsm->isDir(right);
    // Folders first for Name sort; for Recent/Modified keep mixed by date.
    if (m_sortMode == SortMode::Name && leftDir != rightDir)
      return leftDir && !rightDir;

    const QString leftPath = fsm->filePath(left);
    const QString rightPath = fsm->filePath(right);

    if (m_sortMode == SortMode::Modified || m_smartView == SmartView::Recent) {
      if (m_smartView == SmartView::Recent) {
        const QStringList recent = LibraryOrgStore::recentPaths(48);
        const int li = recent.indexOf(leftPath);
        const int ri = recent.indexOf(rightPath);
        if (li >= 0 || ri >= 0)
          return (li >= 0 ? li : 9999) < (ri >= 0 ? ri : 9999);
      }
      const QDateTime lt = QFileInfo(leftPath).lastModified();
      const QDateTime rt = QFileInfo(rightPath).lastModified();
      if (lt != rt)
        return lt < rt; // Ascending=oldest first; Descending=newest first
    }

    if (m_sortMode == SortMode::Place) {
      // MainWindow is not available here — compare by path root heuristics.
      const QString lp = leftPath.toLower();
      const QString rp = rightPath.toLower();
      if (lp != rp)
        return lp < rp;
    }

    if (m_sortMode == SortMode::Size) {
      const qint64 ls = leftDir ? -1 : QFileInfo(leftPath).size();
      const qint64 rs = rightDir ? -1 : QFileInfo(rightPath).size();
      if (ls != rs)
        return ls < rs;
    }

    const QString ln = left.data(Qt::DisplayRole).toString();
    const QString rn = right.data(Qt::DisplayRole).toString();
    return QString::localeAwareCompare(ln, rn) < 0;
  }

private:
  void refreshFilter() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    endFilterChange();
#else
    invalidateFilter();
#endif
    sort(0, m_sortOrder);
  }

  QString m_search;
  QStringList m_tags;
  SmartView m_smartView{SmartView::All};
  SortMode m_sortMode{SortMode::Name};
  Qt::SortOrder m_sortOrder{Qt::AscendingOrder};
};

QString blopWebMenuStyleSheet() {
  // Einheitliches Overlay-Menue-Design (Tokens aus BlopOverlay::menuQss).
  return BlopOverlay::menuQss();
}

// Lightweight in-window toast. Replaces QMessageBox on Android, where any
// QDialog::exec() crashes the single-window surface (Qt 6.10 inproc). The
// toast is a plain QLabel child of window() (no top-level flags), auto-hides
// after `durationMs`, and never blocks the event loop.
void showAndroidToast(QWidget *anchor, const QString &text,
                      int durationMs = 2200) {
  QWidget *win = anchor ? anchor->window() : nullptr;
  if (!win)
    return;
  auto *toast = new QLabel(text, win);
  toast->setAttribute(Qt::WA_DeleteOnClose);
  toast->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  toast->setAlignment(Qt::AlignCenter);
  toast->setWordWrap(true);
  toast->setStyleSheet(QStringLiteral(
      "QLabel { background: rgba(20,20,30,0.92); color: #E8E4FF;"
      " border: 1px solid rgba(255,255,255,0.10); border-radius: 10px;"
      " padding: 10px 18px; font-size: 14px; }"));
  const int maxW = qMin(win->width() - UiScale::dp(40), UiScale::dp(360));
  toast->setMaximumWidth(maxW);
  toast->adjustSize();
  toast->move((win->width() - toast->width()) / 2,
              win->height() - toast->height() - UiScale::dp(60));
  toast->show();
  toast->raise();
  QTimer::singleShot(durationMs, toast, &QWidget::close);
}

// In-window crash report overlay. Reads the previous run's crash dump via
// BlopDiag::takeCrashReportIfPresent() and displays it as a child QWidget of
// the parent window (NOT a top-level QDialog -- that path is exactly what
// crashes on Android). Provides Copy/Mail/Dismiss buttons.
// Shown after a previous run aborted (SIGSEGV/SIGABRT…). Must use BlopModal —
// a raw full-window rgba backdrop with a free-floating frame left a permanent
// "black glass pane" on Android whenever the frame laid out off-screen.
void showCrashReportOverlay(QWidget *parent, const QString &report) {
  if (!parent || report.isEmpty())
    return;
  QWidget *win = parent->window();
  if (!win)
    return;

  // Never stack on an existing modal/scrim.
  if (win->findChild<BlopModal *>(QString(), Qt::FindDirectChildrenOnly))
    return;
  const auto leftovers = win->findChildren<QWidget *>(
      QStringLiteral("BlopCrashBackdrop"), Qt::FindDirectChildrenOnly);
  for (QWidget *w : leftovers) {
    if (w)
      w->deleteLater();
  }

  auto *form = new QWidget;
  form->setObjectName(QStringLiteral("BlopCrashReportForm"));
  auto *vlay = new QVBoxLayout(form);
  vlay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()));
  vlay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  auto *title = new QLabel(QObject::tr("Letzter Lauf ist abgestürzt"), form);
  title->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: #FF6B6B; font-size: 15px; font-weight: 700; "
                     "background: transparent;")));
  vlay->addWidget(title);

  auto *subtitle = new QLabel(
      QObject::tr("Der Stack Trace unten hilft uns, die Ursache zu finden. "
                  "Bitte mit \"Kopieren\" einsenden."),
      form);
  subtitle->setWordWrap(true);
  subtitle->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: %1; font-size: 12px; background: transparent;")
          .arg(BlopTheme::textSecondary().name())));
  vlay->addWidget(subtitle);

  auto *textEdit = new QPlainTextEdit(form);
  textEdit->setReadOnly(true);
  textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
  textEdit->setPlainText(report);
  textEdit->setMinimumHeight(UiScale::dp(180));
  textEdit->setStyleSheet(BlopTheme::themed(
      QStringLiteral("QPlainTextEdit {"
                     "  background: %1; color: %2;"
                     "  border: 1px solid %3; border-radius: 8px;"
                     "  font-family: 'Consolas','Courier New',monospace;"
                     "  font-size: 11px; }")
          .arg(BlopTheme::surfaceMuted().name(QColor::HexRgb),
               BlopTheme::textPrimary().name(QColor::HexRgb),
               BlopTheme::borderSubtle().name(QColor::HexRgb))));
  vlay->addWidget(textEdit, 1);

  auto *btnRow = new QHBoxLayout();
  btnRow->setSpacing(UiScale::dp(8));
  auto *btnCopy = new QPushButton(QObject::tr("Kopieren"), form);
  btnCopy->setStyleSheet(BlopTheme::secondaryButtonQss());
  auto *btnMail = new QPushButton(QObject::tr("Per Mail senden"), form);
  btnMail->setStyleSheet(BlopTheme::secondaryButtonQss());
  auto *btnDismiss = new QPushButton(QObject::tr("Verwerfen"), form);
  btnDismiss->setStyleSheet(BlopTheme::primaryButtonQss());
  btnRow->addWidget(btnCopy);
  btnRow->addWidget(btnMail);
  btnRow->addStretch(1);
  btnRow->addWidget(btnDismiss);
  vlay->addLayout(btnRow);

  BlopModal *modal = BlopModal::present(win, form, BlopModal::Mode::Card,
                                        QObject::tr("Absturzbericht"));
  if (!modal) {
    form->deleteLater();
    return;
  }
#ifdef Q_OS_ANDROID
  modal->setPreferredCardWidth(UiScale::dp(360));
#else
  modal->setPreferredCardWidth(UiScale::dp(520));
#endif

  QObject::connect(btnCopy, &QPushButton::clicked, form, [report]() {
    if (auto *cb = QGuiApplication::clipboard())
      cb->setText(report);
  });
  QObject::connect(btnMail, &QPushButton::clicked, form, [report]() {
    QUrl mailto;
    mailto.setScheme(QStringLiteral("mailto"));
    mailto.setPath(QStringLiteral(""));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("subject"),
                   QStringLiteral("Blop Crash Report"));
    QString body = report;
    if (body.size() > 1800)
      body = body.left(1800) + QStringLiteral("\n... (truncated)");
    q.addQueryItem(QStringLiteral("body"), body);
    mailto.setQuery(q);
    QDesktopServices::openUrl(mailto);
  });
  QObject::connect(btnDismiss, &QPushButton::clicked, modal, &BlopModal::dismiss);
  QObject::connect(modal, &BlopModal::dismissed, form, &QObject::deleteLater);
}

void applyBlopWebSheetStyle(QDialog *dlg) {
  // v3.18.1: themed()-Wrap, damit die Web-Dialoge im Light-Mode nicht als
  // dunkle Fremdkörper erscheinen (Dark-Mode bleibt unverändert).
  dlg->setStyleSheet(BlopTheme::themed(QString::fromUtf8(
      R"(QDialog { background-color: #14121F; }
QLabel { color: #E8E4FF; font-size: 13px; background: transparent; }
QLineEdit { background-color: #1A1829; color: #F2F1FF; border: 1px solid #2C2940; border-radius: 10px; padding: 10px 14px; font-size: 13px; min-height: 20px; selection-background-color: rgba(124,92,252,0.45); }
QLineEdit:focus { border: 1px solid rgba(124,92,252,0.75); }
QListWidget { background-color: #1A1829; color: #E8E4FF; border: 1px solid #2C2940; border-radius: 10px; padding: 4px; outline: none; font-size: 13px; }
QListWidget::item { padding: 10px 12px; border-radius: 6px; }
QListWidget::item:selected { background: rgba(124,92,252,0.38); color: #FFFFFF; }
QListWidget::item:hover { background: rgba(255,255,255,0.06); })")));
}

QString blopPrimaryButtonStyle() { return BlopTheme::primaryButtonQss(); }

QString blopGhostButtonStyle() { return BlopTheme::secondaryButtonQss(); }

QByteArray replyBody(QNetworkReply *reply) {
  if (!reply || reply->error() != QNetworkReply::NoError || !reply->isOpen())
    return {};
  return reply->readAll();
}

QByteArray postJsonSync(QNetworkAccessManager *nam, const QUrl &url,
                        const QJsonObject &payload, int *statusCodeOut = nullptr,
                        QNetworkReply::NetworkError *errorOut = nullptr) {
  if (!nam) {
    if (statusCodeOut)
      *statusCodeOut = 0;
    if (errorOut)
      *errorOut = QNetworkReply::UnknownNetworkError;
    return QByteArray();
  }
  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  const QString sid =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("session_id"))
          .toString()
          .trimmed();
  if (!sid.isEmpty())
    req.setRawHeader("X-Session-Id", sid.toUtf8());
  QNetworkReply *reply =
      nam->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
  QEventLoop loop;
  QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
  loop.exec();
  if (statusCodeOut)
    *statusCodeOut =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  if (errorOut)
    *errorOut = reply->error();
  const QByteArray raw = replyBody(reply);
  reply->deleteLater();
  return raw;
}

QByteArray getSync(QNetworkAccessManager *nam, const QUrl &url,
                   int *statusCodeOut = nullptr,
                   QNetworkReply::NetworkError *errorOut = nullptr) {
  if (!nam) {
    if (statusCodeOut)
      *statusCodeOut = 0;
    if (errorOut)
      *errorOut = QNetworkReply::UnknownNetworkError;
    return QByteArray();
  }
  QNetworkRequest req(url);
  const QString sid =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("session_id"))
          .toString()
          .trimmed();
  if (!sid.isEmpty())
    req.setRawHeader("X-Session-Id", sid.toUtf8());
  QNetworkReply *reply = nam->get(req);
  QEventLoop loop;
  QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
  loop.exec();
  if (statusCodeOut)
    *statusCodeOut =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  if (errorOut)
    *errorOut = reply->error();
  const QByteArray raw = replyBody(reply);
  reply->deleteLater();
  return raw;
}

QString chooseCloudFolderId(QWidget *parent, QNetworkAccessManager *nam,
                            const QString &username) {
  int status = 0;
  QNetworkReply::NetworkError err = QNetworkReply::NoError;
  QUrl foldersUrl(kBlopStudyUrl + "/api/folders");
  QUrlQuery query;
  query.addQueryItem("username", username);
  const QString sid =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("session_id"))
          .toString()
          .trimmed();
  if (!sid.isEmpty())
    query.addQueryItem(QStringLiteral("session_id"), sid);
  foldersUrl.setQuery(query);
  const QByteArray raw = getSync(nam, foldersUrl, &status, &err);
  if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
    BlopDialogs::notify(parent, QStringLiteral("Ordner laden fehlgeschlagen"),
                        QStringLiteral("Serverantwort (%1):\n%2")
                            .arg(status)
                            .arg(QString::fromUtf8(raw)));
    return QString();
  }
  const QJsonDocument doc = QJsonDocument::fromJson(raw);
  if (!doc.isArray()) {
    BlopDialogs::notify(parent, QStringLiteral("Ordner laden fehlgeschlagen"),
                        QStringLiteral("Unerwartete Antwort vom Server."));
    return QString();
  }
  QStringList labels;
  QHash<QString, QString> labelToId;
  for (const QJsonValue &v : doc.array()) {
    const QJsonObject o = v.toObject();
    const QString id = o.value("id").toString().trimmed();
    if (id.isEmpty())
      continue;
    const QString name = o.value("name").toString().trimmed();
    const QString label = name.isEmpty() ? id : QString("%1 (%2)").arg(name, id);
    labels << label;
    labelToId.insert(label, id);
  }
  if (labels.isEmpty()) {
    BlopDialogs::notify(parent, QStringLiteral("Keine Ordner"),
                        QStringLiteral("Es wurden keine Cloud-Ordner gefunden."));
    return QString();
  }
  const QString chosen = BlopDialogs::promptChoice(
      parent, QStringLiteral("Cloud-Zielordner"),
      QStringLiteral("Wähle den Zielordner:"), labels, 0);
  if (chosen.isEmpty())
    return QString();
  return labelToId.value(chosen);
}

QString resolveCloudFileId(QWidget *parent, QNetworkAccessManager *nam,
                           const QString &username,
                           const QString &localFilePathOrName) {
  const QString localName = QFileInfo(localFilePathOrName).fileName().trimmed();
  const QString localBase = QFileInfo(localFilePathOrName).baseName().trimmed();

  int status = 0;
  QNetworkReply::NetworkError err = QNetworkReply::NoError;
  QUrl foldersUrl(kBlopStudyUrl + "/api/folders");
  QUrlQuery folderQuery;
  folderQuery.addQueryItem("username", username);
  const QString sid =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("session_id"))
          .toString()
          .trimmed();
  if (!sid.isEmpty())
    folderQuery.addQueryItem(QStringLiteral("session_id"), sid);
  foldersUrl.setQuery(folderQuery);
  const QByteArray foldersRaw = getSync(nam, foldersUrl, &status, &err);
  if (err != QNetworkReply::NoError || status < 200 || status >= 300)
    return QString();
  const QJsonDocument foldersDoc = QJsonDocument::fromJson(foldersRaw);
  if (!foldersDoc.isArray())
    return QString();

  QString fallbackId;
  for (const QJsonValue &folderVal : foldersDoc.array()) {
    const QJsonObject folderObj = folderVal.toObject();
    const QString folderId = folderObj.value("id").toString().trimmed();
    if (folderId.isEmpty())
      continue;
    QUrl filesUrl(kBlopStudyUrl + "/api/files/" + QUrl::toPercentEncoding(folderId));
    QUrlQuery filesQuery;
    filesQuery.addQueryItem("username", username);
    if (!sid.isEmpty())
      filesQuery.addQueryItem(QStringLiteral("session_id"), sid);
    filesUrl.setQuery(filesQuery);

    int filesStatus = 0;
    QNetworkReply::NetworkError filesErr = QNetworkReply::NoError;
    const QByteArray filesRaw = getSync(nam, filesUrl, &filesStatus, &filesErr);
    if (filesErr != QNetworkReply::NoError || filesStatus < 200 || filesStatus >= 300)
      continue;
    const QJsonDocument filesDoc = QJsonDocument::fromJson(filesRaw);
    if (!filesDoc.isArray())
      continue;
    for (const QJsonValue &fileVal : filesDoc.array()) {
      const QJsonObject fileObj = fileVal.toObject();
      const QString cloudId = fileObj.value("id").toString().trimmed();
      const QString cloudName = fileObj.value("name").toString().trimmed();
      if (cloudId.isEmpty())
        continue;
      if (!localName.isEmpty() && cloudName.compare(localName, Qt::CaseInsensitive) == 0)
        return cloudId;
      if (!localBase.isEmpty() && QFileInfo(cloudName).baseName().compare(localBase, Qt::CaseInsensitive) == 0) {
        if (fallbackId.isEmpty())
          fallbackId = cloudId;
      }
    }
  }
  return fallbackId;
}

#ifdef Q_OS_ANDROID
void applyAndroidImmersiveUi() {
  // Keep system bars hidden app-wide; re-apply on key UI lifecycle moments
  // because Android can restore bars after focus/layer transitions.
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid())
      return;

    QJniObject window =
        activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
    if (!window.isValid())
      return;

    // NOTE: deliberately NOT calling addFlags(FLAG_DRAWS_SYSTEM_BAR_
    // BACKGROUNDS, 0x80000000). With it, OEM SystemUI (especially on
    // Samsung One UI) ends up re-tinting a "protected" strip at the
    // top - that black bar the user kept reporting. Without the flag
    // plus the transparent statusBarColor below, the app's own
    // background fills the top edge.
    window.callMethod<void>("setStatusBarColor", "(I)V", 0x00000000);
    window.callMethod<void>("setNavigationBarColor", "(I)V", 0x00000000);

    // Modern edge-to-edge: tell the window not to fit system bars so
    // app content extends into the area where the status bar / nav
    // bar are drawn. API 30+, no-op on older versions (the
    // IMMERSIVE_STICKY decorView flags below cover those).
    const int sdkInt = QJniObject::getStaticField<jint>(
        "android/os/Build$VERSION", "SDK_INT");
    if (sdkInt >= 30) {
      window.callMethod<void>("setDecorFitsSystemWindows", "(Z)V",
                              jboolean(false));
    }

    QJniObject decorView =
        window.callObjectMethod("getDecorView", "()Landroid/view/View;");
    if (decorView.isValid()) {
      // v3.18.52: edge-to-edge WITHOUT hiding the system bars. The status /
      // navigation bars stay visible (and transparent, see setStatusBarColor
      // above) while app content draws behind them. Previously we also set
      // HIDE_NAVIGATION (0x2) | FULLSCREEN (0x4) | IMMERSIVE_STICKY (0x1000),
      // which *hid* the status bar; Qt's QScreen::availableGeometry still
      // reported the status-bar height, so the header reserved a top inset for
      // a bar that wasn't there — the phantom "Balken" strip that left the app
      // not flush with the display. Keeping only the LAYOUT_* flags makes the
      // computed inset match the real, visible status bar.
      // SYSTEM_UI_FLAG_LAYOUT_STABLE | LAYOUT_HIDE_NAVIGATION | LAYOUT_FULLSCREEN
      const jint uiFlags = 0x00000100 | 0x00000200 | 0x00000400;
      decorView.callMethod<void>("setSystemUiVisibility", "(I)V", uiFlags);
    }
  });
}

void syncAndroidHeaderGeometry(MainWindow *window) {
  if (!window)
    return;
  QWidget *chrome = window->findChild<QWidget *>(QStringLiteral("AndroidTopChrome"));
  QWidget *inner =
      window->findChild<QWidget *>(QStringLiteral("AndroidTopHeaderInner"));
  if (!chrome || !inner)
    return;
  
  // v3.18.27: During login (authNavigationLocked), hide header completely to avoid margin
  if (window->isAuthNavigationLocked()) {
    chrome->setVisible(false);
    chrome->setFixedHeight(0);
    return;
  } else {
    chrome->setVisible(true);
  }
  auto *headerLay = qobject_cast<QHBoxLayout *>(inner->layout());
  if (!headerLay)
    return;

  const int clampedInset = UiScale::safeTopPx(window);
  const bool phoneUi = UiScale::isAndroidPhoneUi(window);
  QWidget *docTabs =
      window->findChild<QWidget *>(QStringLiteral("AndroidDocumentTabBar"));
  const bool editorChrome = docTabs && docTabs->isVisible();
  QWidget *notesTab =
      window->findChild<QWidget *>(QStringLiteral("AndroidHeaderTabNotes"));
  const bool tabsShowing = notesTab && notesTab->isVisible();

  // Phone shell: library / Study / Dashboard use a status-bar spacer only.
  // Editor keeps the full chrome (back + export + document tabs).
  if (phoneUi && !editorChrome && !tabsShowing) {
    const int spacer = qMax(1, clampedInset);
    chrome->setFixedHeight(spacer);
    inner->setFixedHeight(spacer);
    headerLay->setContentsMargins(0, 0, 0, 0);
    return;
  }

  // Anchor responsive sizing to the *usable* viewport (screen minus a small
  // safety margin against Android system cutouts that availableGeometry
  // doesn't always reflect). This is what guarantees the right-edge buttons
  // (Page-Manager, Export-three-dots) stay reachable on phones.
  const int screenW = UiScale::androidUsableViewportWidthPx(window);
  const int contentW = UiScale::androidContentWidthPx(window);

  // Tablet vs phone via physical screen size (mm) - independent of any
  // OEM logicalDpi quirks. Phones get the compact layout; tablets keep
  // the roomier desktop-style layout with the inline search bar.
  const bool isTablet = UiScale::isAndroidTablet(window);
  const bool narrowPhone = !isTablet;
  const int horizontalPad = narrowPhone
                                ? UiScale::dp(8)
                                : UiScale::safeHorizontalPaddingPx(window);
  // Always reserve dp(12) on the right edge on Android so the Export
  // three-dots / Page-Manager pill never sits flush against a curved
  // corner or gesture inset.
  const int rightPad = UiScale::dp(12);
  // v3.18.7: was UiScale::dp(4). See setupUi() comment — keeps the chip
  // row flush against the status-bar inset without a discrete dark lip.
  const int topExtra = 0;

  const int headerHeight =
      qBound(UiScale::dp(46), int(screenW * 0.09), UiScale::dp(60));
  // Smaller chrome buttons on narrow phones - mandatory headroom for tabs +
  // searchbar + right-side menu.
  const int btnW = narrowPhone
                       ? qBound(UiScale::dp(34), int(screenW * 0.10),
                                UiScale::dp(46))
                       : qBound(UiScale::dp(40), int(screenW * 0.11),
                                UiScale::dp(56));
  const int btnH =
      qBound(UiScale::dp(36), int(headerHeight * 0.75), UiScale::dp(44));
  const int compactPillH =
      qBound(UiScale::dp(36), int(headerHeight * 0.72), UiScale::dp(44));
  const int rowHeight = headerHeight + clampedInset + topExtra;
  const int tabsH =
      (docTabs && docTabs->isVisible()) ? qMax(UiScale::dp(36), docTabs->height()) : 0;
  const int totalHeight = rowHeight + tabsH;

  chrome->setFixedHeight(totalHeight);
  inner->setFixedHeight(rowHeight);
  headerLay->setContentsMargins(horizontalPad, clampedInset + topExtra,
                                rightPad, UiScale::dp(4));
  headerLay->setSpacing(narrowPhone ? UiScale::dp(6) : UiScale::dp(8));

  auto syncBtn = [&](QWidget *w) {
    if (!w)
      return;
    w->setFixedSize(btnW, btnH);
  };
  syncBtn(window->findChild<QWidget *>(QStringLiteral("AndroidHeaderBtnHome")));
  syncBtn(window->findChild<QWidget *>(QStringLiteral("AndroidHeaderBtnMenu")));
  syncBtn(
      window->findChild<QWidget *>(QStringLiteral("AndroidHeaderBtnPageMgr")));
  syncBtn(window->findChild<QWidget *>(QStringLiteral("AndroidHeaderBtnExport")));
  // v3.18.5: square icon (22dp) inside the home pill instead of
  // icon-stretched-to-button. Other header buttons stay full-rect.
  if (auto *home = window->findChild<QAbstractButton *>(
          QStringLiteral("AndroidHeaderBtnHome"))) {
    home->setIconSize(QSize(UiScale::dp(22), UiScale::dp(22)));
  }

  // Pill height is the only purely-geometric value here. Padding/font-size/
  // max-width live in applyAndroidTabStyles() (narrow-phone-aware QSS) so
  // they survive tab-switch resets that re-apply colour-state stylesheets.
  auto syncPillHeight = [&](QWidget *w) {
    if (!w)
      return;
    w->setFixedHeight(compactPillH);
  };
  syncPillHeight(window->findChild<QWidget *>(QStringLiteral("AndroidHeaderTabNotes")));
  syncPillHeight(window->findChild<QWidget *>(QStringLiteral("AndroidHeaderTabStudy")));
  // Re-apply the narrow-aware QSS in case orientation/inset changed.
  if (QStackedWidget *stack =
          window->findChild<QStackedWidget *>(QStringLiteral("MainContentStack"))) {
    window->applyAndroidTabStyles(stack->currentIndex());
  } else {
    // Fallback: assume Notes-active if stack not found yet (early setup).
    window->applyAndroidTabStyles(0);
  }

  if (QWidget *plus =
          window->findChild<QWidget *>(QStringLiteral("AndroidHeaderBtnPlus"))) {
    plus->setFixedSize(qBound(UiScale::dp(28), int(screenW * 0.085),
                              UiScale::dp(36)),
                       compactPillH);
  }

  if (QLineEdit *searchBar = window->findChild<QLineEdit *>(
          QStringLiteral("androidTopSearchBar"))) {
    searchBar->setFixedHeight(btnH);
    // Reserve room for the two right-side editor buttons (Page-Manager +
    // Export) plus their gaps so the search bar shrinks first instead of
    // squeezing them off-screen.
    const int rightReserved = 2 * btnW + 3 * headerLay->spacing();
    const int searchMin = narrowPhone ? UiScale::dp(60) : UiScale::dp(100);
    const int searchMaxCap = qBound(UiScale::dp(140),
                                     int(screenW * 0.40),
                                     UiScale::dp(360));
    const int searchMax = qMax(searchMin,
                               qMin(contentW - rightReserved, searchMaxCap));
    searchBar->setMinimumWidth(searchMin);
    searchBar->setMaximumWidth(searchMax);

    // Phones (anything < 600 dp wide via DPI-robust check) hide the search
    // bar entirely so the right-side menu always has room. Switch its size
    // policy to Ignored too — an Expanding QLineEdit can keep claiming
    // horizontal space even while invisible.
    if (!isTablet) {
      searchBar->setProperty("blopHiddenBecauseTooNarrow", true);
      searchBar->hide();
      searchBar->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    } else {
      searchBar->setProperty("blopHiddenBecauseTooNarrow", false);
      searchBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
      // Visibility owned by editor-mode logic in updateSidebarState.
    }
  }
}

QRect androidSafeOverlayRect(QWidget *host) {
  if (!host)
    return QRect();
  QRect r = host->rect();
  const int topInset = UiScale::safeTopPx(host);
  const int bottomInset = UiScale::safeBottomPx(host);
  r.adjust(0, topInset, 0, -bottomInset);
  // Clamp the horizontal extents to the actual device viewport so that on
  // phones where the host widget is reported wider than the visible screen
  // (e.g. cutouts, gesture insets) overlays don't spill past the right edge.
  const int realW = UiScale::androidScreenWidthPx(host);
  if (realW > 0 && r.width() > realW) {
    r.setX(qMax(0, (host->width() - realW) / 2));
    r.setWidth(realW);
  }
  return r;
}
#endif

} // namespace

// ============================================================================
// 1. DELEGATES & BUTTONS
// ============================================================================

SidebarNavDelegate::SidebarNavDelegate(MainWindow *parent)
    : QStyledItemDelegate(parent), m_window(parent) {}

QSize SidebarNavDelegate::sizeHint(const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const {
  bool isHeader = index.data(Qt::UserRole + 1).toBool();
#ifndef Q_OS_ANDROID
  const int row = isHeader ? UiScale::dp(28) : UiScale::dp(34);
  return QSize(option.rect.width(), row);
#else
  return QSize(option.rect.width(),
               isHeader ? ROW_HEIGHT_HEADER : ROW_HEIGHT_ITEM);
#endif
}

void SidebarNavDelegate::paint(QPainter *painter,
                               const QStyleOptionViewItem &option,
                               const QModelIndex &index) const {
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
#ifdef Q_OS_ANDROID
  const int navFont = SIDEBAR_NAV_FONT_PT;
#else
  const int navFont = FONT_SIZE_BASE;
#endif

  bool isHeader = index.data(Qt::UserRole + 1).toBool();
  bool isExpandable = index.data(Qt::UserRole + 6).toBool();
  int depth = index.data(Qt::UserRole + 9).toInt();
  int indent = 12 * depth;

  QString text = index.data(Qt::DisplayRole).toString();

  // Desktop follows librarySidebar (light or dark). No forced charcoal ink.
  const bool isDark = BlopTheme::instance().isDark();
#ifndef Q_OS_ANDROID
  const QColor secondaryText =
      isDark ? QColor(0xB4, 0xBA, 0xC8) : BlopStyle::paperInkMuted();
  const QColor primaryText =
      isDark ? BlopStyle::obsidianText() : BlopStyle::paperInk();
  const QColor accentBlue = m_window->currentAccentColor().isValid()
                                ? m_window->currentAccentColor()
                                : BlopTheme::accentPrimary();
  QColor accentTint = accentBlue;
  accentTint.setAlpha(isDark ? 40 : 36);
  const QColor hoverTint =
      isDark ? QColor(255, 255, 255, 12) : BlopStyle::paperHover();
  const QColor dividerColor =
      isDark ? QColor(255, 255, 255, 28) : BlopStyle::paperBorder();
#else
  const QColor secondaryText = BlopTheme::textSecondary();
  const QColor primaryText = BlopTheme::textPrimary();
  const QColor accentBlue = m_window->currentAccentColor().isValid()
                                ? m_window->currentAccentColor()
                                : BlopTheme::accentPrimary();
  QColor accentTint = accentBlue;
  accentTint.setAlpha(40);
  const QColor hoverTint = isDark ? QColor(255, 255, 255, 12)
                                  : QColor(0, 0, 0, 12);
  const QColor dividerColor = BlopTheme::borderSubtle();
#endif

  if (isHeader) {
    painter->setPen(secondaryText);
    QFont f = m_window->font();
    f.setBold(true);
    f.setPointSize(navFont - 2);
    painter->setFont(f);

    int arrowX = option.rect.left() + 15;
    int arrowY = option.rect.center().y();
    QPainterPath arrow;
    bool collapsed = index.data(Qt::UserRole + 3).toBool();
    if (collapsed) {
      arrow.moveTo(arrowX, arrowY - 4);
      arrow.lineTo(arrowX + 5, arrowY);
      arrow.lineTo(arrowX, arrowY + 4);
    } else {
      arrow.moveTo(arrowX, arrowY - 2);
      arrow.lineTo(arrowX + 8, arrowY - 2);
      arrow.lineTo(arrowX + 4, arrowY + 3);
    }
    painter->setBrush(secondaryText);
    painter->setPen(Qt::NoPen);
    painter->drawPath(arrow);
    const bool hasAdd =
#ifndef Q_OS_ANDROID
        text == QStringLiteral("ORDNER");
#else
        false;
#endif
    const int plusReserve = hasAdd ? UiScale::dp(28) : 0;
    QRect textRect = option.rect.adjusted(30, 0, -15 - plusReserve, 0);
    painter->setPen(secondaryText);
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text);
    QFontMetrics fm(f);
    int textW = fm.horizontalAdvance(text);
    int lineX = textRect.left() + textW + 10;
    int lineY = option.rect.center().y();
    painter->setPen(dividerColor);
    painter->drawLine(lineX, lineY, option.rect.right() - 15 - plusReserve,
                      lineY);
#ifndef Q_OS_ANDROID
    if (hasAdd) {
      const int s = UiScale::dp(18);
      QRect plusRect(option.rect.right() - s - UiScale::dp(10),
                     option.rect.center().y() - s / 2, s, s);
      painter->setPen(QPen(QColor(0x9A, 0xA0, 0xAE), 1.4));
      painter->setBrush(Qt::NoBrush);
      painter->drawRoundedRect(plusRect, 4, 4);
      const int cx = plusRect.center().x();
      const int cy = plusRect.center().y();
      painter->drawLine(cx - 4, cy, cx + 4, cy);
      painter->drawLine(cx, cy - 4, cx, cy + 4);
    }
#endif
  } else {
#ifdef Q_OS_ANDROID
    QRect rect = option.rect.adjusted(8 + indent, 1, -8, -1);
#else
    QRect rect = option.rect.adjusted(8 + indent, 2, -8, -2);
#endif
    bool selected = (option.state & QStyle::State_Selected);
    bool hover = (option.state & QStyle::State_MouseOver);

    if (selected) {
      painter->setBrush(accentTint);
      painter->setPen(Qt::NoPen);
      painter->drawRoundedRect(rect, UiScale::dp(8), UiScale::dp(8));
      // Notion-style left accent rail for clearer selection.
      const int barW = UiScale::dp(3);
      QRect bar(rect.left(), rect.top() + UiScale::dp(4), barW,
                rect.height() - UiScale::dp(8));
      painter->setBrush(accentBlue);
      painter->drawRoundedRect(bar, barW / 2.0, barW / 2.0);
    } else if (hover) {
      painter->setBrush(hoverTint);
      painter->setPen(Qt::NoPen);
      painter->drawRoundedRect(rect, UiScale::dp(8), UiScale::dp(8));
    }

    int iconOffset = 12;
    if (isExpandable) {
      int arrowX = rect.left() + 6;
      int arrowY = rect.center().y();
      QPainterPath arrow;
      bool isExpanded = index.data(Qt::UserRole + 3).toBool();
      if (isExpanded) {
        arrow.moveTo(arrowX, arrowY - 2);
        arrow.lineTo(arrowX + 8, arrowY - 2);
        arrow.lineTo(arrowX + 4, arrowY + 3);
      } else {
        arrow.moveTo(arrowX, arrowY - 4);
        arrow.lineTo(arrowX + 5, arrowY);
        arrow.lineTo(arrowX, arrowY + 4);
      }
#ifndef Q_OS_ANDROID
      painter->setBrush(secondaryText);
#else
      painter->setBrush(selected ? m_window->currentAccentColor() : secondaryText);
#endif
      painter->setPen(Qt::NoPen);
      painter->drawPath(arrow);
      iconOffset = 22;
    }

    QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
#ifdef Q_OS_ANDROID
    const int iconSize = 24;
#else
    const int iconSize = UiScale::dp(16);
#endif

    QRect iconRect(rect.left() + iconOffset, rect.center().y() - iconSize / 2,
                   iconSize, iconSize);
    if (selected) {
      icon.paint(painter, iconRect, Qt::AlignCenter, QIcon::Normal, QIcon::On);
    } else {
#ifndef Q_OS_ANDROID
      painter->setOpacity(0.92);
#else
      painter->setOpacity(isDark ? 0.92 : 0.95);
#endif
      icon.paint(painter, iconRect, Qt::AlignCenter, QIcon::Normal, QIcon::On);
      painter->setOpacity(1.0);
    }

    QString count = index.data(Qt::UserRole + 2).toString();
#ifdef Q_OS_ANDROID
    const int badgeH = 18;
#else
    const int badgeH = 20;
#endif
    int badgeW = 0;
    if (!count.isEmpty()) {
      QFont bf = m_window->font();
      bf.setPointSize(navFont - 2);
      bf.setBold(true);
      badgeW = qMax(badgeH, QFontMetrics(bf).horizontalAdvance(count) + 12);
    }
    const int rightPad = count.isEmpty() ? 8 : (badgeW + 10);

    QRect textRect = rect;
    textRect.setLeft(iconRect.right() + 15);
    textRect.setRight(rect.right() - rightPad);
    painter->setPen(selected ? accentBlue : primaryText);

    QFont f = m_window->font();
    f.setPointSize(navFont);
    if (selected)
      f.setWeight(QFont::DemiBold);
    painter->setFont(f);

    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                      painter->fontMetrics().elidedText(text, Qt::ElideRight,
                                                        textRect.width()));

    if (!count.isEmpty()) {
      QRect badgeRect(rect.right() - badgeW - 5, rect.center().y() - badgeH / 2,
                      badgeW, badgeH);
#ifndef Q_OS_ANDROID
      painter->setPen(Qt::NoPen);
      painter->setBrush(isDark ? QColor(0x2A, 0x2D, 0x36)
                               : QColor(0xE8, 0xEB, 0xF0));
      painter->drawRoundedRect(badgeRect, badgeH / 2, badgeH / 2);
      painter->setPen(isDark ? QColor(0x9A, 0xA0, 0xAE)
                             : BlopStyle::paperInkMuted());
#else
      painter->setPen(m_window->currentAccentColor());
#endif
      QFont bf = f;
      bf.setBold(true);
      bf.setPointSize(navFont - 2);
      painter->setFont(bf);
      painter->drawText(badgeRect, Qt::AlignCenter, count);
    }
  }
  painter->restore();
}

bool SidebarNavDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                                     const QStyleOptionViewItem &option,
                                     const QModelIndex &index) {
#ifndef Q_OS_ANDROID
  if ((event->type() == QEvent::MouseButtonRelease ||
       event->type() == QEvent::MouseButtonPress) &&
      index.data(Qt::UserRole + 1).toBool() &&
      index.data(Qt::DisplayRole).toString() == QStringLiteral("ORDNER")) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      const int s = UiScale::dp(18);
      QRect plusRect(option.rect.right() - s - UiScale::dp(10),
                     option.rect.center().y() - s / 2, s, s);
      plusRect.adjust(-10, -10, 10, 10);
      const QPoint pos = me->position().toPoint();
      if (plusRect.contains(pos)) {
        if (event->type() == QEvent::MouseButtonRelease && m_window)
          m_window->onCreateFolder();
        return true;
      }
    }
  }
#else
  Q_UNUSED(event);
  Q_UNUSED(model);
  Q_UNUSED(option);
  Q_UNUSED(index);
#endif
  return QStyledItemDelegate::editorEvent(event, model, option, index);
}

ModernItemDelegate::ModernItemDelegate(MainWindow *parent)
    : QStyledItemDelegate(parent), m_window(parent) {}
QSize ModernItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const {
  Q_UNUSED(option);
  Q_UNUSED(index);
  if (m_window && m_window->m_fileListView) {
    const QSize grid = m_window->m_fileListView->gridSize();
    if (grid.width() > 32 && grid.height() > 32) {
      const int spacing = m_window->m_fileListView->spacing();
      return QSize(qMax(32, grid.width() - spacing),
                   qMax(32, grid.height() - spacing));
    }
    const QSize icons = m_window->m_fileListView->iconSize();
    if (icons.width() > 32 && icons.height() > 32)
      return icons;
  }
  return QSize(UiScale::dp(140), UiScale::dp(140));
}

namespace {
bool libraryUsesListPaint(bool listMode) {
#ifdef Q_OS_ANDROID
  Q_UNUSED(listMode);
  return false;
#else
  return listMode;
#endif
}

QRect libraryRowMenuRect(const QRect &itemRect, bool listMode) {
#ifdef Q_OS_ANDROID
  Q_UNUSED(listMode);
  const QRect rect = itemRect.adjusted(4, 4, -4, -4);
  const bool wide = rect.width() > rect.height() * 1.5;
  const int pillW = UiScale::dp(28);
  const int pillH = UiScale::dp(20);
  QRect menuRect(rect.right() - pillW - 6, rect.top() + 6, pillW, pillH);
  if (wide)
    menuRect.moveTop(rect.center().y() - pillH / 2);
  return menuRect;
#else
  if (!libraryUsesListPaint(listMode))
    return {};
  const auto cols = LibraryListColumns::columnRects(itemRect);
  return LibraryListColumns::menuRect(cols[LibraryListColumns::Modified]);
#endif
}

QString libraryOpenedLabel(const QString &path) {
  if (path.isEmpty())
    return QStringLiteral("—");
  const QDateTime dt = QFileInfo(path).lastModified();
  if (!dt.isValid())
    return QStringLiteral("—");
  const QDate d = dt.date();
  const QDate today = QDate::currentDate();
  if (d == today)
    return dt.toString(QStringLiteral("HH:mm"));
  if (d == today.addDays(-1))
    return QStringLiteral("Gestern");
  return QLocale().toString(d, QStringLiteral("d. MMM"));
}

QString libraryStoragePlace(const QString &path, const QString &localRoot) {
  if (path.isEmpty())
    return QStringLiteral("—");
  const QString canon = QFileInfo(path).canonicalFilePath();
  const QString probe = canon.isEmpty() ? path : canon;
  const QString cloud = StoragePrefs::primaryLinkedCloudPath();
  if (!cloud.isEmpty()) {
    const QString c = QFileInfo(cloud).canonicalFilePath();
    const QString cloudRoot = c.isEmpty() ? cloud : c;
    if (probe.startsWith(cloudRoot, Qt::CaseInsensitive))
      return QStringLiteral("Cloud");
  }
  for (const CloudStorageEntry &e : CloudStorageStore::load()) {
    if (e.path.isEmpty() || !StoragePrefs::isUsableFilesystemDir(e.path))
      continue;
    const QString c = QFileInfo(e.path).canonicalFilePath();
    const QString root = c.isEmpty() ? e.path : c;
    if (probe.startsWith(root, Qt::CaseInsensitive))
      return QStringLiteral("Cloud");
  }
  if (!localRoot.isEmpty()) {
    const QString l = QFileInfo(localRoot).canonicalFilePath();
    const QString local = l.isEmpty() ? localRoot : l;
    if (probe.startsWith(local, Qt::CaseInsensitive))
      return QStringLiteral("Lokal");
  }
  return QStringLiteral("Lokal");
}
} // namespace

void ModernItemDelegate::paint(QPainter *painter,
                               const QStyleOptionViewItem &option,
                               const QModelIndex &index) const {
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  painter->setRenderHint(QPainter::SmoothPixmapTransform);

  const bool hovered = option.state & QStyle::State_MouseOver;
  const bool selected = option.state & QStyle::State_Selected;

  QString fileName = index.data(Qt::DisplayRole).toString();
  QString path;
  bool isFolder = false;
  const bool cloudItem =
      !index.data(Qt::UserRole + 13).toString().isEmpty();
  const QString cloudMime = index.data(Qt::UserRole + 15).toString();
  if (auto *proxy = qobject_cast<const QSortFilterProxyModel *>(index.model())) {
    const QModelIndex src = proxy->mapToSource(index);
    if (auto *fsm =
            qobject_cast<const QFileSystemModel *>(proxy->sourceModel())) {
      path = fsm->filePath(src);
      isFolder = fsm->isDir(src);
    }
  } else if (auto *fsm =
                 qobject_cast<const QFileSystemModel *>(index.model())) {
    path = fsm->filePath(index);
    isFolder = fsm->isDir(index);
  } else {
    path = index.data(Qt::UserRole).toString();
    if (cloudItem)
      isFolder = index.data(Qt::UserRole + 14).toBool();
    else if (!path.isEmpty())
      isFolder = QFileInfo(path).isDir();
  }

  const bool isBnote = fileName.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive);
  const bool isBlop = fileName.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive);
  const bool isStruct =
      fileName.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive);
  // Do not guess "folder" from missing extensions — that painted Assistent
  // JSON and other stray files as yellow folders in the library grid.

  // Clean caption: strip Blop extensions so tiles read as product names.
  QString text = fileName;
  if (isBnote)
    text.chop(6);
  else if (isBlop)
    text.chop(5);
  else if (isStruct)
    text.chop(7);

  bool isWideList = libraryUsesListPaint(m_window && m_window->m_libraryListMode);
#ifdef Q_OS_ANDROID
  isWideList = false;
  const double iconShrink = 0.94;
#else
  const double iconShrink = 0.96;
#endif

#ifndef Q_OS_ANDROID
  // High-density table row — no card chrome.
  if (isWideList) {
    const QRect row = option.rect;
    const bool darkRow = BlopTheme::instance().isDark();
    const QColor muted =
        darkRow ? QColor(0x9C, 0xA3, 0xAF) : QColor(0x6B, 0x72, 0x80);
    const QColor ink =
        darkRow ? QColor(0xF8, 0xFA, 0xFC) : QColor(0x11, 0x18, 0x27);

    painter->setPen(Qt::NoPen);
    if (selected)
      painter->setBrush(darkRow ? QColor(59, 130, 246, 36)
                                : QColor(0xEF, 0xF6, 0xFF));
    else if (hovered)
      painter->setBrush(darkRow ? QColor(255, 255, 255, 10)
                                : QColor(0xF8, 0xFA, 0xFC));
    else
      painter->setBrush(Qt::NoBrush);
    if (selected || hovered)
      painter->drawRect(row);
    if (selected) {
      painter->setBrush(QColor(0x3B, 0x82, 0xF6));
      painter->drawRect(QRect(row.left(), row.top(), 2, row.height()));
    }
    painter->setPen(QPen(darkRow ? QColor(255, 255, 255, 15)
                                 : QColor(0xF3, 0xF4, 0xF6),
                         1));
    painter->drawLine(row.bottomLeft(), row.bottomRight());

    const auto cols = LibraryListColumns::columnRects(row);
    const QRect checkR = LibraryListColumns::checkboxRect(cols[0]);
    const QRect starR = LibraryListColumns::starRect(cols[0]);
    const QRect menuR = LibraryListColumns::menuRect(cols[5]);
    const LibraryListColumns::Meta meta = LibraryListColumns::peekMeta(
        path, isFolder, m_window ? m_window->m_rootPath : QString());
    const bool inTrash =
        m_window && !path.isEmpty() && m_window->isPathInLibraryTrash(path);

    // Col0: checkbox + star (star hidden in trash)
    {
      const bool fav = !path.isEmpty() && LibraryOrgStore::isFavorite(path);
      const bool idleChrome = !hovered && !selected;
      painter->save();
      if (idleChrome)
        painter->setOpacity(0.45);
      if (selected) {
        painter->setPen(QPen(QColor(0x25, 0x63, 0xEB), 1.5));
        painter->setBrush(QColor(0x25, 0x63, 0xEB));
        painter->drawRoundedRect(checkR, 4, 4);
        painter->setPen(QPen(QColor(0xFF, 0xFF, 0xFF), 1.6));
        const int x0 = checkR.left() + 3;
        const int y0 = checkR.center().y();
        painter->drawLine(x0, y0, x0 + 3, y0 + 3);
        painter->drawLine(x0 + 3, y0 + 3, x0 + 9, y0 - 4);
      } else {
        const QColor fill =
            darkRow ? QColor(0, 0, 0, 0) : QColor(0xFF, 0xFF, 0xFF);
        const QColor border =
            hovered ? QColor(0x3B, 0x82, 0xF6)
                    : (darkRow ? QColor(0x47, 0x55, 0x69)
                               : QColor(0xCB, 0xD5, 0xE1));
        painter->setPen(QPen(border, 1.5));
        painter->setBrush(fill);
        painter->drawRoundedRect(checkR, 4, 4);
      }
      painter->restore();

      if (!inTrash) {
        painter->save();
        if (idleChrome && !fav)
          painter->setOpacity(0.45);
        QFont sf = painter->font();
        sf.setPixelSize(UiScale::sp(13));
        painter->setFont(sf);
        painter->setPen(fav ? QColor(0xF5, 0x9E, 0x0B) : muted);
        painter->drawText(starR, Qt::AlignCenter,
                          fav ? QStringLiteral("★") : QStringLiteral("☆"));
        painter->restore();
      }
    }

    // Col1: thumb + title + format badge
    {
      const QRect nameCol = cols[1];
      const int thumbW = 18;
      const int thumbH = 24;
      QRect thumb(nameCol.left(), nameCol.center().y() - thumbH / 2, thumbW,
                  thumbH);
      QPixmap preview;
      if (cloudItem)
        preview = NotePreviewIcon::pixmapForCloud(fileName, cloudMime, isFolder,
                                                  thumbH);
      else
        preview = NotePreviewIcon::pixmapForPath(path, isFolder, thumbH);
      if (!preview.isNull())
        painter->drawPixmap(thumb, preview);

      QFont tf = painter->font();
      tf.setPixelSize(UiScale::sp(13));
      tf.setWeight(QFont::DemiBold);
      painter->setFont(tf);
      painter->setPen(ink);
      int textX = thumb.right() + UiScale::dp(8);
      QString badge = meta.formatBadge;
      int badgeW = 0;
      if (!badge.isEmpty() && !isFolder) {
        QFont bf = tf;
        bf.setPixelSize(UiScale::sp(10));
        bf.setWeight(QFont::Medium);
        badgeW = QFontMetrics(bf).horizontalAdvance(badge) + UiScale::dp(12);
      }
      const int titleMax =
          qMax(40, nameCol.right() - textX - badgeW - UiScale::dp(8));
      const QString elided =
          painter->fontMetrics().elidedText(text, Qt::ElideRight, titleMax);
      const int titleW = painter->fontMetrics().horizontalAdvance(elided);
      painter->drawText(QRect(textX, nameCol.top(), titleW, nameCol.height()),
                        Qt::AlignVCenter | Qt::AlignLeft, elided);
      if (badgeW > 0) {
        QFont bf = tf;
        bf.setPixelSize(UiScale::sp(10));
        bf.setWeight(QFont::Medium);
        painter->setFont(bf);
        const int bh = UiScale::dp(16);
        QRect br(textX + titleW + UiScale::dp(6),
                 nameCol.center().y() - bh / 2, badgeW, bh);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(107, 114, 128, 30));
        painter->drawRoundedRect(br, 4, 4);
        painter->setPen(muted);
        painter->drawText(br, Qt::AlignCenter, badge);
      }
    }

    // Col2: tags / ghost (+ Tag always on hover)
    {
      const QRect tagsCol = cols[2];
      const QStringList tags =
          (!isFolder && !path.isEmpty()) ? LibraryTagStore::tagsForPath(path)
                                         : QStringList();
      QFont metaF = painter->font();
      metaF.setPixelSize(UiScale::sp(11));
      metaF.setWeight(QFont::Normal);
      painter->setFont(metaF);
      int x = tagsCol.left();
      const int pillH = UiScale::dp(22);
      const int y = tagsCol.center().y() - pillH / 2;
      int shown = 0;
      const int ghostReserve =
          hovered ? UiScale::dp(72) : UiScale::dp(28);
      for (const QString &tag : tags) {
        const QString label = tag.trimmed();
        if (label.isEmpty())
          continue;
        const int tw =
            painter->fontMetrics().horizontalAdvance(label) + UiScale::dp(22);
        // Prefer at least two full pills before collapsing to +N.
        if (shown >= 2 && x + tw > tagsCol.right() - ghostReserve)
          break;
        if (x + tw > tagsCol.right() - UiScale::dp(8))
          break;
        const QColor dot = LibraryTagStore::tagColor(label);
        painter->setPen(Qt::NoPen);
        painter->setBrush(darkRow ? QColor(255, 255, 255, 20)
                                  : QColor(0xF3, 0xF4, 0xF6));
        painter->drawRoundedRect(QRect(x, y, tw, pillH), pillH / 2, pillH / 2);
        painter->setBrush(dot);
        const int dotS = 6;
        painter->drawEllipse(QRect(x + 6, y + (pillH - dotS) / 2, dotS, dotS));
        painter->setPen(ink);
        painter->drawText(QRect(x + 16, y, tw - 18, pillH),
                          Qt::AlignVCenter | Qt::AlignLeft, label);
        x += tw + UiScale::dp(4);
        ++shown;
      }
      const int rest = tags.size() - shown;
      if (rest > 0) {
        painter->setPen(muted);
        const int rw = painter->fontMetrics().horizontalAdvance(
                           QStringLiteral("+%1").arg(rest)) +
                       UiScale::dp(4);
        painter->drawText(QRect(x, y, rw, pillH),
                          Qt::AlignVCenter | Qt::AlignLeft,
                          QStringLiteral("+%1").arg(rest));
        x += rw + UiScale::dp(4);
      }
      if (hovered && !isFolder) {
        const QString ghost = QStringLiteral("+ Tag");
        const int gw =
            painter->fontMetrics().horizontalAdvance(ghost) + UiScale::dp(14);
        QRect gr(x, y, qMin(gw, qMax(0, tagsCol.right() - x)), pillH);
        if (gr.width() >= UiScale::dp(40)) {
          QPen dash(darkRow ? QColor(255, 255, 255, 70) : QColor(0x9C, 0xA3, 0xAF),
                    1.2, Qt::DashLine);
          painter->setPen(dash);
          painter->setBrush(Qt::NoBrush);
          painter->drawRoundedRect(gr, pillH / 2, pillH / 2);
          painter->setPen(darkRow ? QColor(0xCB, 0xD5, 0xE1)
                                  : QColor(0x6B, 0x72, 0x80));
          painter->drawText(gr, Qt::AlignCenter, ghost);
        }
      }
    }

    // Col3: place
    {
      QFont mf = painter->font();
      mf.setPixelSize(UiScale::sp(12));
      mf.setWeight(QFont::Normal);
      painter->setFont(mf);
      painter->setPen(muted);
      const bool isCloud =
          cloudItem || meta.placeLabel.startsWith(QLatin1String("Cloud"));
      const int iconS = UiScale::dp(14);
      QRect ir(cols[3].left(), cols[3].center().y() - iconS / 2, iconS, iconS);
      if (m_window) {
        const QColor placeTint =
            darkRow ? muted : QColor(0x6B, 0x72, 0x80);
        m_window
            ->createModernIcon(isCloud ? QStringLiteral("cloud")
                                       : QStringLiteral("device"),
                               placeTint)
            .paint(painter, ir, Qt::AlignCenter);
      }
      QRect tr(ir.right() + UiScale::dp(6), cols[3].top(),
               cols[3].right() - ir.right() - UiScale::dp(6), cols[3].height());
      painter->drawText(
          tr, Qt::AlignVCenter | Qt::AlignLeft,
          painter->fontMetrics().elidedText(meta.placeLabel, Qt::ElideRight,
                                            tr.width()));
    }

    // Col4: extent
    {
      QFont mf = painter->font();
      mf.setPixelSize(UiScale::sp(12));
      mf.setStyleHint(QFont::Monospace);
      mf.setWeight(QFont::Normal);
      painter->setFont(mf);
      painter->setPen(muted);
      painter->drawText(
          cols[4], Qt::AlignVCenter | Qt::AlignLeft,
          painter->fontMetrics().elidedText(meta.extentLabel, Qt::ElideRight,
                                            cols[4].width()));
    }

    // Col5: modified + menu (or restore action in trash)
    {
      QFont mf = painter->font();
      mf.setPixelSize(UiScale::sp(12));
      mf.setStyleHint(QFont::SansSerif);
      mf.setWeight(QFont::Normal);
      painter->setFont(mf);
      painter->setPen(muted);
      if (inTrash && hovered) {
        const QString restoreLbl = QStringLiteral("↺ Wiederherstellen");
        QFont rf = mf;
        rf.setPixelSize(UiScale::sp(11));
        rf.setWeight(QFont::DemiBold);
        painter->setFont(rf);
        const int need =
            painter->fontMetrics().horizontalAdvance(restoreLbl) +
            UiScale::dp(16);
        QRect restoreR(cols[5].right() - need, cols[5].top() + 4, need,
                       cols[5].height() - 8);
        painter->setPen(Qt::NoPen);
        painter->setBrush(darkRow ? QColor(59, 130, 246, 40)
                                  : QColor(0xEF, 0xF6, 0xFF));
        painter->drawRoundedRect(restoreR, 6, 6);
        painter->setPen(QColor(0x1D, 0x4E, 0xD8));
        painter->drawText(restoreR, Qt::AlignCenter, restoreLbl);
      } else {
        QRect dateR =
            cols[5].adjusted(0, 0, -menuR.width() - UiScale::dp(4), 0);
        painter->drawText(
            dateR, Qt::AlignVCenter | Qt::AlignRight,
            painter->fontMetrics().elidedText(meta.modifiedLabel, Qt::ElideRight,
                                              dateR.width()));
        if (hovered) {
          painter->setPen(Qt::NoPen);
          painter->setBrush(darkRow ? QColor(255, 255, 255, 20)
                                    : QColor(0xE5, 0xE7, 0xEB));
          painter->drawRoundedRect(menuR, 6, 6);
        }
        if (m_window) {
          const QColor menuTint =
              hovered ? (darkRow ? QColor(0xF8, 0xFA, 0xFC)
                                 : QColor(0x11, 0x18, 0x27))
                      : QColor(0x6B, 0x72, 0x80);
          m_window->createModernIcon(QStringLiteral("more_pill"), menuTint)
              .paint(painter, menuR.adjusted(5, 5, -5, -5), Qt::AlignCenter);
        }
      }
    }

    painter->restore();
    return;
  }
#endif

  QRect rect = option.rect.adjusted(4, 4, -4, -4);

#ifndef Q_OS_ANDROID
  const bool darkLib = BlopTheme::instance().isDark();
  QColor bgColor =
      darkLib ? BlopTheme::surfaceElevated() : QColor(255, 255, 255);
  if (hovered && !selected)
    bgColor = darkLib ? BlopTheme::surfaceMuted() : QColor(247, 248, 251);
  const QColor idleBorder =
      darkLib ? BlopTheme::borderSubtle() : QColor(0xE2, 0xE8, 0xF0);
  const QColor hoverBorder =
      darkLib ? QColor(244, 245, 247, 48) : QColor(0xCB, 0xD5, 0xE1);
  const QColor selectBorder =
      darkLib ? m_window->currentAccentColor() : QColor(0x25, 0x63, 0xEB);
  const int radius = UiScale::dp(10);
  // Soft drop under dark cards — color-on-color without a hard seam.
  if (darkLib) {
    painter->setPen(Qt::NoPen);
    for (int i = 2; i >= 0; --i) {
      const int dy = 1 + i;
      const int expand = i;
      painter->setBrush(QColor(0, 0, 0, 12 + i * 6));
      painter->drawRoundedRect(
          rect.adjusted(-expand, dy, expand, dy + 1), radius, radius);
    }
  }
  painter->setBrush(bgColor);
  painter->setPen(QPen(selected ? selectBorder
                                : (hovered ? hoverBorder : idleBorder),
                       selected ? 2.0 : 1.0));
#else
  // Soft tile plate — opaque elevated card so icons don't sink into black.
  QColor bgColor = BlopTheme::surfaceElevated();
  if (selected) {
    bgColor = m_window->currentAccentColor();
    bgColor.setAlpha(56);
  } else if (hovered) {
    bgColor = BlopTheme::surfaceMuted();
  }

  painter->setBrush(bgColor);
  QColor border = selected ? m_window->currentAccentColor()
                           : BlopTheme::borderSubtle();
  if (!selected)
    border.setAlpha(hovered ? 120 : 80);
  painter->setPen(QPen(border, 1.0));
  const int radius = UiScale::dp(12);
#endif
  painter->drawRoundedRect(rect, radius, radius);

#ifndef Q_OS_ANDROID
  painter->setPen(BlopTheme::instance().isDark() ? BlopTheme::textPrimary()
                                                 : BlopStyle::paperInk());
#else
  painter->setPen(BlopTheme::textPrimary());
#endif

  {
    // Preview (~65%) above a white footer (~35%).
    const int textH = qMax(UiScale::dp(56), (rect.height() * 35) / 100);
    QRect previewBand(rect.left() + 1, rect.top() + 1, rect.width() - 2,
                      qMax(22, rect.height() - textH));
#ifdef Q_OS_ANDROID
    int iconDim = qMin(previewBand.width(), previewBand.height());
    iconDim = qMax(22, int(iconDim * iconShrink));
    iconDim = qMax(iconDim, qMin(previewBand.width(),
                                 qMin(previewBand.height(), UiScale::dp(80))));
    QRect iconRect(previewBand.center().x() - iconDim / 2,
                   previewBand.center().y() - iconDim / 2, iconDim, iconDim);
    QPixmap preview;
    if (cloudItem)
      preview = NotePreviewIcon::pixmapForCloud(fileName, cloudMime, isFolder,
                                                iconDim);
    else
      preview = NotePreviewIcon::pixmapForPath(path, isFolder, iconDim);
    if (!preview.isNull())
      painter->drawPixmap(iconRect, preview);
#else
    Q_UNUSED(iconShrink);
    const int captionTop = rect.bottom() - textH + 1;
    const bool darkCard = BlopTheme::instance().isDark();
    {
      QPainterPath cardPath;
      cardPath.addRoundedRect(QRectF(rect), radius, radius);
      painter->save();
      painter->setClipPath(cardPath);
      painter->setPen(Qt::NoPen);
      painter->setBrush(darkCard ? BlopTheme::surfaceMuted()
                                 : QColor(0xF8, 0xFA, 0xFB));
      painter->drawRect(previewBand);
      painter->restore();
    }
    const int heroPad = UiScale::dp(14);
    QRect hero = previewBand.adjusted(heroPad, heroPad, -heroPad, -heroPad);
    if (hero.width() < UiScale::dp(8) || hero.height() < UiScale::dp(8))
      hero = previewBand;
    painter->save();
    {
      QPainterPath heroClip;
      heroClip.addRoundedRect(QRectF(rect), radius, radius);
      painter->setClipPath(heroClip);
    }
    if (cloudItem)
      NotePreviewIcon::paintCloudHero(painter, hero, fileName, cloudMime,
                                      isFolder);
    else
      NotePreviewIcon::paintHero(painter, hero,
                                 NotePreviewIcon::specForPath(path, isFolder));
    painter->restore();
    {
      QPainterPath cardPath;
      cardPath.addRoundedRect(QRectF(rect), radius, radius);
      QRectF captionFill(rect.left(), captionTop, rect.width(),
                         rect.bottom() - captionTop + 1);
      painter->save();
      painter->setClipPath(cardPath);
      painter->setPen(Qt::NoPen);
      painter->setBrush(darkCard ? QColor(0x1C, 0x20, 0x28) : QColor(255, 255, 255));
      painter->drawRect(captionFill);
      painter->restore();
    }
    painter->setPen(QPen(darkCard ? QColor(255, 255, 255, 22)
                                  : QColor(0xF3, 0xF4, 0xF6),
                         1));
    painter->drawLine(rect.left() + 1, captionTop, rect.right() - 1, captionTop);
#endif

    QRect textRect(rect.left() + UiScale::dp(8),
                   rect.bottom() - textH + UiScale::dp(2),
                   rect.width() - UiScale::dp(16), textH - UiScale::dp(4));
#ifndef Q_OS_ANDROID
    QString dateStr;
    if (!path.isEmpty()) {
      const QDateTime dt = QFileInfo(path).lastModified();
      if (dt.isValid()) {
        const QDate d = dt.date();
        const QDate today = QDate::currentDate();
        if (d == today)
          dateStr = QStringLiteral("Heute, %1")
                        .arg(dt.toString(QStringLiteral("HH:mm")));
        else if (d == today.addDays(-1))
          dateStr = QStringLiteral("Gestern");
        else
          dateStr = QLocale().toString(d, QStringLiteral("d. MMM"));
      }
    }
    const int footPadX = UiScale::dp(12);
    const int footPadY = UiScale::dp(10);
    const int titleH = UiScale::dp(18);
    QRect titleRect(rect.left() + footPadX, captionTop + footPadY,
                    rect.width() - 2 * footPadX, titleH);
    QFont f = painter->font();
    f.setPixelSize(UiScale::sp(13));
    f.setWeight(QFont::DemiBold);
    painter->setFont(f);
    painter->setPen(BlopTheme::instance().isDark() ? BlopTheme::textPrimary()
                                                   : QColor(0x11, 0x18, 0x27));
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                      painter->fontMetrics().elidedText(text, Qt::ElideRight,
                                                        titleRect.width()));
    if (!dateStr.isEmpty()) {
      QFont df = painter->font();
      df.setPixelSize(UiScale::sp(11));
      df.setWeight(QFont::Normal);
      painter->setFont(df);
      painter->setPen(BlopTheme::instance().isDark()
                          ? BlopTheme::textTertiary()
                          : QColor(0x6B, 0x72, 0x80));
      QRect dateRect(titleRect.left(), titleRect.bottom() + UiScale::dp(2),
                     titleRect.width(), UiScale::dp(16));
      painter->drawText(dateRect, Qt::AlignLeft | Qt::AlignVCenter, dateStr);
    }
#else
    QFont f = painter->font();
    f.setPointSize(FONT_SIZE_BASE);
    f.setWeight(QFont::DemiBold);
    painter->setFont(f);
    painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignVCenter,
                      painter->fontMetrics().elidedText(text, Qt::ElideRight,
                                                        textRect.width()));
#endif
  }

#ifndef Q_OS_ANDROID
  // K cards: no persistent overflow pill — context menu stays on right-click.
#else
  QIcon menuIcon = m_window->createModernIcon(
      QStringLiteral("more_pill"), QColor(QStringLiteral("#C8CDDC")));
  const int pillW = UiScale::dp(28);
  const int pillH = UiScale::dp(20);
  QRect menuRect(rect.right() - pillW - 6, rect.top() + 6, pillW, pillH);
  if (isWideList)
    menuRect.moveTop(rect.center().y() - pillH / 2);
  menuIcon.paint(painter, menuRect, Qt::AlignCenter);
#endif

  // Organization badges: color label stripe + favorite star (grid only —
  // list rows would paint them over the 24×32 thumb).
  if (!isWideList && !path.isEmpty()) {
    const auto label = LibraryOrgStore::colorLabel(path);
    if (label != LibraryOrgStore::ColorLabel::None) {
      QColor stripe = LibraryOrgStore::colorForLabel(label);
      stripe.setAlpha(230);
      painter->setPen(Qt::NoPen);
      painter->setBrush(stripe);
      painter->drawRoundedRect(
          QRect(rect.left() + 2, rect.top() + 10, 4, rect.height() - 20), 2, 2);
    }
    if (LibraryOrgStore::isFavorite(path) &&
        !(m_window && m_window->isPathInLibraryTrash(path))) {
      painter->setPen(Qt::NoPen);
      painter->setBrush(QColor(QStringLiteral("#E6B450")));
      const QPointF c(rect.left() + 16, rect.top() + 16);
      QPolygonF star;
      for (int i = 0; i < 5; ++i) {
        const qreal a = -M_PI / 2 + i * 2 * M_PI / 5;
        star << QPointF(c.x() + qCos(a) * 6.5, c.y() + qSin(a) * 6.5);
        const qreal b = a + M_PI / 5;
        star << QPointF(c.x() + qCos(b) * 3.0, c.y() + qSin(b) * 3.0);
      }
      painter->drawPolygon(star);
    }
  }

  painter->restore();
}
bool ModernItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                                     const QStyleOptionViewItem &option,
                                     const QModelIndex &index) {
#ifdef Q_OS_ANDROID
  // Android tiles paint a ⋯ pill; desktop opens the menu via right-click only.
  if (event->type() == QEvent::MouseButtonRelease) {
    QMouseEvent *me = static_cast<QMouseEvent *>(event);
    QRect rect = option.rect.adjusted(4, 4, -4, -4);
    const int pillW = UiScale::dp(28);
    const int pillH = UiScale::dp(20);
    QRect menuRect(rect.right() - pillW - 6, rect.top() + 6, pillW, pillH);
    if (rect.width() > rect.height() * 1.5)
      menuRect.moveTop(rect.center().y() - pillH / 2);
    menuRect.adjust(-6, -6, 6, 6);
    if (menuRect.contains(me->pos())) {
      if (m_window->libraryCloudNotesMode())
        m_window->showCloudContextMenu(QCursor::pos(), index);
      else
        m_window->showContextMenu(QCursor::pos(), index);
      return true;
    }
  }
#else
  if (event->type() == QEvent::MouseButtonRelease) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton && m_window &&
        m_window->m_libraryListMode) {
      const auto cols = LibraryListColumns::columnRects(option.rect);
      const QRect check = LibraryListColumns::checkboxRect(cols[0]);
      const QRect star = LibraryListColumns::starRect(cols[0]);
      const QRect menu = LibraryListColumns::menuRect(cols[5]);
      const QRect tagGhost = LibraryListColumns::tagGhostRect(cols[2]);

      auto resolvePath = [&]() -> QString {
        if (auto *proxy =
                qobject_cast<const QSortFilterProxyModel *>(index.model())) {
          const QModelIndex src = proxy->mapToSource(index);
          if (auto *fsm = qobject_cast<const QFileSystemModel *>(
                  proxy->sourceModel()))
            return fsm->filePath(src);
        } else if (auto *fsm =
                       qobject_cast<const QFileSystemModel *>(index.model())) {
          return fsm->filePath(index);
        }
        return index.data(Qt::UserRole).toString();
      };

      if (check.adjusted(-4, -4, 4, 4).contains(me->pos())) {
        if (auto *view = qobject_cast<QAbstractItemView *>(
                const_cast<QWidget *>(option.widget))) {
          m_window->m_suppressLibraryClick = true;
          QItemSelectionModel *sel = view->selectionModel();
          if (sel) {
            if (sel->isSelected(index))
              sel->select(index, QItemSelectionModel::Deselect |
                                     QItemSelectionModel::Rows);
            else
              sel->select(index, QItemSelectionModel::Select |
                                     QItemSelectionModel::Rows);
          }
          return true;
        }
      }
      {
        const QString path = resolvePath();
        const bool inTrash =
            !path.isEmpty() && m_window->isPathInLibraryTrash(path);
        if (inTrash) {
          const QString restoreLbl = QStringLiteral("↺ Wiederherstellen");
          QFontMetrics fm(option.font);
          const int need =
              fm.horizontalAdvance(restoreLbl) + UiScale::dp(16);
          QRect restoreR(cols[5].right() - need, cols[5].top() + 4, need,
                         cols[5].height() - 8);
          if (restoreR.adjusted(-4, -4, 4, 4).contains(me->pos())) {
            m_window->m_suppressLibraryClick = true;
            m_window->restorePathFromTrash(path);
            if (auto *view = qobject_cast<QAbstractItemView *>(
                    const_cast<QWidget *>(option.widget)))
              view->viewport()->update();
            return true;
          }
        } else if (star.adjusted(-4, -4, 4, 4).contains(me->pos())) {
          if (!path.isEmpty()) {
            m_window->m_suppressLibraryClick = true;
            LibraryOrgStore::toggleFavorite(path);
            if (auto *view = qobject_cast<QAbstractItemView *>(
                    const_cast<QWidget *>(option.widget)))
              view->viewport()->update(option.rect);
            return true;
          }
        }
      }
      {
        const QString path = resolvePath();
        const bool isDir = !path.isEmpty() && QFileInfo(path).isDir();
        if (!isDir && !path.isEmpty()) {
          // Ghost "+ Tag" sits after painted pills; approximate hit as the
          // trailing stretch of the tags column (always available on click).
          const QStringList tags = LibraryTagStore::tagsForPath(path);
          QRect ghostHit = tagGhost;
          if (!tags.isEmpty()) {
            QFontMetrics fm(option.font);
            int x = cols[2].left();
            const int reserve = UiScale::dp(64);
            int shown = 0;
            for (const QString &tag : tags) {
              const QString label = tag.trimmed();
              if (label.isEmpty())
                continue;
              const int tw =
                  fm.horizontalAdvance(label) + UiScale::dp(22);
              if (x + tw > cols[2].right() - reserve && shown > 0)
                break;
              x += tw + UiScale::dp(4);
              ++shown;
            }
            ghostHit = QRect(x, cols[2].top(),
                             qMax(UiScale::dp(48), cols[2].right() - x),
                             cols[2].height());
          }
          if (ghostHit.contains(me->pos())) {
            m_window->m_suppressLibraryClick = true;
            m_window->assignTagsForNotePath(path);
            if (auto *view = qobject_cast<QAbstractItemView *>(
                    const_cast<QWidget *>(option.widget)))
              view->viewport()->update();
            return true;
          }
        }
      }
      if (menu.adjusted(-4, -4, 4, 4).contains(me->pos())) {
        QPoint global = me->globalPosition().toPoint();
        if (auto *view = qobject_cast<QAbstractItemView *>(
                const_cast<QWidget *>(option.widget))) {
          if (view->viewport())
            global = view->viewport()->mapToGlobal(me->pos());
        }
        m_window->m_suppressLibraryClick = true;
        if (m_window->libraryCloudNotesMode())
          m_window->showCloudContextMenu(global, index);
        else
          m_window->showContextMenu(global, index);
        return true;
      }
    } else if (me->button() == Qt::LeftButton) {
      const QRect menu = libraryRowMenuRect(
          option.rect, m_window && m_window->m_libraryListMode);
      const QRect hit = menu.adjusted(-6, -6, 6, 6);
      if (!menu.isNull() && hit.contains(me->pos())) {
        QPoint global = me->globalPosition().toPoint();
        if (auto *view = qobject_cast<QAbstractItemView *>(
                const_cast<QWidget *>(option.widget))) {
          if (view->viewport())
            global = view->viewport()->mapToGlobal(me->pos());
        }
        m_window->m_suppressLibraryClick = true;
        if (m_window->libraryCloudNotesMode())
          m_window->showCloudContextMenu(global, index);
        else
          m_window->showContextMenu(global, index);
        return true;
      }
    }
  }
#endif
  return QStyledItemDelegate::editorEvent(event, model, option, index);
}

// --- ModernButton ---
ModernButton::ModernButton(QWidget *parent)
    : QToolButton(parent), m_scale(1.0), m_accentColor(Qt::white) {
  m_anim = new QPropertyAnimation(this, "buttonScale", this);
  m_anim->setDuration(150);
  m_anim->setEasingCurve(QEasingCurve::OutQuad);

  setCursor(Qt::PointingHandCursor);
  setStyleSheet("border: none; background: transparent;");
  setIconSize(QSize(28, 28));
}
void ModernButton::setButtonScale(double s) {
  m_scale = s;
  update();
}
void ModernButton::setAccentColor(QColor c) {
  m_accentColor = c;
  update();
}
void ModernButton::enterEvent(QEnterEvent *event) {
  if (!m_hoverScaleEnabled) {
    QToolButton::enterEvent(event);
    return;
  }
  m_anim->stop();
  m_anim->setEndValue(1.2);
  m_anim->start();
  QToolButton::enterEvent(event);
}
void ModernButton::leaveEvent(QEvent *event) {
  if (!m_hoverScaleEnabled) {
    QToolButton::leaveEvent(event);
    return;
  }
  m_anim->stop();
  m_anim->setEndValue(1.0);
  m_anim->start();
  QToolButton::leaveEvent(event);
}

bool ModernButton::hitButton(const QPoint &pos) const {
  // Full widget rect — never shrink to the painted glyph (edge-only clicks).
  return QRect(0, 0, width(), height()).contains(pos);
}

void ModernButton::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  // Optional quiet chrome (title-bar sidebar toggle mirrors rail buttons).
  if (property("blopChromeButton").toBool()) {
    const bool hover = underMouse() && isEnabled();
    const bool press = isDown();
    const QColor border = property("blopChromeBorder").value<QColor>();
    const QColor fill = press ? property("blopChromePress").value<QColor>()
                        : hover ? property("blopChromeHover").value<QColor>()
                                : property("blopChromeFill").value<QColor>();
    const qreal rad = property("blopChromeRadius").isValid()
                          ? property("blopChromeRadius").toReal()
                          : 8.0;
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    if (fill.isValid() && fill.alpha() > 0) {
      p.setPen(Qt::NoPen);
      p.setBrush(fill);
      p.drawRoundedRect(r, rad, rad);
    }
    if (border.isValid() && border.alpha() > 0) {
      p.setPen(QPen(border, 1.0));
      p.setBrush(Qt::NoBrush);
      p.drawRoundedRect(r, rad, rad);
    }
  }
  QIcon ic = icon();
  if (ic.isNull())
    return;
  int w = width();
  int h = height();
  const int iw = qMax(1, iconSize().width());
  const int ih = qMax(1, iconSize().height());
  p.translate(w / 2.0, h / 2.0);
  p.scale(m_scale, m_scale);
  p.translate(-iw / 2.0, -ih / 2.0);
  QIcon::Mode mode = isChecked() ? QIcon::Active : QIcon::Normal;
  ic.paint(&p, 0, 0, iw, ih, Qt::AlignCenter, mode);
}

// ============================================================================
// 2. MAINWINDOW IMPLEMENTATION
// ============================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_renameOverlay(nullptr) {
  // All pointer members are nullptr-initialized via in-class initializers in mainwindow.h

  // Single custom chrome bar (Cursor-style). No native Windows title bar —
  // window controls live in setupTitleBar(); drag/min/max via HTTEST + Win32
  // styles applied in showEvent (without WS_CAPTION).
  setWindowFlags(Qt::FramelessWindowHint | Qt::Window);

#ifdef Q_OS_ANDROID
  QFont f = this->font();
  f.setPointSize(FONT_SIZE_BASE);
  this->setFont(f);
#endif
#ifdef Q_OS_ANDROID
  // Register JNI callbacks early so the first pickOpen/pickSave call
  // in this session does not race with the JVM class-loader.
  AndroidContentPicker::instance();
#endif

  m_profileManager = new UiProfileManager(this);
  connect(m_profileManager, &UiProfileManager::profileChanged, this,
          &MainWindow::applyProfile);

  // FIX: Singleton verwenden statt new
  m_toolManager = &ToolManager::instance();

  m_currentAccentColor = UIStyles::Accent;
  m_penColor = Qt::black;
  m_penWidth = 3;
  m_activeToolType = CanvasView::ToolType::Pen;
  m_penOnlyMode = true; // Default to pen-only input for writing-first behavior
  m_lblActiveNote = nullptr;
  m_isSidebarOpen = false;

  m_autoSaveTimer = new QTimer(this);
  m_autoSaveTimer->setInterval(1500);
  m_autoSaveTimer->setSingleShot(true);
  connect(m_autoSaveTimer, &QTimer::timeout, this,
          &MainWindow::performAutoSave);

  m_gridSpacingTimer = new QTimer(this);
  m_gridSpacingTimer->setInterval(100);
  m_gridSpacingTimer->setSingleShot(true);
  connect(m_gridSpacingTimer, &QTimer::timeout, this,
          &MainWindow::applyDelayedGridSpacing);

  m_a4SaveDebounce = new QTimer(this);
  m_a4SaveDebounce->setSingleShot(true);
  m_a4SaveDebounce->setInterval(1500);
  connect(m_a4SaveDebounce, &QTimer::timeout, this, [this]() {
    if (!pendingA4SaveValid()) return;
    Note copy = *m_pendingA4SaveNote;
    const QString p = m_pendingA4SavePath;
    saveA4Async(copy, p);
  });
  applyAutoSavePrefs();

  // Surface silent save failures / backup recoveries (NoteManager, stores).
  connect(&SaveStatus::instance(), &SaveStatus::failed, this,
          &MainWindow::onSaveFailed);
  connect(&SaveStatus::instance(), &SaveStatus::recovered, this,
          [this](const QString &path) {
            showAndroidToast(
                this,
                QStringLiteral("„%1“ war beschädigt und wurde aus der "
                               "Sicherung wiederhergestellt.")
                    .arg(QFileInfo(path).completeBaseName()),
                7000);
          });

  // Surface silent save failures / backup recoveries (NoteManager, stores).
  connect(&SaveStatus::instance(), &SaveStatus::failed, this,
          &MainWindow::onSaveFailed);
  connect(&SaveStatus::instance(), &SaveStatus::recovered, this,
          [this](const QString &path) {
            showAndroidToast(
                this,
                QStringLiteral("„%1“ war beschädigt und wurde aus der "
                               "Sicherung wiederhergestellt.")
                    .arg(QFileInfo(path).completeBaseName()),
                7000);
          });
  createDefaultFolder();

  loadWebBookmarksFromSettings();

  setupTools(); // <-- WICHTIG: ToolManager Initialisierung hat gefehlt!
  setupUi();

  applyProfile(m_profileManager->currentProfile());
  applyTheme();

#ifdef Q_OS_ANDROID
  m_isSidebarOpen = false;
  m_sidebarContainer->hide();
  m_sidebarStrip->hide();
  // Let mode-aware visibility decide which hamburger is shown.
  updateSidebarState();
  m_mainSplitter->setHandleWidth(0);
#else
  updateSidebarState();
#endif

  // Initial mode: guest → Study login, logged-in → Notes (setCurrentIndex emits onModeChanged)
  QString savedUser = QSettings("Blop", "BlopApp").value("username").toString();
  {
    // Migration: installs that finished onboarding but never signed in used to
    // be locked behind the Study login forever. Treat them as guests.
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    if (isPlaceholderStudyUser(savedUser) &&
        !st.contains(QStringLiteral("auth/guestMode")) &&
        st.value(QStringLiteral("ui/onboardingDone"), false).toBool()) {
      st.setValue(QStringLiteral("auth/guestMode"), true);
    }
  }
  qInfo() << "MainWindow: startup savedUser=" << savedUser
          << "placeholder=" << isPlaceholderStudyUser(savedUser)
          << "authLocked=" << m_authNavigationLocked
          << "sidebarOpen=" << m_isSidebarOpen;
  updateSidebarUser(savedUser);
  qInfo() << "MainWindow: after updateSidebarUser authLocked=" << m_authNavigationLocked
          << "sidebarOpen=" << m_isSidebarOpen
          << "mainStack=" << (m_mainContentStack ? m_mainContentStack->currentIndex() : -1);
  // Start unfolded in Notes for logged-in users — not on phone burger UI.
  // Respect Sidebar-beim-Start pref. The notes library itself always opens
  // the drawer (see ensureNotesLibrarySidebar).
  {
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const bool openSidebar =
        st.value(QStringLiteral("ui/sidebarStartOpen"), true).toBool();
    const bool dashboardHome =
        m_shellStack && m_shellStack->currentIndex() == 0;
    if (!m_authNavigationLocked && !UiScale::usePhoneBurgerMenu(this) &&
        (openSidebar || dashboardHome)) {
      animateSidebar(true);
    }
    ensureNotesLibrarySidebar();
  }

  // First-run wizard before reopening the last note (modal, blocks). The flag
  // is set up-front so the deferred startup tasks below wait for the wizard.
  // Snapshot/smoke must see the canvas — never park on Willkommen.
  if (qEnvironmentVariableIsSet("BLOP_UI_SNAPSHOT") ||
      qEnvironmentVariableIsSet("BLOP_UI_OVERLAYS") ||
      qEnvironmentVariableIsSet("BLOP_UI_TOUR")) {
    m_onboardingOpen = false;
  } else {
    m_onboardingOpen =
        !QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
             .value(QStringLiteral("ui/onboardingDone"), false)
             .toBool();
    QTimer::singleShot(0, this, [this]() { showOnboardingWizard(false); });
  }

  // Optional: reopen last note after UI is ready.
  QTimer::singleShot(0, this, [this]() {
    runWhenStartupIdle([this]() {
      if (m_authNavigationLocked)
        return;
      QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      if (st.value(QStringLiteral("ui/startView"), QStringLiteral("library"))
              .toString() != QLatin1String("lastNote"))
        return;
      const QStringList recent = LibraryOrgStore::recentPaths(1);
      if (recent.isEmpty() || !QFileInfo::exists(recent.first()))
        return;
      openNotePath(recent.first());
    });
  });

  // Dev-Hook fuer headless UI-Verifikation: BLOP_UI_SNAPSHOT=<Notizpfad>
  // oeffnet die Notiz, rendert die Seitenende-Zustaende nach
  // BLOP_UI_SNAPSHOT_DIR und beendet die App.
  if (qEnvironmentVariableIsSet("BLOP_UI_SNAPSHOT")) {
    const QString dir =
        qEnvironmentVariable("BLOP_UI_SNAPSHOT_DIR", QDir::tempPath());
    auto log = [dir](const QString &msg) {
      QFile f(QDir(dir).filePath(QStringLiteral("snapshot.log")));
      if (f.open(QIODevice::Append | QIODevice::Text))
        f.write((msg + QLatin1Char('\n')).toUtf8());
    };
    QTimer::singleShot(2000, this, [this, dir, log]() {
      QDir().mkpath(dir); // harness dir may not exist yet at this point
      log(QStringLiteral("open: authLocked=%1 onboarding=%2")
              .arg(m_authNavigationLocked)
              .arg(m_onboardingOpen));
#ifndef Q_OS_ANDROID
      // Shell-Chrome fuer Icon-Review: Dashboard + Bibliothek, dunkel + hell.
      // Theme-Modus wird anschliessend exakt wiederhergestellt.
      {
        auto settle = [](int ms) {
          QEventLoop loop;
          QTimer::singleShot(ms, &loop, &QEventLoop::quit);
          loop.exec();
        };
        const bool wasDark = BlopTheme::instance().isDark();
        const bool followed = BlopTheme::instance().followSystem();
        if (!wasDark) {
          BlopTheme::instance().setMode(BlopTheme::Mode::Dark);
          settle(250);
        }
        switchToApp(false); // Dashboard
        if (m_libraryIconRail)
          m_libraryIconRail->setActiveId(QStringLiteral("home"));
        settle(400); // crossfadeStackTo laeuft animiert
        grab().save(QDir(dir).filePath(
            QStringLiteral("shell_dashboard_dark.png")));
        // Bibliothek (nur Navigation, keine Nutzerdatei wird veraendert).
        switchToApp(true);
        if (m_libraryOrgBar)
          m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
        setLibraryFavoritesMode(false);
        navigateLibraryToPath(m_rootPath);
        onBackToOverview();
        if (m_libraryIconRail)
          m_libraryIconRail->setActiveId(QStringLiteral("library"));
        settle(400);
        grab().save(
            QDir(dir).filePath(QStringLiteral("shell_library_dark.png")));
        switchToApp(false); // zurueck zum Dashboard fuer die helle Aufnahme
        BlopTheme::instance().setMode(BlopTheme::Mode::Light);
        settle(500);
        grab().save(QDir(dir).filePath(
            QStringLiteral("shell_dashboard_light.png")));
        BlopTheme::instance().setMode(wasDark ? BlopTheme::Mode::Dark
                                              : BlopTheme::Mode::Light);
        if (followed)
          BlopTheme::instance().setFollowSystem(true);
        settle(250);
        log(QStringLiteral("shell shots done"));
      }
#endif
      // Frische 2-seitige A4-Notiz (Kariert) — keine Nutzerdatei anfassen.
      Note snapNote;
      snapNote.ensurePage(1);
      openLoadedA4Note(qEnvironmentVariable("BLOP_UI_SNAPSHOT"),
                       QStringLiteral("SnapTest"), std::move(snapNote));
      auto *poll = new QTimer(this);
      auto tries = std::make_shared<int>(0);
      connect(poll, &QTimer::timeout, this, [this, poll, tries, dir, log]() {
        MultiPageNoteView *v = currentNoteView();
        if (!v && ++*tries < 30)
          return;
        poll->stop();
        poll->deleteLater();
        log(QStringLiteral("view=%1 tries=%2").arg(v != nullptr).arg(*tries));
        if (v) {
          QTimer::singleShot(1200, v, [this, v, dir, log]() {
            if (qEnvironmentVariableIsSet("BLOP_UI_SNAPSHOT_GRAPH")) {
              if (QWidget *w = v->window()) {
                w->show();
                w->raise();
                w->activateWindow();
              }
              v->debugSnapshotGraphRootsSlow(dir);
              log(QStringLiteral("graph roots slow done"));
              // Extra Pause, damit man den Endzustand noch sieht.
              QTimer::singleShot(4000, qApp, &QCoreApplication::quit);
            } else {
              v->debugSnapshotTools(dir);
              debugSnapshotToolOverlay(dir);
              v->debugSnapshotPagesBar(dir);
              log(QStringLiteral("snapshot done"));
              QTimer::singleShot(300, qApp, &QCoreApplication::quit);
            }
          });
        } else {
          QTimer::singleShot(300, qApp, &QCoreApplication::quit);
        }
      });
      poll->start(500);
    });
  }

  // Dev-Hook BLOP_UI_OVERLAYS=<dir>: oeffnet alle Overlays/Dialoge/Menues
  // einmal, speichert dark/light PNGs + index.log und beendet die App.
  if (qEnvironmentVariableIsSet("BLOP_UI_OVERLAYS")) {
    const QString dir = qEnvironmentVariable("BLOP_UI_OVERLAYS");
    QTimer::singleShot(2500, this,
                       [this, dir]() { runOverlayGallery(dir); });
  }

  // Dev-Hook BLOP_UI_TOUR=<dir>: filmt die eigene UI (Qt Multimedia,
  // H.264 mp4 + Keyframes + tour.log) waehrend eine Klick-Tour durchs
  // Redesign laeuft; endet hart per _Exit(0).
  if (qEnvironmentVariableIsSet("BLOP_UI_TOUR")) {
    const QString dir = qEnvironmentVariable("BLOP_UI_TOUR");
    QTimer::singleShot(2500, this, [this, dir]() { runUiTour(dir); });
  }

  auto failOAuthFlow = [this](const QString &reason) {
#ifdef Q_OS_ANDROID
    dismissAndroidOAuthOverlay();
    setAndroidNativeLoginBusy(
        false, reason == QLatin1String("cancelled")
                   ? QString()
                   : QStringLiteral("Anmeldung fehlgeschlagen. Bitte erneut versuchen."));
#endif
    m_googleLoginInFlight = false;
    m_googleLoginInFlightSinceMs = 0;
    // Guests must stay gated on the login/Study surface; only clear the
    // temporary Google-login lock, don't unlock Notes for anonymous users.
    const QString user =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username"))
            .toString()
            .trimmed();
    m_authNavigationLocked = isAuthLockedFor(user);
#ifdef Q_OS_ANDROID
    if (m_androidHeader) {
      m_androidHeader->setVisible(!m_authNavigationLocked);
      if (!m_authNavigationLocked)
        m_androidHeader->raise();
    }
    if (m_authNavigationLocked)
      setAndroidNativeLoginGateVisible(true);
#endif
    emit oauthFailed(reason);
  };

  // Connect GoogleAuthManager's browser prompts to custom overlay logic
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::requireBrowser,
          this, [this, failOAuthFlow](const QUrl &url) {
#ifdef Q_OS_ANDROID
              // Avoid blocking dialogs on Android GL surface; fail fast and unlock UI.
              if (!QSslSocket::supportsSsl()) {
                  qCritical() << "Google login aborted: TLS unsupported. OpenSSL missing?"
                              << "TLS version:" << QSslSocket::sslLibraryVersionString();
                  failOAuthFlow(QStringLiteral("tls_unavailable"));
                  return;
              }
#endif
              if (!showAuthOverlay(url)) {
                qWarning() << "Google login aborted: could not open browser URL" << url;
                failOAuthFlow(QStringLiteral("browser_open_failed"));
                return;
              }
#ifdef Q_OS_ANDROID
              setAndroidNativeLoginGateVisible(true);
              setAndroidNativeLoginBusy(
                  true, QStringLiteral(
                            "Google-Konto wählen und auf Weiter tippen…"));
#endif
#ifndef Q_OS_ANDROID
              runStudyJavaScript(QStringLiteral(
                  "try { document.dispatchEvent(new CustomEvent('blop-oauth-pending')); }"
                  "catch (e) {}"));
#endif
          });
          
#ifdef Q_OS_ANDROID
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::redirectReceived,
          this, [this]() {
            setAndroidNativeLoginBusy(
                true, QStringLiteral("Zurück in Blop — Anmeldung wird abgeschlossen…"));
            if (m_androidNativeLoginGate)
              setAndroidNativeLoginGateVisible(true);
          });
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::loginPhaseChanged,
          this, [this](const QString &phase) {
            if (phase == QLatin1String("browser")) {
              setAndroidNativeLoginBusy(
                  true, QStringLiteral("Google-Konto wählen und auf Weiter tippen…"));
            } else if (phase == QLatin1String("callback")) {
              setAndroidNativeLoginBusy(
                  true, QStringLiteral("Zurück in Blop — Anmeldung wird abgeschlossen…"));
            } else if (phase == QLatin1String("verify")) {
              setAndroidNativeLoginBusy(
                  true, QStringLiteral("Anmeldung wird bestätigt…"));
            }
          });
#endif

  // Close the overlay when login completes successfully
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::authenticated, this, [this]() {
      m_googleLoginInFlight = false;
      m_googleLoginInFlightSinceMs = 0;
#ifdef Q_OS_ANDROID
      dismissAndroidOAuthOverlay();
      setAndroidNativeLoginGateVisible(false);
#endif
#ifndef Q_OS_ANDROID
      DesktopDeepLink::bringWindowToFront(this);
#endif
      if (m_authOverlay) {
          m_authOverlay->accept();
          m_authOverlay->deleteLater();
          m_authOverlay = nullptr;
      }
  });


  // Verify the Google access token via our own backend and inject session into the WebView
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::idTokenReceived, this, [this, failOAuthFlow](const QString &token) {
      if (token.trimmed().isEmpty()) {
        qWarning() << "Google idTokenReceived was empty";
        failOAuthFlow(QStringLiteral("empty_id_token"));
        return;
      }
#ifdef Q_OS_ANDROID
      setAndroidNativeLoginBusy(
          true, QStringLiteral("Anmeldung wird bestätigt…"));
#endif
      auto attemptVerify = std::make_shared<std::function<void(int)>>();
      *attemptVerify = [this, token, attemptVerify, failOAuthFlow](int attempt) {
        QNetworkAccessManager *nam = new QNetworkAccessManager(this);
        QNetworkRequest req(QUrl("https://www.blop-study.com/api/auth/google/verify"));
        req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
        // Avoid infinite "Anmeldung wird bestätigt…" if the network stalls.
        req.setTransferTimeout(25000);

        QJsonObject body;
        body["token"] = token;
#ifdef Q_OS_ANDROID
        body["client_id"] = QStringLiteral(
            "571766217-5pcb10b1bgdv5g31vjgfvftdudufjc4s.apps.googleusercontent.com");
#else
        // Desktop GIS bridge / id_token verify uses the Web client audience.
        body["client_id"] = QStringLiteral(
            "571766217-ruevgp3i4pj9t0imddardh6mnc3rqfah.apps.googleusercontent.com");
#endif
        QByteArray postData = QJsonDocument(body).toJson(QJsonDocument::Compact);

        QNetworkReply *reply = nam->post(req, postData);
        connect(reply, &QNetworkReply::finished, this, [this, reply, nam, attempt, attemptVerify, failOAuthFlow]() {
          const QString errorText = reply->errorString();
          const QByteArray raw = replyBody(reply);
          const QString rawText = QString::fromUtf8(raw);
          const int statusCode =
              reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
          const QNetworkReply::NetworkError networkError = reply->error();
          const bool transientErr11 =
              errorText.contains("Resource temporarily unavailable", Qt::CaseInsensitive) ||
              rawText.contains("Errno 11", Qt::CaseInsensitive);

          reply->deleteLater();
          nam->deleteLater();

          if (transientErr11 && attempt < 3) {
            qWarning() << "Google verify transient Errno11, retrying attempt"
                       << (attempt + 1);
            QTimer::singleShot(400 * attempt, this, [attemptVerify, attempt]() {
              (*attemptVerify)(attempt + 1);
            });
            return;
          }

          if (networkError != QNetworkReply::NoError || statusCode >= 400) {
            qWarning() << "Backend Google verify failed:" << errorText
                       << "status:" << statusCode << "body:" << rawText;
            failOAuthFlow(QStringLiteral("backend_verify_failed"));
            return;
          }

          QJsonDocument doc = QJsonDocument::fromJson(raw);
          if (doc.isNull() || !doc.isObject()) {
            qWarning() << "Backend Google verify invalid JSON:" << rawText;
            failOAuthFlow(QStringLiteral("invalid_backend_json"));
            return;
          }
          QJsonObject obj = doc.object();
          QString sessionId = obj.value("session_id").toString();
          QString username = obj.value("username").toString();
          if (sessionId.isEmpty() || username.isEmpty()) {
            qWarning() << "Backend returned empty session_id or username!";
            failOAuthFlow(QStringLiteral("missing_session_or_username"));
            return;
          }
          m_googleLoginInFlight = false;

          QSettings st("Blop", "BlopApp");
          st.setValue("session_id", sessionId);
          st.sync();
          // Unlock native UI even when Study WebView is black / runJavaScript fails.
          updateSidebarUser(username);
#ifndef Q_OS_ANDROID
          // User finished Google in the system browser — bring Blop back.
          DesktopDeepLink::bringWindowToFront(this);
#endif

          // Sync Study WebView localStorage when the embedded view works (optional).
          // Desktop: leave /login so the Study tab is the dashboard, not a stale
          // guest form. Android: do not navigate to '/' here — the SurfaceView
          // would composite Study's navy shell over Notes; the next Study open
          // hydrates via loadStudyEntryFresh + blop_usr/blop_sid.
          QString js = QStringLiteral(
                           "localStorage.setItem('session_id', '%1');"
                           "localStorage.setItem('username', '%2');")
                           .arg(sessionId, username);
#ifndef Q_OS_ANDROID
          js += QStringLiteral(
              "if ((location.pathname||'')==='/login'||(location.pathname||'')==='/register')"
              "{ location.replace('/'); }");
#endif

#ifdef Q_OS_ANDROID
          emit injectToken(js); // We reuse injectToken to pass raw JS to the QML WebView
#else
#ifdef BLOP_HAS_WEBENGINE
          if (m_studyWebView && m_studyWebView->page())
            m_studyWebView->page()->runJavaScript(js);
#endif
#endif
        });
      };
      (*attemptVerify)(1);
  });

  // Warn user if OAuth fails locally or via server
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::authenticationFailed, this, [this, failOAuthFlow](const QString& error) {
      failOAuthFlow(error);
      QString friendly = QStringLiteral(
          "Google-Anmeldung ist fehlgeschlagen. Bitte erneut versuchen.");
      if (error.contains(QStringLiteral("state_mismatch")))
        friendly = QStringLiteral(
            "Die Anmeldung wurde unterbrochen (App neu gestartet). "
            "Bitte tippe noch einmal auf „Über Google anmelden“.");
      else if (error.contains(QStringLiteral("oauth_redirect_missing")))
        friendly = QStringLiteral(
            "Google hat dich nicht zurück in die App gebracht "
            "(oft bleibt der Browser bei google.com hängen). "
            "Schließe den Google-Tab vollständig, öffne Blop erneut "
            "und tippe noch einmal auf „Über Google anmelden“.");
      else if (error.contains(QStringLiteral("token_exchange")))
        friendly = QStringLiteral(
            "Google konnte den Login nicht bestätigen. Prüfe die "
            "Internetverbindung und versuche es erneut.");
      else if (error.contains(QStringLiteral("oauth_error")))
        friendly = QStringLiteral(
            "Google hat die Anmeldung abgebrochen. Bitte erneut versuchen.");
      else if (error.contains(QStringLiteral("backend_verify")))
        friendly = QStringLiteral(
            "Server-Bestätigung fehlgeschlagen. Bitte später erneut versuchen.");
      else if (error.contains(QStringLiteral("browser_open")))
        friendly = QStringLiteral(
            "Es konnte kein Browser geöffnet werden. Installiere Chrome "
            "oder einen anderen Browser und versuche es erneut.");
#ifdef Q_OS_ANDROID
      // Avoid QDialog after Custom-Tab return — it can freeze the GL surface
      // into the gray standstill. Errors stay on the native login gate.
      setAndroidNativeLoginBusy(false, friendly);
#endif
      QJsonObject detail;
      detail["error"] = error;
      detail["friendly"] = friendly;
      const QString detailJson = QString::fromUtf8(
          QJsonDocument(detail).toJson(QJsonDocument::Compact));
      const QString js = QStringLiteral(
          "try { "
          "var evt = new CustomEvent('blop-oauth-failure', { detail: %1 });"
          "document.dispatchEvent(evt);"
          "} catch (e) { console.error('blop-oauth-failure dispatch failed', e); }")
                             .arg(detailJson);
      runStudyJavaScript(js);
  });

  QTimer::singleShot(100, this, &MainWindow::updateGrid);
  // Delay update check by 5s so the web view has time to render before the
  // modal blocks
#ifndef Q_OS_ANDROID
  QTimer::singleShot(5000, this, [this]() {
    runWhenStartupIdle([this]() { checkForUpdates(); });
  });
#endif

  // Crash-Replay: if the previous run was killed by SIGSEGV/SIGABRT/etc.,
  // BlopDiag wrote /AppData/last_crash.txt; install() rotated it to
  // previous_crash.txt at startup. Show via BlopModal Card (never a raw
  // full-window glass scrim). Delay past first paint + Study boot races.
  QTimer::singleShot(1200, this, [this]() { fillAccessibleNames(this); });
  QTimer::singleShot(1600, this, [this]() {
    runWhenStartupIdle([this]() {
      const QString report = BlopDiag::takeCrashReportIfPresent();
      if (!report.isEmpty()) {
        showCrashReportOverlay(this, report);
      }
    });
  });

  // v3.17.0: re-skin theme-aware surfaces whenever the user toggles
  // Light/Dark mode in the Settings dialog. The slot is intentionally
  // narrow -- it touches only the surfaces we have already converted to
  // theme tokens (Phase B3). Other widgets still using hard-coded hex
  // values will be migrated incrementally in v3.17.1+.
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          &MainWindow::applyThemeRefresh);
}
MainWindow::~MainWindow() {}

void MainWindow::refreshOpenEditorSceneBackgrounds() {
  if (!m_editorTabs)
    return;
  // Editor surround uses NoteChrome black — not the bluish library surface.
  const QColor sceneBg = NoteChrome::canvasBg();
  for (int i = 0; i < m_editorTabs->count(); ++i) {
    QWidget *tab = m_editorTabs->widget(i);
    if (!tab)
      continue;
    if (auto *editor = qobject_cast<NoteEditor *>(tab)) {
      if (auto *view = editor->findChild<MultiPageNoteView *>()) {
        view->setBackgroundBrush(sceneBg);
        view->viewport()->update();
        view->update();
      }
    } else if (auto *canvas = qobject_cast<CanvasView *>(tab)) {
      canvas->setBackgroundBrush(sceneBg);
      if (canvas->viewport())
        canvas->viewport()->update();
      canvas->update();
    } else if (auto *wrapper = tab->findChild<CanvasView *>()) {
      wrapper->setBackgroundBrush(sceneBg);
      if (wrapper->viewport())
        wrapper->viewport()->update();
      wrapper->update();
    }
  }
}

#ifdef Q_OS_ANDROID
void MainWindow::syncStudyChromeTheme() {
  const QColor chrome = m_authNavigationLocked ? androidAuthSurfaceColor()
                                               : libraryPageBackground();
  if (m_centralContainer) {
    m_centralContainer->setStyleSheet(
        QStringLiteral("QWidget#CentralContainer { background-color: %1; }")
            .arg(chrome.name(QColor::HexRgb)));
  }
  if (m_studyContainer) {
    m_studyContainer->setStyleSheet(
        QStringLiteral("background-color: %1;").arg(chrome.name(QColor::HexRgb)));
  }
  if (m_studyQQuickView) {
    m_studyQQuickView->setColor(chrome);
    if (QObject *root = m_studyQQuickView->rootObject()) {
      root->setProperty("studyChromeColor", chrome);
      root->setProperty("authLocked", m_authNavigationLocked);
    }
  }
}

void MainWindow::refreshAndroidTopChrome() {
  if (!m_androidHeader || m_authNavigationLocked)
    return;

  const bool noteOpen =
      m_documentTabBar && m_documentTabBar->noteChromeMode();
  const bool onDashboard = m_shellStack && m_shellStack->currentIndex() == 0;
  QColor bar;
  QColor pageBg = libraryPageBackground();
  if (noteOpen) {
    bar = NoteChrome::toolbarFill();
    pageBg = NoteChrome::canvasBg();
  } else if (!BlopTheme::instance().isDark()) {
    bar = BlopStyle::paperBgLibrary();
  } else {
    bar = QColor(0x25, 0x25, 0x25);
  }

  m_androidHeader->setStyleSheet(
      QStringLiteral("QWidget#AndroidTopChrome { background-color: %1; "
                     "border: none; }")
          .arg(bar.name(QColor::HexRgb)));
  if (m_centralContainer) {
    m_centralContainer->setStyleSheet(
        QStringLiteral("QWidget#CentralContainer { background-color: %1; }")
            .arg(pageBg.name(QColor::HexRgb)));
  }
  if (m_studyContainer && !m_authNavigationLocked) {
    m_studyContainer->setStyleSheet(
        QStringLiteral("background-color: %1;")
            .arg(libraryPageBackground().name(QColor::HexRgb)));
  }
}
#endif

void MainWindow::applyThemeRefresh() {
  {
    const QColor themeAcc = BlopTheme::accentPrimary();
    if (themeAcc.isValid())
      m_currentAccentColor = themeAcc;
  }
  if (m_centralContainer) {
    const QColor centralBg =
#ifdef Q_OS_ANDROID
        m_authNavigationLocked ? androidAuthSurfaceColor()
                               : libraryPageBackground();
#else
        // Desktop library/dashboard paper; editor overrides via NoteChrome paths.
        libraryPageBackground();
#endif
    m_centralContainer->setStyleSheet(
        QStringLiteral("QWidget#CentralContainer { background-color: %1; }")
            .arg(centralBg.name(QColor::HexRgb)));
  }
#ifdef Q_OS_ANDROID
  refreshAndroidTopChrome();
  syncStudyChromeTheme();
#endif
  refreshOpenEditorSceneBackgrounds();
  // v3.17.1: re-run the whole stylesheet construction so every QSS
  // wrapped in BlopTheme::themed() (mainwindow chrome, sidebar, title
  // bar, overview, editor tab strip) picks up the new token values.
  // applyTheme() is the central QSS factory -- calling it is equivalent
  // to "re-skin the entire main window now".
  applyTheme();

  // Settings shell page follows Light/Dark with the rest of the workspace.
  if (m_settingsShellPage) {
    m_settingsShellPage->setStyleSheet(QStringLiteral(
        "QWidget#SettingsShellPage { background: %1; }")
                                           .arg(libraryPageBackground().name(
                                               QColor::HexRgb)));
  }

  // Toolbars: ask each one to rebuild its own stylesheet. ModernToolbar
  // and AndroidPhoneToolbar both expose setAccentColor() which already
  // re-skins their internal QSS off the current accent + base colors;
  // since UIStyles + BlopStyle now read from BlopTheme, calling that
  // is enough.
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
#ifndef Q_OS_ANDROID
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    tb->setAccentColor(editorOpen ? NoteChrome::accent()
                                  : m_currentAccentColor);
#else
    tb->setAccentColor(m_currentAccentColor);
#endif
  }
  if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    phone->setAccentColor(editorOpen ? NoteChrome::accent()
                                     : m_currentAccentColor);
  }
  if (m_penPresetBar) {
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    m_penPresetBar->setAccentColor(editorOpen ? NoteChrome::accent()
                                              : m_currentAccentColor);
  }
  if (m_documentTabBar) {
#ifndef Q_OS_ANDROID
    if (m_documentTabBar->noteChromeMode()) {
      m_documentTabBar->setAccentColor(NoteChrome::accent());
    } else
#endif
      m_documentTabBar->setAccentColor(m_currentAccentColor);
    m_documentTabBar->refreshTheme();
  }
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->setAccentColor(
#ifndef Q_OS_ANDROID
          (m_documentTabBar && m_documentTabBar->noteChromeMode())
              ? NoteChrome::accent()
              :
#endif
              m_currentAccentColor);
    if (m_noteLeftRail)
      m_noteLeftRail->setAccentColor(
#ifndef Q_OS_ANDROID
          (m_documentTabBar && m_documentTabBar->noteChromeMode())
              ? NoteChrome::accent()
              :
#endif
              m_currentAccentColor);
    if (m_radialFab)
      m_radialFab->setAccentColor(m_currentAccentColor);
    if (m_libraryTagsPanel)
      m_libraryTagsPanel->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
    if (m_libraryExplorer)
      m_libraryExplorer->setAccentColor(m_currentAccentColor);
    if (m_libraryIconRail)
      m_libraryIconRail->setAccentColor(m_currentAccentColor);
#endif
    if (m_libraryOrgBar)
      m_libraryOrgBar->setAccentColor(m_currentAccentColor);
  if (m_noteHeader) {
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    if (editorOpen)
      styleNoteHeaderChrome();
    else
      m_noteHeader->setStyleSheet(
          QStringLiteral("QWidget#NoteHeader { background: transparent; border-bottom: 1px solid %1; }")
              .arg(BlopTheme::borderSubtle().name(QColor::HexArgb)));
  }

  // PageManager: re-skin scrim + panel using the new tokens. The panel
  // QSS was set once in the ctor; this method is the documented post-
  // theme-change refresh hook.
  if (m_pageManager) {
    m_pageManager->applyThemeRefresh();
  }
  // v3.18.5: re-skin every control inside the Page-Settings sheet so
  // theme toggles take effect on already-constructed widgets.
  refreshPageSettingsTheme();

#ifndef Q_OS_ANDROID
  {
    const bool onDashboard =
        m_shellStack && m_shellStack->currentIndex() == 0;
    const bool inEditor =
        m_rightStack && m_rightStack->currentWidget() == m_editorContainer &&
        !onDashboard;
    const bool inNote =
        inEditor && m_documentTabBar && m_documentTabBar->noteChromeMode();
    if (inNote)
      applyNoteChromeTheme();
    else {
      refreshNoteTitleChrome(false);
      applyLibraryNoteFrame(false);
    }
    // Keep under-stack editors in sync when Settings sits on top.
    if (!inNote && m_editorTabs && m_editorTabs->count() > 0 &&
        m_documentTabBar && m_documentTabBar->noteChromeMode()) {
      refreshOpenEditorSceneBackgrounds();
      if (m_editorCenterWidget) {
        m_editorCenterWidget->setStyleSheet(
            QStringLiteral("QWidget { background: %1; }")
                .arg(NoteChrome::canvasBg().name(QColor::HexRgb)));
      }
      if (m_pageBookmarkRail)
        m_pageBookmarkRail->refreshTheme();
      styleStrukturBackPill();
      applyLibraryNoteFrame(NoteChrome::isDark());
    }
    refreshEditorThemeToggle();
  }
#endif

  // Nudge the file-list viewport so AndroidTileDelegate re-paints with
  // the new card color.
  // applyTheme() already rebuilt OverviewContainer object-name QSS.
  // Do not replace it with a background-only rule — that drops title,
  // search and action-chip contrast after a Light/Dark toggle.
  if (m_overviewSearchBar) {
    const auto acts = m_overviewSearchBar->actions();
    for (QAction *a : acts) {
      if (a)
        a->setIcon(createModernIcon(QStringLiteral("search"),
                                    BlopTheme::textSecondary()));
    }
  }
  if (m_libraryOrgBar)
    m_libraryOrgBar->setAccentColor(m_currentAccentColor);
  if (btnOverviewMenu)
    btnOverviewMenu->setIcon(
        createModernIcon(QStringLiteral("menu"), BlopTheme::textPrimary()));
  if (btnBackOverview)
    btnBackOverview->setIcon(
        createModernIcon(QStringLiteral("arrow_left"), BlopTheme::textPrimary()));
  if (btnStripMenu)
    btnStripMenu->setIcon(
        createModernIcon(QStringLiteral("menu"), BlopTheme::textPrimary()));
  // Empty-state icon visibility is driven by updateSidebarBadges().
  if (m_fileListView && m_fileListView->viewport())
    m_fileListView->viewport()->update();
  // Force a polish pass on the entire MainWindow so any QSS-tagged
  // widgets pick up the new tokens without needing per-widget churn.
  if (style()) {
    style()->unpolish(this);
    style()->polish(this);
  }
#ifdef Q_OS_ANDROID
  if (m_mainContentStack)
    applyAndroidTabStyles(m_mainContentStack->currentIndex());
  if (m_btnAndroidHome) {
    const QColor fg = BlopTheme::textPrimary();
    m_btnAndroidHome->setIcon(
        createModernIcon(QStringLiteral("home"), fg));
    m_btnAndroidHome->setIconSize(QSize(UiScale::dp(22), UiScale::dp(22)));
    m_btnAndroidHome->setStyleSheet(
        BlopStyle::toolButtonAccentQss(m_currentAccentColor, UiScale::dp(16)));
  }
#endif
  // v3.18.5: re-tint sidebar nav icons and force a delegate repaint so
  // the Light/Dark switch is fully reflected in the custom-painted
  // nav list (QSS rules don't reach the delegate).
  if (m_navSidebar) {
    for (int i = 0; i < m_navSidebar->count(); ++i) {
      QListWidgetItem *it = m_navSidebar->item(i);
      if (!it)
        continue;
      const bool isHeader = it->data(Qt::UserRole + 1).toBool();
      if (isHeader)
        continue;
      const QString iconKey = it->data(Qt::UserRole + 11).toString();
      if (!iconKey.isEmpty()) {
        it->setIcon(createModernIcon(iconKey, libraryNavTint(iconKey)));
      }
    }
    if (m_navSidebar->viewport())
      m_navSidebar->viewport()->update();
  }
  if (m_settingsNavList) {
    for (int i = 0; i < m_settingsNavList->count(); ++i) {
      QListWidgetItem *it = m_settingsNavList->item(i);
      if (!it || it->data(Qt::UserRole + 1).toBool())
        continue;
      const QString iconKey = it->data(Qt::UserRole + 11).toString();
      if (!iconKey.isEmpty())
        it->setIcon(createModernIcon(iconKey, libraryNavTint(iconKey)));
    }
    if (m_settingsNavList->viewport())
      m_settingsNavList->viewport()->update();
  }
  update();
}

void MainWindow::setupTools() {
  // FIX: Konkrete Tool-Instanzen erstellen und ToolMode enum nutzen
  if (m_toolManager) {
    // Register Tools
    m_toolManager->registerTool(new PenTool());
    m_toolManager->registerTool(
        new PencilTool()); // NEU: Bleistift auch registrieren
    m_toolManager->registerTool(new EraserTool());

    // FIX: HighlighterTool statt MarkerTool
    m_toolManager->registerTool(new HighlighterTool());

    m_toolManager->registerTool(new LassoTool());
    m_toolManager->registerTool(new RulerTool());
    m_toolManager->registerTool(new ImageTool());
    m_toolManager->registerTool(new ShapeTool());
    m_toolManager->registerTool(new FormulaTool());
    m_toolManager->registerTool(new DimensionTool());
    m_toolManager->registerTool(new TextTool()); // <--- TextTool Registrierung
    m_toolManager->registerTool(new StickyNoteTool());
    m_toolManager->registerTool(new HandTool());
    m_toolManager->registerTool(new LaserTool());

    m_toolManager->selectTool(ToolMode::Pen);
  }
}

void MainWindow::checkForUpdates() {
#ifndef Q_OS_ANDROID
  // Android updates are handled via Play Store.
  if (!m_netManager)
    m_netManager = new QNetworkAccessManager(this);
  if (!m_updateChecker)
    m_updateChecker = new UpdateChecker(this, m_netManager,
                                        QString::fromLatin1(BLOP_VERSION), this);
  m_updateChecker->check();
#endif
}

void MainWindow::loadWebBookmarksFromSettings() {
  m_webBookmarks.clear();
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const int n = s.beginReadArray(QStringLiteral("webBookmarks"));
  for (int i = 0; i < n; ++i) {
    s.setArrayIndex(i);
    QString title = s.value(QStringLiteral("title")).toString();
    const QUrl url = s.value(QStringLiteral("url")).toUrl();
    if (url.isValid() && (url.scheme() == QLatin1String("http") ||
                          url.scheme() == QLatin1String("https"))) {
      if (title.isEmpty())
        title = url.host().isEmpty() ? url.toDisplayString() : url.host();
      m_webBookmarks.push_back({title, url});
    }
  }
  s.endArray();
}

void MainWindow::saveWebBookmarksToSettings() const {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.beginWriteArray(QStringLiteral("webBookmarks"));
  for (int i = 0; i < m_webBookmarks.size(); ++i) {
    s.setArrayIndex(i);
    s.setValue(QStringLiteral("title"), m_webBookmarks[i].title);
    s.setValue(QStringLiteral("url"), m_webBookmarks[i].url);
  }
  s.endArray();
  s.sync();
}

void MainWindow::rebuildModeSelectorItems() {
  if (!m_modeSelector)
    return;
  const int prev = m_modeSelector->currentIndex();
  QSignalBlocker blocker(m_modeSelector);
  m_modeSelector->clear();
  m_modeSelector->addItem(tr("Notizen"));
  m_modeSelector->addItem(tr("Study"));
  for (const WebBookmark &bm : m_webBookmarks) {
    const int idx = m_modeSelector->count();
    m_modeSelector->addItem(bm.title);
    m_modeSelector->setItemData(idx, bm.url, Qt::UserRole);
  }
  const int maxIdx = qMax(0, m_modeSelector->count() - 1);
  const int newIdx = qBound(0, prev, maxIdx);
  m_modeSelector->setCurrentIndex(newIdx);
  if (m_btnMode)
    m_btnMode->setText(m_modeSelector->itemText(newIdx) + QStringLiteral("  \u25be"));
  if (m_sidebarModeBtn)
    m_sidebarModeBtn->setText(m_modeSelector->itemText(newIdx) +
                              QStringLiteral("  \u25be"));
}

QUrl MainWindow::normalizedUserWebUrl(QString input) const {
  input = input.trimmed();
  if (input.isEmpty())
    return {};
  if (!input.contains(QLatin1String("://")))
    input = QStringLiteral("https://") + input;
  const QUrl u = QUrl::fromUserInput(input);
  if (!u.isValid() || (u.scheme() != QLatin1String("http") &&
                       u.scheme() != QLatin1String("https")))
    return {};
  return u;
}

void MainWindow::openModeMenuAtButton() {
  QPushButton *anchor = qobject_cast<QPushButton *>(sender());
  if (!anchor)
    anchor = m_btnMode;
  if (!anchor || !m_modeSelector)
    return;
#ifdef Q_OS_ANDROID
  QList<BlopInWindowMenu::Item> items;
  items.append({tr("Notizen"), QIcon(),
                [this]() { selectModeIndex(0); },
                false, false, false, QStringLiteral("pages")});
  items.append({tr("Study"), QIcon(),
                [this]() { selectModeIndex(1); },
                false, false, false, QStringLiteral("library")});
  if (!m_webBookmarks.isEmpty())
    items.append({QString(), QIcon(), {}, false, true});
  for (int i = 0; i < m_webBookmarks.size(); ++i) {
    const int idx = 2 + i;
    items.append({m_webBookmarks[i].title, QIcon(), [this, idx]() {
      selectModeIndex(idx);
    }, false, false, false, QStringLiteral("link")});
  }
  items.append({QString(), QIcon(), {}, false, true});
  items.append({tr("URL hinzufügen…"), QIcon(),
                [this]() { showAddWebBookmarkDialog(); },
                false, false, false, QStringLiteral("plus")});
  items.append({tr("Web-Lesezeichen verwalten…"), QIcon(),
                [this]() { showManageWebBookmarksDialog(); },
                false, false, false, QStringLiteral("bookmarks")});
  BlopInWindowMenu::show(this, anchor->mapToGlobal(QPoint(0, anchor->height())), items);
#else
  QMenu menu(this);
  menu.setStyleSheet(blopWebMenuStyleSheet());
  const QColor modeInk = BlopOverlay::textPrimary();
  QAction *aNotes = menu.addAction(
      createModernIcon(QStringLiteral("pages"), modeInk), tr("Notizen"));
  aNotes->setData(0);
  QAction *aStudy = menu.addAction(
      createModernIcon(QStringLiteral("library"), modeInk), tr("Study"));
  aStudy->setData(1);
  if (!m_webBookmarks.isEmpty())
    menu.addSeparator();
  for (int i = 0; i < m_webBookmarks.size(); ++i) {
    QAction *a = menu.addAction(
        createModernIcon(QStringLiteral("link"), modeInk),
        m_webBookmarks[i].title);
    a->setData(2 + i);
  }
  menu.addSeparator();
  QAction *aAdd = menu.addAction(
      createModernIcon(QStringLiteral("plus"), modeInk),
      tr("URL hinzufügen…"));
  aAdd->setData(-1);
  QAction *aManage = menu.addAction(
      createModernIcon(QStringLiteral("bookmarks"), modeInk),
      tr("Web-Lesezeichen verwalten…"));
  aManage->setData(-2);
  QAction *chosen =
      menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
  if (!chosen)
    return;
  const int tag = chosen->data().toInt();
  if (tag == -1) {
    showAddWebBookmarkDialog();
    return;
  }
  if (tag == -2) {
    showManageWebBookmarksDialog();
    return;
  }
  if (tag >= 0 && m_modeSelector && tag < m_modeSelector->count()) {
    QTimer::singleShot(0, this, [this, tag]() { selectModeIndex(tag); });
  }
#endif
}

void MainWindow::showAddWebBookmarkDialog() {
  QDialog dlg(this);
  dlg.setWindowTitle(tr("Webseite hinzufügen"));
  dlg.setModal(true);
  dlg.setMinimumWidth(420);
  applyBlopWebSheetStyle(&dlg);

  auto *rootLay = new QVBoxLayout(&dlg);
  rootLay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()),
                           UiScale::dp(BlopStyle::edgeInsetDp()));
  rootLay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  auto *lblHead = new QLabel(tr("Neue Webseite"), &dlg);
  lblHead->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: #E0E0E0; font-size: 20px; font-weight: 700; "
                     "letter-spacing: 0.3px;")));
  rootLay->addWidget(lblHead);

  auto *lblSub = new QLabel(
      tr("Speichere eine Seite als Lesezeichen — du wechselst später über das "
         "Menü neben „Notizen“."),
      &dlg);
  lblSub->setWordWrap(true);
  lblSub->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: rgba(232,228,255,0.72); font-size: 12px;")));
  rootLay->addWidget(lblSub);

  auto *lblUrl = new QLabel(tr("Adresse"), &dlg);
  lblUrl->setStyleSheet(BlopTheme::themed(
      QStringLiteral("font-weight: 600; color: #D8D4F5;")));
  rootLay->addWidget(lblUrl);
  auto *edUrl = new QLineEdit(&dlg);
  edUrl->setPlaceholderText(QStringLiteral("https://…"));
  rootLay->addWidget(edUrl);

  auto *lblTit = new QLabel(tr("Anzeigename (optional)"), &dlg);
  lblTit->setStyleSheet(BlopTheme::themed(
      QStringLiteral("font-weight: 600; color: #D8D4F5;")));
  rootLay->addWidget(lblTit);
  auto *edTitle = new QLineEdit(&dlg);
  edTitle->setPlaceholderText(tr("z. B. GeoGebra"));
  rootLay->addWidget(edTitle);

  auto *btnRow = new QHBoxLayout();
  btnRow->addStretch(1);
  auto *btnCancel = new QPushButton(tr("Abbrechen"), &dlg);
  btnCancel->setCursor(Qt::PointingHandCursor);
  btnCancel->setStyleSheet(blopGhostButtonStyle());
  auto *btnAdd = new QPushButton(tr("Hinzufügen"), &dlg);
  btnAdd->setDefault(true);
  btnAdd->setCursor(Qt::PointingHandCursor);
  btnAdd->setStyleSheet(blopPrimaryButtonStyle());
  btnRow->addWidget(btnCancel);
  btnRow->addWidget(btnAdd);
  rootLay->addLayout(btnRow);

  connect(btnCancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  connect(btnAdd, &QPushButton::clicked, &dlg, &QDialog::accept);
  connect(edUrl, &QLineEdit::returnPressed, &dlg, &QDialog::accept);

  if (BlopModal::execBlocking(this, &dlg) != QDialog::Accepted)
    return;
  const QUrl url = normalizedUserWebUrl(edUrl->text());
  if (!url.isValid()) {
    BlopDialogs::notify(this, tr("Ungültige Adresse"),
                        tr("Bitte eine gültige http- oder https-Adresse eingeben."));
    return;
  }
  QString title = edTitle->text().trimmed();
  if (title.isEmpty())
    title = url.host().isEmpty() ? url.toDisplayString() : url.host();
  m_webBookmarks.push_back({title, url});
  saveWebBookmarksToSettings();
  rebuildModeSelectorItems();
  selectModeIndex(m_modeSelector->count() - 1);
}

void MainWindow::showManageWebBookmarksDialog() {
  if (m_webBookmarks.isEmpty()) {
    BlopDialogs::notify(this, tr("Web-Lesezeichen"),
                        tr("Noch keine gespeicherten Seiten."));
    return;
  }
  QDialog dlg(this);
  dlg.setWindowTitle(tr("Web-Lesezeichen"));
  dlg.resize(440, 360);
  applyBlopWebSheetStyle(&dlg);
  auto *lay = new QVBoxLayout(&dlg);
  lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()));
  lay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));
  auto *hdr = new QLabel(tr("Gespeicherte Seiten"), &dlg);
  hdr->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: #E0E0E0; font-size: 18px; font-weight: 700;")));
  lay->addWidget(hdr);
  auto *sub = new QLabel(tr("Auswahl markieren und entfernen."), &dlg);
  sub->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: rgba(232,228,255,0.65); font-size: 12px;")));
  lay->addWidget(sub);
  auto *list = new QListWidget(&dlg);
  const auto refillList = [&]() {
    list->clear();
    for (int i = 0; i < m_webBookmarks.size(); ++i) {
      QListWidgetItem *it =
          new QListWidgetItem(m_webBookmarks[i].title + QStringLiteral(" — ") +
                              m_webBookmarks[i].url.toDisplayString());
      it->setData(Qt::UserRole, i);
      list->addItem(it);
    }
  };
  refillList();
  lay->addWidget(list, 1);
  auto *btnRow = new QHBoxLayout();
  QPushButton *btnDel = new QPushButton(tr("Entfernen"), &dlg);
  btnDel->setCursor(Qt::PointingHandCursor);
  btnDel->setStyleSheet(
      QString::fromUtf8(
          R"(QPushButton { background: rgba(232, 72, 85, 0.18); color: #FFB4B8; border: 1px solid rgba(232,72,85,0.45); border-radius: 10px; padding: 10px 20px; font-size: 13px; font-weight: 600; }
QPushButton:hover { background: rgba(232, 72, 85, 0.28); color: #FFFFFF; })"));
  QPushButton *btnClose = new QPushButton(tr("Fertig"), &dlg);
  btnClose->setCursor(Qt::PointingHandCursor);
  btnClose->setStyleSheet(blopPrimaryButtonStyle());
  btnRow->addWidget(btnDel);
  btnRow->addStretch(1);
  btnRow->addWidget(btnClose);
  lay->addLayout(btnRow);
  connect(btnClose, &QPushButton::clicked, &dlg, &QDialog::accept);
  connect(btnDel, &QPushButton::clicked, this, [&]() {
    const QList<QListWidgetItem *> sel = list->selectedItems();
    if (sel.isEmpty())
      return;
    const int bmIdx = sel.front()->data(Qt::UserRole).toInt();
    if (bmIdx < 0 || bmIdx >= m_webBookmarks.size())
      return;
    m_webBookmarks.removeAt(bmIdx);
    saveWebBookmarksToSettings();
    rebuildModeSelectorItems();
    const int cur = m_modeSelector ? m_modeSelector->currentIndex() : 0;
    onModeChanged(cur);
    refillList();
  });
  BlopModal::execBlocking(this, &dlg);
}

void MainWindow::openWebBookmarkOverflowMenuFromWidget(QWidget *anchor) {
  if (!anchor || !m_modeSelector)
    return;
#ifdef Q_OS_ANDROID
  qInfo() << "Android uses QML bookmark sheet only; widget menu suppressed";
  return;
#endif

  QMenu menu(this);
  menu.setStyleSheet(blopWebMenuStyleSheet());
  for (int i = 0; i < m_webBookmarks.size(); ++i) {
    QAction *a = menu.addAction(m_webBookmarks[i].title);
    a->setData(2 + i);
  }
  if (!m_webBookmarks.isEmpty())
    menu.addSeparator();
  QAction *aAdd = menu.addAction(tr("URL hinzufügen…"));
  aAdd->setData(-1);
  QAction *aManage = menu.addAction(tr("Web-Lesezeichen verwalten…"));
  aManage->setData(-2);
  QAction *chosen =
      menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
  if (!chosen)
    return;
  const int tag = chosen->data().toInt();
  if (tag == -1) {
    showAddWebBookmarkDialog();
    return;
  }
  if (tag == -2) {
    showManageWebBookmarksDialog();
    return;
  }
  if (tag >= 2 && tag < m_modeSelector->count()) {
    QTimer::singleShot(0, this, [this, tag]() { selectModeIndex(tag); });
  }
}

void MainWindow::applyDesktopWebSubviewForModeIndex(int modeIndex) {
#if defined(BLOP_HAS_WEBENGINE) && !defined(Q_OS_ANDROID)
  if (modeIndex <= 0) {
    if (m_studySsoTimer)
      m_studySsoTimer->stop();
    return;
  }
  if (!m_webViewStack || !m_studyWebView) {
    if (modeIndex >= 2 && m_modeSelector) {
      const QUrl u = m_modeSelector->itemData(modeIndex, Qt::UserRole).toUrl();
      if (u.isValid())
        QDesktopServices::openUrl(u);
    }
    return;
  }
  if (modeIndex == 1) {
    m_webViewStack->setCurrentWidget(m_studyWebView);
    if (m_studySsoTimer)
      m_studySsoTimer->start();
    return;
  }
  if (m_customWebView) {
    m_webViewStack->setCurrentWidget(m_customWebView);
    if (m_studySsoTimer)
      m_studySsoTimer->stop();
    if (m_modeSelector) {
      const QUrl u = m_modeSelector->itemData(modeIndex, Qt::UserRole).toUrl();
      if (u.isValid())
        m_customWebView->load(u);
    }
  }
#endif
}

void MainWindow::resetEmbeddedWebToStudy() {
#ifdef Q_OS_ANDROID
  invokeAndroidWebDestination(0);
#else
#if defined(BLOP_HAS_WEBENGINE)
  if (m_webViewStack && m_studyWebView)
    m_webViewStack->setCurrentWidget(m_studyWebView);
#endif
#endif
}

#ifdef Q_OS_ANDROID
void MainWindow::invokeAndroidWebDestination(int kind, const QString &url) {
  if (!m_studyQQuickView)
    return;
  QObject *root = m_studyQQuickView->rootObject();
  if (!root)
    return;
  const QVariant k(kind);
  const QVariant u(url);
  const bool ok = QMetaObject::invokeMethod(
      root, "setWebDestination", Qt::QueuedConnection, Q_ARG(QVariant, k),
      Q_ARG(QVariant, u));
  if (!ok)
    qWarning() << "QML setWebDestination invoke failed";
  // JNI cache scheduling is handled by the guarded onModeChanged deferred path.
}

void MainWindow::invokeAndroidCloudBrowser(const QString &url,
                                          const QString &title) {
  if (!m_studyQQuickView)
    return;
  QObject *root = m_studyQQuickView->rootObject();
  if (!root)
    return;
  root->setProperty("cloudBrowserTitle", title);
  const bool ok = QMetaObject::invokeMethod(
      root, "openCloudBrowser", Qt::QueuedConnection, Q_ARG(QVariant, url),
      Q_ARG(QVariant, title));
  if (!ok)
    qWarning() << "QML openCloudBrowser invoke failed";
}

void MainWindow::dismissAndroidOAuthOverlay() {
  if (!m_androidOAuthOverlay)
    return;
  QWidget *w = m_androidOAuthOverlay;
  m_androidOAuthOverlay = nullptr;
  w->hide();
  w->deleteLater();
}

void MainWindow::ensureAndroidNativeLoginGate() {
  if (m_androidNativeLoginGate || !m_centralContainer)
    return;

  auto *gate = new QWidget(m_centralContainer);
  gate->setObjectName(QStringLiteral("AndroidNativeLoginGate"));
  gate->setAttribute(Qt::WA_StyledBackground, true);
  gate->setStyleSheet(QStringLiteral(
      "QWidget#AndroidNativeLoginGate { background-color: %1; }")
                          .arg(libraryPageBackground().name(QColor::HexRgb)));

  auto *outer = new QVBoxLayout(gate);
  outer->setContentsMargins(UiScale::safeHorizontalPaddingPx(this),
                            UiScale::safeTopPx(this) + UiScale::dp(12),
                            UiScale::safeHorizontalPaddingPx(this),
                            UiScale::safeBottomPx(this) + UiScale::dp(12));
  outer->setSpacing(0);

  auto *scroll = new QScrollArea(gate);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
  scroll->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
  BlopScroll::enableFingerScroll(scroll, BlopScroll::Axes::VerticalOnly);
  outer->addWidget(scroll, 1);

  auto *scrollHost = new QWidget();
  scrollHost->setStyleSheet(QStringLiteral("background: transparent;"));
  auto *hostLay = new QVBoxLayout(scrollHost);
  hostLay->setContentsMargins(0, UiScale::dp(8), 0, UiScale::dp(8));
  hostLay->addStretch(1);

  auto *card = new QFrame(scrollHost);
  card->setObjectName(QStringLiteral("AndroidLoginPaperCard"));
  card->setAttribute(Qt::WA_StyledBackground, true);
  const int cardW =
      qMin(UiScale::dp(360), UiScale::androidContentWidthPx(this));
  card->setMaximumWidth(cardW);
  card->setMinimumWidth(qMin(cardW, UiScale::dp(280)));
  const QString paperHex = BlopStyle::paperBg().name(QColor::HexRgb);
  const QString inkHex = BlopStyle::paperInk().name(QColor::HexRgb);
  const QString mutedHex = BlopStyle::paperInkMuted().name(QColor::HexRgb);
  card->setStyleSheet(QStringLiteral(
      "QFrame#AndroidLoginPaperCard {"
      "  background: %1; border: 1px solid rgba(20,24,40,0.10);"
      "  border-radius: 16px; }")
                          .arg(paperHex));

  auto *lay = new QVBoxLayout(card);
  lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()));
  lay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  auto *brand = new QLabel(QStringLiteral("Blop"), card);
  brand->setAlignment(Qt::AlignCenter);
  brand->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 32px; font-weight: 800; letter-spacing: 0.5px;"
      " background: transparent;")
                           .arg(inkHex));
  lay->addWidget(brand);

  auto *sub = new QLabel(QStringLiteral("Notizen & Lernen in einer App"), card);
  sub->setAlignment(Qt::AlignCenter);
  sub->setWordWrap(true);
  sub->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 15px; font-weight: 500; background: transparent;")
                         .arg(mutedHex));
  lay->addWidget(sub);

  lay->addSpacing(UiScale::dp(12));

  auto *modeRow = new QWidget(card);
  auto *modeLay = new QHBoxLayout(modeRow);
  modeLay->setContentsMargins(0, 0, 0, 0);
  modeLay->setSpacing(UiScale::dp(6));
  const QString segQss = BlopStyle::paperSegmentQss();
  m_androidNativeLoginModeLogin =
      new QPushButton(QStringLiteral("Anmelden"), modeRow);
  m_androidNativeLoginModeRegister =
      new QPushButton(QStringLiteral("Registrieren"), modeRow);
  for (QPushButton *b :
       {m_androidNativeLoginModeLogin, m_androidNativeLoginModeRegister}) {
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp()));
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    b->setStyleSheet(segQss);
    modeLay->addWidget(b);
  }
  m_androidNativeLoginModeLogin->setChecked(true);
  connect(m_androidNativeLoginModeLogin, &QPushButton::clicked, this, [this]() {
    m_androidNativeLoginRegisterMode = false;
    syncAndroidNativeLoginModeUi();
  });
  connect(m_androidNativeLoginModeRegister, &QPushButton::clicked, this,
          [this]() {
            m_androidNativeLoginRegisterMode = true;
            syncAndroidNativeLoginModeUi();
          });
  lay->addWidget(modeRow);

  auto makeField = [&](const QString &placeholder,
                       QLineEdit::EchoMode echo = QLineEdit::Normal) {
    auto *ed = new QLineEdit(card);
    ed->setPlaceholderText(placeholder);
    ed->setEchoMode(echo);
    ed->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp()));
    ed->setStyleSheet(BlopStyle::paperInputQss());
    return ed;
  };

  m_androidNativeLoginUser =
      makeField(QStringLiteral("Nutzername oder E-Mail"));
  lay->addWidget(m_androidNativeLoginUser);

  m_androidNativeLoginEmail = makeField(QStringLiteral("E-Mail"));
  m_androidNativeLoginEmail->hide();
  lay->addWidget(m_androidNativeLoginEmail);

  m_androidNativeLoginPassword =
      makeField(QStringLiteral("Passwort"), QLineEdit::Password);
  lay->addWidget(m_androidNativeLoginPassword);

  m_androidNativeLoginProgress = new QProgressBar(card);
  m_androidNativeLoginProgress->setRange(0, 0);
  m_androidNativeLoginProgress->setTextVisible(false);
  m_androidNativeLoginProgress->setFixedWidth(UiScale::dp(220));
  m_androidNativeLoginProgress->setFixedHeight(UiScale::dp(4));
  m_androidNativeLoginProgress->setStyleSheet(QStringLiteral(
      "QProgressBar { background: %1; border: none; border-radius: 2px; }"
      "QProgressBar::chunk { background: #5B9DFF; border-radius: 2px; }")
                                                    .arg(BlopStyle::paperChipBg()
                                                             .name(QColor::HexRgb)));
  m_androidNativeLoginProgress->hide();
  lay->addWidget(m_androidNativeLoginProgress, 0, Qt::AlignHCenter);

  m_androidNativeLoginStatus = new QLabel(card);
  m_androidNativeLoginStatus->setAlignment(Qt::AlignCenter);
  m_androidNativeLoginStatus->setWordWrap(true);
  m_androidNativeLoginStatus->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 14px; background: transparent; padding: 0 4px;")
                                                .arg(mutedHex));
  m_androidNativeLoginStatus->hide();
  lay->addWidget(m_androidNativeLoginStatus);

  m_androidNativeLoginSubmitBtn =
      new QPushButton(QStringLiteral("Anmelden"), card);
  m_androidNativeLoginSubmitBtn->setCursor(Qt::PointingHandCursor);
  m_androidNativeLoginSubmitBtn->setMinimumHeight(
      UiScale::dp(BlopStyle::touchTargetMinDp()));
  m_androidNativeLoginSubmitBtn->setSizePolicy(QSizePolicy::Expanding,
                                               QSizePolicy::Fixed);
  m_androidNativeLoginSubmitBtn->setStyleSheet(BlopStyle::paperPrimaryButtonQss());
  connect(m_androidNativeLoginSubmitBtn, &QPushButton::clicked, this,
          &MainWindow::requestPasswordAuth);
  connect(m_androidNativeLoginPassword, &QLineEdit::returnPressed, this,
          &MainWindow::requestPasswordAuth);
  lay->addWidget(m_androidNativeLoginSubmitBtn);

  m_androidNativeLoginForgotBtn =
      new QPushButton(QStringLiteral("Passwort vergessen?"), card);
  m_androidNativeLoginForgotBtn->setCursor(Qt::PointingHandCursor);
  m_androidNativeLoginForgotBtn->setFlat(true);
  m_androidNativeLoginForgotBtn->setStyleSheet(QStringLiteral(
      "QPushButton { background: transparent; color: %1; border: none;"
      "  font-size: 13px; font-weight: 500; padding: 6px; }"
      "QPushButton:pressed { color: #5B9DFF; }")
                                                  .arg(mutedHex));
  connect(m_androidNativeLoginForgotBtn, &QPushButton::clicked, this, [this]() {
    showAuthOverlay(QUrl(QStringLiteral("https://www.blop-study.com/login")));
  });
  lay->addWidget(m_androidNativeLoginForgotBtn, 0, Qt::AlignHCenter);

  auto *orLbl = new QLabel(QStringLiteral("oder"), card);
  orLbl->setAlignment(Qt::AlignCenter);
  orLbl->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; font-weight: 600; background: transparent;"
      " padding: 4px 0;")
                           .arg(mutedHex));
  lay->addWidget(orLbl);

  m_androidNativeLoginGoogleBtn =
      new QPushButton(QStringLiteral("Mit Google anmelden"), card);
  m_androidNativeLoginGoogleBtn->setCursor(Qt::PointingHandCursor);
  m_androidNativeLoginGoogleBtn->setMinimumHeight(
      UiScale::dp(BlopStyle::touchTargetMinDp()));
  m_androidNativeLoginGoogleBtn->setSizePolicy(QSizePolicy::Expanding,
                                               QSizePolicy::Fixed);
  m_androidNativeLoginGoogleBtn->setStyleSheet(
      BlopStyle::paperSecondaryButtonQss());
  connect(m_androidNativeLoginGoogleBtn, &QPushButton::clicked, this,
          [this]() { requestGoogleLogin(); });
  lay->addWidget(m_androidNativeLoginGoogleBtn);

  auto *hint = new QLabel(
      QStringLiteral("Melde dich an, um Notizen zu synchronisieren und "
                     "Lerninhalte zu nutzen."),
      card);
  hint->setAlignment(Qt::AlignCenter);
  hint->setWordWrap(true);
  hint->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 13px; background: transparent; padding: 0 4px;")
                          .arg(mutedHex));
  lay->addWidget(hint);

  m_androidNativeLoginCancelBtn =
      new QPushButton(QStringLiteral("Abbrechen"), card);
  m_androidNativeLoginCancelBtn->setCursor(Qt::PointingHandCursor);
  m_androidNativeLoginCancelBtn->setMinimumHeight(
      UiScale::dp(BlopStyle::touchTargetMinDp()));
  m_androidNativeLoginCancelBtn->setSizePolicy(QSizePolicy::Expanding,
                                               QSizePolicy::Fixed);
  m_androidNativeLoginCancelBtn->setStyleSheet(
      BlopStyle::paperSecondaryButtonQss());
  m_androidNativeLoginCancelBtn->hide();
  connect(m_androidNativeLoginCancelBtn, &QPushButton::clicked, this, [this]() {
    cancelGoogleLogin();
    m_passwordAuthInFlight = false;
    setAndroidNativeLoginBusy(false, QString());
  });
  lay->addWidget(m_androidNativeLoginCancelBtn);

  hostLay->addWidget(card, 0, Qt::AlignHCenter);
  hostLay->addStretch(1);
  scroll->setWidget(scrollHost);
  gate->hide();
  m_androidNativeLoginGate = gate;
  syncAndroidNativeLoginModeUi();
}

void MainWindow::syncAndroidNativeLoginModeUi() {
  if (m_androidNativeLoginModeLogin)
    m_androidNativeLoginModeLogin->setChecked(!m_androidNativeLoginRegisterMode);
  if (m_androidNativeLoginModeRegister)
    m_androidNativeLoginModeRegister->setChecked(
        m_androidNativeLoginRegisterMode);
  if (m_androidNativeLoginEmail)
    m_androidNativeLoginEmail->setVisible(m_androidNativeLoginRegisterMode);
  if (m_androidNativeLoginUser) {
    m_androidNativeLoginUser->setPlaceholderText(
        m_androidNativeLoginRegisterMode
            ? QStringLiteral("Nutzername")
            : QStringLiteral("Nutzername oder E-Mail"));
  }
  if (m_androidNativeLoginSubmitBtn) {
    m_androidNativeLoginSubmitBtn->setText(
        m_androidNativeLoginRegisterMode ? QStringLiteral("Konto erstellen")
                                         : QStringLiteral("Anmelden"));
  }
  if (m_androidNativeLoginForgotBtn)
    m_androidNativeLoginForgotBtn->setVisible(!m_androidNativeLoginRegisterMode);
}

void MainWindow::requestPasswordAuth() {
#ifdef Q_OS_ANDROID
  if (m_passwordAuthInFlight || m_googleLoginInFlight)
    return;
  ensureAndroidNativeLoginGate();
  const QString user =
      m_androidNativeLoginUser ? m_androidNativeLoginUser->text().trimmed()
                               : QString();
  const QString email =
      m_androidNativeLoginEmail ? m_androidNativeLoginEmail->text().trimmed()
                                : QString();
  const QString password =
      m_androidNativeLoginPassword ? m_androidNativeLoginPassword->text()
                                   : QString();
  if (user.isEmpty() || password.isEmpty()) {
    setAndroidNativeLoginBusy(
        false, QStringLiteral("Bitte Nutzername und Passwort eingeben."));
    return;
  }
  if (m_androidNativeLoginRegisterMode && email.isEmpty()) {
    setAndroidNativeLoginBusy(false,
                              QStringLiteral("Bitte eine E-Mail angeben."));
    return;
  }

  m_passwordAuthInFlight = true;
  setAndroidNativeLoginBusy(
      true, m_androidNativeLoginRegisterMode
                ? QStringLiteral("Konto wird erstellt…")
                : QStringLiteral("Anmeldung läuft…"));

  const QString endpoint =
      m_androidNativeLoginRegisterMode
          ? QStringLiteral("https://www.blop-study.com/api/auth/register")
          : QStringLiteral("https://www.blop-study.com/api/auth/login");
  QJsonObject body;
  body.insert(QStringLiteral("username"), user);
  body.insert(QStringLiteral("password"), password);
  if (m_androidNativeLoginRegisterMode)
    body.insert(QStringLiteral("email"), email);

  auto *nam = new QNetworkAccessManager(this);
  QNetworkRequest req{QUrl(endpoint)};
  req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                   QNetworkRequest::NoLessSafeRedirectPolicy);
  req.setTransferTimeout(25000);
  QNetworkReply *reply =
      nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
  connect(reply, &QNetworkReply::finished, this, [this, reply, nam]() {
    const QByteArray raw = replyBody(reply);
    const int status =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const auto netErr = reply->error();
    reply->deleteLater();
    nam->deleteLater();
    m_passwordAuthInFlight = false;

    if (netErr != QNetworkReply::NoError || status >= 400) {
      qWarning() << "Password auth failed status=" << status << "body=" << raw;
      QString msg = QStringLiteral("Anmeldung fehlgeschlagen. Bitte erneut versuchen.");
      const QJsonDocument errDoc = QJsonDocument::fromJson(raw);
      if (errDoc.isObject()) {
        const QString detail =
            errDoc.object().value(QStringLiteral("detail")).toString();
        if (!detail.isEmpty())
          msg = detail;
      }
      setAndroidNativeLoginBusy(false, msg);
      return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject()) {
      setAndroidNativeLoginBusy(
          false, QStringLiteral("Ungültige Server-Antwort."));
      return;
    }
    const QJsonObject obj = doc.object();
    const QString sessionId = obj.value(QStringLiteral("session_id")).toString();
    const QString username = obj.value(QStringLiteral("username")).toString();
    if (sessionId.isEmpty() || username.isEmpty()) {
      setAndroidNativeLoginBusy(
          false, QStringLiteral("Anmeldung ohne Session — bitte erneut."));
      return;
    }

    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    st.setValue(QStringLiteral("session_id"), sessionId);
    st.sync();
    setAndroidNativeLoginBusy(false, QString());
    setAndroidNativeLoginGateVisible(false);
    updateSidebarUser(username);
  });
#endif
}

void MainWindow::syncAndroidNativeLoginGateGeometry() {
  if (!m_androidNativeLoginGate || !m_centralContainer)
    return;
  m_androidNativeLoginGate->setGeometry(m_centralContainer->rect());
}

void MainWindow::setAndroidNativeLoginGateVisible(bool visible) {
  ensureAndroidNativeLoginGate();
  if (!m_androidNativeLoginGate)
    return;
  // Keep gate fill in sync with Light/Dark library desk.
  m_androidNativeLoginGate->setStyleSheet(QStringLiteral(
      "QWidget#AndroidNativeLoginGate { background-color: %1; }")
                                              .arg(libraryPageBackground().name(
                                                  QColor::HexRgb)));
  syncAndroidNativeLoginGateGeometry();
  m_androidNativeLoginGate->setVisible(visible);
  if (m_studyQQuickView && m_studyQQuickView->rootObject())
    m_studyQQuickView->rootObject()->setProperty("authLocked",
                                                 m_authNavigationLocked);
  if (visible) {
    m_androidNativeLoginGate->raise();
    if (!m_googleLoginInFlight && !m_passwordAuthInFlight)
      setAndroidNativeLoginBusy(false, QString());
  }
  if (m_phoneShell)
    m_phoneShell->setShellVisible(!visible && UiScale::isAndroidPhoneUi(this) &&
                                  !m_authNavigationLocked);
  if (m_fabNote && visible)
    m_fabNote->hide();
}

void MainWindow::setAndroidNativeLoginBusy(bool busy, const QString &status) {
  ensureAndroidNativeLoginGate();
  if (m_androidNativeLoginProgress)
    m_androidNativeLoginProgress->setVisible(busy);
  if (m_androidNativeLoginGoogleBtn)
    m_androidNativeLoginGoogleBtn->setEnabled(!busy);
  if (m_androidNativeLoginSubmitBtn)
    m_androidNativeLoginSubmitBtn->setEnabled(!busy);
  if (m_androidNativeLoginModeLogin)
    m_androidNativeLoginModeLogin->setEnabled(!busy);
  if (m_androidNativeLoginModeRegister)
    m_androidNativeLoginModeRegister->setEnabled(!busy);
  if (m_androidNativeLoginUser)
    m_androidNativeLoginUser->setEnabled(!busy);
  if (m_androidNativeLoginEmail)
    m_androidNativeLoginEmail->setEnabled(!busy);
  if (m_androidNativeLoginPassword)
    m_androidNativeLoginPassword->setEnabled(!busy);
  if (m_androidNativeLoginForgotBtn)
    m_androidNativeLoginForgotBtn->setEnabled(!busy);
  if (m_androidNativeLoginCancelBtn)
    m_androidNativeLoginCancelBtn->setVisible(busy);
  if (m_androidNativeLoginStatus) {
    m_androidNativeLoginStatus->setText(status);
    m_androidNativeLoginStatus->setVisible(!status.isEmpty());
  }
  if (m_androidNativeLoginGate && m_androidNativeLoginGate->isVisible())
    m_androidNativeLoginGate->raise();
}

void MainWindow::ensureAndroidStudyBootOverlay() {
  if (m_androidStudyBootOverlay || !m_centralContainer)
    return;

  auto *overlay = new QWidget(m_centralContainer);
  overlay->setObjectName(QStringLiteral("AndroidStudyBootOverlay"));
  overlay->setAttribute(Qt::WA_StyledBackground, true);
  overlay->setStyleSheet(
      QStringLiteral("QWidget#AndroidStudyBootOverlay { background-color: %1; }")
          .arg(BlopTheme::surfaceBackground().name(QColor::HexRgb)));

  auto *lay = new QVBoxLayout(overlay);
  lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()));
  lay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));
  lay->setAlignment(Qt::AlignCenter);

  auto *lbl = new QLabel(tr("Lade Anmeldung..."), overlay);
  lbl->setAlignment(Qt::AlignCenter);
  lbl->setWordWrap(true);
  lbl->setStyleSheet(BlopTheme::themed(QStringLiteral(
      "color: %1; font-size: 15px; font-weight: 600; background: transparent;")
                           .arg(BlopTheme::textPrimary().name())));
  lay->addWidget(lbl);

  auto *progress = new QProgressBar(overlay);
  progress->setRange(0, 0);
  progress->setFixedWidth(UiScale::dp(220));
  progress->setTextVisible(false);
  lay->addWidget(progress, 0, Qt::AlignHCenter);

  m_androidStudyBootRetryBtn = new QPushButton(tr("Erneut versuchen"), overlay);
  m_androidStudyBootRetryBtn->setStyleSheet(BlopTheme::primaryButtonQss());
  m_androidStudyBootRetryBtn->setFixedHeight(UiScale::dp(42));
  m_androidStudyBootRetryBtn->setMinimumWidth(UiScale::dp(180));
  m_androidStudyBootRetryBtn->hide();
  lay->addWidget(m_androidStudyBootRetryBtn, 0, Qt::AlignHCenter);

  connect(m_androidStudyBootRetryBtn, &QPushButton::clicked, this, [this]() {
    qInfo() << "MainWindow: study boot overlay retry tapped";
    if (m_androidStudyBootRetryBtn)
      m_androidStudyBootRetryBtn->hide();
    if (m_androidStudyBootRetryTimer)
      m_androidStudyBootRetryTimer->start();
    if (m_studyQQuickView && m_studyQQuickView->rootObject()) {
      QObject *root = m_studyQQuickView->rootObject();
      QMetaObject::invokeMethod(
          root, "scheduleStudyWebViewRecreate", Qt::QueuedConnection,
          Q_ARG(QVariant, QVariant(QStringLiteral("userRetryCpp"))));
    }
  });

  m_androidStudyBootRetryTimer = new QTimer(overlay);
  m_androidStudyBootRetryTimer->setSingleShot(true);
  m_androidStudyBootRetryTimer->setInterval(6000);
  connect(m_androidStudyBootRetryTimer, &QTimer::timeout, this,
          &MainWindow::showAndroidStudyBootRetry);

  overlay->hide();
  m_androidStudyBootOverlay = overlay;
}

void MainWindow::syncAndroidStudyBootOverlayGeometry() {
  if (!m_androidStudyBootOverlay || !m_mainContentStack || !m_centralContainer)
    return;
  const QPoint topLeft =
      m_mainContentStack->mapTo(m_centralContainer, QPoint(0, 0));
  m_androidStudyBootOverlay->setGeometry(
      QRect(topLeft, m_mainContentStack->size()));
}

void MainWindow::setAndroidStudyBootOverlayVisible(bool visible) {
  // v3.18.13: The C++ boot overlay is disabled. The QML startupLoadingOverlay
  // (AndroidWebView.qml) already provides a spinner + retry button and does
  // not block touch events. The C++ overlay was covering the QML layer and
  // preventing interaction even after the WebView had loaded.
  Q_UNUSED(visible)
}

void MainWindow::completeAndroidStudyTabEntry() {
  if (!m_studyWindowContainer || !m_studyVBoxLayout)
    return;
  m_studyWindowContainer->setAttribute(Qt::WA_TransparentForMouseEvents, false);
  m_studyWindowContainer->setEnabled(true);
  if (m_studyQQuickView && m_studyQQuickView->rootObject()) {
    qInfo() << "MainWindow: BlopStudy setProperty tabActive=true";
    QObject *root = m_studyQQuickView->rootObject();
    root->setProperty("tabActive", true);
    if (!m_googleLoginInFlight)
      root->setProperty("oauthPending", false);
  }
  if (m_studyVBoxLayout->indexOf(m_studyWindowContainer) < 0)
    m_studyVBoxLayout->addWidget(m_studyWindowContainer);
  if (m_studyQQuickView && m_studyQQuickView->rootObject()) {
    QObject *root = m_studyQQuickView->rootObject();
    qInfo() << "MainWindow: BlopStudy tab enter — ensureStudyLoaded()";
    if (m_pendingAndroidWebKind == 0)
      QMetaObject::invokeMethod(root, "ensureStudyLoaded");
    if (m_authNavigationLocked) {
      QMetaObject::invokeMethod(
          root, "requestSurfaceActivation", Qt::QueuedConnection,
          Q_ARG(QVariant, QVariant(QStringLiteral("modeChanged"))));
    }
  }
  if (m_pendingAndroidWebKind == 0)
    invokeAndroidWebDestination(0);
  if (m_authNavigationLocked)
    setAndroidStudyBootOverlayVisible(true);
  else
    setAndroidStudyBootOverlayVisible(false);
  QTimer::singleShot(0, this, [this]() {
    if (!m_mainContentStack || m_mainContentStack->currentIndex() != 1)
      return;
    if (!m_studyWindowContainer || !m_studyVBoxLayout)
      return;
    syncAndroidHeaderGeometry(this);
    if (m_androidHeader)
      m_androidHeader->raise();
    if (m_androidStudyBootOverlay && m_androidStudyBootOverlay->isVisible())
      m_androidStudyBootOverlay->raise();
  });
}

#endif

void MainWindow::prepareStudySurfaceBoot() {
#ifdef Q_OS_ANDROID
  suppressAndroidAccessibilityForSurface();
#endif
}

void MainWindow::notifyStudySurfacePhaseActive() {
#ifdef Q_OS_ANDROID
  suppressAndroidAccessibilityForSurface();
  qInfo() << "MainWindow: notifyStudySurfacePhaseActive pending="
          << m_pendingStudyStackSwitch;
  if (!m_pendingStudyStackSwitch)
    return;
  if (!m_mainContentStack)
    return;
  if (m_modeSelector && m_modeSelector->currentIndex() <= 0) {
    m_pendingStudyStackSwitch = false;
    return;
  }
  m_pendingStudyStackSwitch = false;
  m_mainContentStack->setCurrentIndex(1);
  completeAndroidStudyTabEntry();
#endif
}

void MainWindow::notifyStudyFirstLoadDone() {
#ifdef Q_OS_ANDROID
  qInfo() << "MainWindow: notifyStudyFirstLoadDone";
  setAndroidStudyBootOverlayVisible(false);

  // Restore saved session into the WebView localStorage so the user stays
  // logged in after a tab switch or app restart. The Study page will already
  // be on the login screen at this point; injecting session_id + username
  // triggers the SPA to navigate away from /login automatically.
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString sessionId = st.value(QStringLiteral("session_id")).toString();
  const QString username  = st.value(QStringLiteral("username")).toString();
  if (!sessionId.isEmpty() && !isPlaceholderStudyUser(username)) {
    qInfo() << "MainWindow: restoring session into Study WebView for user" << username;
    const QString js = QString(
        "localStorage.setItem('session_id', '%1');"
        "localStorage.setItem('username', '%2');"
        "if (window.location.pathname === '/login' || window.location.pathname === '/register') {"
        "  window.location.href = '/'; }")
        .arg(sessionId, username);
    emit injectToken(js);
  }
#endif
}

QString MainWindow::savedStudySessionParam() const {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString username = st.value(QStringLiteral("username")).toString();
  const QString sessionId = st.value(QStringLiteral("session_id")).toString();
  if (isPlaceholderStudyUser(username) || sessionId.trimmed().isEmpty())
    return QString();
  const QString usrEnc = QString::fromUtf8(QUrl::toPercentEncoding(username));
  const QString sidEnc = QString::fromUtf8(QUrl::toPercentEncoding(sessionId));
  return QStringLiteral("&blop_usr=%1&blop_sid=%2").arg(usrEnc, sidEnc);
}

void MainWindow::applyBrandMark() {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString custom =
      st.value(QStringLiteral("ui/brandMarkPath")).toString().trimmed();
  QPixmap src;
  bool customOk = false;
  if (!custom.isEmpty() && QFile::exists(custom)) {
    customOk = src.load(custom);
    if (!customOk)
      src = QPixmap();
  }
  if (src.isNull())
    src = QPixmap(QStringLiteral(":/assets/logo.jpg"));

  m_brandIsBanner = customOk && src.width() > src.height() * 2;

  auto paintBox = [](const QPixmap &image, const QSize &box, bool cover) {
    QPixmap out(box);
    out.fill(Qt::transparent);
    if (image.isNull() || box.isEmpty())
      return out;
    const QPixmap scaled =
        image.scaled(box, cover ? Qt::KeepAspectRatioByExpanding
                                : Qt::KeepAspectRatio,
                     Qt::SmoothTransformation);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const qreal radius = qMin(box.width(), box.height()) * 0.28;
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, box.width(), box.height()), radius,
                        radius);
    p.setClipPath(clip);
    p.drawPixmap((box.width() - scaled.width()) / 2,
                 (box.height() - scaled.height()) / 2, scaled);
    return out;
  };

  const int side = UiScale::dp(26);
  if (m_titleBrandMark) {
    m_titleBrandMark->setText(QString());
    if (src.isNull()) {
      m_brandIsBanner = false;
      m_titleBrandMark->setPixmap(QPixmap());
      m_titleBrandMark->setText(QStringLiteral("B"));
      m_titleBrandMark->setFixedSize(side, side);
      m_titleBrandMark->setStyleSheet(QStringLiteral(
          "QLabel#TitleBarBrandMark {"
          "  background: #5B9DFF; color: #FFFFFF; border-radius: 8px;"
          "  font-size: 14px; font-weight: 800;"
          "}"));
    } else if (m_brandIsBanner) {
      const int h = side;
      const int w = qBound(h * 2,
                           int(qreal(h) * src.width() / qMax(1, src.height())),
                           UiScale::dp(200));
      m_titleBrandMark->setPixmap(paintBox(src, QSize(w, h), false));
      m_titleBrandMark->setFixedSize(w, h);
      m_titleBrandMark->setStyleSheet(QStringLiteral(
          "QLabel#TitleBarBrandMark { background: transparent; border: none; }"));
    } else {
      m_titleBrandMark->setPixmap(paintBox(src, QSize(side, side), true));
      m_titleBrandMark->setFixedSize(side, side);
      m_titleBrandMark->setStyleSheet(QStringLiteral(
          "QLabel#TitleBarBrandMark { background: transparent; border: none; }"));
    }
  }
  if (m_sidebarBrandMark) {
    const int s = UiScale::dp(28);
    m_sidebarBrandMark->setFixedSize(s, s);
    if (src.isNull()) {
      m_sidebarBrandMark->setPixmap(QPixmap());
      m_sidebarBrandMark->setText(QStringLiteral("B"));
      m_sidebarBrandMark->setStyleSheet(BlopTheme::themed(
          "background-color: rgba(124,92,252,0.35); border-radius: 8px; "
          "color: white; font-weight: 700; font-size: 12px;"));
    } else {
      m_sidebarBrandMark->setText(QString());
      m_sidebarBrandMark->setPixmap(paintBox(src, QSize(s, s), true));
      m_sidebarBrandMark->setStyleSheet(
          QStringLiteral("background: transparent; border: none;"));
    }
  }
  if (m_lblBrand && m_brandIsBanner)
    m_lblBrand->hide();
  if (m_libraryIconRail)
    m_libraryIconRail->setBrandPixmap(src);
}

void MainWindow::showAndroidStudyBootRetry() {
#ifdef Q_OS_ANDROID
  if (!m_androidStudyBootOverlay || !m_androidStudyBootOverlay->isVisible())
    return;
  qInfo() << "MainWindow: study boot overlay retry button armed";
  if (m_androidStudyBootRetryBtn)
    m_androidStudyBootRetryBtn->show();
#endif
}

void MainWindow::setupTitleBar() {
  m_titleBarWidget = new QWidget(this);
  m_titleBarWidget->setObjectName(QStringLiteral("TitleBar"));
  m_titleBarWidget->setFixedHeight(UiScale::dp(44));
  m_titleBarWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_titleBarWidget->setAttribute(Qt::WA_StyledBackground, true);
  m_titleBarWidget->setAutoFillBackground(true);
  // Match window fill exactly — no light top fringe / separator mismatch.
#ifdef Q_OS_ANDROID
  const QColor initialTitleBg = BlopTheme::surfaceBackground();
#else
  // Desktop shell: title bar is part of the continuous dark L-frame.
  const QColor initialTitleBg = BlopShell::frameColor();
#endif
  m_titleBarWidget->setStyleSheet(QStringLiteral(
      "QWidget#TitleBar { background: %1; border: none; }")
                                      .arg(initialTitleBg.name(
                                          QColor::HexRgb)));

  QHBoxLayout *mainLayout = new QHBoxLayout(m_titleBarWidget);
  // Clear the frameless resize border so the hamburger is not a window edge.
  mainLayout->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()), 0, 0, 0);
  mainLayout->setSpacing(UiScale::dp(BlopStyle::controlGapDp()));

  // Layout placeholder — the real toggle is a MainWindow overlay (see below).
  // Title bar lives inside centralWidget; the sidebar is a MainWindow sibling
  // raised above it, so an in-layout button can sit *under* the rail and only
  // its protruding rim receives clicks.
  auto *togglePad = new QWidget(m_titleBarWidget);
  togglePad->setObjectName(QStringLiteral("TitleBarSidebarTogglePad"));
  togglePad->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  togglePad->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  mainLayout->addWidget(togglePad, 0, Qt::AlignVCenter);
  mainLayout->addSpacing(6);

  // ── Sidebar expand overlay (always above sidebar / central chrome) ───────
  btnEditorMenu = new ModernButton(this);
  btnEditorMenu->setObjectName(QStringLiteral("TitleBarSidebarToggle"));
  btnEditorMenu->setProperty("blopTitleInteractive", true);
  btnEditorMenu->setProperty("blopChromeButton", true);
  btnEditorMenu->setHoverScaleEnabled(false);
  btnEditorMenu->setAttribute(Qt::WA_Hover, true);
  btnEditorMenu->setMouseTracking(true);
  btnEditorMenu->setFixedSize(UiScale::dp(BlopStyle::touchTargetMinDp()),
                               UiScale::dp(BlopStyle::touchTargetMinDp()));
  btnEditorMenu->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  btnEditorMenu->setToolTip(QStringLiteral("Seitenleiste aufklappen"));
  btnEditorMenu->setCursor(Qt::PointingHandCursor);
  btnEditorMenu->setFocusPolicy(Qt::StrongFocus);
  btnEditorMenu->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(btnEditorMenu, &QAbstractButton::clicked, this,
          &MainWindow::onToggleSidebar);
  btnEditorMenu->installEventFilter(this);
  btnEditorMenu->hide();
  refreshSidebarToggleButton();

  // ── Blop logo (or a user logo / banner from Einstellungen) ────────────────
  m_titleBrandMark = new QLabel(m_titleBarWidget);
  m_titleBrandMark->setObjectName(QStringLiteral("TitleBarBrandMark"));
  m_titleBrandMark->setAlignment(Qt::AlignCenter);
  m_titleBrandMark->setScaledContents(false);
  mainLayout->addWidget(m_titleBrandMark);
  applyBrandMark();
  mainLayout->addSpacing(4);

  m_lblBrand = new QLabel("Blop", m_titleBarWidget);
  m_lblBrand->setObjectName(QStringLiteral("TitleBarBrand"));
  m_lblBrand->setStyleSheet(
      QStringLiteral(
          "color: %1; font-size: 17px; font-weight: 800;"
          "letter-spacing: 0.4px; background: transparent; border: none;")
          .arg(BlopTheme::textPrimary().name(QColor::HexRgb)));
  mainLayout->addWidget(m_lblBrand);

  // ── Separator ─────────────────────────────────────────────────────────────
  m_titleBarSep = new QFrame(m_titleBarWidget);
  m_titleBarSep->setObjectName(QStringLiteral("TitleBarSep"));
  m_titleBarSep->setFrameShape(QFrame::VLine);
  m_titleBarSep->setFixedSize(1, 16);
  m_titleBarSep->setStyleSheet(
      QStringLiteral("background: %1; border: none;")
          .arg(BlopTheme::borderSubtle().name(QColor::HexArgb)));
  mainLayout->addSpacing(12);
  mainLayout->addWidget(m_titleBarSep);
  mainLayout->addSpacing(12);

  // ── Top Navigation Container ───────────────────────────────────────────────
  m_topNavControls = new QWidget(m_titleBarWidget);
  m_topNavControls->setStyleSheet("background: transparent; border: none;");
  QHBoxLayout *navLayout = new QHBoxLayout(m_topNavControls);
  navLayout->setContentsMargins(0, 0, 0, 0);
  navLayout->setSpacing(8);

  // ── Mode Selector (Breadcrumb) ─────────────────────────────────────────────
  m_modeSelector = new QComboBox(m_topNavControls);
  m_modeSelector->setFixedSize(0, 0);
  m_modeSelector->setMaximumSize(0, 0);
  connect(m_modeSelector, &QComboBox::currentIndexChanged,
          this, &MainWindow::onModeChanged);
  rebuildModeSelectorItems();

  QPushButton *btnMode = new QPushButton(
      m_modeSelector->itemText(m_modeSelector->currentIndex()) + QStringLiteral("  \u25be"),
      m_topNavControls);
  btnMode->setFixedHeight(34);
  btnMode->setCursor(Qt::PointingHandCursor);
  btnMode->setStyleSheet(BlopTheme::themed(
      "QPushButton {"
      "  background: rgba(255,255,255,0.05);"
      "  border: 1px solid rgba(120,130,160,0.16);"
      "  border-radius: 11px;"
      "  color: rgba(220,216,255,0.92);"
      "  font-size: 12px; font-weight: 650;"
      "  padding: 0 14px;"
      "}"
      "QPushButton:hover {"
      "  background: rgba(91,157,255,0.16);"
      "  border-color: rgba(91,157,255,0.40);"
      "  color: #FFFFFF;"
      "}"));
  connect(m_modeSelector, &QComboBox::currentIndexChanged,
          [btnMode, this](int idx) {
            btnMode->setText(m_modeSelector->itemText(idx) + QStringLiteral("  \u25be"));
          });
  m_btnMode = btnMode;
  // QComboBox stays hidden; Qt may refuse showPopup() when visible==false — use QMenu instead.
  m_modeSelector->hide();
  connect(btnMode, &QPushButton::clicked, this, &MainWindow::openModeMenuAtButton);
  navLayout->addWidget(btnMode);

  m_btnAddWebBookmark = new QPushButton(QStringLiteral("+"), m_topNavControls);
  m_btnAddWebBookmark->setFixedSize(32, 32);
  m_btnAddWebBookmark->setCursor(Qt::PointingHandCursor);
  m_btnAddWebBookmark->setToolTip(tr("Webseite hinzufügen"));
  m_btnAddWebBookmark->setStyleSheet(BlopTheme::themed(
      "QPushButton {"
      "  background: rgba(255,255,255,0.06);"
      "  border: none;"
      "  border-radius: 8px;"
      "  color: rgba(200,196,255,0.95);"
      "  font-size: 18px; font-weight: 600;"
      "}"
      "QPushButton:hover {"
      "  background: rgba(91,157,255,0.22);"
      "}"));
  connect(m_btnAddWebBookmark, &QPushButton::clicked, this,
          &MainWindow::showAddWebBookmarkDialog);
  navLayout->addWidget(m_btnAddWebBookmark);
  m_btnAddWebBookmark->hide();
  navLayout->addSpacing(8);

  auto *editorBack = new QPushButton(QStringLiteral("← Zurück"), m_topNavControls);
  editorBack->setObjectName(QStringLiteral("TitleBarEditorBack"));
  editorBack->setCursor(Qt::PointingHandCursor);
  editorBack->setFocusPolicy(Qt::NoFocus);
  editorBack->setFixedHeight(UiScale::dp(28));
  editorBack->hide();
  connect(editorBack, &QPushButton::clicked, this, &MainWindow::onBackToOverview);
  navLayout->addWidget(editorBack, 0, Qt::AlignVCenter);

  // ── TABS ──────────────────────────────────────────────────────────────────
  // Floating squircle document tabs, Drawboard-inspired.
  m_documentTabBar = new DocumentTabBar(m_topNavControls);
  m_documentTabBar->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
  m_documentTabBar->setReadingMarkMode(true);
  m_documentTabBar->setNoteChromeMode(true);
  m_documentTabBar->setMinimumWidth(UiScale::dp(120));
#endif
  connect(m_documentTabBar, &DocumentTabBar::currentChanged, this,
          [this](int index) {
            if (!m_editorTabs || index < 0)
              return;
            if (index != m_editorTabs->currentIndex())
              m_editorTabs->setCurrentIndex(index);
            QWidget *w = m_editorTabs->widget(index);
            if (editorTabIsWorkspace(w))
              switchToWorkspaceChrome();
            else if (qobject_cast<StrukturNoteEditor *>(w)) {
              switchToStrukturChrome();
              if (auto *se = qobject_cast<StrukturNoteEditor *>(w))
                se->refreshAllEmbeds();
            } else
              switchToEditorChrome();
          });
  connect(m_documentTabBar, &DocumentTabBar::tabCloseRequested, this,
          [this](int index) { closeEditorTabAt(index); });
  connect(m_documentTabBar, &DocumentTabBar::homeClicked, this,
          &MainWindow::onBackToOverview);
  connect(m_documentTabBar, &DocumentTabBar::tabTitleEdited, this,
          [this](int index, const QString &title) {
            if (!m_editorTabs || index < 0 || index >= m_editorTabs->count())
              return;
            QWidget *w = m_editorTabs->widget(index);
            if (!w)
              return;
            const QString path = w->property("filePath").toString();
            if (path.isEmpty())
              return;
            const QFileInfo fi(path);
            QString safe;
            for (QChar c : title.trimmed()) {
              if (QStringLiteral("\\/:*?\"<>|").contains(c))
                continue;
              safe += c;
            }
            safe = safe.trimmed();
            if (safe.isEmpty() || safe == fi.completeBaseName()) {
              m_documentTabBar->setTabTitle(index, fi.completeBaseName());
              return;
            }
            const QString next =
                fi.dir().filePath(safe + QLatin1Char('.') + fi.suffix());
            if (QFileInfo::exists(next) ||
                !QFile::rename(fi.absoluteFilePath(), next)) {
              m_documentTabBar->setTabTitle(index, fi.completeBaseName());
              return;
            }
            w->setProperty("filePath", QFileInfo(next).absoluteFilePath());
            m_documentTabBar->setTabTitle(index, safe);
          });

  // "+ Tab" Button — sits immediately beside the document tabs.
  m_btnNewTab = new QPushButton(m_topNavControls);
  m_btnNewTab->setObjectName(QStringLiteral("TitleBarNewTab"));
  m_btnNewTab->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  m_btnNewTab->setCursor(Qt::PointingHandCursor);
  m_btnNewTab->setToolTip(QStringLiteral("Neue Notiz"));
  m_btnNewTab->setIcon(
      createModernIcon(QStringLiteral("add"), BlopTheme::textSecondary()));
  m_btnNewTab->setIconSize(QSize(14, 14));
  m_btnNewTab->setStyleSheet(BlopTheme::themed(
      "QPushButton {"
      "  background: transparent;"
      "  border: none;"
      "  border-radius: 6px;"
      "}"
      "QPushButton:hover {"
      "  background: rgba(91,157,255,0.18);"
      "}"));
  connect(m_btnNewTab, &QPushButton::clicked, this, &MainWindow::onNewPage);

  navLayout->addWidget(m_documentTabBar, /*stretch=*/0);
  navLayout->addWidget(m_btnNewTab);
  m_btnNewTab->hide();
  navLayout->addSpacing(10);
  // Push theme/overflow chrome to the right; + stays next to tabs.
  navLayout->addStretch(1);

  // Title-bar search retired — library search lives in the notes header.
  m_titleSearchBar = new QLineEdit(m_topNavControls);
  m_titleSearchBar->setObjectName(QStringLiteral("TitleSearchBarLegacy"));
  m_titleSearchBar->hide();
  // Keep an invisible instance so existing pointers stay valid; not in layout.

  // Tags & Seiten-Optionen nur noch über Notiz-Menü (⋯) → „Optionen & Tags…“
  // Höhe = ROW_HEIGHT_ITEM (wie Sidebar-Nav-Zeilen „Alle / Blop Notizen / …“).
  const int kTitleBarNavH = UiScale::dp(BlopStyle::touchTargetMinDp());

#ifndef Q_OS_ANDROID
  m_btnTitleBarBell = new ModernButton(m_topNavControls);
  m_btnTitleBarBell->setIcon(
      createModernIcon(QStringLiteral("bell"), BlopTheme::textSecondary()));
  m_btnTitleBarBell->setText(QString());
  m_btnTitleBarBell->setToolButtonStyle(Qt::ToolButtonIconOnly);
  m_btnTitleBarBell->setFixedSize(kTitleBarNavH, kTitleBarNavH);
  m_btnTitleBarBell->setIconSize(QSize(kTitleBarNavH - 6, kTitleBarNavH - 6));
  m_btnTitleBarBell->setToolTip(QStringLiteral("Benachrichtigungen"));
  m_btnTitleBarBell->setCursor(Qt::PointingHandCursor);
  m_btnTitleBarBell->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(m_btnTitleBarBell, &QAbstractButton::clicked, this, [this]() {
    BlopDialogs::notify(this, QStringLiteral("Benachrichtigungen"),
                        QStringLiteral(
                            "Keine neuen Benachrichtigungen. "
                            "Cloud-Sync und Updates erscheinen hier später."));
  });
  m_btnTitleBarBell->hide();
  navLayout->addWidget(m_btnTitleBarBell);
  navLayout->addSpacing(4);
#endif

  m_btnEditorThemeToggle = new ModernButton(m_topNavControls);
  m_btnEditorThemeToggle->setText(QString());
  m_btnEditorThemeToggle->setToolButtonStyle(Qt::ToolButtonIconOnly);
  m_btnEditorThemeToggle->setFixedSize(kTitleBarNavH, kTitleBarNavH);
  m_btnEditorThemeToggle->setIconSize(
      QSize(kTitleBarNavH - 4, kTitleBarNavH - 4));
  m_btnEditorThemeToggle->setToolTip(QStringLiteral("Hell / Dunkel"));
  m_btnEditorThemeToggle->setCursor(Qt::PointingHandCursor);
  m_btnEditorThemeToggle->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(m_btnEditorThemeToggle, &QAbstractButton::clicked, this, [this]() {
    NoteChrome::toggleMode();
    applyThemeRefresh();
  });
  m_btnEditorThemeToggle->hide();
  navLayout->addWidget(m_btnEditorThemeToggle);
  navLayout->addSpacing(2);

  m_btnEditorNoteOverflow = new ModernButton(m_topNavControls);
  m_btnEditorNoteOverflow->setIcon(
      createModernIcon(QStringLiteral("more_pill"), BlopTheme::textSecondary()));
  m_btnEditorNoteOverflow->setText(QString());
  m_btnEditorNoteOverflow->setToolButtonStyle(Qt::ToolButtonIconOnly);
  m_btnEditorNoteOverflow->setFixedSize(kTitleBarNavH, kTitleBarNavH);
  m_btnEditorNoteOverflow->setIconSize(
      QSize(kTitleBarNavH - 4, kTitleBarNavH - 4));
  m_btnEditorNoteOverflow->setToolTip(QStringLiteral("Notiz-Menü"));
  m_btnEditorNoteOverflow->setCursor(Qt::PointingHandCursor);
  m_btnEditorNoteOverflow->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(m_btnEditorNoteOverflow, &QAbstractButton::clicked, this,
          &MainWindow::onEditorNoteOverflowMenu);
  m_btnEditorNoteOverflow->hide();
  navLayout->addWidget(m_btnEditorNoteOverflow);
  navLayout->addSpacing(4);

#ifndef Q_OS_ANDROID
  m_btnTitleBarPageManager = new ModernButton(m_topNavControls);
  m_btnTitleBarPageManager->setToolTip(QStringLiteral("Seitenmanager"));
  m_btnTitleBarPageManager->setToolButtonStyle(Qt::ToolButtonIconOnly);
  m_btnTitleBarPageManager->setIcon(createModernIcon(
      QStringLiteral("pages_pill"), BlopTheme::textSecondary()));
  {
    const int pmW = qRound(kTitleBarNavH * 1.72);
    m_btnTitleBarPageManager->setFixedSize(pmW, kTitleBarNavH);
    m_btnTitleBarPageManager->setIconSize(QSize(pmW - 8, kTitleBarNavH - 4));
  }
  m_btnTitleBarPageManager->setHoverScaleEnabled(false);
  m_btnTitleBarPageManager->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(m_btnTitleBarPageManager, &QAbstractButton::clicked, this,
          &MainWindow::onTogglePageManager);
  m_btnTitleBarPageManager->hide();
  navLayout->addWidget(m_btnTitleBarPageManager);
  navLayout->addSpacing(4);
#endif

  navLayout->addWidget(m_modeSelector); // hidden 0×0 — am Ende, kein Layout-Zwang

  // === INJECT TOP NAV CONTAINER ===
  mainLayout->addWidget(m_topNavControls, 1); // Expand to fill middle space
  mainLayout->addSpacing(16); // Gap before window controls

#ifndef Q_OS_ANDROID
  // Mini focus timer: visible only while a phase runs and the dashboard is
  // not on screen; clicking the time jumps back to the dashboard.
  m_focusChip = new FocusTimerChip(m_titleBarWidget);
  connect(m_focusChip, &FocusTimerChip::openDashboardRequested, this, [this]() {
    if (m_settingsShellActive)
      closeSettingsShell();
    switchToApp(false);
    if (m_libraryIconRail)
      m_libraryIconRail->setActiveId(QStringLiteral("home"));
  });
  mainLayout->addWidget(m_focusChip, 0, Qt::AlignVCenter);
  mainLayout->addSpacing(UiScale::dp(6));
  // Blop Studio Capsule — segmented min / max / close (Windows order, iOS hovers).
  m_winControls = new BlopWindowControls(m_titleBarWidget);
  m_winControls->setProperty("blopTitleInteractive", true);
  connect(m_winControls, &BlopWindowControls::minimizeRequested, this,
          &MainWindow::onWinMinimize);
  connect(m_winControls, &BlopWindowControls::maximizeRequested, this,
          &MainWindow::onWinMaximize);
  connect(m_winControls, &BlopWindowControls::closeRequested, this,
          &MainWindow::onWinClose);
  mainLayout->addWidget(m_winControls, 0, Qt::AlignVCenter);
  mainLayout->addSpacing(UiScale::dp(8));
#endif

  // Drag / double-click maximize: empty title areas (incl. stretch spacer).
  m_titleBarWidget->installEventFilter(this);
  if (m_topNavControls)
    m_topNavControls->installEventFilter(this);
}


// Window Dragging Implementation
bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
#ifndef Q_OS_ANDROID
  if (obj == m_lblZoomHud && event->type() == QEvent::MouseButtonRelease) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      if (auto *view = currentNoteView())
        view->setZoomFactor(1.0);
      else if (CanvasView *cv = getCurrentCanvas()) {
        const qreal s = cv->transform().m11();
        if (s > 1e-6)
          cv->scale(1.0 / s, 1.0 / s);
      }
      updateNoteBottomChrome();
      return true;
    }
  }
  if (obj == m_sidebarSearch &&
      (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
    // no-op (shortcut chip removed)
  }
  // Sidebar expand: if the rail/title steals the click over the chevron rect,
  // toggle manually. Direct hits on the button itself use normal clicked().
  if (btnEditorMenu && btnEditorMenu->isVisible() &&
      (event->type() == QEvent::MouseButtonPress ||
       event->type() == QEvent::MouseButtonRelease ||
       event->type() == QEvent::MouseButtonDblClick)) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      const QPoint g = me->globalPosition().toPoint();
      const QRect r(btnEditorMenu->mapToGlobal(QPoint(0, 0)),
                    btnEditorMenu->size());
      if (r.contains(g)) {
        const bool onButton = (obj == btnEditorMenu);
        const bool covering =
            obj == m_titleBarWidget || obj == m_sidebarContainer ||
            obj == m_libraryIconRail ||
            (m_libraryIconRail &&
             m_libraryIconRail->isAncestorOf(qobject_cast<QWidget *>(obj)));
        if (onButton)
          return false; // normal QAbstractButton path
        if (covering) {
          if (event->type() == QEvent::MouseButtonRelease ||
              event->type() == QEvent::MouseButtonDblClick)
            onToggleSidebar();
          return true;
        }
      }
    }
  }
  // Cross-platform title-bar drag / double-click maximize (also covers
  // Linux and acts as a fallback when Win32 HTTEST is unavailable).
  auto startTitleDragIfEmpty = [this](QWidget *origin, const QPoint &localPos) -> bool {
    if (!m_titleBarWidget || !windowHandle())
      return false;
    QWidget *hit = origin->childAt(localPos);
    // Walk interactive check — same rules as WM_NCHITTEST.
    auto interactive = [](QWidget *w, QWidget *titleBar) {
      for (QWidget *cur = w; cur && cur != titleBar;
           cur = cur->parentWidget()) {
        if (qobject_cast<QAbstractButton *>(cur) ||
            qobject_cast<QLineEdit *>(cur) ||
            qobject_cast<QComboBox *>(cur) ||
            qobject_cast<QAbstractSlider *>(cur) ||
            qobject_cast<QTabBar *>(cur))
          return true;
        if (cur->metaObject() &&
            QByteArray(cur->metaObject()->className())
                    .indexOf("DocumentTabBar") >= 0)
          return true;
        if (cur->property("blopTitleInteractive").toBool())
          return true;
      }
      return false;
    };
    if (interactive(hit, m_titleBarWidget))
      return false;
    return windowHandle()->startSystemMove();
  };

  if (m_titleBarWidget &&
      (obj == m_titleBarWidget || obj == m_topNavControls)) {
    if (event->type() == QEvent::MouseButtonDblClick) {
      auto *me = static_cast<QMouseEvent *>(event);
      if (me->button() == Qt::LeftButton) {
        onWinMaximize();
        return true;
      }
    }
    if (event->type() == QEvent::MouseButtonPress) {
      auto *me = static_cast<QMouseEvent *>(event);
      if (me->button() == Qt::LeftButton) {
        if (auto *w = qobject_cast<QWidget *>(obj)) {
          if (startTitleDragIfEmpty(w, me->pos()))
            return true;
        }
      }
    }
  }
#endif
#ifdef Q_OS_ANDROID
  if (obj == m_androidSidebarScrim && event->type() == QEvent::MouseButtonPress) {
    animateSidebar(false);
    return true;
  }
#endif
  if (obj == m_editorCenterWidget && event->type() == QEvent::Resize && m_floatingTools) {
    if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
      const int h = phone->preferredHeightPx();
      const int margin = UiScale::dp(8);
      const int avail = qMax(UiScale::dp(180), m_editorCenterWidget->width());
      const int w = qMin(avail - 2 * margin, UiScale::dp(360));
      const int y = qMax(0, m_editorCenterWidget->height() - h -
                                UiScale::safeBottomPx(this) - UiScale::dp(8));
      phone->setGeometry((avail - w) / 2, y, w, h);
      phone->raise();
      syncPenPresetBarGeometry();
      // Phone: single bottom chrome = AndroidPhoneToolbar only.
      // Hide the desktop page/zoom notch so it cannot stack/overlap.
      if (m_noteBottomChrome)
        m_noteBottomChrome->hide();
    } else if (ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
      const int headerH = noteHeaderHeight();
      tb->setTopBound(headerH);
#ifdef Q_OS_ANDROID
      if (tb->isDockedMode()) {
        int idealW = tb->calculateMinLength();
        idealW = qMax(220, int(idealW * 0.90));
        const int availableW = qMax(240, m_editorCenterWidget->width());
        const int dockW = qMin(idealW, availableW);
        int dockX = qMax(0, (availableW - dockW) / 2);
        if (dockX + dockW > m_editorCenterWidget->width())
          dockX = m_editorCenterWidget->width() - dockW;
        tb->setGeometry(dockX, headerH, dockW, 48);
        positionNoteChrome();
      } else {
        positionNoteChrome();
      }
#else
      // Desktop Drawboard chrome owns geometry (left pages + top markup bar).
      positionNoteChrome();
#endif
      tb->raise();
      syncPenPresetBarGeometry();
    }
    if (m_pageSettingsOverlay && m_editorCenterWidget) {
      m_pageSettingsOverlay->setGeometry(
          0, 0, m_editorCenterWidget->width(), m_editorCenterWidget->height());
      if (m_pageSettingsCard)
        m_pageSettingsCard->setMaximumHeight(
            qMax(200, m_editorCenterWidget->height() - 64));
      if (m_pageSettingsOverlay->isVisible())
        m_pageSettingsOverlay->raise();
    }
  } else if (obj == m_pageSettingsOverlay &&
             event->type() == QEvent::MouseButtonPress) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (m_pageSettingsCard &&
        !m_pageSettingsCard->geometry().contains(me->pos())) {
      setPageSettingsOverlayVisible(false);
      return true;
    }
  } else if (obj == m_floatingTools && event->type() == QEvent::Move) {
    // Chips follow the toolbar every move so floating bar + presets stay one cluster.
    syncPenPresetBarGeometry();
    // v119 perf: QEvent::Move fires on EVERY pixel of a drag and was
    // re-evaluating the dock condition + (when triggered) running an
    // animation 60+ times per second. Gate on a small y-threshold so
    // we only re-evaluate when the toolbar's y actually crossed a
    // meaningful boundary.
    const int newY = m_floatingTools->y();
    if (qAbs(newY - m_lastDockCheckY) >= 8) {
      m_lastDockCheckY = newY;
      // Re-dock Markup Toolbar when dragged to the top.
      if (newY <= 10) {
        if (ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
          tb->setDockMode(true);
          positionNoteChrome();
          syncPenPresetBarGeometry();
        }
      }
    }
  } else if (obj == m_lblNoteZoom &&
             event->type() == QEvent::MouseButtonDblClick) {
    if (auto *view = currentNoteView()) {
      view->fitPage();
      updateNoteBottomChrome();
    } else if (CanvasView *cv = getCurrentCanvas()) {
      cv->fitPage();
      updateNoteBottomChrome();
    }
    return true;
  } else if (m_noteBottomChrome &&
             (obj == m_noteBottomChrome || obj == m_btnNoteChromeGrip)) {
#ifndef Q_OS_ANDROID
    if (event->type() == QEvent::MouseButtonPress ||
        event->type() == QEvent::MouseMove ||
        event->type() == QEvent::MouseButtonRelease) {
      auto *me = static_cast<QMouseEvent *>(event);
      if (event->type() == QEvent::MouseButtonPress &&
          me->button() == Qt::RightButton) {
        showNoteChromeEdgeMenu(me->globalPosition().toPoint());
        return true;
      }
      if (event->type() == QEvent::MouseButtonPress &&
          me->button() == Qt::LeftButton) {
        bool startDrag = (obj == m_btnNoteChromeGrip);
        if (!startDrag && obj == m_noteBottomChrome) {
          QWidget *hit = m_noteBottomChrome->childAt(me->pos());
          startDrag = !hit;
          if (hit && m_btnNoteChromeGrip &&
              (hit == m_btnNoteChromeGrip ||
               m_btnNoteChromeGrip->isAncestorOf(hit)))
            startDrag = true;
          if (hit && (qobject_cast<QAbstractButton *>(hit) ||
                      qobject_cast<QLabel *>(hit)))
            startDrag = false;
        }
        if (startDrag) {
          m_noteChromeDragging = true;
          m_noteChromeDragHotspot = (obj == m_btnNoteChromeGrip)
              ? me->pos() + m_btnNoteChromeGrip->pos()
              : me->pos();
          m_noteBottomChrome->grabMouse();
          m_noteBottomChrome->raise();
          return true;
        }
      }
      if (m_noteChromeDragging && event->type() == QEvent::MouseMove) {
        const QPoint parentPos =
            m_editorCenterWidget
                ? m_editorCenterWidget->mapFromGlobal(
                      me->globalPosition().toPoint())
                : me->globalPosition().toPoint();
        QPoint topLeft = parentPos - m_noteChromeDragHotspot;
        if (m_editorCenterWidget) {
          const QRect bounds = m_editorCenterWidget->rect();
          topLeft.setX(qBound(bounds.left(), topLeft.x(),
                              bounds.right() - m_noteBottomChrome->width() + 1));
          topLeft.setY(qBound(bounds.top(), topLeft.y(),
                              bounds.bottom() - m_noteBottomChrome->height() + 1));
        }
        m_noteBottomChrome->move(topLeft);
        return true;
      }
      if (m_noteChromeDragging && event->type() == QEvent::MouseButtonRelease &&
          me->button() == Qt::LeftButton) {
        m_noteChromeDragging = false;
        m_noteBottomChrome->releaseMouse();
        const QPoint center = m_noteBottomChrome->geometry().center();
        setNoteChromeEdge(nearestNoteChromeEdge(center));
        return true;
      }
    }
#endif
  }
  return QMainWindow::eventFilter(obj, event);
}

// ---------------------------------------------------------------------------
// addNoteTab / closeNoteTab  (floating squircle document tabs)
// ---------------------------------------------------------------------------
void MainWindow::addNoteTab(const QString &title, const QString &iconName) {
  if (!m_documentTabBar)
    return;
  m_documentTabBar->setHomeActive(false);
  int idx = m_documentTabBar->addTab(title, iconName);
  m_documentTabBar->setCurrentIndex(idx);
}


void MainWindow::onShowNewTabPopup() {
  if (!m_fileModel) return;

  // Schwebendes Centered-Overlay erzeugen (QDialog)
  QDialog *overlay = new QDialog(this, Qt::FramelessWindowHint | Qt::Popup);
  overlay->setAttribute(Qt::WA_DeleteOnClose);
  overlay->setAttribute(Qt::WA_TranslucentBackground); // WICHTIG: Erlaubt weiche Rundungen ohne schwarze Ecken!

  overlay->setMinimumSize(UiScale::dp(320), UiScale::dp(380));
  overlay->resize(UiScale::dp(450), UiScale::dp(550));
  overlay->setStyleSheet(BlopTheme::themed(
      QStringLiteral(
          "QDialog {"
          "  background-color: #1A1A24;"
          "  border: 1px solid rgba(255, 255, 255, 0.1);"
          "  border-radius: 20px;"
          "}"
          "QListWidget {"
          "  background: transparent;"
          "  border: none;"
          "  outline: none;"
          "  color: #E0E0E0;"
          "}"
          "QListWidget::item {"
          "  padding: 12px 20px;"
          "  border-radius: 8px;"
          "  font-size: 14px;"
          "  margin: 4px 16px;"
          "}"
          "QListWidget::item:hover {"
          "  background-color: rgba(255, 255, 255, 0.06);"
          "}"
          "QListWidget::item:selected {"
          "  background-color: #7C5CFC;"
          "  color: white;"
          "}")));

  QVBoxLayout *overlayLayout = new QVBoxLayout(overlay);
  overlayLayout->setContentsMargins(0, 20, 0, 20);
  overlayLayout->setSpacing(10);

  // Header Title
  QLabel *lblTitle = new QLabel("Eine Notiz auswählen", overlay);
  lblTitle->setStyleSheet(BlopTheme::themed(QStringLiteral(
      "color: #F4F5FB; font-size: 18px; font-weight: bold; margin-bottom: 10px;")));
  lblTitle->setAlignment(Qt::AlignCenter);
  overlayLayout->addWidget(lblTitle);

  // List Widget
  QListWidget *listWidget = new QListWidget(overlay);
  listWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

  // Create physical file action
  QListWidgetItem *itemNew = new QListWidgetItem("+ Leere Notiz erstellen", listWidget);
  itemNew->setData(Qt::UserRole, "CREATE_NEW");
  itemNew->setTextAlignment(Qt::AlignCenter);

  // Populate files
  QModelIndex rootIndex = m_fileModel->index(m_fileModel->rootPath());
  int rowCount = m_fileModel->rowCount(rootIndex);
  for (int i = 0; i < rowCount; ++i) {
    QModelIndex idx = m_fileModel->index(i, 0, rootIndex);
    if (!m_fileModel->isDir(idx)) {
      QString fileName = idx.data().toString();
      QListWidgetItem *noteItem = new QListWidgetItem(fileName, listWidget);
      noteItem->setData(Qt::UserRole, m_fileModel->filePath(idx));
    }
  }

  overlayLayout->addWidget(listWidget);

  // Fenster direkt zentrieren
  QPoint parentCenter = mapToGlobal(rect().center());
  overlay->move(parentCenter.x() - overlay->width() / 2,
                parentCenter.y() - overlay->height() / 2);

  // Event handler for selection
  connect(listWidget, &QListWidget::itemClicked, this, [this, overlay](QListWidgetItem *item) {
    QString action = item->data(Qt::UserRole).toString();
    if (action == "CREATE_NEW") {
      // ECHTE DATEI ERSTELLEN
      QString newName = "Neue Notiz.blop";
      QString fullPath = m_fileModel->rootPath() + "/" + newName;
      int counter = 1;
      while (QFile::exists(fullPath)) {
        newName = QString("Neue Notiz (%1).blop").arg(counter++);
        fullPath = m_fileModel->rootPath() + "/" + newName;
      }
      
      QFile file(fullPath);
      if (file.open(QIODevice::WriteOnly)) {
        QDataStream out(&file);
        out << (quint32)0xB10B0005;
        out << true;            // infinite canvas
        out << (qint32)2;       // PageStyle::Squared
        out << (qint32)40;      // grid
        out << QColor(252, 250, 245);
        out << (int)0;          // strokes
        out << (qint32)0;       // stickies
        file.close();
      }
      
      QModelIndex newIdx = m_fileModel->index(fullPath);
      onFileDoubleClicked(newIdx);

    } else if (!action.isEmpty()) {
      QModelIndex idx = m_fileModel->index(action);
      if (idx.isValid()) {
        onFileDoubleClicked(idx);
      }
    }
    overlay->accept(); // Close the dialog
  });

  overlay->show(); // Benutzt show() statt exec() um Modalitäts-Glasscheibe zu verhindern
}

void MainWindow::closeNoteTab(int index) {
  closeEditorTabAt(index);
}

void MainWindow::flushEditorWidget(QWidget *w) {
  if (!w)
    return;
  if (auto *ed = qobject_cast<NoteEditor *>(w)) {
    if (ed->view()) {
      ed->view()->flushStickyNoteSync();
      ed->view()->persistViewState(
          ed->view()->property("viewStateKey").toString());
      // Push latest note into the debounce buffer so flushPendingA4SaveSync
      // can write it — even if the 1.5s timer has not fired yet.
      if (ed->onSaveRequested && ed->view()->note())
        ed->onSaveRequested(ed->view()->note());
    }
    return;
  }
  if (auto *struktur = qobject_cast<StrukturNoteEditor *>(w)) {
    struktur->saveNow();
    return;
  }
  if (auto *md = qobject_cast<MarkdownEditor *>(w)) {
    if (md->onSaveRequested)
      md->onSaveRequested(md->text());
    return;
  }
  if (auto *cv = qobject_cast<CanvasView *>(w)) {
    cv->saveToFile();
    return;
  }
  if (auto *cv = w->findChild<CanvasView *>())
    cv->saveToFile();
}

namespace {
bool sameNotePath(const QString &a, const QString &b);
} // namespace

namespace {
bool sameNotePath(const QString &a, const QString &b);
} // namespace

void MainWindow::saveA4Async(const Note &copy, const QString &p) {
  QPointer<MainWindow> self(this);
  m_noteManager.saveNoteAsync(copy, p, [self, p](bool ok) {
    if (!self)
      return;
    if (ok)
      self->mirrorNoteIfNeeded(p);
    // Failures are reported through SaveStatus (see onSaveFailed).
  });
}

void MainWindow::remapOrCloseEditorTabs(const QString &oldPath,
                                       const QString &newPath) {
  if (!m_editorTabs || oldPath.isEmpty())
    return;
  const QString oldAbs =
      QDir::fromNativeSeparators(QFileInfo(oldPath).absoluteFilePath());
  const bool oldDir = QFileInfo(oldPath).isDir();
  const QString oldPrefix = oldAbs + QLatin1Char('/');
  for (int i = m_editorTabs->count() - 1; i >= 0; --i) {
    QWidget *w = m_editorTabs->widget(i);
    if (!w)
      continue;
    const QString fp = QDir::fromNativeSeparators(
        QFileInfo(w->property("filePath").toString()).absoluteFilePath());
    if (fp.isEmpty())
      continue;
    QString next;
    if (sameNotePath(fp, oldAbs)) {
      next = newPath;
    } else if (oldDir && fp.startsWith(oldPrefix, Qt::CaseInsensitive)) {
      if (newPath.isEmpty())
        next = QString();
      else {
        const QString destAbs = QDir::fromNativeSeparators(
            QFileInfo(newPath).absoluteFilePath());
        next = destAbs + fp.mid(oldAbs.size());
      }
    } else {
      continue;
    }
    if (next.isEmpty()) {
      closeEditorTabAt(i);
      continue;
    }
    w->setProperty("filePath", next);
  }
}

void MainWindow::retrySaveForPath(const QString &path) {
  if (!m_editorTabs)
    return;
  for (int i = 0; i < m_editorTabs->count(); ++i) {
    auto *ed = qobject_cast<NoteEditor *>(m_editorTabs->widget(i));
    if (!ed || !ed->view() || !ed->view()->note() || !ed->onSaveRequested)
      continue;
    if (!sameNotePath(ed->property("filePath").toString(), path))
      continue;
    ed->setProperty("forceSave", true);
    ed->onSaveRequested(ed->view()->note());
    return;
  }
}

void MainWindow::onSaveFailed(const QString &what, const QString &path) {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const QString suffix = QFileInfo(path).suffix().toLower();
  const bool isNote = suffix == QLatin1String("bnote") ||
                      suffix == QLatin1String("blop") ||
                      suffix == QLatin1String("struct");
  if (!isNote) {
    if (now - m_lastSaveFailMs < 8000)
      return;
    m_lastSaveFailMs = now;
    showAndroidToast(
        this,
        QStringLiteral("Speichern fehlgeschlagen: %1. Bitte Speicherplatz und "
                       "Schreibrechte prüfen.")
            .arg(what),
        7000);
    return;
  }
  if (m_saveFailDialogOpen)
    return;
  m_saveFailDialogOpen = true;
  const bool retry = BlopDialogs::confirm(
      this, QStringLiteral("Speichern fehlgeschlagen"),
      QStringLiteral("„%1“ konnte nicht gespeichert werden. Bitte "
                     "Speicherplatz und Schreibrechte prüfen. Erneut "
                     "versuchen?")
          .arg(what),
      QStringLiteral("Erneut versuchen"), QStringLiteral("Später"));
  m_saveFailDialogOpen = false;
  if (retry)
    retrySaveForPath(path);
}

void MainWindow::flushPendingA4SaveSync() {
  if (!pendingA4SaveValid())
    return;
  if (m_a4SaveDebounce)
    m_a4SaveDebounce->stop();
  Note copy = *m_pendingA4SaveNote;
  const QString p = m_pendingA4SavePath;
  m_pendingA4SaveNote = nullptr;
  m_pendingA4SavePath.clear();
  if (!m_noteManager.saveNote(copy, p))
    qWarning() << "A4 sync flush failed" << p;
  else
    mirrorNoteIfNeeded(p);
}

void MainWindow::flushAllOpenEditors() {
  if (m_editorTabs) {
    for (int i = 0; i < m_editorTabs->count(); ++i)
      flushEditorWidget(m_editorTabs->widget(i));
  }
  flushPendingA4SaveSync();
}

void MainWindow::closeEditorTabAt(int index) {
  if (!m_editorTabs || index < 0 || index >= m_editorTabs->count())
    return;
  QWidget *w = m_editorTabs->widget(index);
  flushEditorWidget(w);
  // Any pending A4 debounce (this tab or another) must hit disk before
  // widgets are destroyed — sync, not async.
  flushPendingA4SaveSync();
  m_editorTabs->removeTab(index);
  if (m_documentTabBar)
    m_documentTabBar->removeTab(index);
  if (w)
    w->deleteLater();
  if (m_editorTabs->count() == 0)
    onBackToOverview();
}

bool MainWindow::editorTabIsWorkspace(QWidget *w) const {
  return w && !w->property("blopWorkspaceKind").toString().isEmpty();
}

int MainWindow::findWorkspaceTabIndex(const QString &kind) const {
  if (!m_editorTabs || kind.isEmpty())
    return -1;
  for (int i = 0; i < m_editorTabs->count(); ++i) {
    QWidget *w = m_editorTabs->widget(i);
    if (w && w->property("blopWorkspaceKind").toString() == kind)
      return i;
  }
  return -1;
}

void MainWindow::switchToWorkspaceChrome() {
  if (m_rightStack) {
    const int editorIdx = m_rightStack->indexOf(m_editorContainer);
    m_rightStack->setCurrentIndex(editorIdx);
  }
#ifndef Q_OS_ANDROID
  if (m_editorCenterWidget) {
    m_editorCenterWidget->setStyleSheet(
        QStringLiteral("QWidget { background: %1; }")
            .arg(BlopTheme::surfaceBackground().name(QColor::HexRgb)));
  }
  if (m_documentTabBar) {
    m_documentTabBar->setNoteChromeMode(false);
    m_documentTabBar->setAccentColor(m_currentAccentColor);
  }
  refreshNoteTitleChrome(false);
  applyLibraryNoteFrame(false);
  refreshTopNavChrome();
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->hide();
#endif
  updateSidebarState();
}

void MainWindow::openSettingsShell() {
  switchToApp(true);

  if (m_settingsShellDlg)
    m_settingsShellDlg->clearSectionPageEffects();

  if (m_settingsShellActive) {
    if (!m_isSidebarOpen)
      animateSidebar(true);
    if (m_rightStack && m_settingsShellPage)
      m_rightStack->setCurrentWidget(m_settingsShellPage);
    if (m_settingsShellDlg)
      m_settingsShellDlg->clearSectionPageEffects();
    syncSidebarPushLayout();
    updateSidebarState();
    return;
  }

  // Close leftover workspace-tab Settings if any.
  if (m_editorTabs) {
    const int existing = findWorkspaceTabIndex(QStringLiteral("settings"));
    if (existing >= 0)
      closeEditorTabAt(existing);
  }

  if (!m_isSidebarOpen)
    animateSidebar(true);

  if (!m_settingsShellPage || !m_settingsShellDlg) {
    m_settingsShellPage = new QWidget();
    m_settingsShellPage->setObjectName(QStringLiteral("SettingsShellPage"));
    m_settingsShellPage->setSizePolicy(QSizePolicy::Expanding,
                                       QSizePolicy::Expanding);
    m_settingsShellPage->setStyleSheet(QStringLiteral(
        "QWidget#SettingsShellPage { background: %1; }")
                                           .arg(libraryPageBackground().name(
                                               QColor::HexRgb)));
    auto *lay = new QVBoxLayout(m_settingsShellPage);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    m_settingsShellDlg = new SettingsDialog(m_profileManager, m_settingsShellPage);
    m_settingsShellDlg->embedInWorkspace(/*asWorkspaceTab=*/true);
    m_settingsShellDlg->setAppShellMode(true);
    lay->addWidget(m_settingsShellDlg, 1);

    ModernToolbar *toolbar = qobject_cast<ModernToolbar *>(m_floatingTools);
    if (toolbar) {
      bool isRad = (toolbar->currentStyle() == ModernToolbar::Radial);
      bool isHalf = (toolbar->radialType() == ModernToolbar::HalfEdge);
      m_settingsShellDlg->setToolbarConfig(isRad, isHalf);
    }
    connect(m_settingsShellDlg, &SettingsDialog::accentColorChanged, this,
            &MainWindow::updateTheme);
    connect(m_settingsShellDlg, &SettingsDialog::studioToolbarVariantChanged,
            this, [this, toolbar](int variant) {
#ifndef Q_OS_ANDROID
              if (!toolbar)
                return;
              toolbar->setStudioToolbarVariant(
                  static_cast<ModernToolbar::StudioToolbarVariant>(variant),
                  true);
              if (m_radialFab)
                m_radialFab->setVisible(
                    variant ==
                    static_cast<int>(
                        ModernToolbar::StudioToolbarVariant::ComplexRadial));
              positionDrawboardToolbar();
              positionNoteChrome();
#else
              Q_UNUSED(variant);
              Q_UNUSED(toolbar);
#endif
            });
    connect(m_settingsShellDlg, &SettingsDialog::noteToolbarStyleChanged, this, [this]() {
  #ifndef Q_OS_ANDROID
      if (m_noteToolbars) {
        m_noteToolbars->applyStyle();
        positionNoteToolbars();
        syncNoteToolbarUndoState();
      }
  #endif
    });
  
    connect(m_settingsShellDlg, &SettingsDialog::toolbarStyleChanged, this,
            [this, toolbar](bool radial) {
#ifndef Q_OS_ANDROID
              Q_UNUSED(radial);
              if (toolbar)
                positionDrawboardToolbar();
#else
              if (toolbar)
                toolbar->setStyle(radial ? ModernToolbar::Radial
                                         : ModernToolbar::Normal);
              if (m_radialFab)
                m_radialFab->setVisible(radial);
#endif
            });
    connect(m_settingsShellDlg, &SettingsDialog::storagePrefsChanged, this,
            [this]() { applyStoragePrefsToLibrary(); });
    connect(m_settingsShellDlg, &SettingsDialog::onboardingReplayRequested, this,
            [this]() { showOnboardingWizard(true); });
    connect(m_settingsShellDlg, &SettingsDialog::uiLayoutPrefsChanged, this,
            &MainWindow::applyCompactNavPref);
    connect(m_settingsShellDlg, &SettingsDialog::appPrefsChanged, this,
            &MainWindow::applyAutoSavePrefs);
    connect(m_settingsShellDlg, &SettingsDialog::appPrefsChanged, this,
            &MainWindow::applyBrandMark);
    connect(m_settingsShellDlg, &SettingsDialog::appPrefsChanged, this,
            &MainWindow::applyBrandMark);
    connect(m_settingsShellDlg, &SettingsDialog::appPrefsChanged, this,
            &MainWindow::applyToolHotkeys);
    connect(m_settingsShellDlg, &SettingsDialog::appPrefsChanged, this, [this]() {
      QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      setLibraryDensity(
          qBound(0, st.value(QStringLiteral("ui/libraryDensity"), 1).toInt(), 2));
    });
    connect(m_settingsShellDlg, &SettingsDialog::logoutRequested, this,
            [this]() {
              QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
              st.remove(QStringLiteral("session_id"));
              st.remove(QStringLiteral("username"));
              st.setValue(QStringLiteral("auth/guestMode"), true);
              st.sync();
              const QString clearJs = QStringLiteral(
                  "localStorage.removeItem('session_id');"
                  "localStorage.removeItem('username');"
                  "window.location.href = '/login';");
              updateSidebarUser(QString());
              emit injectToken(clearJs);
            });
    connectSettingsAccountActions(m_settingsShellDlg);
    connect(m_settingsShellDlg, &SettingsDialog::profileEditRequested, this,
            [this](const QString &id) {
              UiProfile p = m_profileManager->profileById(id);
              UiProfile original = p;
              ProfileEditorDialog editor(p, this);
              connect(&editor, &ProfileEditorDialog::previewRequested, this,
                      &MainWindow::applyProfile);
              if (BlopModal::execBlocking(this, &editor, BlopModal::Mode::Auto,
                                          qMin(UiScale::dp(600), 699)) ==
                  QDialog::Accepted) {
                m_profileManager->updateProfile(editor.getProfile(), true);
                applyProfile(editor.getProfile());
              } else {
                m_profileManager->updateProfile(original, true);
                applyProfile(m_profileManager->currentProfile());
              }
            });
    connect(m_settingsShellDlg, &QDialog::finished, this,
            [this](int) { closeSettingsShell(); });

    if (m_rightStack)
      m_rightStack->addWidget(m_settingsShellPage);
  } else {
    m_settingsShellDlg->setAppShellMode(true);
  }

  // Sidebar: same mid chrome as Bibliothek (SidebarNavDelegate + section headers).
  if (!m_settingsNavList) {
    QWidget *mid = nullptr;
    if (m_sidebarMidScroll)
      mid = m_sidebarMidScroll->widget();
    if (!mid)
      mid = m_sidebarNavCard ? static_cast<QWidget *>(m_sidebarNavCard)
                             : m_sidebarNavPanel;
    m_settingsNavList = new QListWidget(mid);
    m_settingsNavList->setObjectName(QStringLiteral("SettingsShellNavList"));
    m_settingsNavList->setItemDelegate(new SidebarNavDelegate(this));
    m_settingsNavList->setFocusPolicy(Qt::NoFocus);
    m_settingsNavList->setFrameShape(QFrame::NoFrame);
    m_settingsNavList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_settingsNavList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_settingsNavList->setTextElideMode(Qt::ElideRight);
    m_settingsNavList->setSpacing(1);
    m_settingsNavList->setStyleSheet(QStringLiteral(
        "QListWidget { background-color: transparent; border: none; outline: "
        "0; margin-left: 4px; margin-right: 4px; padding: 2px 1px; }"
        "QListWidget::item { border: none; }"));
    if (auto *midLay = mid ? qobject_cast<QVBoxLayout *>(mid->layout()) : nullptr) {
      int insertAt = 0;
      QWidget *navAnchor = m_sidebarMidSplitter
                              ? static_cast<QWidget *>(m_sidebarMidSplitter)
                              : (m_sidebarSegNav
                                     ? static_cast<QWidget *>(m_sidebarSegNav)
                                     : static_cast<QWidget *>(m_navSidebar));
      if (navAnchor) {
        const int navIdx = midLay->indexOf(navAnchor);
        if (navIdx >= 0)
          insertAt = navIdx;
      }
      midLay->insertWidget(insertAt, m_settingsNavList);
    } else {
      QWidget *navHost = m_sidebarNavCard
                             ? static_cast<QWidget *>(m_sidebarNavCard)
                             : m_sidebarNavPanel;
      auto *lay = navHost ? qobject_cast<QVBoxLayout *>(navHost->layout())
                          : nullptr;
      if (lay) {
        int insertAt = 1;
        if (m_sidebarSearchWrap)
          insertAt = lay->indexOf(m_sidebarSearchWrap) + 1;
        else if (m_sidebarMidScroll)
          insertAt = lay->indexOf(m_sidebarMidScroll);
        if (insertAt < 0)
          insertAt = lay->count();
        lay->insertWidget(insertAt, m_settingsNavList, 1);
      }
    }
    BlopScroll::makeListFitContents(m_settingsNavList);
    connect(m_settingsNavList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
              if (!item || !m_settingsShellActive)
                return;
              if (item->data(Qt::UserRole + 1).toBool()) {
                const bool collapsed = !item->data(Qt::UserRole + 3).toBool();
                item->setData(Qt::UserRole + 3, collapsed);
                const QString gid = item->data(Qt::UserRole + 4).toString();
                for (int i = 0; i < m_settingsNavList->count(); ++i) {
                  QListWidgetItem *child = m_settingsNavList->item(i);
                  if (!child || child == item)
                    continue;
                  if (child->data(Qt::UserRole + 1).toBool())
                    continue;
                  if (child->data(Qt::UserRole + 4).toString() == gid)
                    child->setHidden(collapsed);
                }
                if (m_settingsNavList->viewport())
                  m_settingsNavList->viewport()->update();
                return;
              }
              const QString role = item->data(Qt::UserRole + 5).toString();
              if (role != QLatin1String("settings_section"))
                return;
              // Expand parent group and clear settings search — never put the
              // leaf label into the search field.
              const QString gid = item->data(Qt::UserRole + 4).toString();
              for (int i = 0; i < m_settingsNavList->count(); ++i) {
                QListWidgetItem *hdr = m_settingsNavList->item(i);
                if (!hdr || !hdr->data(Qt::UserRole + 1).toBool())
                  continue;
                if (hdr->data(Qt::UserRole + 4).toString() != gid)
                  continue;
                hdr->setData(Qt::UserRole + 3, false); // expanded
                for (int j = 0; j < m_settingsNavList->count(); ++j) {
                  QListWidgetItem *child = m_settingsNavList->item(j);
                  if (!child || child->data(Qt::UserRole + 1).toBool())
                    continue;
                  if (child->data(Qt::UserRole + 4).toString() == gid)
                    child->setHidden(false);
                }
                break;
              }
              if (m_settingsShellDlg) {
                if (auto *search = m_settingsShellDlg->findChild<QLineEdit *>(
                        QStringLiteral("SettingsSearch"))) {
                  // Clear without writing the leaf label into the field; emit
                  // textChanged so all section rows become visible again.
                  if (!search->text().isEmpty())
                    search->clear();
                }
              }
              m_settingsNavList->setCurrentItem(item);
              const int section = item->data(Qt::UserRole + 12).toInt();
              if (m_settingsShellDlg)
                m_settingsShellDlg->setSectionIndex(section);
              if (m_settingsNavList->viewport())
                m_settingsNavList->viewport()->update();
            });
  }

  rebuildSettingsShellNav();
  setLibraryMidChromeVisible(false);
  // Settings owns the mid list only — no library search / Bibliothek|Explorer.
  if (m_libraryModeSwitch)
    m_libraryModeSwitch->hide();
  if (m_libraryExplorer)
    m_libraryExplorer->hide();
  if (m_sidebarMidScroll)
    m_sidebarMidScroll->show();
  if (m_sidebarSearchWrap)
    m_sidebarSearchWrap->hide();
  if (m_sidebarSearch)
    m_sidebarSearch->clear();
  if (m_btnSidebarNewNote)
    m_btnSidebarNewNote->hide();
  if (m_sidebarModeBtn)
    m_sidebarModeBtn->setText(QStringLiteral("Einstellungen  \u25be"));

  if (m_rightStack && m_settingsShellPage)
    m_rightStack->setCurrentWidget(m_settingsShellPage);
  if (m_libraryIconRail)
    m_libraryIconRail->setActiveId(QStringLiteral("settings"));

  m_settingsShellActive = true;
  syncSidebarPushLayout();
  refreshNoteTitleChrome(false);
  updateSidebarState();
}

void MainWindow::setLibraryMidChromeVisible(bool visible) {
#ifndef Q_OS_ANDROID
  if (m_sidebarMidSplitter)
    m_sidebarMidSplitter->setVisible(visible);
  else {
    if (m_sidebarSegNav)
      m_sidebarSegNav->setVisible(visible);
    else if (m_navSidebar)
      m_navSidebar->setVisible(visible);
    if (m_sidebarSegCloud)
      m_sidebarSegCloud->setVisible(visible);
    else if (m_sidebarCloudList)
      m_sidebarCloudList->setVisible(visible);
    if (m_sidebarSegTags)
      m_sidebarSegTags->setVisible(visible);
    else if (m_libraryTagsPanel)
      m_libraryTagsPanel->setVisible(visible);
  }
#else
  if (m_navSidebar)
    m_navSidebar->setVisible(visible);
  if (m_sidebarCloudList)
    m_sidebarCloudList->setVisible(visible);
  if (m_libraryTagsPanel)
    m_libraryTagsPanel->setVisible(visible);
#endif
  if (m_sidebarNotesList)
    m_sidebarNotesList->setVisible(visible);
  QWidget *mid = m_sidebarMidScroll ? m_sidebarMidScroll->widget() : nullptr;
  if (mid) {
    if (auto *n = mid->findChild<QLabel *>(QStringLiteral("SidebarNotesHeader")))
      n->setVisible(visible);
    if (auto *c = mid->findChild<QLabel *>(QStringLiteral("SidebarCloudHeader")))
      c->setVisible(visible);
    if (auto *h = mid->findChild<QLabel *>(QStringLiteral("SidebarCloudHint")))
      h->setVisible(visible);
  }
  if (m_settingsNavList)
    m_settingsNavList->setVisible(!visible);
}

void MainWindow::rebuildSettingsShellNav() {
  if (!m_settingsNavList)
    return;
  m_settingsNavList->clear();

  auto addHeader = [this](const QString &title, const QString &groupId) {
    auto *h = new QListWidgetItem(m_settingsNavList);
    h->setText(title);
    h->setData(Qt::UserRole + 1, true);
    h->setData(Qt::UserRole + 3, false); // expanded
    h->setData(Qt::UserRole + 4, groupId);
    h->setData(Qt::UserRole + 9, 0);
    h->setFlags(Qt::ItemIsEnabled);
  };
  auto addLeaf = [this](const QString &title, const QString &icon,
                        const QString &groupId, const QString &role, int payload,
                        int depth = 1) {
    auto *it = new QListWidgetItem(m_settingsNavList);
    it->setText(title);
    it->setIcon(createModernIcon(icon, libraryNavTint(icon)));
    it->setData(Qt::UserRole + 11, icon);
    it->setData(Qt::UserRole + 1, false);
    it->setData(Qt::UserRole + 4, groupId);
    it->setData(Qt::UserRole + 5, role);
    it->setData(Qt::UserRole + 9, depth);
    it->setData(Qt::UserRole + 12, payload);
    it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  };

  // Desktop stack: 0 Konto, 1 Darstellung, 2 Werkzeuge, 3 Tastatur,
  // 4 Profile, 5 Cloud, 6 Kalender, 7 System — shell leaves skip Tastatur/System.
  addHeader(QStringLiteral("KONTO"), QStringLiteral("grp_konto"));
  addLeaf(QStringLiteral("Konto"), QStringLiteral("person"),
          QStringLiteral("grp_konto"), QStringLiteral("settings_section"), 0);
  addLeaf(QStringLiteral("Profile"), QStringLiteral("person"),
          QStringLiteral("grp_konto"), QStringLiteral("settings_section"), 4);

  addHeader(QStringLiteral("NOTIZEN"), QStringLiteral("grp_notes"));
  addLeaf(QStringLiteral("Darstellung"), QStringLiteral("palette"),
          QStringLiteral("grp_notes"), QStringLiteral("settings_section"), 1);
  addLeaf(QStringLiteral("Werkzeuge"), QStringLiteral("settings"),
          QStringLiteral("grp_notes"), QStringLiteral("settings_section"), 2);

  addHeader(QStringLiteral("ONLINE"), QStringLiteral("grp_online"));
  addLeaf(QStringLiteral("Cloud"), QStringLiteral("cloud"),
          QStringLiteral("grp_online"), QStringLiteral("settings_section"), 5);
  addLeaf(QStringLiteral("Kalender"), QStringLiteral("history"),
          QStringLiteral("grp_online"), QStringLiteral("settings_section"), 6);

  // Select first leaf (Konto).
  for (int i = 0; i < m_settingsNavList->count(); ++i) {
    QListWidgetItem *it = m_settingsNavList->item(i);
    if (!it || it->data(Qt::UserRole + 1).toBool())
      continue;
    if (it->data(Qt::UserRole + 5).toString() !=
        QLatin1String("settings_section"))
      continue;
    m_settingsNavList->setCurrentItem(it);
    if (m_settingsShellDlg)
      m_settingsShellDlg->setSectionIndex(
          it->data(Qt::UserRole + 12).toInt());
    break;
  }
  m_settingsNavList->show();
}

void MainWindow::closeSettingsShell() {
  if (!m_settingsShellActive && !m_settingsShellPage)
    return;
  if (m_settingsShellDlg)
    m_settingsShellDlg->clearSectionPageEffects();
  m_settingsShellActive = false;

  if (m_settingsNavList) {
    for (int i = 0; i < m_settingsNavList->count(); ++i) {
      if (auto *it = m_settingsNavList->item(i))
        it->setHidden(false);
    }
  }
  setLibraryMidChromeVisible(true);
  if (m_libraryModeSwitch)
    m_libraryModeSwitch->show();
  if (m_sidebarMidScroll)
    m_sidebarMidScroll->show();
  if (m_sidebarSearchWrap)
    m_sidebarSearchWrap->show();
  if (m_sidebarSearch)
    m_sidebarSearch->clear();
  refreshSidebarSearchHint();
  // Restore Bibliothek vs Explorer body after settings hid both.
  setLibrarySidebarMode(m_libraryExplorerMode);
  if (m_btnSidebarNewNote)
    m_btnSidebarNewNote->setVisible(true);
  if (m_sidebarModeBtn && m_modeSelector) {
    const int idx = m_modeSelector->currentIndex();
    m_sidebarModeBtn->setText(
        m_modeSelector->itemText(qMax(0, idx)) + QStringLiteral("  \u25be"));
  } else if (m_sidebarModeBtn) {
    m_sidebarModeBtn->setText(QStringLiteral("Notizen  \u25be"));
  }

  if (m_rightStack && m_overviewContainer)
    m_rightStack->setCurrentWidget(m_overviewContainer);
  if (m_libraryIconRail)
    m_libraryIconRail->setActiveId(QStringLiteral("library"));

  syncSidebarPushLayout();
  refreshNoteTitleChrome(false);
  updateSidebarState();
  onBackToOverview();
  ensureNotesLibrarySidebar();
}


void MainWindow::onWinMinimize() { showMinimized(); }
void MainWindow::onWinClose() { close(); }
void MainWindow::onWinMaximize() {
  if (isMaximized() || (windowState() & Qt::WindowMaximized))
    showNormal();
  else
    showMaximized();
#ifndef Q_OS_ANDROID
  if (m_winControls)
    m_winControls->setMaximized(isMaximized());
#endif
}
void MainWindow::mousePressEvent(QMouseEvent *event) {
  QMainWindow::mousePressEvent(event);
}
void MainWindow::mouseMoveEvent(QMouseEvent *event) {
  QMainWindow::mouseMoveEvent(event);
}
void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
  QMainWindow::mouseReleaseEvent(event);
}

#ifdef Q_OS_WIN
namespace {
bool titleBarRegionIsInteractive(QWidget *hit, QWidget *titleBar) {
  for (QWidget *cur = hit; cur && cur != titleBar;
       cur = cur->parentWidget()) {
    if (qobject_cast<QAbstractButton *>(cur) ||
        qobject_cast<QLineEdit *>(cur) || qobject_cast<QComboBox *>(cur) ||
        qobject_cast<QAbstractSlider *>(cur) ||
        qobject_cast<QTabBar *>(cur))
      return true;
    if (cur->metaObject() &&
        QByteArray(cur->metaObject()->className())
                .indexOf("DocumentTabBar") >= 0)
      return true;
    if (cur->property("blopTitleInteractive").toBool())
      return true;
  }
  return false;
}

int winResizeBorderPx(HWND hwnd) {
  UINT dpi = 96;
  HMODULE user32 = GetModuleHandleW(L"user32.dll");
  using GetDpiForWindowFn = UINT (WINAPI *)(HWND);
  using GetSystemMetricsForDpiFn = int (WINAPI *)(int, UINT);
  int raw = 6;
  if (user32) {
    auto getDpi = reinterpret_cast<GetDpiForWindowFn>(
        GetProcAddress(user32, "GetDpiForWindow"));
    if (getDpi)
      dpi = getDpi(hwnd);
    auto getSm = reinterpret_cast<GetSystemMetricsForDpiFn>(
        GetProcAddress(user32, "GetSystemMetricsForDpi"));
    if (getSm)
      raw = getSm(SM_CXFRAME, dpi) + getSm(SM_CXPADDEDBORDER, dpi);
  } else {
    raw = GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
  }
  // Win11 frame metrics are generous; capping keeps the Icon-Rail / sidebar
  // clickable instead of becoming a permanent resize grip.
  return qBound(4, raw, 6);
}

bool hitBlocksWindowResize(QWidget *hit, QWidget *windowRoot) {
  for (QWidget *cur = hit; cur && cur != windowRoot;
       cur = cur->parentWidget()) {
    if (qobject_cast<QAbstractButton *>(cur) ||
        qobject_cast<QAbstractItemView *>(cur) ||
        qobject_cast<QLineEdit *>(cur) || qobject_cast<QComboBox *>(cur) ||
        qobject_cast<QAbstractSlider *>(cur) || qobject_cast<QTabBar *>(cur) ||
        qobject_cast<QScrollArea *>(cur) || qobject_cast<QScrollBar *>(cur))
      return true;
    const QString n = cur->objectName();
    if (n.contains(QLatin1String("Sidebar")) ||
        n.contains(QLatin1String("Rail")) ||
        n.contains(QLatin1String("Overview")) ||
        n.contains(QLatin1String("Library")) ||
        n.contains(QLatin1String("Nav")) ||
        n.contains(QLatin1String("IconRail")))
      return true;
    if (cur->property("blopTitleInteractive").toBool())
      return true;
    if (cur->metaObject() &&
        QByteArray(cur->metaObject()->className())
                .indexOf("DocumentTabBar") >= 0)
      return true;
  }
  return false;
}
} // namespace

void MainWindow::syncWindowsDwmChrome() {
  HWND hwnd = reinterpret_cast<HWND>(winId());
  if (!hwnd)
    return;

  const LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
  const LONG_PTR desired =
      (style & ~static_cast<LONG_PTR>(WS_CAPTION)) |
      WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU;
  if (desired != style) {
    SetWindowLongPtr(hwnd, GWL_STYLE, desired);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                     SWP_FRAMECHANGED);
  }

  // Keep DWM caption tint in sync with the painted title bar. Dark chrome
  // follows library sidebar charcoal (BlopStyle::obsidianNav), not pure black.
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
  const bool notesMode =
      m_modeSelector && m_modeSelector->currentIndex() == 0;
  const bool noteChrome =
      m_documentTabBar && m_documentTabBar->noteChromeMode() && !onDashboard &&
      m_rightStack && m_rightStack->currentWidget() == m_editorContainer;
  QColor titleBg = BlopTheme::surfaceBackground();
  if (m_authNavigationLocked) {
    titleBg = BlopStyle::obsidianNav();
  } else if (noteChrome) {
    // Match painted charcoal title bar in Light — not white toolbarFill.
    titleBg = BlopStyle::libraryTitleBar();
  } else if (notesMode || onDashboard) {
    // Title/caption stays on dark desk; content pane uses obsidianContent.
    titleBg = BlopTheme::instance().isDark() ? BlopStyle::obsidianDesk()
                                             : libraryPageBackground();
  }
#ifndef Q_OS_ANDROID
  // Desktop shell: caption tint always matches the continuous dark L-frame.
  if (!m_authNavigationLocked)
    titleBg = BlopShell::frameColor();
#endif

  BOOL dark = titleBg.lightness() < 148 ? TRUE : FALSE;
  DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark,
                        sizeof(dark));

  // Hide the 1px DWM hairline Win11 paints above a frameless client, and
  // tint any leftover caption so native min/max hover is not white/black.
  const COLORREF none = DWMWA_COLOR_NONE;
  DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &none, sizeof(none));
  const COLORREF cap = RGB(titleBg.red(), titleBg.green(), titleBg.blue());
  DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &cap, sizeof(cap));

  // Win11: round the window corners to match the floating-sheet shell.
  // Unsupported on Win10 — DwmSetWindowAttribute simply fails, ignore it.
  const DWORD cornerPref = DWMWCP_ROUND;
  DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref,
                        sizeof(cornerPref));

  const MARGINS margins = {0, 0, 0, 0};
  DwmExtendFrameIntoClientArea(hwnd, &margins);
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result) {
  if (eventType != "windows_generic_MSG" && eventType != "windows_dispatcher_MSG")
    return QMainWindow::nativeEvent(eventType, message, result);

  MSG *msg = static_cast<MSG *>(message);

  // Client area = full window. When maximized, clip to the monitor work
  // area so the window does not jump 8px off-screen (WS_THICKFRAME inset).
  if (msg->message == WM_NCCALCSIZE) {
    if (msg->wParam == TRUE) {
      auto *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
      if (IsZoomed(msg->hwnd)) {
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST),
                           &mi)) {
          params->rgrc[0] = mi.rcWork;
        }
      }
    }
    *result = 0;
    return true;
  }

  if (msg->message == WM_GETMINMAXINFO) {
    QMainWindow::nativeEvent(eventType, message, result);
    auto *mmi = reinterpret_cast<MINMAXINFO *>(msg->lParam);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST),
                       &mi)) {
      const RECT &work = mi.rcWork;
      const RECT &mon = mi.rcMonitor;
      mmi->ptMaxPosition.x = work.left - mon.left;
      mmi->ptMaxPosition.y = work.top - mon.top;
      mmi->ptMaxSize.x = work.right - work.left;
      mmi->ptMaxSize.y = work.bottom - work.top;
    }
    *result = 0;
    return true;
  }

  // Do not let DWM paint the native caption on activate (white flash / 1px line).
  if (msg->message == WM_NCACTIVATE) {
    *result = TRUE;
    return true;
  }

  if (msg->message == WM_NCHITTEST) {
    // lParam is native (physical) screen pixels. QWidget geometry / childAt
    // use device-independent pixels. Feeding physical coords into
    // mapFromGlobal() makes most of the window look like a resize edge on
    // 125–200% DPI (only a strip near the origin stays HTCLIENT).
    const long sx = GET_X_LPARAM(msg->lParam);
    const long sy = GET_Y_LPARAM(msg->lParam);
    POINT nativeClient{sx, sy};
    ScreenToClient(msg->hwnd, &nativeClient);
    const qreal dpr = qMax(qreal(1.0), devicePixelRatioF());
    const QPoint pos(qRound(static_cast<qreal>(nativeClient.x) / dpr),
                     qRound(static_cast<qreal>(nativeClient.y) / dpr));
    // Title-bar sidebar toggle. WM_NCHITTEST lParam is *physical* screen px;
    // QWidget::mapToGlobal is logical (DIP). Mixing them made only the
    // button rim register as HTCLIENT — center became HTCAPTION (drag).
    if (btnEditorMenu && btnEditorMenu->isVisible()) {
      const int pad = UiScale::dp(10);
      const QRect btnLocal(btnEditorMenu->mapTo(this, QPoint(0, 0)),
                           btnEditorMenu->size());
      QRect hit = btnLocal.adjusted(-pad, -pad, pad, pad);
      if (m_titleBarWidget) {
        hit.setTop(0);
        hit.setBottom(m_titleBarWidget->height() - 1);
      }
      if (hit.contains(pos)) {
        *result = HTCLIENT;
        return true;
      }
    }
    // Cap in logical px so Icon-Rail / sidebar stay clickable.
    const int borderSize =
        qBound(4, qRound(static_cast<qreal>(winResizeBorderPx(msg->hwnd)) / dpr),
               8);
    const bool zoomed = IsZoomed(msg->hwnd);

    const bool overInteractiveTitle = [&]() {
      if (!m_titleBarWidget || !m_titleBarWidget->isVisible())
        return false;
      if (!m_titleBarWidget->geometry().contains(pos))
        return false;
      QWidget *child =
          m_titleBarWidget->childAt(m_titleBarWidget->mapFrom(this, pos));
      return titleBarRegionIsInteractive(child, m_titleBarWidget);
    }();

    // Interactive title controls (min/max/close, search, tabs) must stay
    // HTCLIENT. Returning HTTOP for the top 6px used to let Win11 paint
    // native caption-button hover (white hairline → black on hover).
    if (overInteractiveTitle) {
      *result = HTCLIENT;
      return true;
    }

    if (!zoomed) {
      const bool left = pos.x() < borderSize;
      const bool right = pos.x() > width() - borderSize;
      const bool top = pos.y() < borderSize;
      const bool bottom = pos.y() > height() - borderSize;
      const bool onEdge = left || right || top || bottom;

      if (onEdge) {
        // Prefer UI clicks over resize when the cursor is on the Icon-Rail,
        // sidebar, library grid, buttons, etc.
        QWidget *hit = childAt(pos);
        if (hitBlocksWindowResize(hit, this)) {
          *result = HTCLIENT;
          return true;
        }
      }

      if (top && left) { *result = HTTOPLEFT; return true; }
      if (top && right) { *result = HTTOPRIGHT; return true; }
      if (bottom && left) { *result = HTBOTTOMLEFT; return true; }
      if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
      if (left) { *result = HTLEFT; return true; }
      if (right) { *result = HTRIGHT; return true; }
      if (top) { *result = HTTOP; return true; }
      if (bottom) { *result = HTBOTTOM; return true; }
    }

    if (m_titleBarWidget && m_titleBarWidget->isVisible()) {
      const QRect titleRect(m_titleBarWidget->mapTo(this, QPoint(0, 0)),
                            m_titleBarWidget->size());
      if (titleRect.contains(pos)) {
        // Never treat the sidebar-toggle rect as caption (window drag).
        if (btnEditorMenu && btnEditorMenu->isVisible()) {
          const QRect btnRect(btnEditorMenu->mapTo(this, QPoint(0, 0)),
                              btnEditorMenu->size());
          if (btnRect.adjusted(-2, -2, 2, 2).contains(pos)) {
            *result = HTCLIENT;
            return true;
          }
        }
        // Full-height sidebar overlays the left title strip. Returning
        // HTCAPTION there stole clicks from SidebarNewNoteBtn / mode menu.
        QWidget *hit = childAt(pos);
        if (hit && hit != m_titleBarWidget &&
            !m_titleBarWidget->isAncestorOf(hit)) {
          *result = HTCLIENT;
          return true;
        }
        if (titleBarRegionIsInteractive(hit, m_titleBarWidget) ||
            (hit && m_titleBarWidget->isAncestorOf(hit) &&
             titleBarRegionIsInteractive(hit, m_titleBarWidget))) {
          *result = HTCLIENT;
          return true;
        }
        // childAt on the button can miss; map through title bar too.
        if (btnEditorMenu && btnEditorMenu->isVisible()) {
          const QPoint inTitle = m_titleBarWidget->mapFrom(this, pos);
          if (btnEditorMenu->geometry().adjusted(-4, -4, 4, 4).contains(inTitle)) {
            *result = HTCLIENT;
            return true;
          }
        }
        *result = HTCAPTION;
        return true;
      }
    }

    *result = HTCLIENT;
    return true;
  }
  return QMainWindow::nativeEvent(eventType, message, result);
}
#endif

void MainWindow::onContentModified() {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const int ms = st.value(QStringLiteral("ui/autoSaveMs"), 1500).toInt();
  if (ms < 0)
    return;
  if (ms == 0) {
    performAutoSave();
    return;
  }
  m_autoSaveTimer->start();
}

void MainWindow::applyToolHotkeys() {
#ifndef Q_OS_ANDROID
  if (!m_editorCenterWidget)
    return;
  for (QShortcut *sc : m_toolHotkeys)
    delete sc;
  m_toolHotkeys.clear();
  auto *topToolbar = qobject_cast<ModernToolbar *>(m_floatingTools);
  for (const ResolvedHotkey &hk : resolvedToolHotkeys()) {
    if (hk.sequence.isEmpty())
      continue;
    auto *sc = new QShortcut(hk.sequence, m_editorCenterWidget);
    sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sc, &QShortcut::activated, this, [this, topToolbar, hk]() {
      QWidget *fw = QApplication::focusWidget();
      if (fw && (qobject_cast<QLineEdit *>(fw) || qobject_cast<QTextEdit *>(fw) ||
                 qobject_cast<QPlainTextEdit *>(fw) ||
                 fw->inherits("QKeySequenceEdit")))
        return;
      if (MultiPageNoteView *noteView = currentNoteView();
          noteView && noteView->isEditingText())
        return;
      if (hk.penPreset) {
        ToolConfig cfg = ToolManager::instance().configFor(ToolMode::Pen);
        cfg.penColor = hk.color;
        cfg.penWidth = hk.width;
        if (ToolManager::instance().activeToolMode() != ToolMode::Pen)
          ToolManager::instance().selectTool(ToolMode::Pen);
        ToolManager::instance().setConfig(cfg);
        if (topToolbar)
          topToolbar->setToolMode(ToolMode::Pen);
        return;
      }
      const ToolMode mode = hk.mode;
      if (!topToolbar) {
        ToolManager::instance().selectTool(mode);
        return;
      }
      const QList<RailSlot> rail = topToolbar->railSlots();
      int idx = -1;
      for (int i = 0; i < rail.size(); ++i) {
        if (rail[i].mode == mode) {
          idx = i;
          break;
        }
      }
      if (idx >= 0)
        topToolbar->applyRailSlot(idx);
      else {
        ToolManager::instance().selectTool(mode);
        topToolbar->setToolMode(mode);
      }
    });
    m_toolHotkeys.append(sc);
  }
#endif
}

void MainWindow::applyAutoSavePrefs() {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const int ms = st.value(QStringLiteral("ui/autoSaveMs"), 1500).toInt();
  if (ms < 0) {
    if (m_autoSaveTimer)
      m_autoSaveTimer->stop();
    if (m_a4SaveDebounce)
      m_a4SaveDebounce->stop();
    return;
  }
  const int interval = (ms == 0) ? 1 : ms;
  if (m_autoSaveTimer)
    m_autoSaveTimer->setInterval(interval);
  if (m_a4SaveDebounce)
    m_a4SaveDebounce->setInterval(interval);
}

void MainWindow::performAutoSave() {
  CanvasView *cv = getCurrentCanvas();
  if (cv) {
    cv->saveToFile();
    updateSidebarBadges();
  }
}
CanvasView *MainWindow::getCurrentCanvas() {
  if (!m_editorTabs) return nullptr;
  QWidget *current = m_editorTabs->currentWidget();
  if (!current) return nullptr;
  // Direct cast (when not wrapped)
  if (auto *cv = qobject_cast<CanvasView *>(current))
    return cv;
  // Search inside wrapper widget (e.g. canvas + overlay button)
  return current->findChild<CanvasView *>();
}

void MainWindow::refreshSidebarSearchHint() {
#ifndef Q_OS_ANDROID
  if (!m_sidebarSearch)
    return;
  m_sidebarSearch->setPlaceholderText(
      m_libraryExplorerMode ? QStringLiteral("Dateien & Ordner filtern...")
                            : QStringLiteral("Bibliothek filtern…"));
  m_sidebarSearch->setToolTip(
      QStringLiteral("Nav-Einträge filtern (Notizen suchen: Ctrl+K)"));
  const bool darkNav = BlopTheme::instance().isDark();
  const QColor fg =
      darkNav ? QColor(0x9A, 0xA3, 0xB2) : BlopStyle::paperInkMuted();
  for (QAction *a : m_sidebarSearch->actions()) {
    auto *wa = qobject_cast<QWidgetAction *>(a);
    if (!wa)
      continue;
    if (auto *lbl = qobject_cast<QLabel *>(wa->defaultWidget())) {
      lbl->setPixmap(
          createModernIcon(QStringLiteral("search"), fg)
              .pixmap(UiScale::dp(14), UiScale::dp(14)));
    }
  }
#endif
}

void MainWindow::applyTheme() {
  // Keep library shell accent aligned with BlopTheme (Settings accent tiles).
  {
    const QColor themeAcc = BlopTheme::accentPrimary();
    if (themeAcc.isValid())
      m_currentAccentColor = themeAcc;
  }
  // v3.17.5: gate against no-op invocations. applyTheme() is the central
  // QSS factory and currently issues ~30 setStyleSheet() calls + Android
  // icon-tinting work; calling it when nothing actually changed costs
  // hundreds of ms on Android. We key on (accent, mode) so a Light/Dark
  // toggle or an accent change still re-applies, but back-to-back
  // applyTheme() invocations from the same state become free.
  const QRgb accentKey = m_currentAccentColor.rgba();
  const int modeKey = static_cast<int>(BlopTheme::instance().mode());
  if (m_themeApplied && accentKey == m_lastAppliedAccentRgb &&
      modeKey == m_lastAppliedModeKey) {
    return;
  }
  m_lastAppliedAccentRgb = accentKey;
  m_lastAppliedModeKey = modeKey;
  m_themeApplied = true;
  QString c = m_currentAccentColor.name();
  QString c_light = m_currentAccentColor.lighter(130).name();
#ifdef Q_OS_ANDROID
  const QString c_scrollPress = m_currentAccentColor.darker(118).name();
  const char *sbW = "12px";
  const char *sbH = "12px";
#endif
  if (m_fileListView)
    m_fileListView->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
  if (m_libraryIconRail)
    m_libraryIconRail->setAccentColor(m_currentAccentColor);
#endif
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
#ifndef Q_OS_ANDROID
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    tb->setAccentColor(editorOpen ? NoteChrome::accent()
                                  : m_currentAccentColor);
#else
    tb->setAccentColor(m_currentAccentColor);
#endif
  }
  if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    const bool editorOpen =
        m_documentTabBar && m_documentTabBar->noteChromeMode();
    phone->setAccentColor(editorOpen ? NoteChrome::accent()
                                     : m_currentAccentColor);
  }
  if (m_documentTabBar) {
#ifndef Q_OS_ANDROID
    if (m_documentTabBar->noteChromeMode())
      m_documentTabBar->setAccentColor(NoteChrome::accent());
    else
#endif
      m_documentTabBar->setAccentColor(m_currentAccentColor);
  }
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->setAccentColor(
#ifndef Q_OS_ANDROID
          (m_documentTabBar && m_documentTabBar->noteChromeMode())
              ? NoteChrome::accent()
              :
#endif
              m_currentAccentColor);
    if (m_noteLeftRail)
      m_noteLeftRail->setAccentColor(
#ifndef Q_OS_ANDROID
          (m_documentTabBar && m_documentTabBar->noteChromeMode())
              ? NoteChrome::accent()
              :
#endif
              m_currentAccentColor);
    if (m_penPresetBar) {
      const bool editorOpen =
          m_documentTabBar && m_documentTabBar->noteChromeMode();
      m_penPresetBar->setAccentColor(editorOpen ? NoteChrome::accent()
                                                : m_currentAccentColor);
    }
    if (m_radialFab)
      m_radialFab->setAccentColor(m_currentAccentColor);
    if (m_libraryTagsPanel)
      m_libraryTagsPanel->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
    if (m_libraryExplorer)
      m_libraryExplorer->setAccentColor(m_currentAccentColor);
#endif
    if (m_libraryOrgBar)
      m_libraryOrgBar->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
    if (m_libraryListHeader)
      m_libraryListHeader->syncTheme();
#endif

  // Main window fill — true black in dark mode (via BlopTheme tokens).
  QString style =
      QString(
          "QMainWindow { background-color: %3; } "
          "* { outline: none; } "
          "QListView { background: transparent; border: none; outline: 0; } "
          "QTabWidget::pane { border: 0; background: %3; } "
          "QTabBar::tab { background: %3; color: #888; padding: 10px "
          "25px; border-top-left-radius: 12px; border-top-right-radius: 12px; "
          "margin-right: 2px;} "
          "QTabBar::tab:selected { background: %1; color: white; } ")
          .arg(c, c_light);
#ifdef Q_OS_ANDROID
  style += QString(
      "QScrollBar:vertical {"
      "  border: none;"
      "  background: rgba(255,255,255,0.05);"
      "  width: %3;"
      "  margin: 0px;"
      "  border-radius: 5px;"
      "}"
      "QScrollBar::handle:vertical {"
      "  background: rgba(255,255,255,0.28);"
      "  min-height: 48px;"
      "  border-radius: 5px;"
      "  margin: 2px 1px;"
      "}"
      "QScrollBar::handle:vertical:hover { background: %1; }"
      "QScrollBar::handle:vertical:pressed { background: %2; }"
      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
      "  border: none; background: none; height: 0px; width: 0px;"
      "}"
      "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
      "  background: transparent;"
      "}"
      "QScrollBar:horizontal {"
      "  border: none;"
      "  background: rgba(255,255,255,0.05);"
      "  height: %4;"
      "  margin: 0px;"
      "  border-radius: 5px;"
      "}"
      "QScrollBar::handle:horizontal {"
      "  background: rgba(255,255,255,0.28);"
      "  min-width: 48px;"
      "  border-radius: 5px;"
      "  margin: 1px 2px;"
      "}"
      "QScrollBar::handle:horizontal:hover { background: %1; }"
      "QScrollBar::handle:horizontal:pressed { background: %2; }"
      "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {"
      "  border: none; background: none; width: 0px; height: 0px;"
      "}"
      "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {"
      "  background: transparent;"
      "}")
      .arg(c_light, c_scrollPress, QLatin1String(sbW), QLatin1String(sbH));
#endif
  // v3.17.1: route through BlopTheme::themed so Light mode swaps the
  // dark surface hex (#0D0B14, #201E2E, #888, #E0E0E0) for light tokens
  // while leaving %1/%2 accent placeholders intact.
  this->setStyleSheet(BlopTheme::themed(style));

  if (m_sidebarContainer) {
    // No hairline when the title bar is charcoal — a light seam would cut the
    // continuous dark chrome band (header + title bar). Body contrast is enough.
    const bool onDashboard =
        m_shellStack && m_shellStack->currentIndex() == 0;
    const bool darkChrome =
        BlopStyle::libraryTitleBar().lightness() < 148;
    const bool showLibrarySeam =
        !darkChrome && !BlopTheme::instance().isDark() && !onDashboard;
#ifndef Q_OS_ANDROID
    Q_UNUSED(showLibrarySeam);
#endif
    m_sidebarContainer->setStyleSheet(
        QStringLiteral(
            "QWidget#SidebarContainer {"
            "  background-color: %1;"
            "  border: none;"
            "  %2"
            "}")
#ifdef Q_OS_ANDROID
            .arg(BlopStyle::librarySidebar().name(QColor::HexRgb),
                 showLibrarySeam
                     ? QStringLiteral("border-right: 1px solid %1;")
                           .arg(BlopStyle::paperBorder().name(QColor::HexRgb))
                     : QStringLiteral(""))
#else
            // Desktop shell: sidebar merges into the dark L-frame — no seam.
            .arg(BlopShell::frameColor().name(QColor::HexRgb), QStringLiteral(""))
#endif
        );
  }
  if (m_sidebarStrip)
    m_sidebarStrip->setStyleSheet(
        QStringLiteral(
            "background-color: %1; border: none;")
            .arg(BlopStyle::obsidianNav().name(QColor::HexRgb)));
#ifndef Q_OS_ANDROID
  if (m_sidebarSearchWrap) {
    m_sidebarSearchWrap->setStyleSheet(QStringLiteral(
        "QWidget#SidebarSearchWrap { background: transparent; border: none; }"));
  }
  if (m_sidebarSearch) {
    const bool darkNav = BlopTheme::instance().isDark();
    const QString acc = m_currentAccentColor.name(QColor::HexRgb);
    const QString ink = darkNav ? QStringLiteral("#E8EAF0")
                                : BlopStyle::paperInk().name(QColor::HexRgb);
    const QString bd =
        darkNav ? QStringLiteral("rgba(255,255,255,0.07)")
                : BlopStyle::paperBorder().name(QColor::HexRgb);
    const QString focusBg =
        darkNav ? QStringLiteral("rgba(255,255,255,0.03)")
                : BlopStyle::paperHover().name(QColor::HexRgb);
    m_sidebarSearch->setStyleSheet(QStringLiteral(
        "QLineEdit#SidebarSearch {"
        "  background: transparent; color: %5;"
        "  border: 1px solid %6; border-radius: 8px;"
        "  padding: 0 12px 0 8px; font-size: 13px;"
        "  selection-background-color: rgba(%1,%2,%3,0.35);"
        "}"
        "QLineEdit#SidebarSearch:focus {"
        "  border: 1px solid %4;"
        "  background: %7;"
        "}")
                                       .arg(m_currentAccentColor.red())
                                       .arg(m_currentAccentColor.green())
                                       .arg(m_currentAccentColor.blue())
                                       .arg(acc, ink, bd, focusBg));
    QPalette pal = m_sidebarSearch->palette();
    pal.setColor(QPalette::PlaceholderText,
                 darkNav ? QColor(0x9A, 0xA3, 0xB2)
                         : BlopStyle::paperInkMuted());
    m_sidebarSearch->setPalette(pal);
    refreshSidebarSearchHint();
  }
  {
    const bool darkHeader =
        BlopStyle::libraryTitleBar().lightness() < 148;
    if (QWidget *header =
            findChild<QWidget *>(QStringLiteral("SidebarNavHeader"))) {
      header->setStyleSheet(QStringLiteral(
          "QWidget#SidebarNavHeader {"
          "  background: %1; border: none;"
          "}")
                                .arg(BlopStyle::libraryTitleBar().name(
                                    QColor::HexRgb)));
    }
    if (m_sidebarModeBtn) {
      const QString ink =
          darkHeader ? QStringLiteral("#E8EAF0")
                     : BlopStyle::paperInk().name(QColor::HexRgb);
      const QString acc = m_currentAccentColor.name(QColor::HexRgb);
      m_sidebarModeBtn->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: transparent; border: none; color: %1;"
          "  font-size: 14px; font-weight: 700; text-align: left; padding: 0;"
          "}"
          "QPushButton:hover { color: %2; }")
                                          .arg(ink, acc));
    }
    refreshSidebarHeaderChrome();
  }
  refreshLibraryModeSwitchChrome();
  refreshSidebarCloudSectionChrome();
#endif
  if (m_navSidebar)
    m_navSidebar->setStyleSheet(
#ifdef Q_OS_ANDROID
        "QListWidget { background-color: transparent; border: none; outline: "
        "0; margin-left: 6px; margin-right: 6px; padding: 3px 1px; } "
        "QListWidget::item { border: none; }");
#else
        "QListWidget { background-color: transparent; border: none; outline: "
        "0; margin-left: 8px; margin-right: 8px; padding: 2px 1px; } QListWidget::item { border: "
        "none; }");
#endif
#ifndef Q_OS_ANDROID
  if (m_documentTabBar && m_documentTabBar->noteChromeMode())
    applyLibraryNoteFrame(true);
#endif

  if (m_pageSettingsCard)
    refreshPageSettingsTheme();

  if (m_titleBarWidget) {
    // Keep overview purple chrome; while editing, NoteChrome owns the shell.
    // Auth/login always forces dark Study chrome via refreshNoteTitleChrome.
    bool editorChrome = false;
#ifndef Q_OS_ANDROID
    if (m_documentTabBar && m_documentTabBar->noteChromeMode())
      editorChrome = true;
    refreshNoteTitleChrome(editorChrome);
#else
    Q_UNUSED(editorChrome);
#endif
  }

  // Overview: library chrome. Density follows the device — phone stays
  // touch-sized, desktop keeps the quieter Drawboard action bar.
  if (m_overviewContainer) {
    const bool phoneLibrary = UiScale::isAndroidPhoneUi(this);
    const QString titleSize = phoneLibrary ? QStringLiteral("22")
                                           : QStringLiteral("24");
    const QString searchH =
        QString::number(UiScale::dp(BlopStyle::touchTargetMinDp()));
    const QString btnH =
        QString::number(UiScale::dp(BlopStyle::touchTargetMinDp()));
#ifndef Q_OS_ANDROID
    // Desktop: paper ink on paper, light ink on dark content pane.
    const bool darkLib = BlopTheme::instance().isDark();
    const QString text =
        darkLib ? BlopTheme::textPrimary().name(QColor::HexRgb)
                : QStringLiteral("#111827");
    const QString muted =
        darkLib ? QStringLiteral("rgba(255,255,255,0.08)")
                : BlopStyle::paperHover().name(QColor::HexRgb);
    const QString border =
        darkLib ? QStringLiteral("rgba(255,255,255,0.12)")
                : BlopStyle::paperBorder().name(QColor::HexRgb);
    const QString sub =
        darkLib ? BlopTheme::textSecondary().name(QColor::HexRgb)
                : BlopStyle::paperInkMuted().name(QColor::HexRgb);
    const QString folderHover =
        darkLib ? QStringLiteral("rgba(255,255,255,0.06)")
                : QStringLiteral("rgba(0,0,0,0.06)");
    const QString folderIdle =
        darkLib ? QStringLiteral("rgba(255,255,255,0.04)")
                : QStringLiteral("rgba(0,0,0,0.03)");
#else
    const QString text = BlopTheme::textPrimary().name(QColor::HexRgb);
    const QString muted = BlopTheme::surfaceMuted().name(QColor::HexRgb);
    const QString border = BlopTheme::borderSubtle().name(QColor::HexArgb);
    const QString pageBg = libraryPageBackground().name(QColor::HexRgb);
    const QString mainWell = pageBg;
    const QString sub = BlopTheme::textSecondary().name(QColor::HexRgb);
    const QString folderHover = QStringLiteral("rgba(0,0,0,0.06)");
    const QString folderIdle = QStringLiteral("rgba(0,0,0,0.03)");
#endif
    const QString folderQss = phoneLibrary
        ? QStringLiteral(
              "QPushButton#overviewBtnNewFolder {"
              "  background-color: %4; color: %1;"
              "  border-radius: 10px; padding: 0;"
              "  border: 1px solid %2; min-width: 44px; max-width: 44px;"
              "  min-height: 44px; max-height: 44px;"
              "}"
              "QPushButton#overviewBtnNewFolder:hover {"
              "  background-color: %5; border-color: %3; }")
              .arg(text, border, c, folderIdle, folderHover)
        : QStringLiteral(
              "QPushButton#overviewBtnNewFolder,"
              "QPushButton#overviewBtnTags {"
              "  background-color: %5; color: %1; border-radius: 10px;"
              "  padding: 0 16px; font-weight: 600; font-size: 13px;"
              "  border: 1px solid %2; min-height: %3px; max-height: %3px;"
              "}"
              "QPushButton#overviewBtnNewFolder:hover,"
              "QPushButton#overviewBtnTags:hover {"
              "  background-color: %6; border-color: %4; }")
              .arg(text, border, btnH, c, folderIdle, folderHover);
    const QString radMd =
        QString::number(UiScale::dp(BlopStyle::radiusMdDp()));
    const QString radLg =
        QString::number(UiScale::dp(BlopStyle::radiusLgDp()));
    // Theme refresh rebuilds labels/search; outer corner radii via syncLibraryShellCorners.
    QString overviewQss = QStringLiteral(
        "QLabel#overviewLibraryTitle {"
        "  color: %1; font-size: %2px; font-weight: 700;"
        "  letter-spacing: -0.4px; background: transparent;"
        "}"
        "QLabel#overviewLibrarySubtitle {"
        "  color: %3; font-size: 12px; font-weight: 500;"
        "  background: transparent;"
        "}"
        "QLabel#overviewEmptyTitle {"
        "  color: %1; font-size: 15px; font-weight: 650;"
        "  background: transparent;"
        "}"
        "QLabel#overviewEmptySubtitle {"
        "  color: %3; font-size: 12px; font-weight: 500;"
        "  background: transparent;"
        "}"
        "QPushButton#overviewEmptyCta {"
        "  background: transparent; color: %4;"
        "  border: 1px solid %5; border-radius: %6px;"
        "  padding: 0 16px; font-size: 13px; font-weight: 600;"
        "}");
    overviewQss =
        overviewQss.arg(text, titleSize, sub, c, border, radMd);
    const bool darkSearch = BlopTheme::instance().isDark();
    const QString searchBg =
        phoneLibrary ? muted
                     : (darkSearch ? QStringLiteral("#2A2E38")
                                   : QStringLiteral("#F3F4F6"));
    const QString searchPx =
        phoneLibrary ? searchH : QString::number(UiScale::dp(36));
    const QString searchRad =
        phoneLibrary ? radLg : QString::number(UiScale::dp(8));
    overviewQss += QStringLiteral(
                       "QWidget#overviewSearchFrame {"
                       "  background-color: %1; border: 1px solid transparent;"
                       "  border-radius: %2px;"
                       "}"
                       "QWidget#overviewSearchFrame:focus-within {"
                       "  border: 1px solid %3;"
                       "}"
                       "QLineEdit#overviewSearchBar {"
                       "  background: transparent; color: %4; border: none;"
                       "  padding: 0; font-size: 13px;"
                       "  min-height: %5px; max-height: %5px;"
                       "}")
                       .arg(searchBg, searchRad, c, text, searchPx);
#ifndef Q_OS_ANDROID
    const QString ctaBg = darkSearch ? c : QStringLiteral("#2563EB");
    const QString ctaHover =
        darkSearch ? c : QStringLiteral("#1D4ED8");
    overviewQss += QStringLiteral(
                       "QPushButton#overviewBtnNewNote {"
                       "  background: %1; color: #FFFFFF; border: none;"
                       "  border-radius: %3px; padding: 0 14px;"
                       "  font-size: 13px; font-weight: 500;"
                       "  min-width: %5px;"
                       "  min-height: %2px; max-height: %2px;"
                       "}"
                       "QPushButton#overviewBtnNewNote:hover { background: %4; }")
                       .arg(ctaBg, searchPx, searchRad, ctaHover)
                       .arg(UiScale::dp(120));
#endif
    overviewQss += QStringLiteral(
                       "QPushButton#overviewEmptyCta:hover {"
                       "  background: rgba(%2,%3,%4,0.12); border-color: %1; }")
                       .arg(c_light)
                       .arg(m_currentAccentColor.red())
                       .arg(m_currentAccentColor.green())
                       .arg(m_currentAccentColor.blue());
    overviewQss += folderQss;
#ifndef Q_OS_ANDROID
    // Keep paper hexes literal — BlopTheme::themed() remaps #000000 and
    // would fight the fixed K paper palette.
    overviewQss += QStringLiteral(
        "QListView, QListView::viewport {"
        "  background: transparent; border: none;"
        "}"
        "QListView::item { background: transparent; }");
    m_libraryOverviewChromeQss = overviewQss;
    syncLibraryShellCorners();
#else
    m_overviewContainer->setStyleSheet(BlopTheme::themed(overviewQss));
#endif
    // Child widgets that got a one-shot stylesheet in setupUi would otherwise
    // keep dark-only colors in Light mode. Object-name rules on the container
    // own the look after this.
    if (m_lblLibraryTitle)
      m_lblLibraryTitle->setStyleSheet(QString());
    if (m_lblLibrarySubtitle)
      m_lblLibrarySubtitle->setStyleSheet(QString());
    if (m_overviewSearchBar)
      m_overviewSearchBar->setStyleSheet(QString());
    // Der Such-Rahmen bekam beim setupUi ein einmaliges Literal-Stylesheet
    // (darkLib damals fixiert) — ohne Clear bleibt er nach einem
    // Theme-Wechsel weiss.
    if (auto *frame = m_overviewContainer->findChild<QWidget *>(
            QStringLiteral("overviewSearchFrame")))
      frame->setStyleSheet(QString());
    if (auto *folderBtn = m_overviewContainer->findChild<QPushButton *>(
            QStringLiteral("overviewBtnNewFolder")))
      folderBtn->setStyleSheet(QString());
    if (auto *noteBtn = m_overviewContainer->findChild<QPushButton *>(
            QStringLiteral("overviewBtnNewNote")))
      noteBtn->setStyleSheet(QString());
#ifndef Q_OS_ANDROID
    if (m_libraryOrgBar) {
      if (QPushButton *sortBtn = m_libraryOrgBar->sortButton()) {
        sortBtn->setMinimumWidth(0);
        sortBtn->setMaximumWidth(QWIDGETSIZE_MAX);
        sortBtn->setFixedHeight(UiScale::dp(32));
      }
      m_libraryOrgBar->setAccentColor(m_currentAccentColor);
    }
    if (m_libraryListHeader)
      m_libraryListHeader->syncTheme();
#endif
  }

  if (m_btnSidebarSettings) {
    m_btnSidebarSettings->setStyleSheet(BlopTheme::themed(
        QString(
            "QPushButton { background: transparent; color: #888; border: none; "
            "font-size: 10px; padding: 0; text-align: left; } "
            "QPushButton:hover { color: %1; }")
            .arg(c)));
  }
  if (m_lblSidebarUser) {
    m_lblSidebarUser->setStyleSheet(QStringLiteral(
        "font-size: 12px; font-weight: 600; color: %1; background: transparent;")
                                        .arg(BlopTheme::textPrimary().name(
                                            QColor::HexRgb)));
  }
  if (m_lblSidebarAvatar) {
    m_lblSidebarAvatar->setStyleSheet(
        QString("background: rgba(%1,%2,%3,0.30); "
                "border-radius: 10px; color: white; font-weight: 700; font-size: 12px;")
            .arg(m_currentAccentColor.red())
            .arg(m_currentAccentColor.green())
            .arg(m_currentAccentColor.blue()));
  }
#ifndef Q_OS_ANDROID
  if (m_btnLibraryGrid && m_btnLibraryList) {
    const bool dark = BlopTheme::instance().isDark();
    const QColor on = dark ? QColor(QStringLiteral("#60A5FA"))
                           : (m_currentAccentColor.isValid()
                                  ? m_currentAccentColor
                                  : BlopTheme::accentPrimary());
    const QColor off = dark ? QColor(0x9A, 0xA3, 0xB2)
                            : BlopStyle::paperInkMuted();
    const bool listMode = m_libraryListMode;
    const QString viewQss = dark
        ? QStringLiteral(
              "QPushButton { background: transparent; border: none; border-radius: 6px; }"
              "QPushButton:checked {"
              "  background: rgba(59,130,246,0.2);"
              "  border: 1px solid rgba(59,130,246,0.4);"
              "}"
              "QPushButton:hover:!checked { background: rgba(255,255,255,0.06); }")
        : QStringLiteral(
              "QPushButton { background: transparent; border: none; border-radius: 6px; }"
              "QPushButton:checked { background: #EFF6FF; }"
              "QPushButton:hover:!checked { background: #F3F4F6; }");
    m_btnLibraryGrid->setStyleSheet(viewQss);
    m_btnLibraryList->setStyleSheet(viewQss);
    m_btnLibraryGrid->setIcon(
        createModernIcon(QStringLiteral("grid_tiles"), listMode ? off : on));
    m_btnLibraryList->setIcon(
        createModernIcon(QStringLiteral("list_lines"), listMode ? on : off));
  }
#endif
#ifdef Q_OS_ANDROID
  // v3.17.5: cache per (resourcePath, tint.rgba()). loadTightIcon is O(W*H)
  // twice (crop + tint) and was previously run from scratch on every
  // applyTheme(), even when the user only toggled an unrelated checkbox.
  // The cache is static-local so it persists across applyTheme() calls
  // for the entire process lifetime; size is bounded by the number of
  // distinct icon-PNGs in the Android UI (~6) times distinct accents (4).
  static QHash<QPair<QString, QRgb>, QIcon> s_tightIconCache;
  auto loadTightIcon = [](const QString &resourcePath, const QIcon &fallback,
                          const QColor &tint) -> QIcon {
    const QRgb tintKey = tint.isValid() ? tint.rgba() : 0;
    const auto key = qMakePair(resourcePath, tintKey);
    auto it = s_tightIconCache.constFind(key);
    if (it != s_tightIconCache.constEnd())
      return *it;
    QPixmap pm(resourcePath);
    if (pm.isNull())
      return fallback;
    QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
    int minX = img.width(), minY = img.height(), maxX = -1, maxY = -1;
    for (int y = 0; y < img.height(); ++y) {
      const QRgb *row = reinterpret_cast<const QRgb *>(img.scanLine(y));
      for (int x = 0; x < img.width(); ++x) {
        if (qAlpha(row[x]) > 8) {
          minX = qMin(minX, x);
          minY = qMin(minY, y);
          maxX = qMax(maxX, x);
          maxY = qMax(maxY, y);
        }
      }
    }
    if (maxX < minX || maxY < minY) {
      QIcon ic(pm);
      s_tightIconCache.insert(key, ic);
      return ic;
    }
    QRect crop(minX, minY, maxX - minX + 1, maxY - minY + 1);
    const int pad = 2;
    crop.adjust(-pad, -pad, pad, pad);
    crop = crop.intersected(QRect(0, 0, img.width(), img.height()));
    QImage out = img.copy(crop).convertToFormat(QImage::Format_ARGB32);
    if (tint.isValid()) {
      // Accent filter for PNG buttons: bias brighter pixels toward accent.
      for (int y = 0; y < out.height(); ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
          QColor px = QColor::fromRgba(row[x]);
          if (px.alpha() == 0)
            continue;
          const int light = qGray(px.red(), px.green(), px.blue());
          if (light >= 70) {
            const qreal mix = (light >= 130) ? 0.60 : 0.28;
            const int r = int(px.red() * (1.0 - mix) + tint.red() * mix);
            const int g = int(px.green() * (1.0 - mix) + tint.green() * mix);
            const int b = int(px.blue() * (1.0 - mix) + tint.blue() * mix);
            row[x] = qRgba(r, g, b, px.alpha());
          }
        }
      }
    }
    QIcon ic(QPixmap::fromImage(out));
    s_tightIconCache.insert(key, ic);
    return ic;
  };
  if (m_btnAndroidToolbarMenu) {
    m_btnAndroidToolbarMenu->setStyleSheet(
        BlopStyle::toolButtonAccentQss(m_currentAccentColor));
    QIcon menuIcon = loadTightIcon(":/assets/android_btn_menu.png",
                                   createModernIcon("menu_pill", QColor("#C8CDDC")),
                                   m_currentAccentColor);
    m_btnAndroidToolbarMenu->setIcon(menuIcon);
  }
  if (m_btnAndroidToolbarExport) {
    m_btnAndroidToolbarExport->setHoverScaleEnabled(false);
    m_btnAndroidToolbarExport->setStyleSheet(
        BlopStyle::toolButtonAccentQss(m_currentAccentColor));
    m_btnAndroidToolbarExport->setFixedSize(UiScale::dp(56), UiScale::dp(32));
    m_btnAndroidToolbarExport->setIconSize(QSize(UiScale::dp(56), UiScale::dp(32)));
    m_btnAndroidToolbarExport->setIcon(
        createModernIcon("more_pill", QColor("#C8CDDC")));
  }
  if (m_btnAndroidToolbarPageManager) {
    m_btnAndroidToolbarPageManager->setStyleSheet(
        BlopStyle::toolButtonAccentQss(m_currentAccentColor));
    QIcon pagesIcon = loadTightIcon(":/assets/android_btn_pages.png",
                                    createModernIcon("pages_pill", QColor("#C8CDDC")),
                                    m_currentAccentColor);
    m_btnAndroidToolbarPageManager->setIcon(pagesIcon);
  }
  if (m_mainContentStack)
    applyAndroidTabStyles(m_mainContentStack->currentIndex());
#endif
  refreshTopNavChrome();
}

void MainWindow::updateTheme(QColor accentColor) {
  m_currentAccentColor = accentColor;
  applyTheme();
}
void MainWindow::onItemSizeChanged(int value) {
  m_currentProfile.iconSize = value;
  updateGrid();
}
void MainWindow::onGridSpacingChanged(int value) {
  m_currentProfile.gridSpacing = value;
  updateGrid();
}

void MainWindow::updateGrid() {
  if (!m_fileListView)
    return;

#ifndef Q_OS_ANDROID
  // List header owns sort; hide the org-bar Sortieren dropdown in list mode.
  if (m_libraryOrgBar) {
    if (QPushButton *sortBtn = m_libraryOrgBar->sortButton())
      sortBtn->setVisible(!m_libraryListMode);
  }
#endif

  // Real Android phones and BLOP_SIMULATE_ANDROID_PHONE=1 use the denser
  // column-fit tile sizing so the main library stays usable on narrow widths.
  const bool phoneGrid = UiScale::isAndroidPhoneUi(this);
#ifdef Q_OS_ANDROID
  const bool usePhoneGrid = true;
  Q_UNUSED(phoneGrid);
#else
  const bool usePhoneGrid = phoneGrid;
#endif
  if (usePhoneGrid) {
    int screenWidth = 0;
    if (m_fileListView->viewport())
      screenWidth = m_fileListView->viewport()->width();
    if (screenWidth <= 0)
      screenWidth = m_fileListView->width();
    if (screenWidth <= 0)
      screenWidth = QApplication::primaryScreen()->availableGeometry().width();

#ifndef Q_OS_ANDROID
    // Phone-sim on desktop still honors the library list toggle.
    if (m_libraryListMode) {
      const int itemWidth = qMax(UiScale::dp(240), screenWidth);
      const int itemHeight = UiScale::dp(40);
      m_fileListView->setListRows(true);
      m_fileListView->setSpacing(0);
      m_fileListView->setItemSize(QSize(itemWidth, itemHeight));
      m_fileListView->setIconSize(QSize(UiScale::dp(24), UiScale::dp(24)));
      m_fileListView->setUniformItemSizes(true);
      m_fileListView->setGridSize(QSize(itemWidth, itemHeight));
      m_fileListView->doItemsLayout();
      if (m_libraryListHeader)
        m_libraryListHeader->setVisible(true);
      return;
    }
    m_fileListView->setListRows(false);
    if (m_libraryListHeader)
      m_libraryListHeader->setVisible(false);
#endif

    int s = m_currentProfile.iconSize;
    if (s <= 20)
      s = 100;
    s = qMax(s, UiScale::dp(140));

    int spacing = m_currentProfile.gridSpacing;
    if (spacing <= 0)
      spacing = 20;
    spacing = qMax(spacing, UiScale::dp(16));

    m_fileListView->setSpacing(spacing);

    int avail = screenWidth;
    int columns = (avail - spacing) / (s + spacing);
    if (columns < 1)
      columns = 1;
    if (columns > 6)
      columns = 6;

    int totalSpacing = (columns + 1) * spacing;
    int itemWidth = (avail - totalSpacing) / columns;
    while (itemWidth < 64 && columns > 1) {
      columns--;
      totalSpacing = (columns + 1) * spacing;
      itemWidth = (avail - totalSpacing) / columns;
    }
    itemWidth = qMax(itemWidth, UiScale::dp(120));
    const int itemHeight = itemWidth;

    m_fileListView->setItemSize(QSize(itemWidth, itemHeight));
    m_fileListView->setIconSize(QSize(itemWidth, itemWidth));
    m_fileListView->setGridSize(QSize(itemWidth + spacing, itemHeight + spacing));
    m_fileListView->setUniformItemSizes(true);
  } else {
    // Desktop K Hauptmenü: denser 6–8 column paper cards (title + date).
    int screenWidth = 0;
    if (m_fileListView->viewport())
      screenWidth = m_fileListView->viewport()->width();
    if (screenWidth <= 0)
      screenWidth = m_fileListView->width();
    if (screenWidth <= 0)
      screenWidth = 960;

    int spacing = m_currentProfile.gridSpacing;
    if (spacing <= 0)
      spacing = 6;
    spacing = qBound(UiScale::dp(4), spacing, UiScale::dp(8));

    if (m_libraryListMode) {
      const int itemWidth = qMax(UiScale::dp(240), screenWidth);
      const int itemHeight = UiScale::dp(40);
      m_fileListView->setListRows(true);
      m_fileListView->setSpacing(0);
      m_fileListView->setItemSize(QSize(itemWidth, itemHeight));
      m_fileListView->setIconSize(QSize(UiScale::dp(24), UiScale::dp(24)));
      m_fileListView->setUniformItemSizes(true);
      m_fileListView->setGridSize(QSize(itemWidth, itemHeight));
      m_fileListView->doItemsLayout();
#ifndef Q_OS_ANDROID
      if (m_libraryListHeader)
        m_libraryListHeader->setVisible(true);
#endif
      return;
    }

    m_fileListView->setListRows(false);
#ifndef Q_OS_ANDROID
    if (m_libraryListHeader)
      m_libraryListHeader->setVisible(false);
#endif
    // Fixed paper cards: 160×200, 16dp gutter, as many columns as fit.
    spacing = UiScale::dp(16);
    const int tileW = UiScale::dp(160);
    const int tilePitch = tileW + spacing;
    const int columns = qMax(1, screenWidth / qMax(1, tilePitch));
    const int totalSpacing = (columns + 1) * spacing;
    int itemWidth = (screenWidth - totalSpacing) / columns;
    itemWidth = qMax(tileW, itemWidth);
    const int itemHeight = UiScale::dp(200);

    m_fileListView->setSpacing(spacing);
    m_fileListView->setItemSize(QSize(itemWidth, itemHeight));
    m_fileListView->setIconSize(QSize(itemWidth, itemWidth));
    m_fileListView->setUniformItemSizes(true);
    m_fileListView->setGridSize(QSize(itemWidth + spacing, itemHeight + spacing));
  }
}

void MainWindow::setLibraryDensity(int density) {
  density = qBound(0, density, 2);
  if (m_libraryDensity == density)
    return;
  m_libraryDensity = density;
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.setValue(QStringLiteral("ui/libraryDensity"), density);
  updateGrid();
  if (m_fileListView && m_fileListView->viewport())
    m_fileListView->viewport()->update();
}

void MainWindow::showLibrarySizeMenu(const QPoint &globalPos) {
  if (!m_fileListView)
    return;
  auto item = [this](const QString &label, int density) {
    BlopInWindowMenu::Item it;
    it.label = label;
    it.checkable = true;
    it.checked = (m_libraryDensity == density);
    it.handler = [this, density]() { setLibraryDensity(density); };
    return it;
  };
  BlopInWindowMenu::Item header;
  header.label = QStringLiteral("ANSICHTSDICHTE");
  header.header = true;
  BlopInWindowMenu::show(
      m_fileListView, globalPos,
      {header, item(QStringLiteral("Klein"), 0),
       item(QStringLiteral("Mittel"), 1), item(QStringLiteral("Groß"), 2)});
}

void MainWindow::applyProfile(const UiProfile &profile) {
  m_currentProfile = profile;
  updateGrid();
  if (m_fileListView)
    m_fileListView->viewport()->update();

  ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
  if (tb) {
#ifdef Q_OS_ANDROID
    // Persist the toolbar style chosen in Settings per profile.
    if (profile.toolbarStyle == 1) {
      tb->setStyle(ModernToolbar::Radial);
      tb->setRadialType(ModernToolbar::FullCircle);
    } else {
      tb->setStyle(ModernToolbar::Normal);
    }
#endif
    if (tb->currentStyle() == ModernToolbar::Radial)
      tb->setScale(profile.toolbarScale);
    if (m_sliderToolbarScale) {
      m_sliderToolbarScale->blockSignals(true);
      m_sliderToolbarScale->setValue(profile.toolbarScale * 100);
      m_sliderToolbarScale->blockSignals(false);
    }
  }

  int btnSize = profile.buttonSize;
  int iconSize = btnSize - 12;
  if (iconSize < 16)
    iconSize = 16;

  const auto buttons = this->findChildren<ModernButton *>();
  for (ModernButton *btn : buttons) {
#ifdef Q_OS_ANDROID
    // Keep custom Android top-bar pill buttons at their dedicated size.
    if (btn == m_btnAndroidToolbarMenu || btn == m_btnAndroidToolbarPageManager ||
        btn == m_btnAndroidToolbarExport) {
      continue;
    }
#endif
#ifndef Q_OS_ANDROID
    // Desktop-Titelleiste: ⋯ + Seitenmanager — feste Maße aus setupTitleBar(),
    // nicht durch Profil-„Button-Größe“ überschreiben (war immer wieder winzig).
    if (btn == m_btnEditorNoteOverflow || btn == m_btnEditorThemeToggle ||
        btn == m_btnTitleBarPageManager) {
      continue;
    }
#endif
    btn->setFixedSize(btnSize, btnSize);
    btn->setIconSize(QSize(iconSize, iconSize));
  }
  int fabS;
#ifdef Q_OS_ANDROID
  fabS = FAB_SIZE_ANDROID;
#else
  fabS = btnSize + 16;
#endif

  if (m_comboProfiles) {
    int idx = m_comboProfiles->findData(profile.id);
    if (idx != -1 && m_comboProfiles->currentIndex() != idx) {
      m_comboProfiles->blockSignals(true);
      m_comboProfiles->setCurrentIndex(idx);
      m_comboProfiles->blockSignals(false);
    }
  }

  QEvent resizeEv(QEvent::Resize);
  QApplication::sendEvent(this, &resizeEv);
  this->repaint();
}

QIcon MainWindow::createModernIcon(const QString &name, const QColor &color) {
#ifdef Q_OS_ANDROID
  // Android takes a completely separate path: a Material-Design icon
  // library that renders into the requested pixel size on demand and
  // caches the result. This avoids the 64-coordinate Windows-flavoured
  // glyphs - they look tiny / blocky when QListView upscales them for
  // touch-sized welcome tiles. AndroidIcons covers every name used by
  // the Android UI (notes, folders, header pills, dialog buttons, etc.).
  // If a name isn't recognised we fall through to the Windows painter so
  // we never regress an existing call site.
  {
    QIcon androidIc = AndroidIcons::icon(name, color, /*dpSize=*/48);
    if (!androidIc.isNull()) {
      QPixmap pm = androidIc.pixmap(96, 96);
      if (!pm.isNull())
        return androidIc;
    }
  }
#endif
  const int size = 64;
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);
  QPainter p(&pixmap);
  p.setRenderHint(QPainter::Antialiasing);
  // Lucide first (desktop chrome shares the toolbar's icon set); the
  // hand-drawn branches below stay as fallback for unmapped names.
  const QColor lucideInk =
      color.isValid() ? color : QColor(QStringLiteral("#C8CDDC"));
  if (blopDrawLucideGlyph64(&p, name, lucideInk))
    return QIcon(pixmap);
  if (name == "menu_pill" || name == "settings_pill" || name == "pages_pill" || name == "more_pill") {
    // Quiet glyph only — no colored capsule (avoids leftover Blop-purple pills).
    const QColor glyph = color.isValid() ? color : QColor(QStringLiteral("#C8CDDC"));
    p.setPen(QPen(glyph, 2.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    if (name == "menu_pill") {
      p.drawLine(18, 24, 46, 24);
      p.drawLine(18, 32, 42, 32);
      p.drawLine(18, 40, 46, 40);
    } else if (name == "settings_pill") {
      const QPointF c(32, 32);
      p.drawEllipse(c, 7.8, 7.8);
      p.drawEllipse(c, 3.8, 3.8);
      const double pi = 3.14159265358979323846;
      for (int i = 0; i < 8; ++i) {
        const double a = (i * pi) / 4.0;
        const double cs = qCos(a);
        const double sn = qSin(a);
        QPointF p1(c.x() + cs * 9.5, c.y() + sn * 9.5);
        QPointF p2(c.x() + cs * 12.8, c.y() + sn * 12.8);
        p.drawLine(p1, p2);
      }
    } else if (name == "pages_pill") {
      p.drawRoundedRect(24, 28, 10, 10, 1.8, 1.8);
      p.drawRoundedRect(28, 24, 10, 10, 1.8, 1.8);
      p.drawRoundedRect(32, 20, 10, 10, 1.8, 1.8);
    } else {
      // more_pill — vertical ⋮
      p.setPen(Qt::NoPen);
      p.setBrush(glyph);
      p.drawEllipse(29, 20, 6, 6);
      p.drawEllipse(29, 29, 6, 6);
      p.drawEllipse(29, 38, 6, 6);
    }
    return QIcon(pixmap);
  }
  p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);
  if (name == "folder") {
    return QIcon(NotePreviewIcon::pixmap(
        NotePreviewIcon::Spec{NotePreviewIcon::Kind::Folder, 2, QColor()},
        size));
  } else if (name == "cloud") {
    QColor fill = color;
    fill.setAlpha(70);
    p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawEllipse(12, 28, 16, 16);
    p.drawEllipse(24, 20, 20, 20);
    p.drawEllipse(40, 28, 14, 14);
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(12, 28, 16, 16);
    p.drawEllipse(24, 20, 20, 20);
    p.drawEllipse(40, 28, 14, 14);
  } else if (name == "share") {
    p.drawEllipse(44, 16, 8, 8);
    p.drawEllipse(44, 48, 8, 8);
    p.drawEllipse(16, 32, 8, 8);
    p.drawLine(22, 30, 42, 20);
    p.drawLine(22, 34, 42, 46);
  } else if (name == "device") {
    QColor fill = color;
    fill.setAlpha(50);
    p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawRoundedRect(20, 14, 24, 36, 4, 4);
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(20, 14, 24, 36, 4, 4);
    p.drawLine(20, 42, 44, 42);
    p.setPen(QPen(color, 2));
    p.drawPoint(32, 46);
  } else if (name == "more_vert") {
    // Vertical 3-dot menu (dots sized for ~18px toolbar icons after downscale)
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    p.drawEllipse(27, 14, 10, 10);
    p.drawEllipse(27, 27, 10, 10);
    p.drawEllipse(27, 40, 10, 10);
  } else if (name == "export") {
    // Box with arrow (export)
    p.drawRect(16, 20, 32, 26);
    p.drawLine(30, 18, 30, 10);
    p.drawLine(22, 18, 30, 10);
    p.drawLine(38, 18, 30, 10);
  } else if (name == "arrow_left") {
    QPainterPath path;
    path.moveTo(42, 12);
    path.lineTo(20, 32);
    path.lineTo(42, 52);
    p.drawPath(path);
  } else if (name == "home") {
    // Haus-Symbol (Titelleisten-Tabs)
    p.setPen(QPen(color, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    QPainterPath roof;
    roof.moveTo(32, 14);
    roof.lineTo(18, 28);
    roof.lineTo(46, 28);
    roof.closeSubpath();
    p.drawPath(roof);
    p.drawRoundedRect(22, 28, 20, 18, 2.5, 2.5);
  } else if (name == "menu") {
    // Compact toolbar-like menu icon (short rounded lines)
    p.setPen(QPen(color, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(18, 20, 46, 20);
    p.drawLine(18, 32, 42, 32);
    p.drawLine(18, 44, 46, 44);
  } else if (name == "win_min") {
    p.setPen(QPen(color, 7.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(14, 32, 50, 32);
  } else if (name == "win_max") {
    p.setPen(QPen(color, 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawRoundedRect(16, 16, 32, 32, 3, 3);
  } else if (name == "win_restore") {
    p.setPen(QPen(color, 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawRoundedRect(22, 12, 24, 24, 3, 3);
    p.drawRoundedRect(12, 22, 24, 24, 3, 3);
  } else if (name == "win_close") {
    p.setPen(QPen(color, 6.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(16, 16, 48, 48);
    p.drawLine(48, 16, 16, 48);
  } else if (name == "settings") {
    // Minimal gear icon inspired by provided reference.
    const QPointF c(32, 32);
    const qreal ringOuter = 14.0;
    const qreal ringInner = 7.0;
    p.setPen(QPen(color, 3.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawEllipse(c, ringOuter, ringOuter);
    p.drawEllipse(c, ringInner, ringInner);
    const double pi = 3.14159265358979323846;
    for (int i = 0; i < 8; ++i) {
      const double a = (i * pi) / 4.0;
      const double cs = qCos(a);
      const double sn = qSin(a);
      QPointF p1(c.x() + cs * 17.0, c.y() + sn * 17.0);
      QPointF p2(c.x() + cs * 21.5, c.y() + sn * 21.5);
      p.drawLine(p1, p2);
    }
  } else if (name == "search") {
    // Magnifier
    p.setPen(QPen(color, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawEllipse(18, 16, 20, 20);
    p.drawLine(35, 36, 52, 53);
  } else if (name == "add") {
    p.setPen(QPen(color, 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(32, 14, 32, 50);
    p.drawLine(14, 32, 50, 32);
  } else if (name == "close") {
    p.drawLine(20, 20, 44, 44);
    p.drawLine(44, 20, 20, 44);
  } else if (name == "drive") {
    p.drawPolygon(QPolygonF()
                  << QPointF(32, 10) << QPointF(54, 50) << QPointF(10, 50));
  } else if (name == "dropbox") {
    p.drawLine(16, 24, 32, 36);
    p.drawLine(32, 36, 48, 24);
    p.drawLine(48, 24, 32, 12);
    p.drawLine(32, 12, 16, 24);
    p.drawLine(16, 24, 16, 40);
    p.drawLine(16, 40, 32, 52);
    p.drawLine(32, 52, 48, 40);
    p.drawLine(48, 40, 48, 24);
  } else if (name == "onedrive") {
    p.drawEllipse(20, 24, 16, 14);
    p.drawEllipse(36, 20, 14, 14);
  } else if (name == "pages") {
    // Cleaner stacked-page icon (no inner lines, like reference style).
    p.setPen(QPen(color, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawRoundedRect(16, 20, 24, 24, 3, 3);
    p.drawRoundedRect(22, 15, 24, 24, 3, 3);
    p.drawRoundedRect(28, 10, 24, 24, 3, 3);
  } else if (name == "note_bnote") {
    NotePreviewIcon::Spec spec;
    spec.kind = NotePreviewIcon::Kind::A4;
    spec.backgroundType = 1; // lined A4 default for chrome
    return QIcon(NotePreviewIcon::pixmap(spec, size));
  } else if (name == "note_blop") {
    NotePreviewIcon::Spec spec;
    spec.kind = NotePreviewIcon::Kind::Infinite;
    spec.backgroundType = 2; // grid infinite
    return QIcon(NotePreviewIcon::pixmap(spec, size));
  } else if (name == "select" || name == "lasso") {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, 2.2, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawRoundedRect(QRectF(14, 14, 36, 36), 4, 4);
    p.setPen(QPen(color, 2.4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(18, 18, 26, 18);
    p.drawLine(18, 18, 18, 26);
  } else if (name == "palette") {
    p.setPen(QPen(color, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(32, 32), 18, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QPointF(22, 26), 3.5, 3.5);
    p.drawEllipse(QPointF(32, 20), 3.5, 3.5);
    p.drawEllipse(QPointF(42, 26), 3.5, 3.5);
    p.drawEllipse(QPointF(28, 38), 4.0, 4.0);
  } else if (name == "person" || name == "user" || name == "account") {
    p.setPen(QPen(color, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(32, 22), 9, 9);
    QPainterPath shoulders;
    shoulders.moveTo(14, 52);
    shoulders.cubicTo(18, 38, 46, 38, 50, 52);
    p.drawPath(shoulders);
  } else if (name == "bookmark" || name == "bookmarks") {
    blopDrawToolbarGlyph64(&p, QStringLiteral("bookmark"), color);
  } else if (name == "history" || name == "clock") {
    blopDrawToolbarGlyph64(&p, QStringLiteral("history"), color);
  } else if (name == "undo" || name == "redo" || name == "chevron_left" ||
             name == "chevron_right" || name == "chevron_rail" ||
             name == "zoom_in" || name == "zoom_out" || name == "fit_width" ||
             name == "fit_page" || name == "library" ||
             name == "layout_rows" || name == "layout_single" ||
             name == "grid_tiles" || name == "list_lines" ||
             name == "sidebar_panel" || name == "inspector_panel" ||
             name == "trash" || name == "delete") {
    blopDrawToolbarGlyph64(&p, name, color);
  }
  return QIcon(pixmap);
}

void MainWindow::createDefaultFolder() {
  // Always create the device-local library root (phone / laptop / Mac / …).
  // Cloud providers are optional overlays — see StoragePrefs + CloudStorageStore.
  m_rootPath = StoragePrefs::ensureLocalLibraryRoot();
  // Hide legacy root-level embed notes that predate .blop-embeds/.
  StrukturDocument::migrateLegacyRootEmbeds(m_rootPath);
}

void MainWindow::setupUi() {
  // Custom TitleBar nur auf Android wurde deaktiviert - Desktop nutzt native Titelleiste
#ifndef Q_OS_ANDROID
  setupTitleBar();
  // Dev-only: start a Work phase + land on the notes app so the title-bar
  // focus chip is visible in automated screenshot runs.
  if (qEnvironmentVariableIsSet("BLOP_FOCUS_DEBUG_START")) {
    FocusTimerService::instance().start();
    if (!qEnvironmentVariableIsSet("BLOP_FOCUS_DEBUG_STAY"))
      QTimer::singleShot(0, this, [this]() { switchToApp(true); });
  }
#endif

  m_centralContainer = new QWidget(this);
  setCentralWidget(m_centralContainer);
  QVBoxLayout *mainLayout = new QVBoxLayout(m_centralContainer);
#ifdef Q_OS_ANDROID
  // Avoid a permanent black bottom strip on Android; per-view layouts handle
  // bottom safe spacing where needed.
  mainLayout->setContentsMargins(0, 0, 0, 0);
#else
  mainLayout->setContentsMargins(0, 0, 0, 0);
#endif
  mainLayout->setSpacing(0);

#ifdef Q_OS_ANDROID
  // QtWebView on Android uses a SurfaceView that can draw above unrelated Qt
  // siblings (including QToolBar). Keep Notizen/Study tabs inside centralWidget,
  // stacked above the content, so the tab row stays visible and tappable.
  // v3.17.0: theme-aware background. CentralContainer is the page-level
  // surface; AndroidTopChrome is the chrome strip above it.
  m_centralContainer->setStyleSheet(
      QStringLiteral("QWidget#CentralContainer { background-color: %1; }")
          .arg(libraryPageBackground().name(QColor::HexRgb)));
  m_centralContainer->setObjectName(QStringLiteral("CentralContainer"));

  QWidget *androidTopChrome = new QWidget(m_centralContainer);
  m_androidHeader = androidTopChrome;
  androidTopChrome->setObjectName(QStringLiteral("AndroidTopChrome"));
  // v3.18.7: chrome blends into the page background so the user sees only
  // floating chips + home button on top of the content surface, instead
  // of a discrete dark bar across the top edge.
  androidTopChrome->setStyleSheet(
      QStringLiteral("QWidget#AndroidTopChrome { background-color: %1; "
                     "border: none; }")
          .arg(libraryPageBackground().name(QColor::HexRgb)));
  const int androidTopInset = UiScale::safeTopPx(this);
  const int androidHeaderSidePad = UiScale::safeHorizontalPaddingPx(this);
  // v3.18.7: was UiScale::dp(4). Dropped to 0 — the chip row sits flush
  // under the system status-bar inset without an extra "lip" of padding.
  const int androidHeaderTopExtra = 0;
  // Anchor responsive sizing to the actual device screen width (works even
  // before the window has been shown), so we don't get oversized buttons
  // because width() still returns the Qt default 640px.
  const int androidScreenW = UiScale::androidScreenWidthPx(this);
  const int androidHeaderHeight =
      qBound(UiScale::dp(46), int(androidScreenW * 0.09), UiScale::dp(60));
  const int androidHeaderButtonW =
      qBound(UiScale::dp(40), int(androidScreenW * 0.11), UiScale::dp(56));
  const int androidHeaderButtonH =
      qBound(UiScale::dp(36), int(androidHeaderHeight * 0.75), UiScale::dp(44));
  const int androidCompactPillH =
      qBound(UiScale::dp(36), int(androidHeaderHeight * 0.72), UiScale::dp(44));
  const int androidHeaderTotalH =
      androidHeaderHeight + androidTopInset + androidHeaderTopExtra;

  QWidget *androidHeader = new QWidget(androidTopChrome);
  androidHeader->setObjectName(QStringLiteral("AndroidTopHeaderInner"));
  androidHeader->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  androidHeader->setFixedHeight(androidHeaderTotalH);
  // v3.18.7: transparent so the AndroidTopChrome surface (which now
  // matches the page background) shows through. Eliminates the hard
  // dark band that used to read as a separate top bar above the chips.
  androidHeader->setStyleSheet(
      QStringLiteral("QWidget#AndroidTopHeaderInner { background: transparent; }"));
  QHBoxLayout *headerLay = new QHBoxLayout(androidHeader);
  headerLay->setContentsMargins(androidHeaderSidePad, androidTopInset + androidHeaderTopExtra,
                                androidHeaderSidePad, UiScale::dp(4));
  headerLay->setSpacing(UiScale::dp(8));

  auto loadTightIcon = [](const QString &resourcePath, const QIcon &fallback,
                          const QColor &tint) -> QIcon {
    QPixmap pm(resourcePath);
    if (pm.isNull())
      return fallback;
    QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
    int minX = img.width(), minY = img.height(), maxX = -1, maxY = -1;
    for (int y = 0; y < img.height(); ++y) {
      const QRgb *row = reinterpret_cast<const QRgb *>(img.scanLine(y));
      for (int x = 0; x < img.width(); ++x) {
        if (qAlpha(row[x]) > 8) {
          minX = qMin(minX, x);
          minY = qMin(minY, y);
          maxX = qMax(maxX, x);
          maxY = qMax(maxY, y);
        }
      }
    }
    if (maxX < minX || maxY < minY)
      return QIcon(pm);
    QRect crop(minX, minY, maxX - minX + 1, maxY - minY + 1);
    const int pad = 2;
    crop.adjust(-pad, -pad, pad, pad);
    crop = crop.intersected(QRect(0, 0, img.width(), img.height()));
    QImage out = img.copy(crop).convertToFormat(QImage::Format_ARGB32);
    if (tint.isValid()) {
      for (int y = 0; y < out.height(); ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
          QColor px = QColor::fromRgba(row[x]);
          if (px.alpha() == 0)
            continue;
          const int light = qGray(px.red(), px.green(), px.blue());
          if (light >= 70) {
            const qreal mix = (light >= 130) ? 0.60 : 0.28;
            const int r = int(px.red() * (1.0 - mix) + tint.red() * mix);
            const int g = int(px.green() * (1.0 - mix) + tint.green() * mix);
            const int b = int(px.blue() * (1.0 - mix) + tint.blue() * mix);
            row[x] = qRgba(r, g, b, px.alpha());
          }
        }
      }
    }
    return QIcon(QPixmap::fromImage(out));
  };

  m_btnAndroidHome = new ModernButton(androidHeader);
  m_btnAndroidHome->setObjectName(QStringLiteral("AndroidHeaderBtnHome"));
  m_btnAndroidHome->setIcon(
      createModernIcon(QStringLiteral("home"), BlopTheme::textPrimary()));
  m_btnAndroidHome->setFixedSize(androidHeaderButtonW, androidHeaderButtonH);
  // v3.18.5: square 22dp icon centered in the button instead of an icon
  // stretched to the full button rect (which looked smudged against the
  // accent pill in the previous build).
  m_btnAndroidHome->setIconSize(QSize(UiScale::dp(22), UiScale::dp(22)));
  m_btnAndroidHome->setHoverScaleEnabled(false);
  m_btnAndroidHome->setToolTip(tr("Zur Übersicht"));
  // v3.18.5: match the accent-pill background used by the menu/page
  // buttons next to it so the header reads as a single, coherent row
  // instead of one ghost button + two filled ones.
  m_btnAndroidHome->setStyleSheet(
      BlopStyle::toolButtonAccentQss(m_currentAccentColor, UiScale::dp(16)));
  connect(m_btnAndroidHome, &QAbstractButton::clicked, this, [this]() {
    if (m_rightStack && m_rightStack->currentWidget() == m_editorContainer) {
      onBackToOverview();
      return;
    }
    if (m_isSidebarOpen)
      animateSidebar(false);
  });
  headerLay->addWidget(m_btnAndroidHome, 0, Qt::AlignVCenter);

  // Hamburger: sidebar in overview + editor (separate from home).
  m_btnAndroidToolbarMenu = new ModernButton(androidHeader);
  m_btnAndroidToolbarMenu->setObjectName(QStringLiteral("AndroidHeaderBtnMenu"));
  {
    QIcon menuIcon = loadTightIcon(":/assets/android_btn_menu.png",
                                   createModernIcon("menu_pill", QColor("#A0A0C8")),
                                   m_currentAccentColor);
    m_btnAndroidToolbarMenu->setIcon(menuIcon);
  }
  m_btnAndroidToolbarMenu->setFixedSize(androidHeaderButtonW, androidHeaderButtonH);
  m_btnAndroidToolbarMenu->setIconSize(QSize(androidHeaderButtonW, androidHeaderButtonH));
  m_btnAndroidToolbarMenu->setHoverScaleEnabled(false);
  m_btnAndroidToolbarMenu->setStyleSheet(
      "QToolButton { background: transparent; border: none; padding: 0; }"
      "QToolButton:hover { background: transparent; }"
      "QToolButton:pressed { background: transparent; }"
  );
  m_btnAndroidToolbarMenu->hide();
  connect(m_btnAndroidToolbarMenu, &QAbstractButton::clicked, this,
          &MainWindow::onToggleSidebar);
  headerLay->addWidget(m_btnAndroidToolbarMenu, 0, Qt::AlignVCenter);

  // Keep mode switch directly next to the main menu icon on Android.
  headerLay->addSpacing(2);

  // Keep m_modeSelector QComboBox as the logic controller (hidden, 0x0)
  // Use visible tab buttons instead — QComboBox popups dismiss immediately on Android touch
  m_modeSelector = new QComboBox(androidHeader);
  m_modeSelector->setFixedSize(0, 0);
  m_modeSelector->setMaximumSize(0, 0);
  rebuildModeSelectorItems();
  // Desktop: combo drives onModeChanged. Android: only explicit onModeChanged (tabs +
  // updateSidebarUser) — otherwise setCurrentIndex fires onModeChanged twice per tap
  // and updateSidebarState() can leave the UI stuck in Notes.
#ifndef Q_OS_ANDROID
  connect(m_modeSelector, &QComboBox::currentIndexChanged,
          this, &MainWindow::onModeChanged);
#endif

  // Visible tab-style toggle buttons. The actual stylesheets are applied via
  // applyAndroidTabStyles() which is narrow-phone-aware (compact padding +
  // smaller font on phones so the right-side menu stays reachable). That
  // function is also re-invoked from syncAndroidHeaderGeometry() on every
  // resize and from onModeChanged() on tab switches, so the compact
  // override survives both kinds of state transitions.
  m_btnAndroidNotes = new QPushButton("Notizen", androidHeader);
  m_btnAndroidNotes->setObjectName(QStringLiteral("AndroidHeaderTabNotes"));
  m_btnAndroidNotes->setFixedHeight(androidCompactPillH);
  m_btnAndroidNotes->setCursor(Qt::PointingHandCursor);

  m_btnAndroidStudy = new QPushButton("Study", androidHeader);
  m_btnAndroidStudy->setObjectName(QStringLiteral("AndroidHeaderTabStudy"));
  m_btnAndroidStudy->setFixedHeight(androidCompactPillH);
  m_btnAndroidStudy->setCursor(Qt::PointingHandCursor);

  applyAndroidTabStyles(0); // default: notes active

  connect(m_btnAndroidNotes, &QPushButton::clicked, this, [this]() {
    BlopDiag::recordUiAction(QStringLiteral("tab_click:notes"));
    if (!m_modeSelector || m_modeSelector->count() <= 1) {
      qWarning() << "Android Notes tap ignored: mode selector not ready";
      return;
    }
    if (m_authNavigationLocked) {
      qInfo() << "Auth gate: Notes tap ignored while login pending";
      return;
    }
    QSignalBlocker b(m_modeSelector);
    m_modeSelector->setCurrentIndex(0);
    onModeChanged(0);
  });
  connect(m_btnAndroidStudy, &QPushButton::clicked, this, [this]() {
    BlopDiag::recordUiAction(QStringLiteral("tab_click:study"));
    qInfo() << "MainWindow: Study tab CLICKED, modeSelector count=" << (m_modeSelector ? m_modeSelector->count() : -1)
            << "authLocked=" << m_authNavigationLocked
            << "sidebarOpen=" << m_isSidebarOpen
            << "mainStack=" << (m_mainContentStack ? m_mainContentStack->currentIndex() : -1);
    if (!m_modeSelector || m_modeSelector->count() <= 1) {
      qWarning() << "Android Study tap ignored: mode selector not ready";
      return;
    }
    QSignalBlocker b(m_modeSelector);
    m_modeSelector->setCurrentIndex(1);
    onModeChanged(1);
    qInfo() << "MainWindow: Study tab after onModeChanged, mainStack=" << (m_mainContentStack ? m_mainContentStack->currentIndex() : -1);
  });

  headerLay->addWidget(m_btnAndroidNotes);
  headerLay->addWidget(m_btnAndroidStudy);

  m_btnAndroidAddWebBookmark = new QPushButton(QStringLiteral("+"), androidHeader);
  m_btnAndroidAddWebBookmark->setObjectName(
      QStringLiteral("AndroidHeaderBtnPlus"));
  m_btnAndroidAddWebBookmark->setFixedSize(
      qBound(UiScale::dp(28), int(androidScreenW * 0.085), UiScale::dp(36)),
      androidCompactPillH);
  m_btnAndroidAddWebBookmark->setCursor(Qt::PointingHandCursor);
  m_btnAndroidAddWebBookmark->setToolTip(tr("Web-Lesezeichen"));
  m_btnAndroidAddWebBookmark->setStyleSheet(BlopTheme::themed(
      "QPushButton {"
      "  background: rgba(255,255,255,0.08);"
      "  color: #F4F5FB;"
      "  border-radius: 13px;"
      "  font-size: 16px; font-weight: 700;"
      "  border: 1px solid rgba(255,255,255,0.16);"
      "}"
      "QPushButton:pressed { background: rgba(255,255,255,0.14); }"));
  connect(m_btnAndroidAddWebBookmark, &QPushButton::clicked, this, [this]() {
    if (!m_btnAndroidAddWebBookmark)
      return;
#ifdef Q_OS_ANDROID
    openWebBookmarkMenuFromWebQmlBar();
#else
    openWebBookmarkOverflowMenuFromWidget(m_btnAndroidAddWebBookmark);
#endif
  });
  headerLay->addWidget(m_btnAndroidAddWebBookmark);

  headerLay->addWidget(m_modeSelector); // hidden 0x0, logic only

  // Symmetric stretches around the search bar so the right-side action
  // buttons (Page-Manager, Export) always sit flush to the right edge,
  // regardless of search bar visibility / pill widths.
  headerLay->addStretch(1);
  m_androidTopSearchBar = new QLineEdit(androidHeader);
  m_androidTopSearchBar->setObjectName("androidTopSearchBar");
  m_androidTopSearchBar->setPlaceholderText(
      QStringLiteral("Notizen durchsuchen (Name & Inhalt)..."));
  m_androidTopSearchBar->setFrame(false);
  m_androidTopSearchBar->setAttribute(Qt::WA_StyledBackground, true);
  m_androidTopSearchBar->setFixedHeight(androidHeaderButtonH);
  // Width is finalised in syncAndroidHeaderGeometry() against the real screen
  // width so it cannot spill past the right edge on phones.
  m_androidTopSearchBar->setMinimumWidth(
      qBound(UiScale::dp(120), int(androidScreenW * 0.28), UiScale::dp(220)));
  m_androidTopSearchBar->setMaximumWidth(
      qBound(UiScale::dp(180), int(androidScreenW * 0.46), UiScale::dp(380)));
  m_androidTopSearchBar->setStyleSheet(QStringLiteral(
      "QLineEdit#androidTopSearchBar {"
      "  background: rgba(255,255,255,0.08);"
      "  color: #F2F1FF;"
      "  border: 1px solid rgba(255,255,255,0.12);"
      "  border-radius: 16px;"
      "  padding: 0 14px;"
      "  font-size: 12px;"
      "  selection-background-color: rgba(91,157,255,0.45);"
      "}"
      "QLineEdit#androidTopSearchBar:focus {"
      "  background: rgba(91,157,255,0.12);"
      "  border: 1px solid rgba(91,157,255,0.55);"
      "}"
      "QLineEdit#androidTopSearchBar::placeholder {"
      "  color: rgba(255,255,255,0.48);"
      "}"));
  m_androidTopSearchBar->hide();
  headerLay->addWidget(m_androidTopSearchBar, 0, Qt::AlignVCenter);
  headerLay->addStretch(1);

  auto jumpToMatchingEditorTab = [this]() {
    if (!m_androidTopSearchBar || !m_editorTabs)
      return;
    const QString needle = m_androidTopSearchBar->text().trimmed();
    if (needle.isEmpty())
      return;
    const int tabCount = m_editorTabs->count();
    if (tabCount <= 0)
      return;
    const int start = qMax(0, m_editorTabs->currentIndex());
    for (int step = 0; step < tabCount; ++step) {
      const int idx = (start + step) % tabCount;
      if (m_editorTabs->tabText(idx).contains(needle, Qt::CaseInsensitive)) {
        m_editorTabs->setCurrentIndex(idx);
        return;
      }
    }
  };
  connect(m_androidTopSearchBar, &QLineEdit::textChanged, this,
          [jumpToMatchingEditorTab](const QString &) { jumpToMatchingEditorTab(); });
  connect(m_androidTopSearchBar, &QLineEdit::returnPressed, this,
          jumpToMatchingEditorTab);

#ifdef Q_OS_ANDROID
  // Page manager (only for A4 notes) - orange button.
  m_btnAndroidToolbarPageManager = new ModernButton(androidHeader);
  m_btnAndroidToolbarPageManager->setObjectName(
      QStringLiteral("AndroidHeaderBtnPageMgr"));
  {
    QIcon pagesIcon = loadTightIcon(":/assets/android_btn_pages.png",
                                    createModernIcon("pages_pill", QColor("#C8CDDC")),
                                    m_currentAccentColor);
    m_btnAndroidToolbarPageManager->setIcon(pagesIcon);
  }
  m_btnAndroidToolbarPageManager->setFixedSize(androidHeaderButtonW, androidHeaderButtonH);
  m_btnAndroidToolbarPageManager->setIconSize(QSize(androidHeaderButtonW, androidHeaderButtonH));
  m_btnAndroidToolbarPageManager->setHoverScaleEnabled(false);
  m_btnAndroidToolbarPageManager->setStyleSheet(
      "QToolButton { background: transparent; border: none; padding: 0; }"
      "QToolButton:hover { background: transparent; }"
      "QToolButton:pressed { background: transparent; }");
  m_btnAndroidToolbarPageManager->hide();
  connect(m_btnAndroidToolbarPageManager, &QAbstractButton::clicked, this,
          &MainWindow::onTogglePageManager);
  headerLay->addWidget(m_btnAndroidToolbarPageManager, 0, Qt::AlignVCenter);

  m_btnAndroidToolbarExport = new ModernButton(androidHeader);
  m_btnAndroidToolbarExport->setObjectName(
      QStringLiteral("AndroidHeaderBtnExport"));
  m_btnAndroidToolbarExport->setToolTip(QStringLiteral("Notiz-Menü"));
  m_btnAndroidToolbarExport->setHoverScaleEnabled(false);
  m_btnAndroidToolbarExport->setStyleSheet(
      "QToolButton { background: transparent; border: none; padding: 0; }"
      "QToolButton:hover { background: transparent; }"
      "QToolButton:pressed { background: transparent; }");
  m_btnAndroidToolbarExport->setFixedSize(androidHeaderButtonW, androidHeaderButtonH);
  m_btnAndroidToolbarExport->setIconSize(QSize(androidHeaderButtonW, androidHeaderButtonH));
  m_btnAndroidToolbarExport->setIcon(
      createModernIcon("more_pill", QColor("#C8CDDC")));
  m_btnAndroidToolbarExport->hide();
  connect(m_btnAndroidToolbarExport, &QAbstractButton::clicked, this,
          &MainWindow::onEditorNoteOverflowMenu);
  headerLay->addWidget(m_btnAndroidToolbarExport, 0, Qt::AlignVCenter);
#endif

  // Document tabs strip (editor only) — Drawboard-style open-note switching.
  m_documentTabBar = new DocumentTabBar(androidTopChrome);
  m_documentTabBar->setObjectName(QStringLiteral("AndroidDocumentTabBar"));
  m_documentTabBar->setAccentColor(m_currentAccentColor);
  m_documentTabBar->setHomeVisible(false); // header Home button already exists
  m_documentTabBar->setFixedHeight(UiScale::dp(40));
  m_documentTabBar->hide();
  connect(m_documentTabBar, &DocumentTabBar::currentChanged, this,
          [this](int index) {
            if (m_editorTabs && index >= 0 && index != m_editorTabs->currentIndex())
              m_editorTabs->setCurrentIndex(index);
          });
  connect(m_documentTabBar, &DocumentTabBar::tabCloseRequested, this,
          [this](int index) { closeEditorTabAt(index); });
  connect(m_documentTabBar, &DocumentTabBar::homeClicked, this,
          &MainWindow::onBackToOverview);

  {
    QVBoxLayout *chromeLay = new QVBoxLayout(androidTopChrome);
    chromeLay->setContentsMargins(0, 0, 0, 0);
    chromeLay->setSpacing(0);
    chromeLay->addWidget(androidHeader);
    chromeLay->addWidget(m_documentTabBar);
  }
  androidTopChrome->setFixedHeight(androidHeaderTotalH);
  mainLayout->addWidget(androidTopChrome, 0);
  syncAndroidHeaderGeometry(this);

  // Apply fullscreen and dark system bar styling on Android UI thread.
  QTimer::singleShot(300, this, []() { applyAndroidImmersiveUi(); });

#else
  if (m_titleBarWidget) {
    mainLayout->addWidget(m_titleBarWidget);
  }
  m_toolOptionsStrip = new ToolOptionsStrip(this);
  m_toolOptionsStrip->hide();
  m_toolOptionsStrip->setEditingResolver([this]() -> QGraphicsTextItem * {
    auto find = [](QGraphicsScene *scene) -> QGraphicsTextItem * {
      if (!scene)
        return nullptr;
      if (auto *focus =
              qgraphicsitem_cast<QGraphicsTextItem *>(scene->focusItem())) {
        if (focus->textInteractionFlags() & Qt::TextEditorInteraction)
          return focus;
      }
      for (QGraphicsItem *it : scene->items()) {
        auto *ti = qgraphicsitem_cast<QGraphicsTextItem *>(it);
        if (!ti || ti->data(0).toString() != QLatin1String("text_item"))
          continue;
        if (ti->textInteractionFlags() & Qt::TextEditorInteraction)
          return ti;
      }
      return nullptr;
    };
    if (auto *view = currentNoteView()) {
      if (auto *item = find(view->scene()))
        return item;
    }
    if (auto *canvas = getCurrentCanvas())
      return find(canvas->scene());
    return nullptr;
  });
  if (auto *stripLay = m_toolOptionsStrip->layout()) {
    // Icon rail is created later and overlays this full-width row.
    const int lead = UiScale::dp(48) + UiScale::dp(16);
    stripLay->setContentsMargins(lead, UiScale::dp(4), UiScale::dp(16),
                                 UiScale::dp(4));
  }
  mainLayout->addWidget(m_toolOptionsStrip);

  // ── Single ModernToolbar instance replaces the docked bar ────────────────
  // (m_floatingTools initialized in setupRightSidebar/setupFloatingToolbar)
#endif

  m_mainContentStack = new QStackedWidget(this);
  m_mainContentStack->setObjectName(QStringLiteral("MainContentStack"));

  QWidget *notesPage = new QWidget(m_mainContentStack);
  QHBoxLayout *notesLayout = new QHBoxLayout(notesPage);
  notesLayout->setContentsMargins(0, 0, 0, 0);
  notesLayout->setSpacing(0);

  m_mainSplitter = new QSplitter(Qt::Horizontal, notesPage);
  notesLayout->addWidget(m_mainSplitter);

  m_fileModel = new QFileSystemModel(this);
  m_fileModel->setRootPath(m_rootPath);
  // Include Hidden so `.Papierkorb` can be opened as a library root and show
  // deleted notes. LibraryFilterProxy still hides the trash folder tile.
  m_fileModel->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot |
                         QDir::Hidden);
  m_fileModel->setReadOnly(false);
  connect(m_fileModel, &QFileSystemModel::rowsInserted, this,
          &MainWindow::updateSidebarBadges);
  connect(m_fileModel, &QFileSystemModel::rowsRemoved, this,
          &MainWindow::updateSidebarBadges);
  connect(m_fileModel, &QFileSystemModel::directoryLoaded, this,
          [this](const QString &path) {
            if (m_pendingLibraryRootPath.isEmpty())
              return;
            const QString pending =
                QFileInfo(m_pendingLibraryRootPath).canonicalFilePath();
            const QString loaded = QFileInfo(path).canonicalFilePath();
            if (pending.isEmpty() || loaded.isEmpty() || pending != loaded)
              return;
            const QModelIndex idx = m_fileModel->index(m_pendingLibraryRootPath);
            if (idx.isValid())
              setLibraryRootFromSource(idx);
            m_pendingLibraryRootPath.clear();
            updateOverviewBackButton();
            updateSidebarBadges();
          });

  setupSidebar();

  m_rightStack = new QStackedWidget(this);
  m_overviewContainer = new QWidget(this);
  m_overviewContainer->setObjectName(QStringLiteral("OverviewContainer"));
#ifndef Q_OS_ANDROID
  // Desk matches sidebar/detail so outer corner radii don't reveal a gap color.
  syncLibraryShellCorners();
#else
  m_overviewContainer->setStyleSheet(
      QStringLiteral("QWidget#OverviewContainer { background-color: %1; }")
          .arg(libraryPageBackground().name(QColor::HexRgb)));
#endif
  // KEIN installEventFilter - damit Klicks auf Buttons korrekt weitergeleitet werden!
  QVBoxLayout *overviewLayout = new QVBoxLayout(m_overviewContainer);
#ifdef Q_OS_ANDROID
  const bool phoneLibrary = UiScale::isAndroidPhoneUi(this);
  overviewLayout->setContentsMargins(
      phoneLibrary ? UiScale::dp(12) : MARGIN_OVERVIEW + UiScale::dp(4),
      phoneLibrary ? UiScale::dp(12) : UiScale::dp(20),
      phoneLibrary ? UiScale::dp(12) : MARGIN_OVERVIEW + UiScale::dp(4),
      (phoneLibrary ? PhoneChrome::contentBottomInsetPx(this)
                    : UiScale::dp(28) + UiScale::androidBottomInsetPx(this)));
#else
  overviewLayout->setContentsMargins(0, 0, 0, 0);
#endif

  QHBoxLayout *overviewTopRow = new QHBoxLayout();
  btnOverviewMenu = new ModernButton(this);
  btnOverviewMenu->setIcon(createModernIcon("menu", BlopTheme::textPrimary()));
  connect(btnOverviewMenu, &QAbstractButton::clicked, this,
          &MainWindow::onToggleSidebar);
#if defined(Q_OS_ANDROID)
  // Android already has the hamburger in the androidHeader bar — hide duplicate
  btnOverviewMenu->hide();
#else
  // Shown only while the library sidebar is collapsed (see updateSidebarState).
  btnOverviewMenu->setToolTip(tr("Seitenleiste einblenden"));
  btnOverviewMenu->setFixedSize(UiScale::dp(40), UiScale::dp(40));
  btnOverviewMenu->hide();
#endif
  overviewTopRow->addWidget(btnOverviewMenu);
  btnBackOverview = new ModernButton(this);
  btnBackOverview->setIcon(createModernIcon("arrow_left", BlopTheme::textPrimary()));
  btnBackOverview->hide();
  connect(btnBackOverview, &QAbstractButton::clicked, this,
          &MainWindow::onNavigateUp);
  overviewTopRow->addWidget(btnBackOverview);
  overviewTopRow->addStretch();
  overviewLayout->addLayout(overviewTopRow);

  // --- Library header (Drawboard-quiet: title + search + actions) ---
  QVBoxLayout *headerLayout = new QVBoxLayout();

#ifdef Q_OS_ANDROID
  const bool phoneHeader = UiScale::isAndroidPhoneUi(this);
  headerLayout->setContentsMargins(0, UiScale::dp(phoneHeader ? 4 : 8),
                                   0, UiScale::dp(phoneHeader ? 8 : 12));
  headerLayout->setSpacing(UiScale::dp(phoneHeader ? 8 : 10));

  // Top chrome already owns the hamburger — don't duplicate it in the library header.
  btnEditorMenu = new ModernButton(m_overviewContainer);
  btnEditorMenu->setIcon(createModernIcon("menu", BlopTheme::textPrimary()));
  btnEditorMenu->setFixedSize(UiScale::dp(40), UiScale::dp(40));
  btnEditorMenu->hide();

  QHBoxLayout *titleRow = new QHBoxLayout();
  titleRow->setContentsMargins(0, 0, 0, 0);
  titleRow->setSpacing(UiScale::dp(8));

  m_lblLibraryTitle = new QLabel(QStringLiteral("Notizen"), m_overviewContainer);
  m_lblLibraryTitle->setObjectName(QStringLiteral("overviewLibraryTitle"));
  m_lblLibraryTitle->setStyleSheet(BlopTheme::themed(
      QStringLiteral("color: #F4F5FB; font-size: %1px; font-weight: 700;"
                     " letter-spacing: -0.3px; background: transparent;")
          .arg(phoneHeader ? 22 : 24)));
  titleRow->addWidget(m_lblLibraryTitle, 1);

  QPushButton *btnNewNote = new QPushButton(QStringLiteral("+ Notiz"), m_overviewContainer);
  btnNewNote->setObjectName("overviewBtnNewNote");
  btnNewNote->setFixedHeight(UiScale::dp(PhoneChrome::primaryCtaDp()));
  m_btnLibraryNewNote = btnNewNote;
  if (phoneHeader)
    btnNewNote->hide();
  btnNewNote->setCursor(Qt::PointingHandCursor);
  btnNewNote->setStyleSheet(BlopTheme::primaryButtonQss());
  connect(btnNewNote, &QPushButton::clicked, this, &MainWindow::onNewPage);
  BlopRipple::attachPressFeedback(btnNewNote, 0.94);
  titleRow->addWidget(btnNewNote, 0);

  QPushButton *btnNewFolder = new QPushButton(m_overviewContainer);
  btnNewFolder->setObjectName("overviewBtnNewFolder");
  btnNewFolder->setCursor(Qt::PointingHandCursor);
  if (phoneHeader) {
    btnNewFolder->setToolTip(QStringLiteral("Neuer Ordner"));
    btnNewFolder->setFixedSize(UiScale::dp(44), UiScale::dp(44));
    btnNewFolder->setIcon(createModernIcon(QStringLiteral("folder"),
                                           QColor(QStringLiteral("#E8C26A"))));
    btnNewFolder->setIconSize(QSize(UiScale::dp(18), UiScale::dp(18)));
    btnNewFolder->setStyleSheet(
        "QPushButton {"
        "  background-color: rgba(255,255,255,0.05);"
        "  border-radius: 12px;"
        "  border: 1px solid rgba(120,130,160,0.28);"
        "}"
        "QPushButton:pressed { background-color: rgba(255,255,255,0.10); }"
    );
  } else {
    btnNewFolder->setText(QStringLiteral("Ordner"));
    btnNewFolder->setFixedHeight(UiScale::dp(44));
    btnNewFolder->setStyleSheet(
        "QPushButton {"
        "  background-color: transparent;"
        "  color: rgba(232,228,255,0.85);"
        "  border-radius: 12px;"
        "  padding: 0 12px;"
        "  font-weight: 500;"
        "  font-size: 12px;"
        "  border: 1px solid rgba(120,130,160,0.28);"
        "}"
        "QPushButton:pressed { background-color: rgba(255,255,255,0.06); }"
    );
  }
  connect(btnNewFolder, &QPushButton::clicked, this, &MainWindow::onCreateFolder);
  BlopRipple::attachPressFeedback(btnNewFolder, 0.94);
  titleRow->addWidget(btnNewFolder, 0);

  headerLayout->addLayout(titleRow);

  m_overviewSearchBar = new QLineEdit(m_overviewContainer);
  m_overviewSearchBar->setObjectName("overviewSearchBar");
  m_overviewSearchBar->setPlaceholderText("Notizen durchsuchen...");
  m_overviewSearchBar->setFrame(false);
  m_overviewSearchBar->setAttribute(Qt::WA_StyledBackground, true);
  m_overviewSearchBar->setFixedHeight(
      UiScale::dp(phoneHeader ? PhoneChrome::primaryCtaDp() : 44));
  m_overviewSearchBar->setStyleSheet(BlopTheme::themed(
      "QLineEdit {"
      "  background-color: #1A1829;"
      "  color: #F4F5FB;"
      "  border: 1px solid #2A2740;"
      "  border-radius: 12px;"
      "  padding: 0 14px 0 8px;"
      "  font-size: 13px;"
      "}"
      "QLineEdit:focus {"
      "  border: 1px solid #7C5CFC;"
      "}"
  ));
  headerLayout->addWidget(m_overviewSearchBar);

#else
  // Desktop K Hauptmenü: title · stretch · view toggles · ⋯
  // Horizontal inset comes from overviewLayout only — avoid double padding.
  headerLayout->setContentsMargins(0, 0, 0, UiScale::dp(10));
  headerLayout->setSpacing(UiScale::dp(8));

  m_libraryOrgBar = new LibraryOrgBar(m_overviewContainer);
  m_libraryOrgBar->setAccentColor(m_currentAccentColor);
#ifndef Q_OS_ANDROID
  m_libraryOrgBar->setSortMode(LibraryOrgBar::SortMode::Modified);
#endif
  connect(m_libraryOrgBar, &LibraryOrgBar::smartViewChanged, this,
          [this](LibraryOrgBar::SmartView v) {
            if (v != LibraryOrgBar::SmartView::All && m_libraryCloudNotesMode)
              setLibraryCloudNotesMode(false);
            setLibraryFavoritesMode(v == LibraryOrgBar::SmartView::Favorites);
            applyLibraryFilters();
          });
  connect(m_libraryOrgBar, &LibraryOrgBar::sortModeChanged, this,
          [this](LibraryOrgBar::SortMode mode) {
            if (auto *proxy = static_cast<LibraryFilterProxy *>(m_libraryProxy)) {
              const auto pm =
                  static_cast<LibraryFilterProxy::SortMode>(mode);
              const Qt::SortOrder order =
                  (mode == LibraryOrgBar::SortMode::Modified)
                      ? Qt::DescendingOrder
                      : Qt::AscendingOrder;
              proxy->setSort(pm, order);
#ifndef Q_OS_ANDROID
              if (m_libraryListHeader) {
                m_libraryListHeader->setSort(
                    mode == LibraryOrgBar::SortMode::Name
                        ? LibraryListHeader::SortColumn::Name
                        : LibraryListHeader::SortColumn::Modified,
                    order);
              }
#endif
            }
            applyLibraryFilters();
          });

  auto *topBar = new QHBoxLayout();
  topBar->setContentsMargins(0, 0, 0, 0);
  topBar->setSpacing(UiScale::dp(8));

  m_lblLibraryTitle = new QLabel(QStringLiteral("Notizen"), m_overviewContainer);
  m_lblLibraryTitle->setObjectName(QStringLiteral("overviewLibraryTitle"));
  m_lblLibraryTitle->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 24px; font-weight: 700;"
      " letter-spacing: -0.3px; background: transparent;")
                                       .arg(BlopTheme::instance().isDark()
                                                ? BlopTheme::textPrimary().name(
                                                      QColor::HexRgb)
                                                : QStringLiteral("#111827")));
  topBar->addWidget(m_lblLibraryTitle, 0, Qt::AlignVCenter);

  m_lblLibrarySubtitle = new QLabel(m_overviewContainer);
  m_lblLibrarySubtitle->setObjectName(QStringLiteral("overviewLibrarySubtitle"));
  m_lblLibrarySubtitle->hide();

  // Library-scoped search (current folder / smart view) — not the title bar.
  m_overviewSearchBar = new QLineEdit(m_overviewContainer);
  m_overviewSearchBar->setObjectName(QStringLiteral("overviewSearchBar"));
  m_overviewSearchBar->setPlaceholderText(
      QStringLiteral("Notizen durchsuchen... (Strg+F)"));
  m_overviewSearchBar->setToolTip(QStringLiteral("Notizen durchsuchen (Strg+F)"));
  m_overviewSearchBar->setClearButtonEnabled(false);
  m_overviewSearchBar->setFixedHeight(UiScale::dp(36));
  m_overviewSearchBar->setMinimumWidth(0);
  m_overviewSearchBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_overviewSearchBar->setStyleSheet(QStringLiteral(
      "QLineEdit#overviewSearchBar {"
      "  background: transparent; border: none; padding: 0; font-size: 13px;"
      "}"));
  {
    QPalette pal = m_overviewSearchBar->palette();
    pal.setColor(QPalette::PlaceholderText, BlopStyle::paperInkMuted());
    m_overviewSearchBar->setPalette(pal);
    const bool darkLib = BlopTheme::instance().isDark();
    auto *frame = new QWidget(m_overviewContainer);
    frame->setObjectName(QStringLiteral("overviewSearchFrame"));
    frame->setFixedHeight(UiScale::dp(36));
    frame->setMinimumWidth(UiScale::dp(180));
    frame->setMaximumWidth(UiScale::dp(260));
    frame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    frame->setStyleSheet(QStringLiteral(
        "QWidget#overviewSearchFrame {"
        "  background: %1; border: 1px solid transparent; border-radius: %2px;"
        "}"
        "QWidget#overviewSearchFrame:focus-within { border: 1px solid %3; }")
                             .arg(darkLib ? QStringLiteral("#2A2E38")
                                          : QStringLiteral("#F3F4F6"))
                             .arg(UiScale::dp(8))
                             .arg(m_currentAccentColor.name(QColor::HexRgb)));
    auto *frameLay = new QHBoxLayout(frame);
    frameLay->setContentsMargins(UiScale::dp(12), 0, UiScale::dp(12), 0);
    frameLay->setSpacing(UiScale::dp(8));
    auto *searchIcon = new QLabel(frame);
    searchIcon->setPixmap(
        createModernIcon(QStringLiteral("search"), BlopStyle::paperInkMuted())
            .pixmap(UiScale::dp(16), UiScale::dp(16)));
    searchIcon->setFixedSize(UiScale::dp(16), UiScale::dp(16));
    frameLay->addWidget(searchIcon, 0, Qt::AlignVCenter);
    frameLay->addWidget(m_overviewSearchBar, 1);
    topBar->addStretch(1);
    topBar->addWidget(frame, 0, Qt::AlignVCenter);
  }

  // Reopen control when the detail pane is fully hidden (no collapsed strip).
  m_btnLibraryDetailShow = new QPushButton(m_overviewContainer);
  m_btnLibraryDetailShow->setObjectName(QStringLiteral("LibraryDetailShow"));
  m_btnLibraryDetailShow->setFixedSize(UiScale::dp(32), UiScale::dp(32));
  m_btnLibraryDetailShow->setCursor(Qt::PointingHandCursor);
  m_btnLibraryDetailShow->setToolTip(QStringLiteral("Details"));
  m_btnLibraryDetailShow->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  const bool detailDark = BlopTheme::instance().isDark();
  m_btnLibraryDetailShow->setStyleSheet(QStringLiteral(
      "QPushButton#LibraryDetailShow {"
      "  background: %1; color: #4B5563;"
      "  border: 1px solid %2; border-radius: 6px;"
      "}"
      "QPushButton#LibraryDetailShow:hover { background: %3; }")
                                            .arg(detailDark ? QStringLiteral("#1C2028")
                                                            : QStringLiteral("#FFFFFF"),
                                                 detailDark ? QStringLiteral("rgba(255,255,255,0.10)")
                                                            : QStringLiteral("#E5E7EB"),
                                                 detailDark ? QStringLiteral("rgba(255,255,255,0.08)")
                                                            : QStringLiteral("#F3F4F6")));
  m_btnLibraryDetailShow->setIcon(createModernIcon(
      QStringLiteral("inspector_panel"),
      detailDark ? QColor(0xC8, 0xCD, 0xD8) : QColor(0x4B, 0x55, 0x63)));
  connect(m_btnLibraryDetailShow, &QPushButton::clicked, this, [this]() {
    if (m_libraryDetail)
      m_libraryDetail->setCollapsed(!m_libraryDetail->isCollapsed());
  });

  // View toggles live on the OrgBar row above the notes (not the title row).
  const int viewBtn = UiScale::dp(32);
  const auto applyViewIcons = [this](bool listMode) {
    if (!m_btnLibraryGrid || !m_btnLibraryList)
      return;
    const bool dark = BlopTheme::instance().isDark();
    const QColor on = dark ? QColor(QStringLiteral("#60A5FA"))
                           : (m_currentAccentColor.isValid()
                                  ? m_currentAccentColor
                                  : BlopTheme::accentPrimary());
    const QColor off = dark ? QColor(0x9A, 0xA3, 0xB2)
                            : BlopStyle::paperInkMuted();
    const QString viewQss = dark
        ? QStringLiteral(
              "QPushButton { background: transparent; border: none; border-radius: 6px; }"
              "QPushButton:checked {"
              "  background: rgba(59,130,246,0.2);"
              "  border: 1px solid rgba(59,130,246,0.4);"
              "}"
              "QPushButton:hover:!checked { background: rgba(255,255,255,0.06); }")
        : QStringLiteral(
              "QPushButton { background: transparent; border: none; border-radius: 6px; }"
              "QPushButton:checked { background: #EFF6FF; }"
              "QPushButton:hover:!checked { background: #F3F4F6; }");
    m_btnLibraryGrid->setStyleSheet(viewQss);
    m_btnLibraryList->setStyleSheet(viewQss);
    m_btnLibraryGrid->setIcon(
        createModernIcon(QStringLiteral("grid_tiles"), listMode ? off : on));
    m_btnLibraryList->setIcon(
        createModernIcon(QStringLiteral("list_lines"), listMode ? on : off));
  };

  m_btnLibraryGrid = new QPushButton(m_libraryOrgBar);
  m_btnLibraryGrid->setFixedSize(viewBtn, viewBtn);
  m_btnLibraryGrid->setCursor(Qt::PointingHandCursor);
  m_btnLibraryGrid->setCheckable(true);
  m_btnLibraryGrid->setChecked(true);
  m_btnLibraryGrid->setToolTip(QStringLiteral("Rasteransicht"));
  m_btnLibraryGrid->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));

  m_btnLibraryList = new QPushButton(m_libraryOrgBar);
  m_btnLibraryList->setFixedSize(viewBtn, viewBtn);
  m_btnLibraryList->setCursor(Qt::PointingHandCursor);
  m_btnLibraryList->setCheckable(true);
  m_btnLibraryList->setToolTip(QStringLiteral("Listenansicht"));
  m_btnLibraryList->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  applyViewIcons(false);
  {
    auto *viewGroup = new QButtonGroup(m_libraryOrgBar);
    viewGroup->setExclusive(true);
    viewGroup->addButton(m_btnLibraryGrid);
    viewGroup->addButton(m_btnLibraryList);
  }
  m_libraryOrgBar->placeViewModeButtons(m_btnLibraryGrid, m_btnLibraryList);
  m_libraryOrgBar->placeInspectorButton(m_btnLibraryDetailShow);

  m_btnEmptyTrash = new QPushButton(QStringLiteral("🗑 Papierkorb leeren"),
                                    m_overviewContainer);
  m_btnEmptyTrash->setObjectName(QStringLiteral("EmptyTrashBtn"));
  m_btnEmptyTrash->setCursor(Qt::PointingHandCursor);
  m_btnEmptyTrash->setToolTip(QStringLiteral("Papierkorb leeren"));
  m_btnEmptyTrash->setFixedHeight(UiScale::dp(36));
  m_btnEmptyTrash->setStyleSheet(QStringLiteral(
      "QPushButton#EmptyTrashBtn {"
      "  background: #FEF2F2; color: #DC2626;"
      "  border: 1px solid #FECACA; border-radius: 8px;"
      "  padding: 0 14px; font-size: 13px; font-weight: 600;"
      "}"
      "QPushButton#EmptyTrashBtn:hover { background: #FEE2E2; }"));
  m_btnEmptyTrash->hide();
  connect(m_btnEmptyTrash, &QPushButton::clicked, this,
          &MainWindow::emptyLibraryTrash);
  topBar->addWidget(m_btnEmptyTrash, 0, Qt::AlignVCenter);

  // Prefer toggled over clicked: exclusive QButtonGroup can swallow a second
  // click on an already-checked sibling, and clicked alone was flaky with
  // FreeGridView still stuck in IconMode.
  connect(m_btnLibraryGrid, &QPushButton::toggled, this,
          [this, applyViewIcons](bool on) {
            if (!on || !m_btnLibraryGrid || !m_btnLibraryList)
              return;
            if (!m_libraryListMode) {
              applyViewIcons(false);
              return;
            }
            m_libraryListMode = false;
            applyViewIcons(false);
            updateGrid();
            if (m_fileListView)
              m_fileListView->viewport()->update();
          });
  connect(m_btnLibraryList, &QPushButton::toggled, this,
          [this, applyViewIcons](bool on) {
            if (!on || !m_btnLibraryGrid || !m_btnLibraryList)
              return;
            if (m_libraryListMode) {
              applyViewIcons(true);
              return;
            }
            m_libraryListMode = true;
            applyViewIcons(true);
            updateGrid();
            if (m_fileListView)
              m_fileListView->viewport()->update();
          });

  // Quiet create in the library header (also Ctrl+N).
  QPushButton *btnNewNote =
      new QPushButton(QStringLiteral("+ Neue Notiz"), m_overviewContainer);
  btnNewNote->setObjectName("overviewBtnNewNote");
  btnNewNote->setFixedHeight(UiScale::dp(36));
  btnNewNote->setMinimumWidth(UiScale::dp(120));
  btnNewNote->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  btnNewNote->setCursor(Qt::PointingHandCursor);
  btnNewNote->setToolTip(QStringLiteral("Neue Notiz (Strg+N)"));
  {
    const bool darkLib = BlopTheme::instance().isDark();
    const QString bg = darkLib ? m_currentAccentColor.name(QColor::HexRgb)
                               : QStringLiteral("#2563EB");
    const QString hover = darkLib ? m_currentAccentColor.name(QColor::HexRgb)
                                  : QStringLiteral("#1D4ED8");
    btnNewNote->setStyleSheet(QStringLiteral(
        "QPushButton#overviewBtnNewNote {"
        "  background: %1; color: #FFFFFF; border: none;"
        "  border-radius: %3px; padding: 0 14px;"
        "  font-size: 13px; font-weight: 500;"
        "  min-width: %4px;"
        "}"
        "QPushButton#overviewBtnNewNote:hover { background: %2; }")
                                  .arg(bg, hover)
                                  .arg(UiScale::dp(8))
                                  .arg(UiScale::dp(120)));
  }
  connect(btnNewNote, &QPushButton::clicked, this, [this]() {
    if (m_libraryCloudNotesMode)
      createCloudFolder();
    else
      onNewPage();
  });
  m_btnLibraryNewNote = btnNewNote;
  btnNewNote->show();
  topBar->addWidget(btnNewNote);

  QPushButton *btnNewFolder = new QPushButton(m_overviewContainer);
  btnNewFolder->setObjectName("overviewBtnNewFolder");
  btnNewFolder->hide();
  connect(btnNewFolder, &QPushButton::clicked, this, &MainWindow::onCreateFolder);

  headerLayout->addLayout(topBar);
#endif

#ifdef Q_OS_ANDROID
  overviewLayout->addLayout(headerLayout);
#endif

  if (m_overviewSearchBar) {
    connect(m_overviewSearchBar, &QLineEdit::textChanged, this,
            [this](const QString &) { applyLibraryFilters(); });
  }
#ifndef Q_OS_ANDROID
  // Title-bar search is retired; keep pointer but no sync.
#endif

  auto *libraryBody = new QWidget(m_overviewContainer);
  libraryBody->setObjectName(QStringLiteral("LibraryBody"));
  auto *libraryBodyLay = new QHBoxLayout(libraryBody);
  // Flush columns — no gutters between explorer / main / detail.
  libraryBodyLay->setContentsMargins(0, 0, 0, 0);
  libraryBodyLay->setSpacing(0);

  auto *libraryMain = new QWidget(libraryBody);
  libraryMain->setObjectName(QStringLiteral("LibraryMainColumn"));
  libraryMain->setAttribute(Qt::WA_StyledBackground, true);
  auto *libraryMainLay = new QVBoxLayout(libraryMain);
#ifndef Q_OS_ANDROID
  libraryMainLay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                                     UiScale::dp(20),
                                     UiScale::dp(BlopStyle::edgeInsetDp()),
                                     UiScale::dp(BlopStyle::edgeInsetDp()));
#else
  libraryMainLay->setContentsMargins(0, 0, 0, 0);
#endif
  libraryMainLay->setSpacing(0);
#ifndef Q_OS_ANDROID
  // Title + search live only above the note column (not over the detail pane).
  libraryMainLay->addLayout(headerLayout);
#endif

  m_libraryProxy = new LibraryFilterProxy(this);
  m_libraryProxy->setSourceModel(m_fileModel);
#ifndef Q_OS_ANDROID
  // Default: newest first (matches OrgBar Modified default).
  static_cast<LibraryFilterProxy *>(m_libraryProxy)
      ->setSort(LibraryFilterProxy::SortMode::Modified, Qt::DescendingOrder);
  if (m_libraryListHeader)
    m_libraryListHeader->setSort(LibraryListHeader::SortColumn::Modified,
                                 Qt::DescendingOrder);
#endif

#ifdef Q_OS_ANDROID
  m_libraryOrgBar = new LibraryOrgBar(libraryMain);
  m_libraryOrgBar->setAccentColor(m_currentAccentColor);
  connect(m_libraryOrgBar, &LibraryOrgBar::smartViewChanged, this,
          [this](LibraryOrgBar::SmartView v) {
            if (v != LibraryOrgBar::SmartView::All && m_libraryCloudNotesMode)
              setLibraryCloudNotesMode(false);
            setLibraryFavoritesMode(v == LibraryOrgBar::SmartView::Favorites);
            applyLibraryFilters();
          });
  connect(m_libraryOrgBar, &LibraryOrgBar::sortModeChanged, this,
          [this](LibraryOrgBar::SortMode) { applyLibraryFilters(); });
#else
  if (m_libraryOrgBar)
    m_libraryOrgBar->setParent(libraryMain);
#endif
  // isVisible() is false while the window is still being built, so a
  // visibility check here skipped the row and left the chips at (0,0)
  // on top of the notes.
  if (m_libraryOrgBar)
    libraryMainLay->addWidget(m_libraryOrgBar, 0);

#ifndef Q_OS_ANDROID
  m_libraryListHeader = new LibraryListHeader(libraryMain);
  m_libraryListHeader->hide();
  libraryMainLay->addWidget(m_libraryListHeader, 0);
  connect(m_libraryListHeader, &LibraryListHeader::sortRequested, this,
          [this](LibraryListHeader::SortColumn col, Qt::SortOrder order) {
            auto *proxy = static_cast<LibraryFilterProxy *>(m_libraryProxy);
            if (!proxy)
              return;
            LibraryFilterProxy::SortMode mode =
                LibraryFilterProxy::SortMode::Modified;
            switch (col) {
            case LibraryListHeader::SortColumn::Name:
              mode = LibraryFilterProxy::SortMode::Name;
              if (m_libraryOrgBar)
                m_libraryOrgBar->setSortMode(LibraryOrgBar::SortMode::Name);
              break;
            case LibraryListHeader::SortColumn::Place:
              mode = LibraryFilterProxy::SortMode::Place;
              break;
            case LibraryListHeader::SortColumn::Extent:
              mode = LibraryFilterProxy::SortMode::Size;
              break;
            case LibraryListHeader::SortColumn::Modified:
              mode = LibraryFilterProxy::SortMode::Modified;
              if (m_libraryOrgBar)
                m_libraryOrgBar->setSortMode(
                    LibraryOrgBar::SortMode::Modified);
              break;
            }
            proxy->setSort(mode, order);
          });
  connect(m_libraryListHeader, &LibraryListHeader::selectAllRequested, this,
          [this](bool selectAll) {
            if (!m_fileListView)
              return;
            if (selectAll)
              m_fileListView->selectAll();
            else
              m_fileListView->clearSelection();
          });
#endif

  m_fileListView = new FreeGridView(this);
  m_fileListView->setModel(m_libraryProxy);
  m_fileListView->setSelectionMode(QAbstractItemView::ExtendedSelection);
  m_fileListView->setSelectionBehavior(QAbstractItemView::SelectItems);
  // DragDrop (not DragOnly): FreeGridView accepts reorders, and DragOnly
  // ate double-clicks when the pointer moved between click and release.
  m_fileListView->setDragDropMode(QAbstractItemView::DragDrop);
  m_fileListView->setDefaultDropAction(Qt::MoveAction);
  m_fileListView->setDragDropOverwriteMode(false);
  // Drag threshold lives in FreeGridView so a shaky double-click still opens
  // and the rest of the app keeps the normal drag distance.
  // Prefer navigateLibraryToPath so fetchMore + directoryLoaded keep the grid
  // populated (bare mapFromSource often yields an empty view at first paint).
  navigateLibraryToPath(m_rootPath);
  applyStoragePrefsToLibrary();
  {
    QSettings densitySettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    m_libraryDensity = qBound(
        0, densitySettings.value(QStringLiteral("ui/libraryDensity"), 1).toInt(),
        2);
  }
  // Icon mode's minimumSizeHint is the whole grid. Without Ignored, that
  // minimum eats the org-bar row and the chips paint on the first notes.
  m_fileListView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
  m_fileListView->setMinimumHeight(0);
  m_fileListView->setSpacing(16);
  m_fileListView->setFrameShape(QFrame::NoFrame);
  m_fileListView->setStyleSheet(
      "QListView { background: transparent; border: none; }"
      "QListView::item { background: transparent; }");
  if (m_fileListView->viewport()) {
    m_fileListView->viewport()->setAutoFillBackground(false);
    m_fileListView->viewport()->setAttribute(Qt::WA_TranslucentBackground, true);
  }
#ifdef Q_OS_ANDROID
  // Android uses a dedicated Material-Design delegate that pulls glyphs
  // from the cached AndroidIcons library; the Windows path stays on the
  // legacy painter-driven ModernItemDelegate.
  m_fileListView->setItemDelegate(new AndroidTileDelegate(this, m_fileListView));
#else
  m_fileListView->setItemDelegate(new ModernItemDelegate(this));
#endif
  BlopScroll::enableFingerScroll(m_fileListView);
  // Dateien: Klick wählt aus (Mehrfach mit Strg/Shift oder Rahmen);
  // Doppelklick öffnet. Ordner öffnen weiterhin per Klick.
  auto mapToSource = [this](const QModelIndex &viewIndex) -> QModelIndex {
    if (!viewIndex.isValid() || !m_fileListView)
      return QModelIndex();
    // Trash view binds directly to QFileSystemModel (proxy hides .Papierkorb).
    if (m_fileListView->model() == m_fileModel)
      return viewIndex;
    if (!m_libraryProxy)
      return QModelIndex();
    return m_libraryProxy->mapToSource(viewIndex);
  };
  connect(m_fileListView, &QListView::clicked, this,
          [this, mapToSource](const QModelIndex &index) {
#ifdef Q_OS_ANDROID
            if (m_androidPillClickPending) {
              m_androidPillClickPending = false;
              return;
            }
#endif
            if (m_suppressLibraryClick) {
              m_suppressLibraryClick = false;
              return;
            }
            // Single click selects (ExtendedSelection). Folders still open;
            // notes open on double-click / Enter so multi-select + Entf works.
            if (m_libraryCloudNotesMode) {
              syncCloudDetailFromIndex(index);
              return;
            }
            if (m_libraryFavoritesMode) {
              const QString path = index.data(Qt::UserRole).toString();
              if (path.isEmpty())
                return;
              if (QFileInfo(path).isDir()) {
                setLibraryFavoritesMode(false);
                if (m_libraryOrgBar)
                  m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
                navigateLibraryToPath(path);
              }
              return;
            }
            const QModelIndex src = mapToSource(index);
            if (!m_fileModel || !src.isValid())
              return;
            // Click selects. Folders open on double-click so the detail
            // panel can describe a folder without entering it.
            if (m_libraryDetail) {
              const QString path = m_fileModel->filePath(src);
              if (!path.isEmpty())
                m_libraryDetail->setPath(path);
            }
          });
  connect(m_fileListView, &QListView::doubleClicked, this,
          [this, mapToSource](const QModelIndex &index) {
            if (m_libraryCloudNotesMode) {
              openCloudLibraryItem(index);
              return;
            }
            if (m_libraryFavoritesMode) {
              const QString path = index.data(Qt::UserRole).toString();
              if (path.isEmpty())
                return;
              if (QFileInfo(path).isDir()) {
                setLibraryFavoritesMode(false);
                if (m_libraryOrgBar)
                  m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
                navigateLibraryToPath(path);
                return;
              }
              openNotePath(path);
              return;
            }
            const QModelIndex src = mapToSource(index);
            if (m_fileModel && src.isValid()) {
              const QString path = m_fileModel->filePath(src);
              if (!path.isEmpty() && QFileInfo(path).isFile())
                openNotePath(path);
              else
                onFileDoubleClicked(src);
            }
          });
  {
    auto *delSc = new QShortcut(QKeySequence::Delete, m_fileListView);
    delSc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(delSc, &QShortcut::activated, this,
            &MainWindow::deleteSelectedLibraryItems);
    auto *bsSc = new QShortcut(QKeySequence(Qt::Key_Backspace), m_fileListView);
    bsSc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(bsSc, &QShortcut::activated, this,
            &MainWindow::deleteSelectedLibraryItems);
    auto *selAll = new QShortcut(QKeySequence::SelectAll, m_fileListView);
    selAll->setContext(Qt::WidgetWithChildrenShortcut);
    connect(selAll, &QShortcut::activated, this, [this]() {
      if (m_fileListView)
        m_fileListView->selectAll();
    });
    auto *enterSc =
        new QShortcut(QKeySequence(Qt::Key_Return), m_fileListView);
    enterSc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(enterSc, &QShortcut::activated, this,
            &MainWindow::openSelectedLibraryItem);
    auto *enterSc2 =
        new QShortcut(QKeySequence(Qt::Key_Enter), m_fileListView);
    enterSc2->setContext(Qt::WidgetWithChildrenShortcut);
    connect(enterSc2, &QShortcut::activated, this,
            &MainWindow::openSelectedLibraryItem);
#ifndef Q_OS_ANDROID
    auto *escSc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escSc->setContext(Qt::WindowShortcut);
    connect(escSc, &QShortcut::activated, this, [this]() {
      if (QApplication::focusWidget()) {
        if (qobject_cast<QLineEdit *>(QApplication::focusWidget()))
          return;
      }
      if (m_libraryDetail && !m_libraryDetail->isCollapsed() &&
          m_rightStack && m_rightStack->currentWidget() == m_overviewContainer)
        m_libraryDetail->setCollapsed(true);
    });
#endif
    // Ctrl+Z in trash restores selection (common expectation vs undo stack).
    auto *restoreSc =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z), m_fileListView);
    restoreSc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(restoreSc, &QShortcut::activated, this, [this]() {
      if (isLibraryTrashView())
        restoreSelectedLibraryItems();
    });
  }
  connect(m_fileListView, &FreeGridView::itemDropped, this,
          &MainWindow::onItemDropped);
  m_fileListView->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_fileListView, &QWidget::customContextMenuRequested,
          [this, mapToSource](const QPoint &pos) {
            const QPoint global = m_fileListView->viewport()->mapToGlobal(pos);
            if (m_libraryCloudNotesMode) {
              showCloudContextMenu(global, m_fileListView->indexAt(pos));
              return;
            }
            // List rows use ⋯ for actions. Right-click sets how large the
            // rows or tiles are. Grid cards keep the action menu on the tile.
            if (!m_libraryListMode) {
              if (m_libraryFavoritesMode) {
                const QModelIndex favIdx = m_fileListView->indexAt(pos);
                const QString path =
                    favIdx.isValid() ? favIdx.data(Qt::UserRole).toString()
                                     : QString();
                if (!path.isEmpty() && m_fileModel) {
                  const QModelIndex src = m_fileModel->index(path);
                  if (src.isValid()) {
                    showContextMenu(global, src);
                    return;
                  }
                }
              } else {
                const QModelIndex index =
                    mapToSource(m_fileListView->indexAt(pos));
                if (index.isValid()) {
                  showContextMenu(global, index);
                  return;
                }
              }
            }
            showLibrarySizeMenu(global);
          });
  connect(m_fileListView, &FreeGridView::longPressed, this,
          [this](const QPoint &pos) {
            showLibrarySizeMenu(m_fileListView->viewport()->mapToGlobal(pos));
          });

#ifndef Q_OS_ANDROID
  m_libraryBulkBar = new QWidget(libraryMain);
  m_libraryBulkBar->setObjectName(QStringLiteral("LibraryBulkBar"));
  m_libraryBulkBar->setAttribute(Qt::WA_StyledBackground, true);
  m_libraryBulkBar->hide();
  {
    auto *bulkLay = new QHBoxLayout(m_libraryBulkBar);
    bulkLay->setContentsMargins(0, UiScale::dp(4), 0, UiScale::dp(8));
    bulkLay->setSpacing(UiScale::dp(10));
    m_lblLibraryBulkCount = new QLabel(m_libraryBulkBar);
    m_lblLibraryBulkCount->setObjectName(QStringLiteral("LibraryBulkCount"));
    bulkLay->addWidget(m_lblLibraryBulkCount, 0, Qt::AlignVCenter);
    bulkLay->addStretch(1);
    auto makeBulkBtn = [&](const QString &text) {
      auto *b = new QPushButton(text, m_libraryBulkBar);
      b->setCursor(Qt::PointingHandCursor);
      b->setFlat(true);
      b->setObjectName(QStringLiteral("LibraryBulkAction"));
      return b;
    };
    m_btnLibraryBulkDelete = makeBulkBtn(QStringLiteral("Löschen"));
    m_btnLibraryBulkMove = makeBulkBtn(QStringLiteral("Verschieben"));
    m_btnLibraryBulkTag = makeBulkBtn(QStringLiteral("Tag…"));
    connect(m_btnLibraryBulkDelete, &QPushButton::clicked, this,
            &MainWindow::deleteSelectedLibraryItems);
    connect(m_btnLibraryBulkMove, &QPushButton::clicked, this,
            &MainWindow::promptMoveSelectedLibraryItems);
    connect(m_btnLibraryBulkTag, &QPushButton::clicked, this, [this]() {
      assignTagsForNotePaths(selectedLibraryPaths());
    });
    bulkLay->addWidget(m_btnLibraryBulkDelete);
    bulkLay->addWidget(m_btnLibraryBulkMove);
    bulkLay->addWidget(m_btnLibraryBulkTag);
    const QString ink = BlopStyle::paperInk().name(QColor::HexRgb);
    const QString muted = BlopStyle::paperInkMuted().name(QColor::HexRgb);
    const QString acc = BlopTheme::accentPrimary().name(QColor::HexRgb);
    m_libraryBulkBar->setStyleSheet(QStringLiteral(
        "QWidget#LibraryBulkBar { background: transparent; }"
        "QLabel#LibraryBulkCount { color: %1; font-size: 12px; font-weight: 650; }"
        "QPushButton#LibraryBulkAction {"
        "  background: transparent; color: %2; border: none;"
        "  font-size: 12px; font-weight: 600; padding: 4px 2px;"
        "}"
        "QPushButton#LibraryBulkAction:hover { color: %3; }")
                                        .arg(ink, muted, acc));
  }
  libraryMainLay->addWidget(m_libraryBulkBar, 0);

  m_lblLibraryStatusFlash = new QLabel(libraryMain);
  m_lblLibraryStatusFlash->setObjectName(QStringLiteral("LibraryStatusFlash"));
  m_lblLibraryStatusFlash->setStyleSheet(QStringLiteral(
      "QLabel#LibraryStatusFlash { color: %1; font-size: 11px; font-weight: 500; "
      "background: transparent; }")
                                             .arg(BlopStyle::paperInkMuted().name(
                                                 QColor::HexRgb)));
  m_lblLibraryStatusFlash->hide();
  libraryMainLay->addWidget(m_lblLibraryStatusFlash, 0);

  // One-shot shell hint retired — kept as hidden label for API stability.
  m_lblLibraryShellHint = new QLabel(libraryMain);
  m_lblLibraryShellHint->setObjectName(QStringLiteral("LibraryShellHint"));
  m_lblLibraryShellHint->hide();
  QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
      .setValue(QStringLiteral("ui/libraryShellHintShown"), true);
#endif

  libraryMainLay->addWidget(m_fileListView, 1);
  applyLibraryFilters();

  m_emptyStateHost = new QWidget(libraryMain);
  m_emptyStateHost->setObjectName(QStringLiteral("LibraryEmptyState"));
  m_emptyStateHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  m_emptyStateHost->hide();
  auto *emptyLay = new QVBoxLayout(m_emptyStateHost);
  const bool phoneEmpty = UiScale::isAndroidPhoneUi(this);
  emptyLay->setContentsMargins(UiScale::dp(32), UiScale::dp(phoneEmpty ? 40 : 48),
                               UiScale::dp(32), UiScale::dp(32));
  emptyLay->setSpacing(UiScale::dp(10));
  emptyLay->addStretch(2);

  m_lblEmptyIcon = new QLabel(m_emptyStateHost);
  m_lblEmptyIcon->setObjectName(QStringLiteral("overviewEmptyIcon"));
  m_lblEmptyIcon->setAlignment(Qt::AlignCenter);
  m_lblEmptyIcon->setFixedSize(UiScale::dp(48), UiScale::dp(48));
  emptyLay->addWidget(m_lblEmptyIcon, 0, Qt::AlignHCenter);

  m_lblEmptyTitle = new QLabel(QStringLiteral("Noch keine Notizen"),
                              m_emptyStateHost);
  m_lblEmptyTitle->setObjectName(QStringLiteral("overviewEmptyTitle"));
  m_lblEmptyTitle->setAlignment(Qt::AlignHCenter);
  emptyLay->addWidget(m_lblEmptyTitle, 0, Qt::AlignHCenter);

  m_lblEmptySubtitle =
      new QLabel(QStringLiteral("Lege deine erste Notiz an — oder ziehe Dateien hierher."),
                 m_emptyStateHost);
  m_lblEmptySubtitle->setObjectName(QStringLiteral("overviewEmptySubtitle"));
  m_lblEmptySubtitle->setAlignment(Qt::AlignHCenter);
  m_lblEmptySubtitle->setWordWrap(true);
  m_lblEmptySubtitle->setMaximumWidth(UiScale::dp(360));
  emptyLay->addWidget(m_lblEmptySubtitle, 0, Qt::AlignHCenter);

  emptyLay->addSpacing(UiScale::dp(6));

  m_btnEmptyCta =
      new QPushButton(QStringLiteral("Notiz erstellen"), m_emptyStateHost);
  m_btnEmptyCta->setObjectName(QStringLiteral("overviewEmptyCta"));
  m_btnEmptyCta->setCursor(Qt::PointingHandCursor);
  m_btnEmptyCta->setFixedHeight(UiScale::dp(phoneEmpty ? 40 : 32));
  m_btnEmptyCta->setMinimumWidth(UiScale::dp(phoneEmpty ? 180 : 140));
  m_btnEmptyCta->setMaximumWidth(UiScale::dp(240));
  connect(m_btnEmptyCta, &QPushButton::clicked, this, [this]() {
    if (m_libraryCloudNotesMode) {
      if (m_overviewSearchBar &&
          !m_overviewSearchBar->text().trimmed().isEmpty()) {
        m_overviewSearchBar->clear();
        applyLibraryFilters();
        return;
      }
      setLibraryCloudNotesMode(false);
      if (m_libraryOrgBar)
        m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
      navigateLibraryToPath(m_rootPath);
      return;
    }
    const bool smartFiltered =
        m_libraryOrgBar &&
        m_libraryOrgBar->smartView() != LibraryOrgBar::SmartView::All;
    const bool searchFiltered =
        m_overviewSearchBar && !m_overviewSearchBar->text().trimmed().isEmpty();
    const bool tagFiltered =
        m_libraryTagsPanel && !m_libraryTagsPanel->selectedTags().isEmpty();
    if (smartFiltered || searchFiltered || tagFiltered) {
      if (m_libraryOrgBar)
        m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
      if (m_overviewSearchBar)
        m_overviewSearchBar->clear();
      if (m_libraryTagsPanel)
        m_libraryTagsPanel->clearSelection();
      applyLibraryFilters();
      return;
    }
    onNewPage();
  });
  BlopRipple::attachPressFeedback(m_btnEmptyCta, 0.94);
  emptyLay->addWidget(m_btnEmptyCta, 0, Qt::AlignHCenter);

  emptyLay->addStretch(3);
  libraryMainLay->addWidget(m_emptyStateHost, 1);
  updateSidebarBadges();
  libraryBodyLay->addWidget(libraryMain, 1);
#ifndef Q_OS_ANDROID
  if (!UiScale::isAndroidPhoneUi(this)) {
    m_libraryDetail = new LibraryDetailPanel(libraryBody);
    m_libraryDetail->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    libraryBodyLay->addWidget(m_libraryDetail, 0, Qt::AlignRight);
    auto syncDetailShowBtn = [this]() {
      if (!m_btnLibraryDetailShow || !m_libraryDetail)
        return;
      m_btnLibraryDetailShow->setVisible(true);
      m_btnLibraryDetailShow->setToolTip(
          m_libraryDetail->isCollapsed()
              ? QStringLiteral("Details einblenden")
              : QStringLiteral("Details ausblenden"));
      syncLibraryShellCorners();
    };
    connect(m_libraryDetail, &LibraryDetailPanel::collapsedChanged, this,
            [syncDetailShowBtn](bool) { syncDetailShowBtn(); });
    syncDetailShowBtn();
    syncLibraryShellCorners();
    connect(m_libraryDetail, &LibraryDetailPanel::openRequested, this,
            [this](const QString &path) {
              const QFileInfo info(path);
              if (!info.exists())
                return;
              if (info.isDir())
                navigateLibraryToPath(path);
              else
                openNotePath(path);
            });
    connect(m_libraryDetail, &LibraryDetailPanel::cloudOpenRequested, this,
            [this]() {
              if (m_fileListView)
                openCloudLibraryItem(m_fileListView->currentIndex());
            });
    connect(m_libraryDetail, &LibraryDetailPanel::cloudRenameRequested, this,
            [this]() {
              if (m_fileListView)
                renameCloudLibraryItem(m_fileListView->currentIndex());
            });
    connect(m_libraryDetail, &LibraryDetailPanel::cloudDeleteRequested, this,
            [this]() { deleteCloudLibraryItems(); });
    connect(m_libraryDetail, &LibraryDetailPanel::favoriteChanged, this,
            [this](const QString &, bool) {
              applyLibraryFilters();
              updateSidebarBadges();
              if (m_fileListView)
                m_fileListView->viewport()->update();
            });
    connect(m_libraryDetail, &LibraryDetailPanel::renameRequested, this,
            [this](const QString &path) {
              if (!m_fileModel)
                return;
              const QModelIndex idx = m_fileModel->index(path);
              if (idx.isValid())
                startRename(idx);
            });
    connect(m_libraryDetail, &LibraryDetailPanel::deleteRequested, this,
            [this](const QString &path) {
              if (!m_fileListView || !m_fileModel)
                return;
              const QModelIndex src = m_fileModel->index(path);
              if (!src.isValid())
                return;
              QModelIndex view = src;
              if (m_libraryProxy && m_fileListView->model() == m_libraryProxy)
                view = m_libraryProxy->mapFromSource(src);
              if (view.isValid()) {
                m_fileListView->setCurrentIndex(view);
                m_fileListView->selectionModel()->select(
                    view, QItemSelectionModel::ClearAndSelect);
              }
              deleteSelectedLibraryItems();
              if (m_libraryDetail)
                m_libraryDetail->clearSelection();
            });
    wireLibrarySelectionModel();
    if (m_fileModel) {
      connect(m_fileModel, &QFileSystemModel::fileRenamed, this,
              [this](const QString &dir, const QString &,
                     const QString &newName) {
                if (m_libraryDetail)
                  m_libraryDetail->setPath(QDir(dir).filePath(newName));
              });
    }
  }
#endif
  // Tags panel is hosted in the left Super sidebar (setupSidebar).

  // Notes overview: library grid only (Dashboard lives in m_shellStack).
  overviewLayout->addWidget(libraryBody, 1);

  {
    // Surface calendar sync problems instead of failing silently.
    auto *cal = &CalendarService::instance();
    connect(cal, &CalendarService::googleSyncFailed, this,
            [this](const QString &msg) { showAndroidToast(this, msg); });
    connect(cal, &CalendarService::googleAuthRequired, this, [this]() {
      static bool asked = false; // once per session; Settings stays available
      if (asked)
        return;
      asked = true;
      QTimer::singleShot(0, this, [this]() {
        if (BlopDialogs::confirm(
                this, QStringLiteral("Google Kalender"),
                QStringLiteral("Die Google-Anmeldung ist abgelaufen. Jetzt "
                               "erneut verbinden?"),
                QStringLiteral("Verbinden"), QStringLiteral("Später")))
          CalendarService::instance().connectGoogle();
      });
    });
  }
  CalendarService::instance().refreshGoogle();
  setupPhoneLibraryNav();

  m_editorContainer = new QWidget(this);



  m_editorContainer = new QWidget(this);
  // KEIN installEventFilter - damit Klicks auf Buttons korrekt weitergeleitet werden!
  
  // Das primäre Editor-Layout
  QHBoxLayout *editorMainLayout = new QHBoxLayout(m_editorContainer);
  editorMainLayout->setContentsMargins(0, 0, 0, 0);
  editorMainLayout->setSpacing(0);

  m_editorCenterWidget = new QWidget(m_editorContainer);
  m_editorCenterWidget->setObjectName(QStringLiteral("EditorCenter"));
  // Allow the floating bottom notch to paint its full border-radius without
  // the parent clipping the lower edge.
  m_editorCenterWidget->setAttribute(Qt::WA_OpaquePaintEvent, false);
  QVBoxLayout *centerLayout = new QVBoxLayout(m_editorCenterWidget);
  centerLayout->setContentsMargins(0, 0, 0, 0);
  centerLayout->setSpacing(0);

  // ── Floating Toolbar ─────────────────────────────────────────────────────
  ModernToolbar *topToolbar = nullptr;
  AndroidPhoneToolbar *phoneToolbar = nullptr;
  // Real Android phones + desktop BLOP_SIMULATE_ANDROID_PHONE=1.
  const bool usePhoneToolbar = UiScale::isAndroidPhoneUi(this);
  if (usePhoneToolbar) {
    phoneToolbar = new AndroidPhoneToolbar(m_editorCenterWidget);
    phoneToolbar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    phoneToolbar->resize(UiScale::dp(360), UiScale::dp(44));
    m_floatingTools = phoneToolbar;
  } else {
    topToolbar = new ModernToolbar(m_editorCenterWidget);
#ifdef Q_OS_ANDROID
    topToolbar->setOrientation(ModernToolbar::Horizontal);
    // Android Tablet: keep toolbar behavior deterministic (fixed/docked).
    topToolbar->setDraggable(false);
    topToolbar->setDockMode(true);
    topToolbar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    topToolbar->setMinimumSize(0, 0);
    topToolbar->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    int idealW = topToolbar->calculateMinLength();
    topToolbar->setFixedHeight(UiScale::dp(56));
    topToolbar->resize(idealW, UiScale::dp(56));
#else
    // Desktop studio: K snapped bottom pill is primary; J float when undocked.
    topToolbar->setDockMode(true);
    topToolbar->applyStudioSnappedPill();
    topToolbar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(topToolbar, &ModernToolbar::dockModeChanged, this,
            [this](bool) {
              positionDrawboardToolbar();
              positionNoteChrome();
            });
    connect(topToolbar, &ModernToolbar::toolOptionsRequested, this, [this]() {
      m_toolPropertiesVisible = true;
      if (m_toolPropertiesPanel) {
        m_toolPropertiesPanel->show();
        m_toolPropertiesPanel->syncFromToolManager();
      }
      if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
        tb->setPropertiesPanelOpen(true);
      positionDrawboardToolbar();
      positionNoteChrome();
      if (m_toolPropertiesPanel) {
        m_toolPropertiesPanel->raise();
      }
    });
    connect(topToolbar, &ModernToolbar::propertiesPanelToggleRequested, this,
            [this]() {
              m_toolPropertiesVisible = !m_toolPropertiesVisible;
              if (m_toolPropertiesPanel)
                m_toolPropertiesPanel->setVisible(m_toolPropertiesVisible);
              if (m_toolPropertiesVisible && m_toolPropertiesPanel)
                m_toolPropertiesPanel->syncFromToolManager();
              if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
                tb->setPropertiesPanelOpen(m_toolPropertiesVisible);
              positionNoteChrome();
            });
    connect(topToolbar, &ModernToolbar::markupLibraryRequested, this, [this]() {
      QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      const QString id =
          s.value(QStringLiteral("ui/markup_library_pending_insert")).toString();
      s.remove(QStringLiteral("ui/markup_library_pending_insert"));
      if (id.isEmpty())
        return;
      if (MultiPageNoteView *view = currentNoteView())
        view->insertMarkupLibraryItem(id);
    });
    connect(topToolbar, &ModernToolbar::railDockEdgeChanged, this,
            [this](ModernToolbar::RailDockEdge) { positionNoteChrome(); });
    topToolbar->setAccentColor(NoteChrome::accent());

    // Desktop: the four mockup toolbars replace the ModernToolbar rail. The
    // ModernToolbar stays constructed (shortcuts, rail slots, props panel)
    // but is never shown while m_noteToolbars exists.
    topToolbar->setFloatingChromeSuppressed(true);
    m_noteToolbars = new NoteToolbarHost(m_editorCenterWidget);
    connect(m_noteToolbars, &NoteToolbarHost::undoRequested, this,
            &MainWindow::onUndo);
    connect(m_noteToolbars, &NoteToolbarHost::redoRequested, this,
            &MainWindow::onRedo);
    connect(m_noteToolbars, &NoteToolbarHost::penStudioRequested, this, [this]() {
      if (!m_penStudio)
        m_penStudio = new PenStudioPopover(m_editorCenterWidget);
      if (m_penStudio->isVisible()) {
        m_penStudio->hide();
        return;
      }
      m_penStudio->present(m_noteToolbars->studioAnchorGlobal(),
                           m_noteToolbars->studioOpensBelow());
    });
    connect(m_noteToolbars, &NoteToolbarHost::toolOptionsRequested, this,
            [this]() {
              setToolPropertiesVisible(!m_toolPropertiesVisible);
            });
    connect(m_noteToolbars, &NoteToolbarHost::toolSettingsOverlayRequested,
            this, [this]() { showPageSettingsTab(1); });
    connect(m_noteToolbars, &NoteToolbarHost::styleChanged, this,
            [this]() { positionNoteChrome(); });
    {
      auto *poll = new QTimer(this);
      poll->setInterval(400);
      connect(poll, &QTimer::timeout, this, [this]() {
        if (noteToolbarsActive())
          syncNoteToolbarUndoState();
      });
      poll->start();
    }

    m_strukturBackPill = new QPushButton(m_editorCenterWidget);
    m_strukturBackPill->setObjectName(QStringLiteral("StrukturBackPill"));
    m_strukturBackPill->setCursor(Qt::PointingHandCursor);
    m_strukturBackPill->setFocusPolicy(Qt::NoFocus);
    m_strukturBackPill->setFixedHeight(UiScale::dp(34));
    styleStrukturBackPill();
    m_strukturBackPill->hide();
    connect(m_strukturBackPill, &QPushButton::clicked, this,
            &MainWindow::returnToStruktur);

    m_floatingTools = topToolbar;
    applyToolHotkeys();
        // Studio: open light tool properties sheet.
    {
      auto *sc = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+O")),
                               m_editorCenterWidget);
      sc->setContext(Qt::WidgetWithChildrenShortcut);
      connect(sc, &QShortcut::activated, this, [this]() {
        m_toolPropertiesVisible = true;
        if (m_toolPropertiesPanel) {
          m_toolPropertiesPanel->syncFromToolManager();
          m_toolPropertiesPanel->show();
          m_toolPropertiesPanel->raise();
        }
        if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
          tb->setPropertiesPanelOpen(true);
        positionDrawboardToolbar();
        positionNoteChrome();
        if (m_toolPropertiesPanel)
          m_toolPropertiesPanel->raise();
      });
    }
    // Studio: toggle K snapped pill ↔ J floating rail.
    {
      auto *sc = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+J")),
                               m_editorCenterWidget);
      sc->setContext(Qt::WidgetWithChildrenShortcut);
      connect(sc, &QShortcut::activated, this, [this, topToolbar]() {
        if (!topToolbar)
          return;
        QWidget *fw = QApplication::focusWidget();
        if (qobject_cast<QLineEdit *>(fw) || qobject_cast<QTextEdit *>(fw) ||
            qobject_cast<QPlainTextEdit *>(fw))
          return;
        topToolbar->setDockMode(!topToolbar->isDockedMode());
      });
    }
    // Space is hold-to-pan in MultiPageNoteView (not a permanent Hand switch).

    auto bindFitShortcut = [this](const QKeySequence &seq, bool width) {
      auto *sc = new QShortcut(seq, m_editorCenterWidget);
      sc->setContext(Qt::WidgetWithChildrenShortcut);
      connect(sc, &QShortcut::activated, this, [this, width]() {
        if (auto *view = currentNoteView()) {
          if (width)
            view->fitToWidth();
          else
            view->fitPage();
          updateNoteBottomChrome();
        } else if (CanvasView *cv = getCurrentCanvas()) {
          if (width)
            cv->fitToWidth();
          else
            cv->fitPage();
          updateNoteBottomChrome();
        }
      });
    };
    bindFitShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), false);
    bindFitShortcut(QKeySequence(Qt::CTRL | Qt::Key_9), true);
#endif
    m_floatingTools = topToolbar;
  }
  m_floatingTools->raise();

#ifndef Q_OS_ANDROID
  // Always apply persisted studio layout (default A). Debug palette stays opt-in.
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    tb->setStudioToolbarVariant(ModernToolbar::loadPersistedStudioVariant(),
                                false);
    connect(tb, &ModernToolbar::studioToolbarVariantChanged, this,
            [this](ModernToolbar::StudioToolbarVariant) {
              positionDrawboardToolbar();
            });
    const bool envDebug = qEnvironmentVariableIsSet("BLOP_TOOLBAR_DEBUG");
    QSettings dbg(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const bool settingsDebug =
        dbg.value(QStringLiteral("diag/toolbarDebug"), false).toBool();
    if (envDebug || settingsDebug) {
      m_toolbarDebugPalette =
          new StudioToolbarDebugPalette(tb, m_editorCenterWidget);
      m_toolbarDebugPalette->move(UiScale::dp(12), UiScale::dp(12));
      m_toolbarDebugPalette->show();
      m_toolbarDebugPalette->raise();
      connect(m_toolbarDebugPalette,
              &StudioToolbarDebugPalette::variantChosen, this,
              [this](int) { positionDrawboardToolbar(); });
    }
  }
#endif

#ifndef Q_OS_ANDROID
  // Radial FAB is optional (Radial toolbar style only). Keep constructed but
  // hidden in the default Drawboard vertical-rail layout to avoid overlap.
  m_radialFab = new RadialToolbarFab(m_editorCenterWidget);
  m_radialFab->setAccentColor(m_currentAccentColor);
  m_radialFab->hide();
  connect(m_radialFab, &RadialToolbarFab::toolSelected, this,
          [this](ToolMode mode) {
            ToolManager::instance().selectTool(mode);
            if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
              tb->setToolMode(mode);
              tb->openToolOptions();
            }
          });
  connect(m_radialFab, &RadialToolbarFab::undoRequested, this,
          &MainWindow::onUndo);
#endif

  // Install event filter to center the floating tools automatically on resize
  m_editorCenterWidget->installEventFilter(this);


  m_editorTabs = new QTabWidget(this);
  m_editorTabs->setDocumentMode(true);
  m_editorTabs->setTabsClosable(true);
  m_editorTabs->tabBar()->hide(); // We use the custom header tab bar instead
  // Style the tab bar to match the dark UI
  m_editorTabs->setStyleSheet(BlopTheme::themed(
      "QTabBar::tab {"
      "  background: transparent;"
      "  color: #888;"
      "  padding: 6px 16px;"
      "  border: none;"
      "  font-size: 12px;"
      "}"
      "QTabBar::tab:selected {"
      "  color: #F4F5FB;"
      "  border-bottom: 2px solid #5B9DFF;"
      "}"
      "QTabBar::tab:hover { color: #ccc; }"
      "QTabWidget::pane { border: none; }"));
  connect(m_editorTabs, &QTabWidget::tabCloseRequested, this,
          [this](int index) { closeEditorTabAt(index); });
  connect(m_editorTabs, &QTabWidget::currentChanged, this,
          &MainWindow::onTabChanged);
  centerLayout->addWidget(m_editorTabs);

  // ── Note Page Header (kept for Android; hidden on desktop Drawboard chrome) ─
  m_noteHeader = new QWidget(m_editorCenterWidget);
  m_noteHeader->setObjectName(QStringLiteral("NoteHeader"));
  m_noteHeader->setFixedHeight(UiScale::dp(44));
  QHBoxLayout *noteHeaderLayout = new QHBoxLayout(m_noteHeader);
  noteHeaderLayout->setContentsMargins(UiScale::dp(18), 0, UiScale::dp(12), 0);
  noteHeaderLayout->setSpacing(UiScale::dp(10));

  m_lblNoteHeaderTitle = new QLabel(m_noteHeader);
  noteHeaderLayout->addWidget(m_lblNoteHeaderTitle);
  noteHeaderLayout->addStretch(1);

  m_lblNoteHeaderMeta = new QLabel(m_noteHeader);
  noteHeaderLayout->addWidget(m_lblNoteHeaderMeta);

  m_btnNoteHeaderLayout = new ModernButton(m_noteHeader);
  m_btnNoteHeaderLayout->setObjectName(QStringLiteral("NoteHeaderLayoutBtn"));
  m_btnNoteHeaderLayout->setFixedSize(UiScale::dp(32), UiScale::dp(32));
  m_btnNoteHeaderLayout->setToolTip(QStringLiteral("Seitenlayout & Hintergrund"));
  connect(m_btnNoteHeaderLayout, &QAbstractButton::clicked, this, [this]() {
    if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget()))
      if (auto *view = editor->view())
        view->openPageLayoutForVisiblePage();
  });
  noteHeaderLayout->addWidget(m_btnNoteHeaderLayout);
  styleNoteHeaderChrome();

  m_noteHeader->hide();
#ifndef Q_OS_ANDROID
  // Desktop Drawboard: title bar tabs replace the note header band.
  m_noteHeader->setVisible(false);
  m_noteHeader->setFixedHeight(0);
#else
  centerLayout->insertWidget(0, m_noteHeader);
#endif

  // ── Drawboard utilities bar: edge-dockable undo/redo · page · zoom ────────
  {
    QSettings edgeSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const int edgeVal =
        edgeSettings.value(QStringLiteral("ui/noteChromeEdge"),
                           int(NoteChromeEdge::Bottom))
            .toInt();
    if (edgeVal >= int(NoteChromeEdge::Top) &&
        edgeVal <= int(NoteChromeEdge::Right))
      m_noteChromeEdge = static_cast<NoteChromeEdge>(edgeVal);
    else
      m_noteChromeEdge = NoteChromeEdge::Bottom;
  }
  m_noteBottomChrome = new QWidget(m_editorCenterWidget);
  m_noteBottomChrome->setObjectName(QStringLiteral("NoteBottomChrome"));
  m_noteBottomChrome->setAttribute(Qt::WA_StyledBackground, true);
  m_noteBottomChrome->setCursor(Qt::ArrowCursor);
  m_noteChromeLayout = new QBoxLayout(QBoxLayout::LeftToRight, m_noteBottomChrome);
  m_noteChromeLayout->setContentsMargins(UiScale::dp(8), UiScale::dp(4),
                                         UiScale::dp(8), UiScale::dp(4));
  m_noteChromeLayout->setSpacing(UiScale::dp(4));

  m_btnNoteChromeGrip = new QPushButton(m_noteBottomChrome);
  m_btnNoteChromeGrip->setObjectName(QStringLiteral("NoteChromeGrip"));
  m_btnNoteChromeGrip->setToolTip(
      QStringLiteral("Ziehen zum Andocken · Rechtsklick: Rand wählen"));
  m_btnNoteChromeGrip->setCursor(Qt::SizeAllCursor);
  m_btnNoteChromeGrip->setFlat(true);
  m_btnNoteChromeGrip->setFocusPolicy(Qt::NoFocus);
  m_btnNoteChromeGrip->setFixedSize(UiScale::dp(28), UiScale::dp(36));
  m_btnNoteChromeGrip->installEventFilter(this);
  m_noteChromeLayout->addWidget(m_btnNoteChromeGrip, 0, Qt::AlignCenter);

  m_noteChromeLayout->addStretch(1);

  m_btnNoteUndo = new QPushButton(m_noteBottomChrome);
  m_btnNoteUndo->setObjectName(QStringLiteral("NoteBtnUndo"));
  m_btnNoteUndo->setToolTip(QStringLiteral("Rückgängig"));
  m_btnNoteUndo->setCursor(Qt::PointingHandCursor);
  m_btnNoteUndo->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNoteUndo, &QPushButton::clicked, this, &MainWindow::onUndo);
  m_noteChromeLayout->addWidget(m_btnNoteUndo, 0, Qt::AlignCenter);

  m_btnNoteRedo = new QPushButton(m_noteBottomChrome);
  m_btnNoteRedo->setObjectName(QStringLiteral("NoteBtnRedo"));
  m_btnNoteRedo->setToolTip(QStringLiteral("Wiederholen"));
  m_btnNoteRedo->setCursor(Qt::PointingHandCursor);
  m_btnNoteRedo->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNoteRedo, &QPushButton::clicked, this, &MainWindow::onRedo);
  m_noteChromeLayout->addWidget(m_btnNoteRedo, 0, Qt::AlignCenter);

  m_noteChromeSep1 = new QFrame(m_noteBottomChrome);
  m_noteChromeSep1->setObjectName(QStringLiteral("NoteChromeSep"));
  m_noteChromeSep1->setFrameShape(QFrame::NoFrame);
  m_noteChromeLayout->addWidget(m_noteChromeSep1, 0, Qt::AlignCenter);

  m_btnNotePagePrev = new QPushButton(m_noteBottomChrome);
  m_btnNotePagePrev->setObjectName(QStringLiteral("NoteBtnPagePrev"));
  m_btnNotePagePrev->setToolTip(QStringLiteral("Vorherige Seite"));
  m_btnNotePagePrev->setCursor(Qt::PointingHandCursor);
  m_btnNotePagePrev->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNotePagePrev, &QPushButton::clicked, this, [this]() {
    if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
      if (auto *view = editor->view()) {
        const int idx = view->currentPageIndex();
        if (idx > 0)
          view->scrollToPage(idx - 1, true);
        updateNoteBottomChrome();
      }
    }
  });
  m_noteChromeLayout->addWidget(m_btnNotePagePrev, 0, Qt::AlignCenter);

  m_lblNotePage = new QLabel(QStringLiteral("1 of 1"), m_noteBottomChrome);
  m_lblNotePage->setObjectName(QStringLiteral("NoteLblPage"));
  m_lblNotePage->setAlignment(Qt::AlignCenter);
  m_lblNotePage->setMinimumWidth(UiScale::dp(64));
  m_noteChromeLayout->addWidget(m_lblNotePage, 0, Qt::AlignCenter);

  m_btnNotePageNext = new QPushButton(m_noteBottomChrome);
  m_btnNotePageNext->setObjectName(QStringLiteral("NoteBtnPageNext"));
  m_btnNotePageNext->setToolTip(QStringLiteral("Nächste Seite"));
  m_btnNotePageNext->setCursor(Qt::PointingHandCursor);
  m_btnNotePageNext->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNotePageNext, &QPushButton::clicked, this, [this]() {
    if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
      if (auto *view = editor->view()) {
        const int idx = view->currentPageIndex();
        if (idx + 1 < view->pageCount())
          view->scrollToPage(idx + 1, true);
        updateNoteBottomChrome();
      }
    }
  });
  m_noteChromeLayout->addWidget(m_btnNotePageNext, 0, Qt::AlignCenter);

  m_noteChromeSep2 = new QFrame(m_noteBottomChrome);
  m_noteChromeSep2->setObjectName(QStringLiteral("NoteChromeSep"));
  m_noteChromeSep2->setFrameShape(QFrame::NoFrame);
  m_noteChromeLayout->addWidget(m_noteChromeSep2, 0, Qt::AlignCenter);

  m_btnNoteZoomOut = new QPushButton(m_noteBottomChrome);
  m_btnNoteZoomOut->setObjectName(QStringLiteral("NoteBtnZoomOut"));
  m_btnNoteZoomOut->setToolTip(QStringLiteral("Verkleinern"));
  m_btnNoteZoomOut->setCursor(Qt::PointingHandCursor);
  m_btnNoteZoomOut->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNoteZoomOut, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView()) {
      view->zoomBy(1.0 / 1.1);
      updateNoteBottomChrome();
    } else if (CanvasView *cv = getCurrentCanvas()) {
      cv->scale(1.0 / 1.1, 1.0 / 1.1);
      updateNoteBottomChrome();
    }
  });
  m_noteChromeLayout->addWidget(m_btnNoteZoomOut, 0, Qt::AlignCenter);

  m_lblNoteZoom = new QLabel(QStringLiteral("100%"), m_noteBottomChrome);
  m_lblNoteZoom->setObjectName(QStringLiteral("NoteLblZoom"));
  m_lblNoteZoom->setAlignment(Qt::AlignCenter);
  m_lblNoteZoom->setMinimumWidth(UiScale::dp(48));
  m_lblNoteZoom->setToolTip(QStringLiteral("Doppelklick: an Inhalt anpassen (Ctrl+0)"));
  m_lblNoteZoom->installEventFilter(this);
  m_noteChromeLayout->addWidget(m_lblNoteZoom, 0, Qt::AlignCenter);

  m_btnNoteZoomIn = new QPushButton(m_noteBottomChrome);
  m_btnNoteZoomIn->setObjectName(QStringLiteral("NoteBtnZoomIn"));
  m_btnNoteZoomIn->setToolTip(QStringLiteral("Vergrößern"));
  m_btnNoteZoomIn->setCursor(Qt::PointingHandCursor);
  m_btnNoteZoomIn->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  connect(m_btnNoteZoomIn, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView()) {
      view->zoomBy(1.1);
      updateNoteBottomChrome();
    } else if (CanvasView *cv = getCurrentCanvas()) {
      cv->scale(1.1, 1.1);
      updateNoteBottomChrome();
    }
  });
  m_noteChromeLayout->addWidget(m_btnNoteZoomIn, 0, Qt::AlignCenter);

  m_noteChromeLayout->addStretch(1);

  // Fit actions live in the note ⋯ menu + Ctrl+0/1 — keep buttons as hidden
  // hooks for shortcuts/automation without bloating the bar.
  m_btnNoteFitWidth = new QPushButton(m_noteBottomChrome);
  m_btnNoteFitWidth->setObjectName(QStringLiteral("NoteBtnFitWidth"));
  m_btnNoteFitWidth->hide();
  connect(m_btnNoteFitWidth, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView()) {
      view->fitToWidth();
      updateNoteBottomChrome();
    } else if (CanvasView *cv = getCurrentCanvas()) {
      cv->fitToWidth();
      updateNoteBottomChrome();
    }
  });

  m_btnNoteFitPage = new QPushButton(m_noteBottomChrome);
  m_btnNoteFitPage->setObjectName(QStringLiteral("NoteBtnFitPage"));
  m_btnNoteFitPage->hide();
  connect(m_btnNoteFitPage, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView()) {
      view->fitPage();
      updateNoteBottomChrome();
    } else if (CanvasView *cv = getCurrentCanvas()) {
      cv->fitPage();
      updateNoteBottomChrome();
    }
  });

  m_noteBottomChrome->installEventFilter(this);
  applyNoteChromeLayoutOrientation();

#ifndef Q_OS_ANDROID
  auto makeHud = [this](const QString &name) {
    auto *hud = new QWidget(m_editorCenterWidget);
    hud->setObjectName(name);
    hud->setAttribute(Qt::WA_StyledBackground, true);
    hud->setFixedHeight(34);
    hud->hide();
    return hud;
  };
  m_pageHud = makeHud(QStringLiteral("PageHud"));
  m_pageHud->setFixedHeight(UiScale::dp(36));
  // ZoomHud matched to same family height in refreshNoteChromeStyle.
  auto *pageLay = new QHBoxLayout(m_pageHud);
  pageLay->setContentsMargins(UiScale::dp(6), 0, UiScale::dp(6), 0);
  pageLay->setSpacing(UiScale::dp(4));
  auto *pagesBtn = new QPushButton(m_pageHud);
  pagesBtn->setObjectName(QStringLiteral("PageHudToggle"));
  pagesBtn->setCursor(Qt::PointingHandCursor);
  pagesBtn->setFocusPolicy(Qt::NoFocus);
  pagesBtn->setFlat(true);
  pagesBtn->setToolTip(QStringLiteral("Seiten-Vorschau"));
  pagesBtn->setMinimumWidth(UiScale::dp(110));
  pagesBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
  pagesBtn->setStyleSheet(
      QStringLiteral("QPushButton#PageHudToggle { padding: 0 %1px; }")
          .arg(UiScale::dp(12)));
  m_lblPageHud = new QLabel(QStringLiteral("Seite 1 / 1"), pagesBtn);
  m_lblPageHud->setObjectName(QStringLiteral("PageHudLabel"));
  m_lblPageHud->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
  {
    QFontMetrics fm(m_lblPageHud->font());
    m_lblPageHud->setMinimumWidth(
        fm.horizontalAdvance(QStringLiteral("Seite 99 / 99")) + 4);
  }
  auto *pagesBtnLay = new QHBoxLayout(pagesBtn);
  pagesBtnLay->setContentsMargins(UiScale::dp(12), 0, UiScale::dp(12), 0);
  pagesBtnLay->setSpacing(UiScale::dp(6));
  auto *pagesIcon = new QLabel(pagesBtn);
  pagesIcon->setObjectName(QStringLiteral("PageHudIcon"));
  pagesIcon->setFixedSize(UiScale::dp(16), UiScale::dp(16));
  pagesIcon->setPixmap(
      createModernIcon(QStringLiteral("pages"), NoteChrome::textSecondary())
          .pixmap(UiScale::dp(16), UiScale::dp(16)));
  pagesBtnLay->addWidget(pagesIcon);
  pagesBtnLay->addWidget(m_lblPageHud, 1);
  connect(pagesBtn, &QPushButton::clicked, this, [this]() {
    if (!m_pageThumbnailSidebar)
      return;
    const bool open = m_pageThumbnailSidebar->isCollapsed() ||
                      !m_pageThumbnailSidebar->isVisible();
    if (open) {
      if (auto *view = currentNoteView())
        m_pageThumbnailSidebar->setNoteView(view);
      m_pageThumbnailSidebar->setCollapsed(false);
      m_pageThumbnailSidebar->show();
      m_pageThumbnailSidebar->rebuild();
      m_pageThumbnailSidebar->raise();
    } else {
      m_pageThumbnailSidebar->setCollapsed(true);
      m_pageThumbnailSidebar->hide();
    }
    positionNoteChrome();
  });
  pageLay->addWidget(pagesBtn);
  auto *pageSep = new QFrame(m_pageHud);
  pageSep->setObjectName(QStringLiteral("PageHudSep"));
  pageSep->setFrameShape(QFrame::VLine);
  pageSep->setFixedSize(1, UiScale::dp(18));
  pageLay->addWidget(pageSep);
  auto *addPageBtn = new QPushButton(QStringLiteral("+"), m_pageHud);
  addPageBtn->setObjectName(QStringLiteral("PageHudAdd"));
  addPageBtn->setCursor(Qt::PointingHandCursor);
  addPageBtn->setFocusPolicy(Qt::NoFocus);
  addPageBtn->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  addPageBtn->setFlat(true);
  addPageBtn->setToolTip(QStringLiteral("Neue Seite"));
  connect(addPageBtn, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView()) {
      view->addNewPage();
      updateNoteBottomChrome();
      if (m_pageThumbnailSidebar && m_pageThumbnailSidebar->isVisible())
        m_pageThumbnailSidebar->rebuild();
    }
  });
  pageLay->addWidget(addPageBtn);

  m_zoomHud = makeHud(QStringLiteral("ZoomHud"));
  m_zoomHud->setFixedHeight(UiScale::dp(36));
  auto *zoomLay = new QHBoxLayout(m_zoomHud);
  zoomLay->setContentsMargins(6, 0, 6, 0);
  zoomLay->setSpacing(2);
  m_btnZoomHudUndo = new QPushButton(m_zoomHud);
  m_btnZoomHudRedo = new QPushButton(m_zoomHud);
  m_btnZoomHudUndo->setObjectName(QStringLiteral("ZoomHudUndo"));
  m_btnZoomHudRedo->setObjectName(QStringLiteral("ZoomHudRedo"));
  m_btnZoomHudUndo->setToolTip(QStringLiteral("Rückgängig"));
  m_btnZoomHudRedo->setToolTip(QStringLiteral("Wiederholen"));
  auto *zoomOut = new QPushButton(m_zoomHud);
  auto *zoomIn = new QPushButton(m_zoomHud);
  zoomOut->setObjectName(QStringLiteral("ZoomHudOut"));
  zoomIn->setObjectName(QStringLiteral("ZoomHudIn"));
  m_lblZoomHud = new QLabel(QStringLiteral("100%"), m_zoomHud);
  m_lblZoomHud->setObjectName(QStringLiteral("ZoomHudPercent"));
  m_lblZoomHud->setAlignment(Qt::AlignCenter);
  m_lblZoomHud->setMinimumWidth(40);
  m_lblZoomHud->setCursor(Qt::PointingHandCursor);
  m_lblZoomHud->setToolTip(QStringLiteral("Zoom auf 100%"));
  auto *fitWidthBtn = new QPushButton(m_zoomHud);
  fitWidthBtn->setObjectName(QStringLiteral("ZoomHudFit"));
  fitWidthBtn->setToolTip(QStringLiteral("Auf Seitenbreite anpassen"));
  auto *fitPageBtn = new QPushButton(m_zoomHud);
  fitPageBtn->setObjectName(QStringLiteral("ZoomHudFitPage"));
  fitPageBtn->setToolTip(QStringLiteral("Ganze Seite"));
  for (QPushButton *b : {m_btnZoomHudUndo, m_btnZoomHudRedo, zoomOut, zoomIn,
                         fitWidthBtn, fitPageBtn}) {
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    b->setFlat(true);
    b->setFixedSize(UiScale::dp(28), UiScale::dp(28));
    b->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  }
  connect(m_btnZoomHudUndo, &QPushButton::clicked, this, &MainWindow::onUndo);
  connect(m_btnZoomHudRedo, &QPushButton::clicked, this, &MainWindow::onRedo);
  connect(zoomOut, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView())
      view->zoomBy(1.0 / 1.1);
    else if (CanvasView *cv = getCurrentCanvas())
      cv->scale(1.0 / 1.1, 1.0 / 1.1);
    updateNoteBottomChrome();
  });
  connect(zoomIn, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView())
      view->zoomBy(1.1);
    else if (CanvasView *cv = getCurrentCanvas())
      cv->scale(1.1, 1.1);
    updateNoteBottomChrome();
  });
  m_lblZoomHud->installEventFilter(this);
  connect(fitWidthBtn, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView())
      view->fitToWidth();
    else if (CanvasView *cv = getCurrentCanvas())
      cv->fitToWidth();
    updateNoteBottomChrome();
  });
  connect(fitPageBtn, &QPushButton::clicked, this, [this]() {
    if (auto *view = currentNoteView())
      view->fitPage();
    else if (CanvasView *cv = getCurrentCanvas())
      cv->fitPage();
    updateNoteBottomChrome();
  });
  zoomLay->addWidget(m_btnZoomHudUndo);
  zoomLay->addWidget(m_btnZoomHudRedo);
  auto *sep = new QFrame(m_zoomHud);
  sep->setObjectName(QStringLiteral("ZoomHudUndoSep"));
  sep->setFrameShape(QFrame::VLine);
  sep->setFixedWidth(1);
  zoomLay->addWidget(sep);
  zoomLay->addWidget(zoomOut);
  zoomLay->addWidget(m_lblZoomHud);
  zoomLay->addWidget(zoomIn);
  auto *sep2 = new QFrame(m_zoomHud);
  sep2->setObjectName(QStringLiteral("ZoomHudSep"));
  sep2->setFrameShape(QFrame::VLine);
  sep2->setFixedWidth(1);
  zoomLay->addWidget(sep2);
  zoomLay->addWidget(fitWidthBtn);
  zoomLay->addWidget(fitPageBtn);
#endif

  refreshNoteChromeStyle();
  refreshNoteBottomChromeIcons();

  m_noteBottomChrome->hide();
  // Overlay on the note canvas — docks flush to an edge (not in the VBox).


#ifndef Q_OS_ANDROID
  // Canvas host — Drawboard charcoal around the white page.
  m_editorCenterWidget->setStyleSheet(
      QStringLiteral("QWidget { background: %1; }")
          .arg(NoteChrome::canvasBg().name(QColor::HexRgb)));
  if (m_editorTabs) {
    m_editorTabs->setStyleSheet(
        QStringLiteral(
            "QTabBar::tab { background: transparent; color: #888; "
            "padding: 6px 16px; border: none; font-size: 12px; }"
            "QTabBar::tab:selected { color: #E8E8E8; "
            "border-bottom: 2px solid %1; }"
            "QTabBar::tab:hover { color: #ccc; }"
            "QTabWidget::pane { border: none; background: %2; }")
            .arg(NoteChrome::accent().name(QColor::HexRgb),
                 NoteChrome::canvasBg().name(QColor::HexRgb)));
  }

  // ── Drawboard left menu strip ────────────────────────────────────────────
  loadPageChromePrefs();
  m_noteLeftRail = new NoteLeftRail(m_editorCenterWidget);
  m_noteLeftRail->setAccentColor(NoteChrome::accent());
  refreshNoteLeftRailIcons();
  connect(m_noteLeftRail, &NoteLeftRail::pagesToggled, this, [this](bool on) {
    if (m_pageThumbnailSidebar) {
      if (on) {
        m_pageThumbnailSidebar->setCollapsed(false);
        m_pageThumbnailSidebar->show();
        m_pageThumbnailSidebar->rebuild();
      } else {
        // Complete fold — hide the whole pages strip (no thin stub).
        m_pageThumbnailSidebar->setCollapsed(true);
        m_pageThumbnailSidebar->hide();
      }
    }
    refreshNoteLeftRailIcons();
    positionNoteChrome();
  });
  connect(m_noteLeftRail, &NoteLeftRail::allPagesClicked, this, [this]() {
    if (!m_allPagesOverlay)
      return;
    m_allPagesOverlay->setNoteView(currentNoteView());
    m_allPagesOverlay->setGeometry(0, 0, m_editorCenterWidget->width(),
                                   m_editorCenterWidget->height());
    m_allPagesOverlay->present();
  });
  connect(m_noteLeftRail, &NoteLeftRail::bookmarksClicked, this,
          &MainWindow::showNoteBookmarksMenu);
  connect(m_noteLeftRail, &NoteLeftRail::historyClicked, this,
          &MainWindow::showNoteHistoryMenu);
  connect(m_noteLeftRail, &NoteLeftRail::searchClicked, this, [this]() {
    // The legacy title search edit is never visible; searching a note means
    // going to the library search (name + note text) and typing there.
    if (m_overviewSearchBar) {
      onBackToOverview();
      m_overviewSearchBar->setFocus(Qt::OtherFocusReason);
      m_overviewSearchBar->selectAll();
    }
  });
  connect(m_noteLeftRail, &NoteLeftRail::propertiesClicked, this, [this]() {
    m_toolPropertiesVisible = !m_toolPropertiesVisible;
    if (m_toolPropertiesPanel)
      m_toolPropertiesPanel->setVisible(m_toolPropertiesVisible);
    if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
      tb->setPropertiesPanelOpen(m_toolPropertiesVisible);
    refreshNoteLeftRailIcons();
    positionNoteChrome();
  });
  connect(m_noteLeftRail, &NoteLeftRail::themeToggleClicked, this, [this]() {
    NoteChrome::toggleMode();
    applyNoteChromeTheme();
  });
  m_noteLeftRail->hide();

  m_toolPropertiesPanel = new ToolPropertiesPanel(m_editorCenterWidget);
  m_toolPropertiesPanel->setAccentColor(NoteChrome::accent());
  m_toolPropertiesPanel->hide();
  connect(m_toolPropertiesPanel, &ToolPropertiesPanel::closeRequested, this,
          [this]() {
            m_toolPropertiesVisible = false;
            m_toolPropertiesPanel->hide();
            if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
              tb->setPropertiesPanelOpen(false);
            positionNoteChrome();
          });

  m_allPagesOverlay = new AllPagesOverlay(m_editorCenterWidget);
  m_allPagesOverlay->setAccentColor(NoteChrome::accent());
  connect(m_allPagesOverlay, &AllPagesOverlay::pageActivated, this,
          [this](int idx) {
            if (auto *view = currentNoteView()) {
              view->scrollToPage(idx, true);
              updateNoteBottomChrome();
              if (m_pageThumbnailSidebar)
                m_pageThumbnailSidebar->onCurrentPageChanged(idx);
              if (m_pageBookmarkRail)
                m_pageBookmarkRail->syncCurrentPage();
            }
          });
  connect(m_allPagesOverlay, &AllPagesOverlay::pagesChanged, this, [this]() {
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->rebuild();
    updateNoteBottomChrome();
  });
#endif

  // ── Page Thumbnail Sidebar ───────────────────────────────────────────────
#ifdef Q_OS_ANDROID
  m_pageThumbnailSidebar = new PageThumbnailSidebar(m_editorContainer);
#else
  m_pageThumbnailSidebar = new PageThumbnailSidebar(m_editorCenterWidget);
#endif
  m_pageThumbnailSidebar->setAccentColor(NoteChrome::accent());
#ifndef Q_OS_ANDROID
  // Desktop: Studio page pill + thumbnail drawer. Bookmark rail retired.
  m_pageThumbnailSidebar->setCollapsed(true);
  m_pageThumbnailSidebar->setFloatingMode(true);
  m_pageBookmarkRailPref = false;
  m_pageBookmarkRail = new PageBookmarkRail(m_editorCenterWidget);
  m_pageBookmarkRail->hide();
  // Digits 1–9 jump to pages while an A4 note is open.
  for (int d = 1; d <= 9; ++d) {
    auto *sc = new QShortcut(QKeySequence(Qt::Key_0 + d), m_editorCenterWidget);
    sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sc, &QShortcut::activated, this, [this, d]() {
      QWidget *fw = QApplication::focusWidget();
      if (qobject_cast<QLineEdit *>(fw) || qobject_cast<QTextEdit *>(fw) ||
          qobject_cast<QPlainTextEdit *>(fw))
        return;
      if (auto *view = currentNoteView()) {
        if (d - 1 < view->pageCount()) {
          view->scrollToPage(d - 1, true);
          updateNoteBottomChrome();
          if (m_pageThumbnailSidebar)
            m_pageThumbnailSidebar->onCurrentPageChanged(d - 1);
        }
      }
    });
  }
#else
  {
    QSettings pageUi(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const bool collapsed =
        pageUi.value(QStringLiteral("ui/pageRailCollapsed"), false).toBool();
    m_pageThumbnailSidebar->setCollapsed(collapsed);
  }
  connect(m_pageThumbnailSidebar, &PageThumbnailSidebar::collapsedChanged, this,
          [](bool collapsed) {
            QSettings pageUi(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
            pageUi.setValue(QStringLiteral("ui/pageRailCollapsed"), collapsed);
          });
#endif
  connect(m_pageThumbnailSidebar, &PageThumbnailSidebar::pageSelected, this,
          [this](int pageIndex) {
            if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget()))
              if (auto *view = editor->view()) {
                view->scrollToPage(pageIndex, true);
                updateNoteBottomChrome();
              }
          });
  connect(m_pageThumbnailSidebar, &PageThumbnailSidebar::addPageRequested, this,
          [this]() {
            if (auto *view = currentNoteView()) {
              if (Note *n = view->note()) {
                const int idx = n->pages.size();
                n->ensurePage(idx);
                view->setNote(n);
                m_pageThumbnailSidebar->rebuild();
                view->scrollToPage(idx, true);
                updateNoteBottomChrome();
              }
            }
          });
  connect(m_pageThumbnailSidebar, &PageThumbnailSidebar::pagesMutated, this,
          [this]() {
            updateNoteBottomChrome();
            positionNoteChrome();
          });
  connect(m_pageThumbnailSidebar, &PageThumbnailSidebar::openAllPagesRequested,
          this, [this]() {
#ifndef Q_OS_ANDROID
            if (!m_allPagesOverlay || !m_editorCenterWidget)
              return;
            m_allPagesOverlay->setNoteView(currentNoteView());
            m_allPagesOverlay->setGeometry(0, 0, m_editorCenterWidget->width(),
                                           m_editorCenterWidget->height());
            m_allPagesOverlay->present();
#endif
          });
  m_pageThumbnailSidebar->hide();

#ifdef Q_OS_ANDROID
  editorMainLayout->addWidget(m_pageThumbnailSidebar, 0);
  editorMainLayout->addWidget(m_editorCenterWidget, 1);
#else
  editorMainLayout->addWidget(m_editorCenterWidget, 1);
#endif

  // Shared handlers: the same code runs whether the active toolbar is
  // ModernToolbar (desktop / Android tablet) or AndroidPhoneToolbar (phone).
  const auto onToolModeChanged = [this](ToolMode m) {
    CanvasView::ToolType type = CanvasView::ToolType::Pen;
    switch (m) {
      case ToolMode::Eraser: type = CanvasView::ToolType::Eraser; break;
      case ToolMode::Lasso: type = CanvasView::ToolType::Lasso; break;
      case ToolMode::Highlighter: type = CanvasView::ToolType::Highlighter; break;
      case ToolMode::Ruler: type = CanvasView::ToolType::Ruler; break;
      case ToolMode::Image: type = CanvasView::ToolType::Image; break;
      case ToolMode::Shape: type = CanvasView::ToolType::Shape; break;
      case ToolMode::Text: type = CanvasView::ToolType::Text; break;
      case ToolMode::Pencil: type = CanvasView::ToolType::Pencil; break;
      case ToolMode::StickyNote: type = CanvasView::ToolType::StickyNote; break;
      case ToolMode::Hand: type = CanvasView::ToolType::Hand; break;
      default: type = CanvasView::ToolType::Pen; break;
    }
    // Formel/Bemassung/Laser haben keinen CanvasView::ToolType — ueber
    // setActiveTool() wuerden sie sofort auf den Kuli zurueckfallen.
    if (m == ToolMode::Formula || m == ToolMode::Dimension ||
        m == ToolMode::Laser) {
      if (m_toolManager)
        m_toolManager->selectTool(m);
    } else {
      setActiveTool(type);
    }
    // The phone toolbar has no separate rulerToggled signal; reproduce the
    // ModernToolbar behavior so the on-screen ruler appears/disappears too.
    // The ruler stays visible as a drawing aid when other tools are picked
    // — it is only hidden explicitly (measure popover), never implicitly.
    const bool rulerActive = (m == ToolMode::Ruler);
    if (rulerActive) {
      if (CanvasView *cv = getCurrentCanvas())
        cv->toggleRuler(true);
      if (m_editorTabs) {
        if (auto *activeEditor =
                qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
          if (auto *view = activeEditor->findChild<MultiPageNoteView *>())
            view->toggleRuler(true);
        }
      }
    }
    if (m_editorTabs) {
      if (auto *activeEditor =
              qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
        if (auto *view = activeEditor->findChild<MultiPageNoteView *>())
          view->setToolMode(m);
      }
    }
  };
  const auto onPenConfigChanged = [this](QColor c, int w) {
    m_penColor = c;
    m_penWidth = w;
    if (CanvasView *cv = getCurrentCanvas()) {
      cv->setPenColor(c);
      cv->setPenWidth(w);
    }
  };

  if (topToolbar) {
    connect(topToolbar, &ModernToolbar::toolChanged, this,
            [this, onToolModeChanged](ToolMode m) {
              onToolModeChanged(m);
              if (m_toolPropertiesPanel && m_toolPropertiesVisible)
                m_toolPropertiesPanel->syncForMode(m);
              syncPenPresetBarGeometry();
            });
    connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
            [this, topToolbar, onToolModeChanged](AbstractTool *tool) {
              if (!tool)
                return;
              if (m_radialFab)
                m_radialFab->setActiveTool(tool->mode());
              if (topToolbar->toolMode() != tool->mode()) {
                // Ensure the topToolbar's own state updates, so icon highlights
                // and double-click radial menus actually trigger.
                topToolbar->setToolMode(tool->mode());
                onToolModeChanged(tool->mode());
              }
              if (m_toolPropertiesPanel && m_toolPropertiesVisible)
                m_toolPropertiesPanel->syncForMode(tool->mode());
            });

    connect(topToolbar, &ModernToolbar::rulerToggled, [this](bool active) {
        // The signal fires on every mode change; only the explicit "ruler
        // on" case shows it — deselecting the ruler tool keeps it visible.
        if (!active)
            return;
        if (CanvasView *cv = getCurrentCanvas()) {
            cv->toggleRuler(true);
        }
        auto* activeEditor = qobject_cast<NoteEditor*>(m_editorTabs->currentWidget());
        if (activeEditor) {
            if (auto* view = activeEditor->findChild<MultiPageNoteView*>()) {
                view->toggleRuler(true);
            }
        }
    });
    connect(topToolbar, &ModernToolbar::undoRequested, this, &MainWindow::onUndo);
    connect(topToolbar, &ModernToolbar::redoRequested, this, &MainWindow::onRedo);
    connect(topToolbar, &ModernToolbar::backToOverviewRequested, this,
            &MainWindow::onBackToOverview);

    connect(topToolbar, &ModernToolbar::penConfigChanged, this, onPenConfigChanged);
    connect(topToolbar, &ModernToolbar::scaleChanged, [this](qreal newScale) {
      if (m_sliderToolbarScale) {
        m_sliderToolbarScale->blockSignals(true);
        m_sliderToolbarScale->setValue(newScale * 100);
        m_sliderToolbarScale->blockSignals(false);
      }
    });
  }
  if (phoneToolbar) {
    connect(phoneToolbar, &AndroidPhoneToolbar::toolChanged, this,
            onToolModeChanged);
    connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
            [this, phoneToolbar, onToolModeChanged](AbstractTool *tool) {
              if (tool && phoneToolbar->toolMode() != tool->mode()) {
                phoneToolbar->setToolMode(tool->mode());
                onToolModeChanged(tool->mode());
              }
            });
    connect(phoneToolbar, &AndroidPhoneToolbar::undoRequested, this,
            &MainWindow::onUndo);
    connect(phoneToolbar, &AndroidPhoneToolbar::redoRequested, this,
            &MainWindow::onRedo);
    connect(phoneToolbar, &AndroidPhoneToolbar::backToOverviewRequested, this,
            &MainWindow::onBackToOverview);
    connect(phoneToolbar, &AndroidPhoneToolbar::penConfigChanged, this,
            onPenConfigChanged);
  }
  setupRightSidebar();
#ifdef Q_OS_ANDROID
  m_pageManager = new PageManager(this);
#else
  m_pageManager = new PageManager(m_editorCenterWidget);
#endif
  m_pageManager->hide();

  m_rightStack->addWidget(m_overviewContainer);
  m_rightStack->addWidget(m_editorContainer);

  m_shellStack = new QStackedWidget(this);
  m_shellStack->setObjectName(QStringLiteral("ShellStack"));
  m_dashboardPage = new DashboardPage(m_shellStack);
  connect(m_dashboardPage, &DashboardPage::openNotePath, this,
          &MainWindow::openNotePath);
  connect(m_dashboardPage, &DashboardPage::newNoteRequested, this,
          &MainWindow::onNewPage);
  connect(m_dashboardPage, &DashboardPage::snapToNotesRequested, this,
          [this]() { switchToApp(true); });
  connect(m_dashboardPage, &DashboardPage::searchLibrary, this,
          [this](const QString &t) {
            if (m_overviewSearchBar)
              m_overviewSearchBar->setText(t);
            applyLibraryFilters();
            switchToApp(true);
          });
  connect(m_dashboardPage, &DashboardPage::studyRequested, this, [this]() {
    selectModeIndex(1);
  });
  m_shellStack->addWidget(m_dashboardPage);
  m_shellStack->addWidget(m_rightStack);
  {
#ifdef Q_OS_ANDROID
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const bool notes =
        st.value(QStringLiteral("ui/lastApp"), QStringLiteral("dashboard"))
            .toString() == QLatin1String("notes");
#else
    // Desktop always opens on the dashboard. lastApp is still written when
    // the user switches, but it does not choose the first screen.
    const bool notes = false;
#endif
    m_shellStack->setCurrentIndex(notes ? 1 : 0);
#ifndef Q_OS_ANDROID
    if (m_sidebarNavPanel)
      m_sidebarNavPanel->setVisible(false);
    if (m_libraryIconRail)
      m_libraryIconRail->setActiveId(QStringLiteral("home"));
#endif
  }

  m_mainSplitter->addWidget(m_shellStack);
  m_mainSplitter->setStretchFactor(0, 0);
  m_mainSplitter->setStretchFactor(1, 1);
  m_mainSplitter->setCollapsible(0, true);
  m_mainSplitter->setStyleSheet(
      "QSplitter::handle { background-color: transparent; }");
#ifdef Q_OS_ANDROID
  m_mainSplitter->setHandleWidth(0);
#endif

  setupWebBrowser();

  m_mainContentStack->addWidget(notesPage);
  m_mainContentStack->addWidget(m_studyContainer);

#ifndef Q_OS_ANDROID
  m_desktopSidebarPushSpacer = new QWidget(m_centralContainer);
  // Reserve the icon rail immediately so dashboard home never paints under it.
  m_desktopSidebarPushSpacer->setFixedWidth(
      m_libraryIconRail ? m_libraryIconRail->preferredWidth()
                        : UiScale::dp(48));
  m_desktopSidebarPushSpacer->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
  QWidget *desktopContentRow = new QWidget(m_centralContainer);
  desktopContentRow->setObjectName(QStringLiteral("BlopShellDesk"));
  desktopContentRow->setAttribute(Qt::WA_StyledBackground, true);
  const auto deskQss = [] {
    return QStringLiteral(
               "QWidget#BlopShellDesk { background: %1; border: none; }")
        .arg(BlopShell::frameColor().name(QColor::HexRgb));
  };
  desktopContentRow->setStyleSheet(deskQss());
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, desktopContentRow,
          [deskQss, desktopContentRow] {
            desktopContentRow->setStyleSheet(deskQss());
          });
  QHBoxLayout *desktopRowLay = new QHBoxLayout(desktopContentRow);
  const int shellGap = UiScale::dp(BlopShell::sheetGapDp());
  // Left 3 + nav card's right margin 3 = uniform 6 between card and sheet.
  desktopRowLay->setContentsMargins(UiScale::dp(3), 0, shellGap, shellGap);
  desktopRowLay->setSpacing(0);
  desktopRowLay->addWidget(m_desktopSidebarPushSpacer);
  desktopRowLay->addWidget(m_mainContentStack, 1);
  BlopShell::SheetCorners::install(m_mainContentStack);
  mainLayout->addWidget(desktopContentRow, 1);
#else
  mainLayout->addWidget(m_mainContentStack, 1);
#endif

  setWindowTitle("Blop");
  // updateSidebarUser() runs from MainWindow ctor after setupUi — avoid calling twice here
}

#ifdef BLOP_HAS_WEBENGINE
bool InterceptingWebPage::acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) {
    if (url.scheme() == "blop" && (url.host() == "google-login" || url.path().contains("google-login"))) {
        emit googleLoginRequested();
        return false;
    }
    return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
}

QWebEnginePage *InterceptingWebPage::createWindow(WebWindowType type) {
  Q_UNUSED(type);
  // Google Identity Services uses a popup. Host it in a small dialog that
  // shares this profile (cookies / session) and closes when the popup finishes.
  auto *dlg = new QDialog(qobject_cast<QWidget *>(parent()));
  dlg->setAttribute(Qt::WA_DeleteOnClose);
  dlg->setWindowTitle(QStringLiteral("Google Anmeldung"));
  dlg->resize(480, 640);
  auto *lay = new QVBoxLayout(dlg);
  lay->setContentsMargins(0, 0, 0, 0);
  auto *view = new QWebEngineView(dlg);
  lay->addWidget(view);
  auto *popupPage = new QWebEnginePage(profile(), view);
  view->setPage(popupPage);
  QObject::connect(popupPage, &QWebEnginePage::windowCloseRequested, dlg,
                   &QDialog::close);
  // If GIS navigates back to blop-study with a session, close the popup.
  QObject::connect(popupPage, &QWebEnginePage::urlChanged, dlg,
                   [dlg](const QUrl &u) {
                     const QString h = u.host();
                     if ((h == QLatin1String("www.blop-study.com") ||
                          h == QLatin1String("blop-study.com")) &&
                         !u.path().contains(QLatin1String("accounts.google"))) {
                       QTimer::singleShot(400, dlg, &QDialog::close);
                     }
                   });
  dlg->show();
  dlg->raise();
  dlg->activateWindow();
  return popupPage;
}
#endif

#ifdef Q_OS_ANDROID
namespace {
void logAndroidSystemWebViewPackageOnce()
{
  static bool sLogged = false;
  if (sLogged)
    return;
  sLogged = true;

  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject pkg = QJniObject::callStaticObjectMethod(
        "android/webkit/WebView", "getCurrentWebViewPackage",
        "()Landroid/content/pm/PackageInfo;");
    if (!pkg.isValid()) {
      qInfo() << "BlopStudy: System WebView package: (unavailable)";
      return;
    }
    const QJniObject packageName =
        pkg.getObjectField("packageName", "Ljava/lang/String;");
    const QJniObject versionName =
        pkg.getObjectField("versionName", "Ljava/lang/String;");
    const QString pkgStr =
        packageName.isValid() ? packageName.toString() : QString();
    const QString verStr =
        versionName.isValid() ? versionName.toString() : QString();
    qInfo().nospace() << "BlopStudy: System WebView package: " << pkgStr << " "
                      << verStr;
  });
}
} // namespace
#endif

void MainWindow::setupWebBrowser() {
  m_studyContainer = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(m_studyContainer);
  layout->setContentsMargins(0, 0, 0, 0);
#ifdef Q_OS_ANDROID
  m_studyVBoxLayout = layout;
#endif

#ifdef Q_OS_ANDROID
  // v3.18.21: Use QQuickView instead of QQuickWidget to fix Android SurfaceView
  // compositing. QQuickView creates a separate Android Surface that properly
  // composites over the WebView SurfaceView, while QQuickWidget renders to
  // an FBO that blocks the WebView.
  QQuickView *view = new QQuickView();
  m_studyQQuickView = view;
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  view->setColor(Qt::transparent);

  // Register MainWindow as 'blopAppBridge' to allow QML to trigger C++ slots for Login
  view->engine()->rootContext()->setContextProperty("blopAppBridge", this);

  // Load the bundled QML (contains QtWebView WebView)
  view->setSource(QUrl("qrc:/AndroidWebView.qml"));

  // Check if it's actually loaded
  if (view->status() == QQuickView::Error) {
      QString errorStr = "Fehler: Konnte Web-Modul nicht laden.\n";
      for (const QQmlError &e : view->errors()) {
          errorStr += e.toString() + "\n";
          qWarning() << "QML Error:" << e.toString();
      }
      QLabel *err = new QLabel(errorStr, m_studyContainer);
      err->setStyleSheet("color: white; font-weight: bold; padding: 20px;");
      err->setWordWrap(true);
      layout->addWidget(err);
      return;
  }

  // Create a container widget to hold the QQuickView's native window
  QWidget *container = QWidget::createWindowContainer(view, m_studyContainer);
  container->setObjectName("StudyQuickContainer");
  m_studyWindowContainer = container;
  // v3.18.25: Fix top margin issue - ensure no container margins
  container->setContentsMargins(0, 0, 0, 0);
  // Touch/focus hardening for Android
  container->setAttribute(Qt::WA_AcceptTouchEvents, true);
  container->setFocusPolicy(Qt::StrongFocus);
  // Cap the embedded Study container to the real device viewport so the
  // Bookmark sheet (anchored to QML parent.left/right) cannot extend past
  // the right edge if the host window is sized wider than the screen.
  container->setMaximumWidth(UiScale::androidScreenWidthPx(this));
  layout->addWidget(container);
  syncStudyChromeTheme();

  logAndroidSystemWebViewPackageOnce();

  // Do not immediately schedule JNI cache retries during startup; trigger only
  // once the Study surface is actually shown to avoid QtThread GL contention.

#else
#ifdef BLOP_HAS_WEBENGINE

#ifdef Q_OS_WIN
  // Ensure packaged builds can resolve WebEngine helpers/resources even when
  // started from unusual working directories (installer shortcuts, etc.).
  {
    const QString appDir = QCoreApplication::applicationDirPath();

    if (qgetenv("QTWEBENGINEPROCESS_PATH").isEmpty()) {
      const QString procPath = appDir + QStringLiteral("/QtWebEngineProcess.exe");
      if (QFile::exists(procPath))
        qputenv("QTWEBENGINEPROCESS_PATH",
                QDir::toNativeSeparators(procPath).toUtf8());
    }
    if (qgetenv("QTWEBENGINE_RESOURCES_PATH").isEmpty()) {
      const QString resPath = appDir + QStringLiteral("/resources");
      if (QDir(resPath).exists())
        qputenv("QTWEBENGINE_RESOURCES_PATH",
                QDir::toNativeSeparators(resPath).toUtf8());
    }
    if (qgetenv("QTWEBENGINE_LOCALES_PATH").isEmpty()) {
      const QString locPath1 =
          appDir + QStringLiteral("/translations/qtwebengine_locales");
      const QString locPath2 = appDir + QStringLiteral("/qtwebengine_locales");
      const QString pick = QDir(locPath1).exists() ? locPath1 : locPath2;
      if (QDir(pick).exists())
        qputenv("QTWEBENGINE_LOCALES_PATH",
                QDir::toNativeSeparators(pick).toUtf8());
    }
  }
#endif

#ifdef Q_OS_WIN
  // Optional Windows fallback for machines where embedded WebEngine still stays black.
  // Default behavior now uses embedded Study (same as Qt Creator / Debug).
  const bool forceBrowserFallback =
      (qEnvironmentVariableIntValue("BLOP_FORCE_BROWSER_LOGIN") == 1);
  if (forceBrowserFallback) {
    QWidget *fallback = new QWidget(m_studyContainer);
    fallback->setStyleSheet(BlopTheme::themed("background: #1e1e1e;"));
    QVBoxLayout *fallbackLayout = new QVBoxLayout(fallback);
    fallbackLayout->setContentsMargins(28, 28, 28, 28);
    fallbackLayout->setSpacing(14);

    QLabel *title = new QLabel(tr("Anmeldung"), fallback);
    title->setStyleSheet(BlopTheme::themed(
        "color: #E8E4FF; font-size: 22px; font-weight: 700;"));
    fallbackLayout->addWidget(title, 0, Qt::AlignLeft);

    QLabel *info = new QLabel(
        tr("Die eingebettete Study-Ansicht bleibt auf manchen Windows-Systemen schwarz.\n"
           "Bitte melde dich hier per Browser an. Danach wechselt Blop automatisch zu den Notizen."),
        fallback);
    info->setWordWrap(true);
    info->setStyleSheet(BlopTheme::themed("color: #C8C4E8; font-size: 13px;"));
    fallbackLayout->addWidget(info);

    QPushButton *btnGoogle = new QPushButton(tr("Mit Google anmelden"), fallback);
    btnGoogle->setCursor(Qt::PointingHandCursor);
    btnGoogle->setMinimumHeight(42);
    btnGoogle->setStyleSheet(
        "QPushButton { background: #4285F4; color: white; border: none; border-radius: 8px; "
        "padding: 0 18px; font-weight: 700; font-size: 14px; }"
        "QPushButton:hover { background: #3367d6; }");
    connect(btnGoogle, &QPushButton::clicked, this, &MainWindow::requestGoogleLogin);
    fallbackLayout->addWidget(btnGoogle, 0, Qt::AlignLeft);

    QPushButton *btnBrowser = new QPushButton(tr("Study im Browser öffnen"), fallback);
    btnBrowser->setCursor(Qt::PointingHandCursor);
    btnBrowser->setMinimumHeight(38);
    btnBrowser->setStyleSheet(BlopTheme::themed(
        "QPushButton { background: #2d2b42; color: #E8E4FF; border: 1px solid rgba(124,92,252,0.45); "
        "border-radius: 8px; padding: 0 16px; font-weight: 600; font-size: 13px; }"
        "QPushButton:hover { background: #3a3754; }"));
    connect(btnBrowser, &QPushButton::clicked, this, []() {
      QDesktopServices::openUrl(QUrl(kBlopStudyUrl));
    });
    fallbackLayout->addWidget(btnBrowser, 0, Qt::AlignLeft);

    fallbackLayout->addStretch(1);
    layout->addWidget(fallback, 1);
    return;
  }
#endif

  m_webViewStack = new QStackedWidget(m_studyContainer);

  QWebEngineView *view = new QWebEngineView(m_studyContainer);
  m_studyWebView = view;
  // Keep viewport fully opaque on Windows release builds. Transparent composition
  // can show as an all-black layer although hit testing still works.
  view->setStyleSheet("background: #1e1e1e;");
  view->setAutoFillBackground(true);
  view->setAttribute(Qt::WA_OpaquePaintEvent, true);
  // FIX: FramelessWindowHint + QWebEngineView auf Windows braucht WA_NativeWindow,
  // damit der interne Chromium-HWND korrekte Mouse-Events bekommt (sonst Glasscheibe).
  view->setAttribute(Qt::WA_NativeWindow);

  // Reduce GPU/compositor paths that often stay black in packaged Windows builds.
  if (QWebEngineSettings *ws = view->settings()) {
    ws->setAttribute(QWebEngineSettings::WebGLEnabled, false);
    ws->setAttribute(QWebEngineSettings::Accelerated2dCanvasEnabled, false);
    ws->setAttribute(QWebEngineSettings::PluginsEnabled, false);
  }

  // --- Auto-reload fix ---
  // After a fresh install the WebEngine sometimes loads a blank page.
  // Retry up to 2 times on failure. Do not blindly reload a working /login
  // page — that used to dump guests onto Study's empty navy dashboard.
  auto *retryCount = new int(0);
  connect(view, &QWebEngineView::loadFinished, m_studyContainer,
          [view, retryCount](bool ok) {
            if (!ok && *retryCount < 2) {
              ++(*retryCount);
              QTimer::singleShot(1500, view, [view]() { view->reload(); });
            }
          });

  // If the first navigation never left about:blank, recover once.
  QTimer::singleShot(4000, view, [view]() {
    if (!view)
      return;
    const QString u = view->url().toString();
    if (u.isEmpty() || u.startsWith(QLatin1String("about:")))
      view->load(studyEntryUrlForSavedSession());
  });

  // Mark desktop Blop as soon as each page loads so Study login can switch
  // to the system-browser bridge button (not GIS popup in WebEngine).
  connect(view, &QWebEngineView::loadFinished, view, [view](bool ok) {
    if (!ok || !view->page())
      return;
    view->page()->runJavaScript(
        QStringLiteral("window.isBlopDesktopApp = true;"));
  });

  InterceptingWebPage *customPage = new InterceptingWebPage(view);
  connect(customPage, &InterceptingWebPage::googleLoginRequested, this, [this]() {
      requestGoogleLogin();
  });
  
  // Bridge: Send Google ID Token back into the Next.js Web App
  connect(&GoogleAuthManager::instance(), &GoogleAuthManager::idTokenReceived, this, [view](const QString& idToken) {
      if (!idToken.isEmpty()) {
          QString js = QString("if (typeof window.handleGoogleLoginSuccess === 'function') { window.handleGoogleLoginSuccess({ credential: '%1' }); }").arg(idToken);
          view->page()->runJavaScript(js);
      } else {
          qWarning() << "Google Auth granted but no id_token received!";
      }
  });
  view->setPage(customPage);
  customPage->setBackgroundColor(QColor(30, 30, 30));
  if (QWebEnginePage *p = view->page())
    p->setBackgroundColor(QColor(30, 30, 30));

  QString weRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                   + QStringLiteral("/BlopWebEngine");
  QDir().mkpath(weRoot);
  {
    QWebEngineProfile *pf = customPage->profile();
    pf->setPersistentStoragePath(weRoot + QStringLiteral("/storage"));
    pf->setCachePath(weRoot + QStringLiteral("/cache"));
    pf->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
    // Google GIS blocks QtWebEngine's default UA; present as desktop Chrome.
    pf->setHttpUserAgent(
        QStringLiteral(
            "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
            "(KHTML, like Gecko) Chrome/122.0.0.0 Safari/537.36"));
  }

  m_customWebView = new QWebEngineView(m_studyContainer);
  m_customWebView->setStyleSheet(QStringLiteral("background: #1e1e1e;"));
  m_customWebView->setAutoFillBackground(true);
  m_customWebView->setAttribute(Qt::WA_OpaquePaintEvent, true);
  m_customWebView->setAttribute(Qt::WA_NativeWindow);
  if (QWebEngineSettings *ws = m_customWebView->settings()) {
    ws->setAttribute(QWebEngineSettings::WebGLEnabled, false);
    ws->setAttribute(QWebEngineSettings::Accelerated2dCanvasEnabled, false);
    ws->setAttribute(QWebEngineSettings::PluginsEnabled, false);
  }
  auto *customPlainPage = new QWebEnginePage(m_customWebView);
  m_customWebView->setPage(customPlainPage);
  customPlainPage->setBackgroundColor(QColor(30, 30, 30));
  {
    QWebEngineProfile *pf = customPlainPage->profile();
    const QString sub = weRoot + QStringLiteral("/custom");
    QDir().mkpath(sub);
    pf->setPersistentStoragePath(sub + QStringLiteral("/storage"));
    pf->setCachePath(sub + QStringLiteral("/cache"));
    pf->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
  }
  connect(customPlainPage, &QWebEnginePage::renderProcessTerminated, m_studyContainer,
          [this](QWebEnginePage::RenderProcessTerminationStatus status, int exitCode) {
            Q_UNUSED(exitCode);
            if (status != QWebEnginePage::RenderProcessTerminationStatus::NormalTerminationStatus)
              QTimer::singleShot(400, m_customWebView,
                                 [this]() { m_customWebView->reload(); });
          });

  m_webViewStack->addWidget(view);
  m_webViewStack->addWidget(m_customWebView);
  m_webViewStack->setCurrentWidget(view);
  layout->addWidget(m_webViewStack, 1);

  // Renderer/GPU crash leaves a black view; reload recovers (common in release-only setups).
  connect(customPage, &QWebEnginePage::renderProcessTerminated, m_studyContainer,
          [view](QWebEnginePage::RenderProcessTerminationStatus status, int exitCode) {
            Q_UNUSED(exitCode);
            if (status != QWebEnginePage::RenderProcessTerminationStatus::NormalTerminationStatus)
              QTimer::singleShot(400, view, [view]() { view->reload(); });
          });

  // Defer first navigation until after the window is shown so the native surface exists
  // (helps some Windows + frameless + WebEngine combinations that stay black).
  // Guests must land on /login — "/" is an empty Gast shell (blob-blue pane).
  QTimer::singleShot(250, view, [view]() { view->load(studyEntryUrlForSavedSession()); });

  // --- SSO Bridge: Poll localStorage to support SPA Routing ---
  // In Next.js, navigating to Dashboard after login doesn't trigger
  // loadFinished, so we must poll localStorage to detect login state changes.
  m_studySsoTimer = new QTimer(m_studyContainer);
  m_studySsoTimer->setInterval(1000);
  // One-shot: surface backend DB outage on the login WebView so email/Google
  // failures are not mysterious (production SUPABASE_URL currently NXDOMAIN).
  QTimer::singleShot(1800, this, [view]() {
    if (!view || !view->page())
      return;
    QNetworkAccessManager *nam = new QNetworkAccessManager(view);
    QNetworkRequest req(QUrl(QStringLiteral("https://www.blop-study.com/api/health/db")));
    QNetworkReply *reply = nam->get(req);
    QObject::connect(reply, &QNetworkReply::finished, view, [view, reply, nam]() {
      const QByteArray raw = replyBody(reply);
      reply->deleteLater();
      nam->deleteLater();
      const QJsonDocument doc = QJsonDocument::fromJson(raw);
      if (!doc.isObject())
        return;
      const QJsonObject obj = doc.object();
      if (obj.value(QStringLiteral("ok")).toBool(false))
        return;
      const QString host = obj.value(QStringLiteral("host")).toString();
      const QString msg =
          QStringLiteral(
              "Anmeldung derzeit nicht möglich: Datenbank-Host nicht erreichbar"
              "%1. Bitte SUPABASE_URL auf Render prüfen.")
              .arg(host.isEmpty() ? QString()
                                  : QStringLiteral(" (%1)").arg(host));
      const QString escaped =
          QString::fromUtf8(QJsonDocument(QJsonArray{msg}).toJson(
                                QJsonDocument::Compact));
      // escaped is like ["msg"] — take the quoted string only.
      const QString jsLiteral =
          escaped.startsWith('[') && escaped.endsWith(']')
              ? escaped.mid(1, escaped.size() - 2)
              : QStringLiteral("\"\"");
      const QString js = QStringLiteral(
          "(function(){"
          "if (document.getElementById('blop-db-banner')) return;"
          "var b=document.createElement('div');"
          "b.id='blop-db-banner';"
          "b.style.cssText='position:fixed;top:12px;left:50%;transform:translateX(-50%);"
          "z-index:99999;max-width:min(520px,92vw);padding:12px 16px;border-radius:12px;"
          "background:#3b1111;color:#ffc9c9;border:1px solid rgba(255,120,120,.35);"
          "font:600 13px/1.35 system-ui,sans-serif;box-shadow:0 10px 30px rgba(0,0,0,.45);"
          "text-align:center';"
          "b.textContent=%1;"
          "document.body.appendChild(b);"
          "})();")
                             .arg(jsLiteral);
      view->page()->runJavaScript(js);
    });
  });
  connect(m_studySsoTimer, &QTimer::timeout, this, [this, view]() {
    if (!m_webViewStack || m_webViewStack->currentWidget() != view)
      return;
    if (!view->page())
      return;
    view->page()->runJavaScript(
        QString::fromUtf8(kStudySessionPollJs),
        [this](const QVariant &result) {
          QString resStr = result.toString().trimmed();
          if (resStr == "TRIGGER_GOOGLE_LOGIN") {
            requestGoogleLogin();
          } else if (!resStr.isEmpty()) {
            QString currentUser =
                QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
                    .value(QStringLiteral("username"))
                    .toString();
            if (resStr != currentUser)
              updateSidebarUser(resStr);
          } else {
            QString currentUser =
                QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
                    .value(QStringLiteral("username"))
                    .toString();
            if (!isPlaceholderStudyUser(currentUser))
              updateSidebarUser(QString());
          }
        });
  });

#else
  // Build without Qt WebEngine (e.g. local MinGW): Study cannot be embedded.
  // Offer the system browser instead of a dead end; Notes stay usable (guest).
  {
    const bool dark = BlopTheme::instance().isDark();
    auto *fallback = new QWidget(m_studyContainer);
    fallback->setObjectName(QStringLiteral("StudyFallbackHost"));
    fallback->setStyleSheet(
        dark ? QStringLiteral("QWidget#StudyFallbackHost { background: #1E1E1E; }")
             : QStringLiteral(
                   "QWidget#StudyFallbackHost { background: #F8FAFC; }"));
    auto *fl = new QVBoxLayout(fallback);
    fl->setAlignment(Qt::AlignCenter);
    fl->setContentsMargins(UiScale::dp(24), UiScale::dp(24), UiScale::dp(24),
                           UiScale::dp(24));
    fl->setSpacing(UiScale::dp(16));

    auto *card = new QFrame(fallback);
    card->setObjectName(QStringLiteral("StudyFallbackCard"));
    card->setStyleSheet(
        dark ? QStringLiteral(
                   "QFrame#StudyFallbackCard {"
                   "  background: #252830; border: 1px solid #3A3F4A;"
                   "  border-radius: 12px; }")
             : QStringLiteral(
                   "QFrame#StudyFallbackCard {"
                   "  background: #FFFFFF; border: 1px solid #E2E8F0;"
                   "  border-radius: 12px; }"));
    auto *cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(UiScale::dp(32), UiScale::dp(32),
                                UiScale::dp(32), UiScale::dp(32));
    cardLay->setSpacing(UiScale::dp(14));
    cardLay->setAlignment(Qt::AlignCenter);

    auto *iconLbl = new QLabel(card);
    iconLbl->setFixedSize(UiScale::dp(48), UiScale::dp(48));
    iconLbl->setAlignment(Qt::AlignCenter);
    {
      QPixmap pm(UiScale::dp(48), UiScale::dp(48));
      pm.fill(Qt::transparent);
      QPainter p(&pm);
      p.setRenderHint(QPainter::Antialiasing, true);
      const QColor ink =
          dark ? QColor(0x94, 0xA3, 0xB8) : QColor(0xCB, 0xD5, 0xE1);
      p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
      // Simple graduation-cap silhouette.
      const qreal s = UiScale::dp(48);
      QPainterPath cap;
      cap.moveTo(s * 0.12, s * 0.42);
      cap.lineTo(s * 0.50, s * 0.22);
      cap.lineTo(s * 0.88, s * 0.42);
      cap.lineTo(s * 0.50, s * 0.58);
      cap.closeSubpath();
      p.fillPath(cap, ink);
      p.drawLine(QPointF(s * 0.88, s * 0.42), QPointF(s * 0.88, s * 0.62));
      p.drawEllipse(QPointF(s * 0.88, s * 0.66), s * 0.035, s * 0.035);
      p.drawRoundedRect(QRectF(s * 0.28, s * 0.52, s * 0.44, s * 0.18), 3, 3);
      iconLbl->setPixmap(pm);
    }
    cardLay->addWidget(iconLbl, 0, Qt::AlignHCenter);

    auto *lblInfo = new QLabel(
        QStringLiteral("Blop Study ist in diesem Build nicht eingebettet.\n"
                       "Du kannst es im Browser öffnen. Notizen funktionieren "
                       "weiterhin ohne Konto."),
        card);
    lblInfo->setAlignment(Qt::AlignCenter);
    lblInfo->setWordWrap(true);
    lblInfo->setStyleSheet(
        dark ? QStringLiteral(
                   "color: #C9CCD3; font-size: 15px; background: transparent;")
             : QStringLiteral(
                   "color: #0F172A; font-size: 15px; background: transparent;"));
    cardLay->addWidget(lblInfo);

    auto *btn = new QPushButton(QStringLiteral("Im Browser öffnen"), card);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(UiScale::dp(36));
    btn->setStyleSheet(QStringLiteral(
        "QPushButton{background:#2563EB;color:#FFFFFF;border:none;"
        "border-radius:8px;padding:0 18px;font-weight:600;font-size:13px;}"
        "QPushButton:hover{background:#1D4ED8;}"));
    connect(btn, &QPushButton::clicked, this, []() {
      QDesktopServices::openUrl(QUrl(kBlopStudyUrl + QStringLiteral("/login")));
    });
    cardLay->addWidget(btn, 0, Qt::AlignHCenter);

    fl->addWidget(card, 0, Qt::AlignHCenter);
    layout->addWidget(fallback);
  }
#endif
#endif
}

#ifdef Q_OS_ANDROID
void MainWindow::applyAndroidTabStyles(int index) {
  if (!m_btnAndroidNotes || !m_btnAndroidStudy)
    return;
  const int contentW = UiScale::androidContentWidthPx(this);
  const bool narrow = contentW < UiScale::dp(420);
  const bool noteOpen =
      m_documentTabBar && m_documentTabBar->noteChromeMode();
  const QString segBase =
      noteOpen ? BlopStyle::noteSegmentQss()
               : (!BlopTheme::instance().isDark() ? BlopStyle::paperSegmentQss()
                                                  : BlopStyle::segmentQss());
  const QColor accent = noteOpen ? NoteChrome::accent() : QColor(QStringLiteral("#5B9DFF"));
  const QString accentHex = accent.name(QColor::HexRgb);
  const QString accentSoft = QStringLiteral("rgba(%1,%2,%3,0.20)")
                                 .arg(accent.red())
                                 .arg(accent.green())
                                 .arg(accent.blue());
  const QString sizeExtra =
      narrow ? QStringLiteral("padding: 6px 12px; font-size: 13px;")
             : QStringLiteral("padding: 5px 14px; font-size: 13px;");
  const QString tabActive = QStringLiteral(
      "QPushButton {"
      "  background: %1;"
      "  color: #FFFFFF;"
      "  border-radius: 10px;"
      "  %2"
      "  font-weight: 600;"
      "  border: 1px solid %3;"
      "  min-height: %4px;"
      "}"
      "QPushButton:pressed { background: %5; }")
                                .arg(accentSoft, sizeExtra, accentHex,
                                     QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 8)),
                                     accent.darker(110).name(QColor::HexRgb));
  const QString tabInactive = segBase + QStringLiteral(
      " QPushButton { %1 min-height: %2px; }")
                                    .arg(sizeExtra,
                                         QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 8)));
  m_btnAndroidNotes->setStyleSheet(index == 0 ? tabActive : tabInactive);
  m_btnAndroidStudy->setStyleSheet(index >= 1 ? tabActive : tabInactive);

  const int pillMaxW = narrow ? UiScale::dp(102) : UiScale::dp(120);
  m_btnAndroidNotes->setMaximumWidth(pillMaxW);
  m_btnAndroidStudy->setMaximumWidth(pillMaxW);
}
#endif

namespace {
// v3.18.2: lightweight stack crossfade. Grabs the outgoing page as a pixmap,
// switches the stack hard, then fades the snapshot out on top of the new
// page. Deliberately avoids QGraphicsOpacityEffect (Android/Windows
// offscreen-pixmap cost) -- the overlay paints the snapshot itself with
// QPainter::setOpacity. Native child views (SurfaceView/WebEngine) are NOT
// wrapped; callers must skip pages that embed them.
class StackFadeOverlay : public QWidget {
public:
  StackFadeOverlay(QWidget *parent, const QPixmap &snapshot)
      : QWidget(parent), m_snapshot(snapshot) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setGeometry(parent->rect());
    show();
    raise();
    auto *anim = new QVariantAnimation(this);
    anim->setDuration(BlopMotion::kEmphasis);
    anim->setStartValue(1.0);
    anim->setEndValue(0.0);
    anim->setEasingCurve(BlopMotion::kEaseStandard);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_opacity = v.toReal();
              update();
            });
    connect(anim, &QVariantAnimation::finished, this, &QWidget::deleteLater);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setOpacity(m_opacity);
    p.drawPixmap(rect(), m_snapshot);
  }

private:
  QPixmap m_snapshot;
  qreal m_opacity{1.0};
};

// Switches `stack` to `newIndex` with a snapshot crossfade of the outgoing
// page. No-op fade (hard switch) when the index doesn't change or the stack
// is hidden.
void crossfadeStackTo(QStackedWidget *stack, int newIndex) {
  if (!stack)
    return;
  const int oldIndex = stack->currentIndex();
  if (oldIndex == newIndex || !stack->isVisible()) {
    stack->setCurrentIndex(newIndex);
    return;
  }
  QPixmap snapshot;
  if (QWidget *out = stack->currentWidget()) {
    if (out->isVisible())
      snapshot = out->grab();
  }
  stack->setCurrentIndex(newIndex);
  if (!snapshot.isNull())
    new StackFadeOverlay(stack, snapshot);
}
} // namespace

void MainWindow::selectModeIndex(int index) {
  if (!m_modeSelector || index < 0 || index >= m_modeSelector->count())
    return;
  {
    QSignalBlocker blocker(m_modeSelector);
    m_modeSelector->setCurrentIndex(index);
  }
  if (m_btnMode) {
    m_btnMode->setText(m_modeSelector->itemText(index) +
                       QStringLiteral("  \u25be"));
  }
  onModeChanged(index);
}

void MainWindow::onModeChanged(int index) {
#ifdef Q_OS_ANDROID
  applyModeChange(index);
#else
  m_pendingModeIndex = index;
  if (m_modeChangePosted)
    return;
  m_modeChangePosted = true;
  QTimer::singleShot(0, this, [this]() {
    m_modeChangePosted = false;
    applyModeChange(m_pendingModeIndex);
  });
#endif
}

void MainWindow::applyModeChange(int index) {
  if (m_btnMode && m_modeSelector && index >= 0 &&
      index < m_modeSelector->count()) {
    m_btnMode->setText(m_modeSelector->itemText(index) +
                       QStringLiteral("  \u25be"));
  }
  BlopDiag::recordUiAction(
      QStringLiteral("onModeChanged:%1").arg(index));
  qInfo() << "MainWindow: onModeChanged index=" << index
          << "authLocked=" << m_authNavigationLocked
          << "sidebarOpen=" << m_isSidebarOpen
          << "studyContainer=" << (m_studyContainer != nullptr)
#ifdef Q_OS_ANDROID
          // m_studyQQuickView is declared only on Android; referencing it on
          // Windows/desktop breaks the build (undeclared identifier).
          << "studyQQuickView=" << (m_studyQQuickView != nullptr)
#endif
      ;
  const int mainStackIdx = (index <= 0) ? 0 : 1;

  // Keep icon-rail in sync: Dashboard → Home, Notes app → library, Study → apps.
  if (m_libraryIconRail) {
    if (mainStackIdx == 1)
      m_libraryIconRail->setActiveId(QStringLiteral("apps"));
    else if (m_shellStack && m_shellStack->currentIndex() == 0)
      m_libraryIconRail->setActiveId(QStringLiteral("home"));
    else if (!m_authNavigationLocked)
      m_libraryIconRail->setActiveId(QStringLiteral("library"));
  }

  // Leaving Notes: drop library selection callbacks before the inspector
  // and file view are hidden or rebuilt.
  if (index > 0) {
    if (m_fileListView && m_fileListView->selectionModel())
      disconnect(m_fileListView->selectionModel(), nullptr, this, nullptr);
  } else {
    wireLibrarySelectionModel();
  }

  // Linke Notizen-Sidebar schließen, wenn wir zu Study/Web wechseln — sonst zwei „Sidebars“.
  if (mainStackIdx != 0 && m_isSidebarOpen && m_sidebarContainer)
    animateSidebar(false);

#ifdef Q_OS_ANDROID
  if (mainStackIdx == 1) {
    const auto transientOverlays = findChildren<QWidget *>(
        QStringLiteral("AndroidTransientOverlay"), Qt::FindDirectChildrenOnly);
    for (QWidget *overlay : transientOverlays) {
      if (overlay && overlay->isVisible())
        overlay->close();
    }
  }
  syncAndroidHeaderGeometry(this);
  applyAndroidImmersiveUi();
  const bool showAndroidHeader = !m_authNavigationLocked;
  if (m_studyVBoxLayout) {
    // Study has its own QML top bar; keep web content flush to avoid double top bars.
    m_studyVBoxLayout->setContentsMargins(0, 0, 0, 0);
  }
  // Leaving Study: only disable input + clear focus. Do NOT hide() the
  // container -- the QStackedWidget swap below already paints the other
  // page over it. Hiding the QQuickWidget that hosts QtWebView's native
  // SurfaceView causes the surface to detach; on re-show the SurfaceView
  // re-attaches without a valid surface and paints black. v3.16.x users
  // saw exactly this regression. We track the deactivation timestamp so
  // re-entry can decide whether a surface refresh is needed.
  if (mainStackIdx == 0) {
    m_pendingStudyStackSwitch = false;
    if (m_studyWindowContainer) {
      m_studyWindowContainer->setAttribute(Qt::WA_TransparentForMouseEvents, true);
      m_studyWindowContainer->setEnabled(false);
      m_studyWindowContainer->clearFocus();
    }
    // v3.17.6: suspend the AndroidWebView poll timers while the Study tab is
    // hidden. We cannot hide the QQuickWidget itself (would detach the
    // SurfaceView and paint black on re-show), so the QML side reads a
    // tabActive property that we toggle here.
    if (m_studyQQuickView && m_studyQQuickView->rootObject()) {
      qInfo() << "MainWindow: BlopStudy setProperty tabActive=false";
      QObject *root = m_studyQQuickView->rootObject();
      root->setProperty("tabActive", false);
      if (!m_googleLoginInFlight)
        root->setProperty("oauthPending", false);
      // Force-drop unfinished WebView surfaces so Android cannot keep
      // compositing a black glass pane above the Notes tab.
      QMetaObject::invokeMethod(root, "suspendForNotesTab",
                                Qt::QueuedConnection);
    }
    m_lastStudyDeactivationMs = QDateTime::currentMSecsSinceEpoch();
    // Clear any leftover C++ glass panes that outlived a Study crash.
    const auto crashPanes = findChildren<QWidget *>(
        QStringLiteral("BlopCrashBackdrop"), Qt::FindChildrenRecursively);
    for (QWidget *w : crashPanes) {
      if (w)
        w->deleteLater();
    }
    if (m_androidSidebarScrim && m_androidSidebarScrim->isVisible() &&
        (!m_sidebarContainer || m_sidebarContainer->width() < UiScale::dp(8))) {
      m_androidSidebarScrim->hide();
    }
  }
  bool deferStudyStackSwitch = false;
  if (mainStackIdx == 1 && m_studyQQuickView
      && m_studyQQuickView->rootObject()) {
    deferStudyStackSwitch =
        !m_studyQQuickView->rootObject()->property("surfacePhaseActive").toBool();
  }
  if (mainStackIdx == 1 && m_studyQQuickView && m_studyQQuickView->rootObject()) {
    QObject *root = m_studyQQuickView->rootObject();
    if (!m_googleLoginInFlight)
      root->setProperty("oauthPending", false);
    root->setProperty("tabActive", true);
    suppressAndroidAccessibilityForSurface();
    QMetaObject::invokeMethod(root, "requestSurfaceActivation", Qt::QueuedConnection,
                              Q_ARG(QVariant, QVariant(QStringLiteral("modeChanged"))));
  }
#endif
  if (m_mainContentStack) {
    // v3.18.2+: Android hard-switches the main stack (no grab() — SurfaceView
    // + performance). Desktop crossfades around native embeds the same way.
#ifdef Q_OS_ANDROID
    if (mainStackIdx == 1 && deferStudyStackSwitch) {
      m_pendingStudyStackSwitch = true;
      qInfo() << "MainWindow: defer Study stack switch until surface boot";
    } else {
      m_pendingStudyStackSwitch = false;
      m_mainContentStack->setCurrentIndex(mainStackIdx);
    }
#else
    crossfadeStackTo(m_mainContentStack, mainStackIdx);
    if (QWidget *cur = m_mainContentStack->currentWidget()) {
      cur->raise();
      cur->setEnabled(true);
      // Study hosts a native web view. Focusing it inside the mode switch
      // re-enters the widget that the combo is still leaving.
      if (mainStackIdx == 0)
        cur->setFocus(Qt::OtherFocusReason);
    }
#endif
#ifdef Q_OS_ANDROID
    if (m_androidHeader) {
      m_androidHeader->setVisible(showAndroidHeader);
      if (showAndroidHeader)
        m_androidHeader->raise();
    }
#endif
  }
#ifdef Q_OS_ANDROID
  if (mainStackIdx == 1 && !deferStudyStackSwitch)
    completeAndroidStudyTabEntry();
  else if (mainStackIdx == 0)
    setAndroidStudyBootOverlayVisible(false);
  if (m_mainContentStack) {
    if (QWidget *cur = m_mainContentStack->currentWidget()) {
      // Study page embeds a native SurfaceView; avoid reordering above the tab chrome.
      if (mainStackIdx == 0)
        cur->raise();
      cur->setEnabled(true);
      // Study embeds a native SurfaceView; immediate focus here can re-enter GL paths.
      if (mainStackIdx != 1)
        cur->setFocus(Qt::OtherFocusReason);
    }
  }
  if (m_androidHeader) {
    m_androidHeader->setVisible(showAndroidHeader);
    if (showAndroidHeader)
      m_androidHeader->raise();
  }
  syncAndroidHeaderGeometry(this);
  // Study switches can transiently report stale availableGeometry on Android.
  // Re-sync shortly after layer reordering so the top tab row stays visible.
  QTimer::singleShot(80, this, [this]() {
    syncAndroidHeaderGeometry(this);
    applyAndroidImmersiveUi();
    if (m_androidHeader)
      m_androidHeader->setVisible(!m_authNavigationLocked);
    if (m_androidHeader && !m_authNavigationLocked)
      m_androidHeader->raise();
  });
#endif

#ifdef Q_OS_ANDROID
  applyAndroidTabStyles(index);
  const int deferredModeIndex = index;
  QTimer::singleShot(48, this, [this, deferredModeIndex]() {
    const int expectedStack = (deferredModeIndex <= 0) ? 0 : 1;
    if (!m_mainContentStack)
      return;
    if (m_mainContentStack->currentIndex() != expectedStack
        && !(expectedStack == 1 && m_pendingStudyStackSwitch)) {
      return;
    }
    if (deferredModeIndex >= 2 && m_modeSelector &&
        m_modeSelector->currentIndex() != deferredModeIndex) {
      return;
    }
    if (deferredModeIndex != 1 && deferredModeIndex < 2)
      return;
    if (!m_studyQQuickView || !m_studyQQuickView->rootObject()) {
      qWarning() << "deferred invokeAndroidWebDestination: study QML not ready, mode index"
                 << deferredModeIndex;
      return;
    }
    if (m_pendingAndroidWebKind == 3 && !m_pendingAndroidWebUrl.isEmpty()) {
      invokeAndroidCloudBrowser(m_pendingAndroidWebUrl,
                                m_pendingCloudBrowserTitle);
      m_pendingAndroidWebKind = 0;
      m_pendingAndroidWebUrl.clear();
    } else if (m_pendingAndroidWebKind == 2 && !m_pendingAndroidWebUrl.isEmpty()) {
      invokeAndroidWebDestination(2, m_pendingAndroidWebUrl);
      m_pendingAndroidWebKind = 0;
      m_pendingAndroidWebUrl.clear();
    } else if (deferredModeIndex == 1) {
      invokeAndroidWebDestination(0);
    } else if (deferredModeIndex >= 2) {
      invokeAndroidWebDestination(1, m_modeSelector
                                         ? m_modeSelector->itemData(deferredModeIndex, Qt::UserRole)
                                               .toUrl()
                                               .toString()
                                         : QString());
    }
    if (deferredModeIndex >= 1) {
      QTimer::singleShot(180, this, [this, deferredModeIndex]() {
        const int expectedStackNow = (deferredModeIndex <= 0) ? 0 : 1;
        if (!m_mainContentStack || m_mainContentStack->currentIndex() != expectedStackNow)
          return;
        scheduleAndroidStudyWebViewNetworkCache();
      });
    }
  });
#endif

#ifndef Q_OS_ANDROID
  if (mainStackIdx == 1)
    applyDesktopWebSubviewForModeIndex(index);
  else
    applyDesktopWebSubviewForModeIndex(0);
  if (m_titleBarWidget) {
    m_titleBarWidget->raise();
    QTimer::singleShot(0, this, [this]() {
      if (m_titleBarWidget)
        m_titleBarWidget->raise();
      // Keep full-height sidebar above the title strip so header + stays
      // painted and hittable after mode switches.
      if (m_sidebarContainer && m_sidebarContainer->isVisible())
        m_sidebarContainer->raise();
    });
    QTimer::singleShot(100, this, [this]() {
      if (m_titleBarWidget)
        m_titleBarWidget->raise();
      if (m_sidebarContainer && m_sidebarContainer->isVisible())
        m_sidebarContainer->raise();
    });
  }
#endif

  // Ensure toolbar/mode selector visibility is correct for the selected mode.
  // Without this, the UI can remain in an "editor" state while the Study
  // WebView is shown, which may block switching back.
  updateSidebarState();
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    tb->requestAdaptiveReflow();
    QTimer::singleShot(0, this, [this]() {
      if (auto *tbNow = qobject_cast<ModernToolbar *>(m_floatingTools))
        tbNow->requestAdaptiveReflow();
    });
  }
  // Phone toolbar reflows via parent resize event - nudge it the same way
  // ModernToolbar gets nudged on mode switches so geometry stays correct
  // immediately and on the next event loop tick.
  if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    if (m_editorCenterWidget) {
      const int h = phone->preferredHeightPx();
      const int margin = UiScale::dp(8);
      const int avail =
          qMax(UiScale::dp(180), m_editorCenterWidget->width());
      const int w = qMin(avail - 2 * margin, UiScale::dp(360));
      const int y = qMax(0, m_editorCenterWidget->height() - h -
                                UiScale::safeBottomPx(this) -
                                UiScale::dp(8));
      phone->setGeometry((avail - w) / 2, y, w, h);
      phone->raise();
    }
  }
}

void MainWindow::requestGoogleLogin() {
    if (m_googleLoginInFlight) {
      const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
      // Only auto-recover after a very long hang (browser never returned).
      if (m_googleLoginInFlightSinceMs > 0 &&
          (nowMs - m_googleLoginInFlightSinceMs) > 10 * 60 * 1000) {
        qWarning() << "Google login in-flight guard was stale, unlocking retry";
        m_googleLoginInFlight = false;
        m_googleLoginInFlightSinceMs = 0;
#ifdef Q_OS_ANDROID
        GoogleAuthManager::instance().cancelPendingLogin();
#endif
        const QString user =
            QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
                .value(QStringLiteral("username"))
                .toString()
                .trimmed();
        m_authNavigationLocked = isAuthLockedFor(user);
      } else {
        qInfo() << "Google login already in flight, ignoring duplicate request";
        return;
      }
    }
#ifdef Q_OS_ANDROID
    // Immediate feedback before OAuth deferral — login felt stalled otherwise.
    setAndroidNativeLoginGateVisible(true);
    setAndroidNativeLoginBusy(true,
                              QStringLiteral("Google wird geöffnet…"));
#endif
    // Defer OAuth start out of WebView/JS callback stack to reduce Android reentrancy crashes.
    QTimer::singleShot(0, this, [this]() {
      if (m_googleLoginInFlight)
        return;
#ifdef Q_OS_ANDROID
      if (!QSslSocket::supportsSsl()) {
        qCritical() << "Google login start skipped: TLS unavailable";
        emit oauthFailed(QStringLiteral("tls_unavailable"));
        setAndroidNativeLoginBusy(
            false, QStringLiteral("Anmeldung fehlgeschlagen. Bitte erneut versuchen."));
        const QString user =
            QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
                .value(QStringLiteral("username"))
                .toString()
                .trimmed();
        m_authNavigationLocked = isAuthLockedFor(user);
        return;
      }
#endif
      m_googleLoginInFlight = true;
      m_googleLoginInFlightSinceMs = QDateTime::currentMSecsSinceEpoch();
      // Keep Study/login gate for guests; do not flip chrome mid-OAuth.
      // Unlock-on-resume / authenticationFailed handles abandoned flows.
      GoogleAuthManager::instance().login();
    });
}

void MainWindow::cancelGoogleLogin() {
  qInfo() << "MainWindow: cancelGoogleLogin";
  GoogleAuthManager::instance().cancelPendingLogin();
#ifdef Q_OS_ANDROID
  dismissAndroidOAuthOverlay();
  setAndroidNativeLoginBusy(false, QString());
  setAndroidNativeLoginGateVisible(m_authNavigationLocked);
#endif
  m_googleLoginInFlight = false;
  m_googleLoginInFlightSinceMs = 0;
  const QString user =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("username"))
          .toString()
          .trimmed();
  m_authNavigationLocked = isAuthLockedFor(user);
  emit oauthFailed(QStringLiteral("cancelled"));
}

void MainWindow::resetAndroidWebViewStorage() {
#ifdef Q_OS_ANDROID
  qInfo() << "Android WebView light reset requested from QML bridge";
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid()) {
      qWarning() << "Android WebView reset skipped: invalid activity";
      return;
    }

    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopWebViewReset", "clearWebViewStateLight",
        "(Landroid/app/Activity;)V", activity.object<jobject>());
    qInfo() << "Android WebView light reset JNI call dispatched";
  });
#endif
}

void MainWindow::resetAndroidWebViewStorageFull() {
#ifdef Q_OS_ANDROID
  qInfo() << "Android WebView full reset requested from QML bridge";
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid()) {
      qWarning() << "Android WebView full reset skipped: invalid activity";
      return;
    }
    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopWebViewReset", "clearWebViewState",
        "(Landroid/app/Activity;)V", activity.object<jobject>());
    qInfo() << "Android WebView full reset JNI call dispatched";
  });
#endif
}

void MainWindow::nudgeAndroidWebViewStopOnly() {
#ifdef Q_OS_ANDROID
  qInfo() << "Android WebView stop-only requested from QML bridge";
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid()) {
      qWarning() << "Android WebView stop-only skipped: invalid activity";
      return;
    }
    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopWebViewReset", "stopLoadingOnly",
        "(Landroid/app/Activity;)V", activity.object<jobject>());
    qInfo() << "Android WebView stop-only JNI call dispatched";
  });
#endif
}

void MainWindow::applyAndroidStudyWebViewNetworkCache() {
#ifdef Q_OS_ANDROID
  qInfo() << "Android Study WebView: apply cache settings (JNI)";
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid()) {
      qWarning() << "applyAndroidStudyWebViewNetworkCache skipped: invalid activity";
      return;
    }
    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopWebViewReset", "applyStudyWebViewNetworkCacheMode",
        "(Landroid/app/Activity;)V", activity.object<jobject>());
  });
#endif
}

void MainWindow::scheduleAndroidStudyWebViewNetworkCache() {
#ifdef Q_OS_ANDROID
  qInfo() << "Android Study WebView: schedule LOAD_NO_CACHE retries (JNI)";
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative", "activity", "()Landroid/app/Activity;");
    if (!activity.isValid()) {
      qWarning() << "scheduleAndroidStudyWebViewNetworkCache skipped: invalid activity";
      return;
    }
    // ~5.6s window at 200ms steps (late WebView attach on Play/split installs).
    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopWebViewReset", "scheduleApplyStudyWebViewNetworkCacheMode",
        "(Landroid/app/Activity;IJ)V", activity.object<jobject>(),
        static_cast<jint>(40), static_cast<jlong>(250));
  });
#endif
}

void MainWindow::switchToNotesFromWebQmlBar() {
#ifdef Q_OS_ANDROID
  if (m_authNavigationLocked) {
    qInfo() << "Auth gate: switchToNotesFromWebQmlBar ignored";
    return;
  }
  if (m_modeSelector) {
    QSignalBlocker b(m_modeSelector);
    m_modeSelector->setCurrentIndex(0);
  }
  onModeChanged(0);
#endif
}

void MainWindow::openWebBookmarkMenuFromWebQmlBar() {
#ifdef Q_OS_ANDROID
  if (!m_studyQQuickView)
    return;
  QObject *root = m_studyQQuickView->rootObject();
  if (!root)
    return;
  const bool ok = QMetaObject::invokeMethod(root, "openBookmarkSheet",
                                             Qt::QueuedConnection);
  if (!ok)
    qWarning() << "QML openBookmarkSheet invoke failed";
#endif
}

QVariantList MainWindow::webBookmarksForQml() const {
  QVariantList out;
  out.reserve(m_webBookmarks.size());
  for (const WebBookmark &bm : m_webBookmarks) {
    QVariantMap row;
    row.insert(QStringLiteral("title"), bm.title);
    row.insert(QStringLiteral("url"), bm.url.toString());
    out.push_back(row);
  }
  return out;
}

bool MainWindow::addWebBookmarkFromQml(const QString &urlInput,
                                       const QString &titleInput) {
  if (!m_modeSelector)
    return false;
  const QUrl url = normalizedUserWebUrl(urlInput);
  if (!url.isValid())
    return false;
  QString title = titleInput.trimmed();
  if (title.isEmpty())
    title = url.host().isEmpty() ? url.toDisplayString() : url.host();
  m_webBookmarks.push_back({title, url});
  saveWebBookmarksToSettings();
  rebuildModeSelectorItems();
  selectModeIndex(m_modeSelector->count() - 1);
  return true;
}

bool MainWindow::removeWebBookmarkFromQml(int index) {
  if (index < 0 || index >= m_webBookmarks.size())
    return false;
  m_webBookmarks.removeAt(index);
  saveWebBookmarksToSettings();
  rebuildModeSelectorItems();
  const int cur = m_modeSelector ? m_modeSelector->currentIndex() : 0;
  onModeChanged(cur);
  return true;
}

void MainWindow::openWebBookmarkFromQml(int index) {
  if (!m_modeSelector)
    return;
  if (index < 0 || index >= m_webBookmarks.size())
    return;
  const int modeIdx = index + 2;
  selectModeIndex(modeIdx);
}

void MainWindow::onSessionCheck(const QString &sessionData) {
    const QString user = sessionData.trimmed();
    if (user.isEmpty() || user == QLatin1String("null")
        || isPlaceholderStudyUser(user)) {
      return;
    }
    m_googleLoginInFlight = false;
    m_googleLoginInFlightSinceMs = 0;
    QString currentUser = QSettings("Blop", "BlopApp").value("username").toString();
    if (user != currentUser)
      updateSidebarUser(user);
}

void MainWindow::updateSidebarUser(const QString &username) {
  const QString persist =
      isPlaceholderStudyUser(username) ? QString() : username.trimmed();
  // Update avatar initial letter
  QString initial = persist.isEmpty() ? "G" : persist.left(1).toUpper();
  if (m_lblSidebarAvatar)
    m_lblSidebarAvatar->setText(initial);
  // Update username text
  if (m_lblSidebarUser)
    m_lblSidebarUser->setText(persist.isEmpty() ? "Gast" : persist);
  if (m_libraryIconRail)
    m_libraryIconRail->setAvatarLetter(initial);
  if (m_phoneLibraryNav)
    m_phoneLibraryNav->setAccountName(persist);

  // Persist for next app launch
  QSettings("Blop", "BlopApp").setValue("username", persist);

  // --- Auth Check Unlock ---
  bool wasLocked = (m_topNavControls && m_topNavControls->isHidden());

  if (!persist.isEmpty() || guestModeEnabled()) {
    m_authNavigationLocked = false;
#ifdef Q_OS_ANDROID
    setAndroidNativeLoginGateVisible(false);
    syncStudyChromeTheme();
#endif
    // Logged in: Switch to Blop Notes mode
    if (m_topNavControls) m_topNavControls->show();
    
    if (m_modeSelector)
      selectModeIndex(0);
#ifdef Q_OS_ANDROID
    if (m_androidHeader)
      m_androidHeader->setVisible(true);
    if (m_btnAndroidNotes) {
      m_btnAndroidNotes->setVisible(true);
      m_btnAndroidNotes->setEnabled(true);
    }
    if (m_btnAndroidStudy) {
      m_btnAndroidStudy->setVisible(true);
      m_btnAndroidStudy->setEnabled(true);
    }
    if (m_btnAndroidAddWebBookmark) {
      m_btnAndroidAddWebBookmark->setVisible(true);
      m_btnAndroidAddWebBookmark->setEnabled(true);
    }
#endif
    if (btnStripMenu)
      btnStripMenu->show();
    if (btnEditorMenu)
      btnEditorMenu->hide(); // Mode-specific logic in updateSidebarState decides visibility

    // Ensure sidebar is closed (not double-visible)
    if (m_isSidebarOpen) {
      onToggleSidebar();
    }
  } else {
    m_authNavigationLocked = true;
    // Logged out: Switch back to Study/Login web view
    if (m_topNavControls) m_topNavControls->hide();

    if (m_modeSelector) {
      QSignalBlocker b(m_modeSelector);
      m_modeSelector->setCurrentIndex(1); // Force back to web login
#ifndef Q_OS_ANDROID
      m_modeSelector->hide();
#endif
    }
#ifndef Q_OS_ANDROID
    onModeChanged(1);
#endif
#ifdef Q_OS_ANDROID
    if (m_androidHeader) {
      m_androidHeader->setVisible(false);
      m_androidHeader->setFixedHeight(0);
    }
    syncAndroidHeaderGeometry(this);
    syncStudyChromeTheme();
    setAndroidNativeLoginGateVisible(true);
    // Keep Notes under the gate — do not boot Study WebView (gray overlay).
    if (m_mainContentStack)
      m_mainContentStack->setCurrentIndex(0);
    // Keep login screen clean: hide Notes/Study pills until session is confirmed.
    if (m_btnAndroidNotes) {
      m_btnAndroidNotes->setVisible(false);
      m_btnAndroidNotes->setEnabled(false);
    }
    if (m_btnAndroidStudy) {
      m_btnAndroidStudy->setVisible(false);
      m_btnAndroidStudy->setEnabled(false);
    }
    // Web/bookmark actions stay hidden until we have a confirmed web session.
    if (m_btnAndroidAddWebBookmark) {
      m_btnAndroidAddWebBookmark->setVisible(false);
      m_btnAndroidAddWebBookmark->setEnabled(false);
    }
#endif
    if (btnStripMenu)
      btnStripMenu->hide(); // Hide the sidebar hamburger when logged out to fully trap user in login
    if (btnEditorMenu)
      btnEditorMenu->hide(); // Hide the Android Header menu when logged out

    if (m_isSidebarOpen)
      onToggleSidebar();
  }

#ifndef Q_OS_ANDROID
  {
    bool editorChrome = false;
    if (m_documentTabBar && m_documentTabBar->noteChromeMode())
      editorChrome = true;
    refreshNoteTitleChrome(editorChrome);
  }
#endif
  
  // Re-sync sidebar strip/full sidebar visibility after mode switch
  updateSidebarState();
}

int MainWindow::effectiveSidebarWidthPx() const {
#ifdef Q_OS_ANDROID
  const int basis = SIDEBAR_WIDTH;
  const int maxByScreen = qMax(120, int(width() * 0.86));
  return qMin(basis, maxByScreen);
#else
  // Dashboard: icon rail only. Notes: rail + nav panel.
  const bool notesApp =
      m_shellStack && m_shellStack->currentIndex() == 1;
  if (!notesApp && m_libraryIconRail)
    return m_libraryIconRail->preferredWidth();
  return UiScale::dp(250);
#endif
}

#ifndef Q_OS_ANDROID
int MainWindow::collapsedSidebarWidthPx() const {
  // Desktop fold keeps the icon rail so the expand control stays reachable.
  if (m_libraryIconRail)
    return m_libraryIconRail->preferredWidth();
  return UiScale::dp(48);
}
#endif

QRect MainWindow::sidebarPushContentRect() const {
  if (!m_centralContainer)
    return QRect(0, 0, effectiveSidebarWidthPx(), height());
  const QPoint tl = m_centralContainer->mapTo(const_cast<MainWindow *>(this),
                                               QPoint(0, 0));
  int y = tl.y();
  int h = m_centralContainer->height();
#ifdef Q_OS_ANDROID
  // v3.18.7: start the drawer BELOW the chrome (status-bar inset + chip row).
  // The drawer is a sibling of m_centralContainer at the MainWindow level,
  // so it paints OVER the chrome regardless of any QWidget::raise() trick.
  // Insetting its geometry by the chrome height is the only reliable way
  // to keep the chrome (notes/study chips + home button) visible — and it
  // also removes the white logo-JPG artifact that used to be painted on
  // top of the chrome's status-bar inset region when the drawer opened.
  if (m_androidHeader && m_androidHeader->isVisible()) {
    const int chromeH = m_androidHeader->height();
    y += chromeH;
    h -= chromeH;
  }
#else
  // Full-height: SidebarNavHeader (44px) lines up with the window title bar
  // as one charcoal band. The expand chevron is a MainWindow overlay above
  // the rail, so it stays clickable without pushing the drawer down.
  return QRect(0, 0, effectiveSidebarWidthPx(), height());
#endif
  return QRect(tl.x(), y, effectiveSidebarWidthPx(), h);
}

void MainWindow::syncSidebarPushLayout() {
  if (!m_centralContainer)
    return;
  // Don't fight an in-flight fold/unfold animation.
  if (m_sidebarAnimating)
    return;
  QRect r = sidebarPushContentRect();
  int h = r.height();
  if (h <= 0)
    h = qMax(100, height() - r.y());

  if (!m_sidebarContainer || !m_sidebarContainer->isVisible()) {
#ifdef Q_OS_ANDROID
    if (QVBoxLayout *mainLayout =
            qobject_cast<QVBoxLayout *>(m_centralContainer->layout())) {
      // Android: page-specific layouts own safe-area insets (no global double inset).
      mainLayout->setContentsMargins(0, 0, 0, 0);
    }
#else
    // Desktop always reserves the icon-rail inset so home content never
    // paints under the rail while the overlay is still being shown.
    const int reserve =
        m_libraryIconRail ? collapsedSidebarWidthPx() : 0;
    if (m_desktopSidebarPushSpacer)
      m_desktopSidebarPushSpacer->setFixedWidth(reserve);
    syncTitleBarSidebarInset();
#endif
    return;
  }
#ifndef Q_OS_ANDROID
  const bool notesApp =
      m_shellStack && m_shellStack->currentIndex() == 1;
  // Dashboard never hosts the library nav panel.
  if (!notesApp && m_sidebarNavPanel && m_sidebarNavPanel->isVisible())
    m_sidebarNavPanel->setVisible(false);
  // Heal open flag from nav visibility + width so spacer matches the overlay.
  const int railW = collapsedSidebarWidthPx();
  if (!notesApp) {
    m_isSidebarOpen = false;
  } else if (m_sidebarNavPanel && !m_sidebarNavPanel->isVisible()) {
    m_isSidebarOpen = false;
  } else if (m_sidebarContainer->width() > railW + UiScale::dp(8)) {
    m_isSidebarOpen = true;
  }
  const int w =
      m_isSidebarOpen ? effectiveSidebarWidthPx() : collapsedSidebarWidthPx();
#else
  const int w = effectiveSidebarWidthPx();
#endif
#ifdef Q_OS_ANDROID
  if (QVBoxLayout *mainLayout =
          qobject_cast<QVBoxLayout *>(m_centralContainer->layout())) {
    // Overlay drawer: no horizontal push on Android; insets handled by active page.
    mainLayout->setContentsMargins(0, 0, 0, 0);
  }
#else
  if (m_desktopSidebarPushSpacer)
    m_desktopSidebarPushSpacer->setFixedWidth(w);
#endif
  m_sidebarContainer->setMaximumWidth(qMax(w, effectiveSidebarWidthPx()));
  // Collapsed: lock width to the rail so the container cannot grow under the
  // title-bar expand control and steal its clicks.
  if (!m_isSidebarOpen) {
    m_sidebarContainer->setFixedWidth(w);
  } else {
    m_sidebarContainer->setMinimumWidth(0);
    m_sidebarContainer->setMaximumWidth(qMax(w, effectiveSidebarWidthPx()));
  }
  m_sidebarContainer->setGeometry(r.x(), r.y(), w, h);
  m_sidebarContainer->raise();
  syncTitleBarSidebarInset();
  // Expand control is a MainWindow-level overlay — always on top of the rail.
  if (btnEditorMenu && btnEditorMenu->isVisible())
    btnEditorMenu->raise();
}

void MainWindow::syncTitleBarSidebarInset() {
#ifndef Q_OS_ANDROID
  if (!m_titleBarWidget)
    return;
  int inset = 0;
  if (m_libraryIconRail ||
      (m_sidebarContainer && m_sidebarContainer->isVisible())) {
    inset = m_isSidebarOpen ? effectiveSidebarWidthPx()
                            : collapsedSidebarWidthPx();
  }
  setTitleBarSidebarInset(inset);
  syncSidebarToggleOverlayGeometry();
#endif
}

void MainWindow::syncSidebarToggleOverlayGeometry() {
#ifndef Q_OS_ANDROID
  if (!btnEditorMenu || !m_titleBarWidget)
    return;
  if (!btnEditorMenu->isVisible())
    return;
  // Match the in-title placeholder: left margin of the title layout, vertically centered.
  int leftMargin = UiScale::dp(16);
  if (auto *lay = m_titleBarWidget->layout())
    leftMargin = lay->contentsMargins().left();
  const QPoint titleOrigin = m_titleBarWidget->mapTo(this, QPoint(0, 0));
  const int x = titleOrigin.x() + leftMargin;
  const int y =
      titleOrigin.y() +
      (m_titleBarWidget->height() - btnEditorMenu->height()) / 2;
  btnEditorMenu->setGeometry(x, y, btnEditorMenu->width(),
                             btnEditorMenu->height());
  // Must be above centralWidget AND the sidebar overlay sibling.
  btnEditorMenu->raise();
#endif
}

void MainWindow::refreshSidebarToggleButton() {
#ifndef Q_OS_ANDROID
  if (!btnEditorMenu)
    return;
  const bool darkBar = BlopStyle::libraryTitleBar().lightness() < 148;
  const QColor ink =
      darkBar ? QColor(0xB8, 0xBE, 0xC9) : BlopStyle::paperInkMuted();
  const QColor hover =
      darkBar ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 20);
  const QColor press =
      darkBar ? QColor(255, 255, 255, 40) : QColor(0, 0, 0, 30);
  btnEditorMenu->setIcon(createModernIcon(QStringLiteral("sidebar_panel"), ink));
  btnEditorMenu->setToolTip(m_isSidebarOpen
                                ? QStringLiteral("Seitenleiste einklappen")
                                : QStringLiteral("Seitenleiste aufklappen"));
  btnEditorMenu->setProperty("blopChromeButton", true);
  btnEditorMenu->setProperty("blopChromeBorder", QColor(0, 0, 0, 0));
  btnEditorMenu->setProperty("blopChromeFill", QColor(0, 0, 0, 0));
  btnEditorMenu->setProperty("blopChromeHover", hover);
  btnEditorMenu->setProperty("blopChromePress", press);
  btnEditorMenu->setProperty("blopChromeRadius", 6.0);
  btnEditorMenu->setHoverScaleEnabled(false);
  btnEditorMenu->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  btnEditorMenu->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  btnEditorMenu->setStyleSheet(QStringLiteral(
      "QAbstractButton#TitleBarSidebarToggle {"
      "  background: transparent; border: none; border-radius: 6px;"
      "}"
      "QAbstractButton#TitleBarSidebarToggle:hover {"
      "  background: rgba(255,255,255,0.08); border: none;"
      "}"));
  btnEditorMenu->update();
#endif
}

void MainWindow::setTitleBarSidebarInset(int insetPx) {
#ifndef Q_OS_ANDROID
  if (!m_titleBarWidget)
    return;
  if (auto *lay = m_titleBarWidget->layout())
    lay->setContentsMargins(qMax(0, insetPx) + UiScale::dp(16), 0, 0, 0);
#else
  Q_UNUSED(insetPx)
#endif
}

void MainWindow::setupSidebar() {
  m_sidebarStrip = new QWidget(this);
  m_sidebarStrip->setFixedWidth(60);
  m_sidebarStrip->hide();
  QVBoxLayout *stripLayout = new QVBoxLayout(m_sidebarStrip);
  stripLayout->setContentsMargins(0, 10, 0, 0);
  stripLayout->setSpacing(20);
  btnStripMenu = new ModernButton(m_sidebarStrip);
  btnStripMenu->setIcon(createModernIcon("menu", BlopTheme::textPrimary()));
  btnStripMenu->setFixedSize(40, 40);
  connect(btnStripMenu, &QAbstractButton::clicked, this,
          &MainWindow::onToggleSidebar);
  stripLayout->addWidget(btnStripMenu, 0, Qt::AlignHCenter);
  stripLayout->addStretch();

#ifndef Q_OS_ANDROID
  m_mainSplitter->addWidget(m_sidebarStrip);
#endif

  m_sidebarContainer = new QWidget(this);
  m_sidebarContainer->setMinimumWidth(0);
  m_sidebarContainer->setMinimumSize(0, 0);
  m_sidebarContainer->setMaximumWidth(SIDEBAR_WIDTH);
  m_sidebarContainer->setAttribute(Qt::WA_LayoutUsesWidgetRect, true);
#ifndef Q_OS_ANDROID
  m_sidebarContainer->installEventFilter(this);
#endif
#ifdef Q_OS_ANDROID
  m_sidebarContainer->setAttribute(Qt::WA_StyledBackground, true);
  m_sidebarContainer->setStyleSheet(QStringLiteral(
      "background-color: %1;")
          .arg(BlopStyle::obsidianNav().name(QColor::HexRgb)));
  const bool useShellRail = !UiScale::isAndroidPhoneUi(this);
#else
  m_sidebarContainer->setAttribute(Qt::WA_StyledBackground, true);
  m_sidebarContainer->setObjectName(QStringLiteral("SidebarContainer"));
  // Desktop starts on the dashboard, so the notes-library border is applied
  // later in switchToApp, not from the saved lastApp.
  m_sidebarContainer->setStyleSheet(QStringLiteral(
      "QWidget#SidebarContainer {"
      "  background-color: %1;"
      "  border: none;"
      "}")
          .arg(BlopShell::frameColor().name(QColor::HexRgb)));
  const bool useShellRail = true;
#endif

  QVBoxLayout *layout = nullptr;
  QVBoxLayout *panelLay = nullptr;
  if (useShellRail) {
  auto *shellLay = new QHBoxLayout(m_sidebarContainer);
  shellLay->setContentsMargins(0, 0, 0, 0);
  shellLay->setSpacing(0);
  m_libraryIconRail = new LibraryIconRail(m_sidebarContainer);
  m_libraryIconRail->setAccentColor(m_currentAccentColor);
  m_libraryIconRail->installEventFilter(this);
  shellLay->addWidget(m_libraryIconRail, 0);
  {
    const QString saved =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username"))
            .toString()
            .trimmed();
    const QString initial =
        saved.isEmpty() || isPlaceholderStudyUser(saved)
            ? QStringLiteral("G")
            : saved.left(1).toUpper();
    m_libraryIconRail->setAvatarLetter(initial);
  }
  connect(m_libraryIconRail, &LibraryIconRail::logoActivated, this,
          &MainWindow::onToggleSidebar);
  connect(m_libraryIconRail, &LibraryIconRail::actionTriggered, this,
          [this](const QString &id) {
            if (id == QLatin1String("home")) {
              if (m_settingsShellActive)
                closeSettingsShell();
              switchToApp(false);
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("home"));
            } else if (id == QLatin1String("library")) {
              if (m_settingsShellActive)
                closeSettingsShell();
              switchToApp(true);
              if (m_libraryOrgBar)
                m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
              setLibraryFavoritesMode(false);
              navigateLibraryToPath(m_rootPath);
              onBackToOverview();
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("library"));
              // Rail Notizen: always reveal the library/explorer drawer.
              if (!m_isSidebarOpen)
                animateSidebar(true);
            } else if (id == QLatin1String("new")) {
              if (m_settingsShellActive)
                closeSettingsShell();
              switchToApp(true);
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("library"));
              QTimer::singleShot(0, this, &MainWindow::onNewPage);
            } else if (id == QLatin1String("favorites")) {
              if (m_settingsShellActive)
                closeSettingsShell();
              switchToApp(true);
              if (m_libraryOrgBar)
                m_libraryOrgBar->setSmartView(
                    LibraryOrgBar::SmartView::Favorites);
              setLibraryFavoritesMode(true);
              onBackToOverview();
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("favorites"));
            } else if (id == QLatin1String("network")) {
#ifndef Q_OS_ANDROID
              switchToApp(true);
              openThoughtThreadsCanvas();
#endif
            } else if (id == QLatin1String("apps")) {
              openModeMenuAtButton();
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("apps"));
            } else if (id == QLatin1String("calendar")) {
              switchToApp(false);
              if (m_dashboardPage)
                m_dashboardPage->showCalendarMaximized();
              if (m_libraryIconRail)
                m_libraryIconRail->setActiveId(QStringLiteral("calendar"));
            } else if (id == QLatin1String("settings")) {
              onOpenSettings();
            } else if (id == QLatin1String("account")) {
              openSettingsSection(0); // Konto
            } else if (id == QLatin1String("help")) {
              showHelp();
            }
          });
  applyBrandMark();
  m_sidebarNavPanel = new QWidget(m_sidebarContainer);
  m_sidebarNavPanel->setObjectName(QStringLiteral("SidebarNavPanel"));
  m_sidebarNavPanel->setAttribute(Qt::WA_StyledBackground, true);
  m_sidebarNavPanel->setStyleSheet(QStringLiteral(
      "QWidget#SidebarNavPanel { background: %1; border: none; }")
      .arg(BlopShell::frameColor().name(QColor::HexRgb)));
  shellLay->addWidget(m_sidebarNavPanel, 1);
#ifndef Q_OS_ANDROID
  // Panel = chrome frame; the nav body floats inside it as a rounded card.
  // Header spans full panel width (menu bar slot, outside the card margins).
  panelLay = new QVBoxLayout(m_sidebarNavPanel);
  panelLay->setContentsMargins(UiScale::dp(2), 0, UiScale::dp(3),
                               UiScale::dp(BlopShell::sheetGapDp()));
  panelLay->setSpacing(0);
  m_sidebarNavCard = new QWidget(m_sidebarNavPanel);
  m_sidebarNavCard->setObjectName(QStringLiteral("SidebarNavCard"));
  m_sidebarNavCard->setAttribute(Qt::WA_StyledBackground, true);
  m_sidebarNavCard->setStyleSheet(QStringLiteral(
      "QWidget#SidebarNavCard { background: %1; border: none; }")
      .arg(BlopShell::navCardColor().name(QColor::HexRgb)));
  panelLay->addWidget(m_sidebarNavCard, 1);
  BlopShell::SheetCorners::install(m_sidebarNavCard);
  layout = new QVBoxLayout(m_sidebarNavCard);
#else
  layout = new QVBoxLayout(m_sidebarNavPanel);
#endif
  } else {
  layout = new QVBoxLayout(m_sidebarContainer);
  }
  layout->setSizeConstraint(QLayout::SetNoConstraint);
#ifdef Q_OS_ANDROID
  layout->setContentsMargins(UiScale::dp(6), 0, UiScale::dp(6), 0);
#else
  // Edge-to-edge: dark header must meet the icon rail and title bar with no
  // light gutters (margins live on search/body wraps below).
  layout->setContentsMargins(0, 0, 0, 0);
#endif

  layout->setSpacing(0);

  // --- HEADER ---
#ifndef Q_OS_ANDROID
  QWidget *header = new QWidget(m_sidebarNavPanel);
  header->setObjectName(QStringLiteral("SidebarNavHeader"));
  header->setAttribute(Qt::WA_StyledBackground, true);
  header->setAutoFillBackground(true);
  // Same height as TitleBar so the charcoal chrome reads as one continuous band.
  header->setFixedHeight(UiScale::dp(44));
  header->setStyleSheet(QStringLiteral(
      "QWidget#SidebarNavHeader { background: %1; border: none; }")
                            .arg(BlopStyle::libraryTitleBar().name(
                                QColor::HexRgb)));
  QHBoxLayout *headerLay = new QHBoxLayout(header);
  headerLay->setContentsMargins(UiScale::dp(BlopStyle::controlGapDp()), 0,
                                UiScale::dp(BlopStyle::controlGapDp()), 0);
  headerLay->setSpacing(UiScale::dp(BlopStyle::controlGapDp()));
  headerLay->setAlignment(Qt::AlignVCenter);
  m_sidebarModeBtn = new QPushButton(
      m_modeSelector
          ? m_modeSelector->itemText(m_modeSelector->currentIndex()) +
                QStringLiteral("  \u25be")
          : QStringLiteral("Notizen  \u25be"),
      header);
  m_sidebarModeBtn->setCursor(Qt::PointingHandCursor);
  m_sidebarModeBtn->setFlat(true);
  {
    const bool darkHeader =
        BlopStyle::libraryTitleBar().lightness() < 148;
    const QString ink = darkHeader ? QStringLiteral("#E8EAF0")
                                   : BlopStyle::paperInk().name(QColor::HexRgb);
    m_sidebarModeBtn->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background: transparent; border: none; color: %1;"
        "  font-size: 14px; font-weight: 700; text-align: left; padding: 0;"
        "}"
        "QPushButton:hover { color: %2; }")
                                        .arg(ink, m_currentAccentColor.name(
                                                      QColor::HexRgb)));
  }
  connect(m_sidebarModeBtn, &QPushButton::clicked, this,
          &MainWindow::openModeMenuAtButton);
  headerLay->addWidget(m_sidebarModeBtn, 1, Qt::AlignVCenter);
  m_closeSidebarBtn = new QPushButton(header);
  m_closeSidebarBtn->setObjectName(QStringLiteral("SidebarCollapseBtn"));
  m_closeSidebarBtn->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  m_closeSidebarBtn->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
  m_closeSidebarBtn->setToolTip(QStringLiteral("Seitenleiste einklappen"));
  m_closeSidebarBtn->setCursor(Qt::PointingHandCursor);
  m_closeSidebarBtn->setFocusPolicy(Qt::NoFocus);
  connect(m_closeSidebarBtn, &QPushButton::clicked, this,
          &MainWindow::onToggleSidebar);
  headerLay->insertWidget(0, m_closeSidebarBtn, 0, Qt::AlignVCenter);
  refreshSidebarHeaderChrome();
  if (panelLay)
    panelLay->setMenuBar(header);
  else
    layout->addWidget(header);
#else
  QWidget *header = new QWidget(m_sidebarContainer);
  header->setFixedHeight(UiScale::dp(44));
  header->setStyleSheet("border-bottom: none; background: transparent;");
  QHBoxLayout *headerLay = new QHBoxLayout(header);
  headerLay->setContentsMargins(UiScale::dp(12), UiScale::dp(8), UiScale::dp(10),
                                UiScale::dp(8));
  headerLay->setSpacing(UiScale::dp(8));

  m_sidebarBrandMark = new QLabel(header);
  m_sidebarBrandMark->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  m_sidebarBrandMark->setAlignment(Qt::AlignCenter);
  m_sidebarBrandMark->setScaledContents(false);
  headerLay->addWidget(m_sidebarBrandMark);
  applyBrandMark();

  QLabel *lblTitle = new QLabel("Blop", header);
  lblTitle->setStyleSheet(BlopTheme::themed(
      "font-size: 15px; font-weight: 700; color: #E0E0E0; "
      "background: transparent; border: none; letter-spacing: 0.2px;"));
  headerLay->addWidget(lblTitle);
  headerLay->addStretch();

  m_closeSidebarBtn = new QPushButton("«", header);
  m_closeSidebarBtn->setFixedSize(24, 24);
  m_closeSidebarBtn->setFocusPolicy(Qt::NoFocus);
  m_closeSidebarBtn->setCursor(Qt::PointingHandCursor);
  m_closeSidebarBtn->setStyleSheet(BlopTheme::themed(
      "QPushButton { background: transparent; color: #888; border: none; "
      "font-size: 16px; outline: none; } QPushButton:hover { color: #E0E0E0; "
      "background: rgba(255,255,255,0.10); outline: none; "
      "border-radius: 6px; }"));
  connect(m_closeSidebarBtn, &QPushButton::clicked, this,
          &MainWindow::onToggleSidebar);
  headerLay->addWidget(m_closeSidebarBtn);
  layout->addWidget(header);
#endif

#ifndef Q_OS_ANDROID
  m_sidebarSearch =
      new QLineEdit(m_sidebarNavCard ? m_sidebarNavCard : m_sidebarNavPanel);
  m_sidebarSearch->setObjectName(QStringLiteral("SidebarSearch"));
  m_sidebarSearch->setClearButtonEnabled(true);
  m_sidebarSearch->setFixedHeight(UiScale::dp(36));
  {
    const bool darkNav = BlopTheme::instance().isDark();
    QPalette pal = m_sidebarSearch->palette();
    pal.setColor(QPalette::PlaceholderText,
                 darkNav ? QColor(0x9A, 0xA3, 0xB2)
                         : BlopStyle::paperInkMuted());
    m_sidebarSearch->setPalette(pal);
    const QString ink = darkNav ? QStringLiteral("#E8EAF0")
                                : BlopStyle::paperInk().name(QColor::HexRgb);
    const QString bd =
        darkNav ? QStringLiteral("rgba(255,255,255,0.07)")
                : BlopStyle::paperBorder().name(QColor::HexRgb);
    const QString focusBg =
        darkNav ? QStringLiteral("rgba(255,255,255,0.03)")
                : BlopStyle::paperHover().name(QColor::HexRgb);
    const QString acc = m_currentAccentColor.name(QColor::HexRgb);
    m_sidebarSearch->setStyleSheet(QStringLiteral(
        "QLineEdit#SidebarSearch {"
        "  background: transparent; color: %5;"
        "  border: 1px solid %6; border-radius: 8px;"
        "  padding: 0 12px 0 8px; font-size: 13px;"
        "  selection-background-color: rgba(%1,%2,%3,0.35);"
        "}"
        "QLineEdit#SidebarSearch:focus {"
        "  border: 1px solid %4;"
        "  background: %7;"
        "}")
                                       .arg(m_currentAccentColor.red())
                                       .arg(m_currentAccentColor.green())
                                       .arg(m_currentAccentColor.blue())
                                       .arg(acc, ink, bd, focusBg));
  }
  {
    m_sidebarSearch->addAction(
        createModernIcon(QStringLiteral("search"), BlopStyle::paperInkMuted()),
        QLineEdit::LeadingPosition);
    refreshSidebarSearchHint();
    auto *searchWrap =
        new QWidget(m_sidebarNavCard ? m_sidebarNavCard : m_sidebarNavPanel);
    searchWrap->setObjectName(QStringLiteral("SidebarSearchWrap"));
    searchWrap->setAttribute(Qt::WA_StyledBackground, true);
    searchWrap->setStyleSheet(QStringLiteral(
        "QWidget#SidebarSearchWrap { background: transparent; border: none; }"));
    m_sidebarSearchWrap = searchWrap;
    auto *sLay = new QHBoxLayout(searchWrap);
    // Shared 8dp inset rhythm with mode switch / nav / explorer.
    sLay->setContentsMargins(UiScale::dp(8), UiScale::dp(20), UiScale::dp(8),
                             0);
    sLay->addWidget(m_sidebarSearch);
    layout->addWidget(searchWrap);
  }
  connect(m_sidebarSearch, &QLineEdit::textChanged, this,
          [this](const QString &t) {
            if (m_settingsShellActive && m_settingsNavList) {
              const QString needle = t.trimmed().toLower();
              QSet<QString> visibleGroups;
              int firstVisible = -1;
              for (int i = 0; i < m_settingsNavList->count(); ++i) {
                QListWidgetItem *it = m_settingsNavList->item(i);
                if (!it || it->data(Qt::UserRole + 1).toBool())
                  continue;
                const bool hit =
                    needle.isEmpty() || it->text().toLower().contains(needle);
                it->setHidden(!hit);
                if (hit) {
                  visibleGroups.insert(it->data(Qt::UserRole + 4).toString());
                  if (firstVisible < 0)
                    firstVisible = i;
                }
              }
              for (int i = 0; i < m_settingsNavList->count(); ++i) {
                QListWidgetItem *it = m_settingsNavList->item(i);
                if (!it || !it->data(Qt::UserRole + 1).toBool())
                  continue;
                const QString gid = it->data(Qt::UserRole + 4).toString();
                it->setHidden(!needle.isEmpty() && !visibleGroups.contains(gid));
                if (!it->isHidden())
                  it->setData(Qt::UserRole + 3, false);
              }
              if (firstVisible >= 0 &&
                  (m_settingsNavList->currentRow() < 0 ||
                   (m_settingsNavList->item(m_settingsNavList->currentRow()) &&
                    m_settingsNavList->item(m_settingsNavList->currentRow())
                        ->isHidden()))) {
                m_settingsNavList->setCurrentRow(firstVisible);
                if (auto *cur = m_settingsNavList->item(firstVisible)) {
                  if (cur->data(Qt::UserRole + 5).toString() ==
                          QLatin1String("settings_section") &&
                      m_settingsShellDlg) {
                    m_settingsShellDlg->setSectionIndex(
                        cur->data(Qt::UserRole + 12).toInt());
                  }
                }
              }
              return;
            }
            if (m_libraryExplorer)
              m_libraryExplorer->setFilterText(t);
            // Library mode: filter sidebar nav rows only — not the note grid.
            if (m_navSidebar) {
              const QString needle = t.trimmed().toLower();
              for (int i = 0; i < m_navSidebar->count(); ++i) {
                QListWidgetItem *it = m_navSidebar->item(i);
                if (!it)
                  continue;
                if (it->data(Qt::UserRole + 1).toBool()) {
                  it->setHidden(false);
                  continue;
                }
                const bool hit =
                    needle.isEmpty() || it->text().toLower().contains(needle);
                it->setHidden(!hit);
              }
            }
          });
  {
    auto *focusSearch = new QShortcut(
        QKeySequence(Qt::CTRL | Qt::Key_K), this);
    focusSearch->setContext(Qt::ApplicationShortcut);
    connect(focusSearch, &QShortcut::activated, this, [this]() {
      // Settings shell: focus the settings content search (sidebar has none).
      if (m_settingsShellActive) {
        if (m_settingsShellDlg)
          m_settingsShellDlg->focusSearchField();
        return;
      }
      // Notes library: always the main note search (not explorer filter).
      const bool notesLibrary =
          m_shellStack && m_shellStack->currentIndex() == 1 &&
          m_rightStack && m_rightStack->currentWidget() == m_overviewContainer;
      if (notesLibrary && m_overviewSearchBar) {
        if (!m_overviewSearchBar->isVisible())
          m_overviewSearchBar->show();
        m_overviewSearchBar->setFocus();
        m_overviewSearchBar->selectAll();
        return;
      }
      if (m_overviewSearchBar && m_overviewSearchBar->isVisible()) {
        m_overviewSearchBar->setFocus();
        m_overviewSearchBar->selectAll();
      } else if (m_isSidebarOpen && m_sidebarSearch) {
        m_sidebarSearch->setFocus();
        m_sidebarSearch->selectAll();
      }
    });
    auto *newNoteSc =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), this);
    newNoteSc->setContext(Qt::ApplicationShortcut);
    connect(newNoteSc, &QShortcut::activated, this, [this]() {
      if (m_authNavigationLocked)
        return;
      // Don't steal Ctrl+N from text editors while a note is open.
      if (m_rightStack && m_rightStack->currentWidget() == m_editorContainer)
        return;
      onNewPage();
    });
  }
#endif

#ifndef Q_OS_ANDROID
  // Bibliothek | Explorer — compact text segment (exclusive body below).
  {
    m_libraryModeSwitch = new QWidget(
        m_sidebarNavCard ? static_cast<QWidget *>(m_sidebarNavCard)
                         : (m_sidebarNavPanel ? m_sidebarNavPanel
                                              : m_sidebarContainer));
    m_libraryModeSwitch->setObjectName(QStringLiteral("LibraryModeSwitch"));
    m_libraryModeSwitch->setFixedHeight(UiScale::dp(34));
    auto *swLay = new QHBoxLayout(m_libraryModeSwitch);
    swLay->setContentsMargins(UiScale::dp(3), UiScale::dp(3), UiScale::dp(3),
                              UiScale::dp(3));
    swLay->setSpacing(0);
    auto *btnLib = new QPushButton(QStringLiteral("Bibliothek"),
                                   m_libraryModeSwitch);
    auto *btnExp =
        new QPushButton(QStringLiteral("Explorer"), m_libraryModeSwitch);
    btnLib->setObjectName(QStringLiteral("LibraryModeLib"));
    btnExp->setObjectName(QStringLiteral("LibraryModeExp"));
    btnLib->setCheckable(true);
    btnExp->setCheckable(true);
    btnLib->setCursor(Qt::PointingHandCursor);
    btnExp->setCursor(Qt::PointingHandCursor);
    btnLib->setToolTip(QStringLiteral("Speicherorte, Integrationen & Tags"));
    btnExp->setToolTip(QStringLiteral("Ordnerbaum der Bibliothek"));
    btnLib->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    btnExp->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_libraryModeGroup = new QButtonGroup(m_libraryModeSwitch);
    m_libraryModeGroup->setExclusive(true);
    m_libraryModeGroup->addButton(btnLib, 0);
    m_libraryModeGroup->addButton(btnExp, 1);
    swLay->addWidget(btnLib, 1);
    swLay->addWidget(btnExp, 1);
    layout->addWidget(m_libraryModeSwitch);
    const QString savedMode =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("ui/librarySidebarMode"),
                   QStringLiteral("explorer"))
            .toString();
    m_libraryExplorerMode = savedMode != QLatin1String("library");
    btnLib->setChecked(!m_libraryExplorerMode);
    btnExp->setChecked(m_libraryExplorerMode);
    refreshLibraryModeSwitchChrome();
    connect(m_libraryModeGroup, &QButtonGroup::idClicked, this,
            [this](int id) { setLibrarySidebarMode(id == 1); });
  }
#endif

  // Header and account/settings stay sticky. Nav + tags flick-scroll together.
  auto *midScroll = new QScrollArea(m_sidebarContainer);
  midScroll->setObjectName(QStringLiteral("SidebarMidScroll"));
  m_sidebarMidScroll = midScroll;
  midScroll->setWidgetResizable(true);
  midScroll->setFrameShape(QFrame::NoFrame);
  midScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  midScroll->setFocusPolicy(Qt::NoFocus);
  OverlayScrollIndicator::install(midScroll);
  BlopScroll::enableFingerScroll(midScroll);
  midScroll->setStyleSheet(
      QStringLiteral("QScrollArea { background: transparent; border: none; }"));

  auto *mid = new QWidget(midScroll);
  mid->setObjectName(QStringLiteral("SidebarMidHost"));
  mid->setAttribute(Qt::WA_StyledBackground, true);
  m_sidebarMidHost = mid;
  auto *midLay = new QVBoxLayout(mid);
  m_sidebarMidLay = midLay;
#ifndef Q_OS_ANDROID
  midLay->setContentsMargins(0, UiScale::dp(8), 0, UiScale::dp(8));
  midLay->setSpacing(0);
  // Splitter must fill the viewport so handles can redistribute height.
  midLay->setSizeConstraint(QLayout::SetDefaultConstraint);
  mid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
#else
  midLay->setContentsMargins(0, UiScale::dp(4), 0, 0);
  midLay->setSpacing(0);
  midLay->setSizeConstraint(QLayout::SetMinimumSize);
  mid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
#endif

  m_navSidebar = new QListWidget(mid);
  m_navSidebar->setItemDelegate(new SidebarNavDelegate(this));
  m_navSidebar->setFrameShape(QFrame::NoFrame);
  m_navSidebar->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  m_navSidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_navSidebar->setTextElideMode(Qt::ElideRight);
  m_navSidebar->setSpacing(1);

  const int rootCount = folderEntryCount(m_rootPath);
  QString rootCountStr = QString::number(rootCount);
  auto addItem = [this, rootCountStr](QString name, QString icon,
                                      bool isHeader = false) {
    QListWidgetItem *item = new QListWidgetItem(m_navSidebar);
    item->setText(name);
    item->setData(Qt::UserRole + 9, 0);
    if (!isHeader) {
      item->setIcon(createModernIcon(icon, libraryNavTint(icon)));
      // v3.18.5: cache icon key so applyThemeRefresh() can re-tint it
      // when the user toggles Light/Dark mode without rebuilding the
      // whole sidebar.
      item->setData(Qt::UserRole + 11, icon);
      if (name == QStringLiteral("Alle") ||
          name == QStringLiteral("Alle Notizen") ||
          name == QStringLiteral("Bibliothek") ||
          name == QStringLiteral("Blop Notizen")) {
        item->setData(Qt::UserRole + 2, rootCountStr);
        item->setData(Qt::UserRole + 10, m_rootPath);
      }
    }
    item->setData(Qt::UserRole + 1, isHeader);
    if (isHeader) {
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    } else {
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
      // Only real expandable folder rows get a disclosure chevron.
      // Smart rows (Alle / Bibliothek) navigate — they do not expand.
      if (name == QStringLiteral("Blop Notizen")) {
        item->setData(Qt::UserRole + 6, true);
      }
    }
  };

#ifndef Q_OS_ANDROID
  // Smart rows: Alle / Gerät / Wolke / Papierkorb (Favoriten → OrgBar chips).
  addItem(QStringLiteral("Alle Notizen"), QStringLiteral("home"));
  if (auto *alle = m_navSidebar->item(m_navSidebar->count() - 1))
    alle->setToolTip(QStringLiteral("Speicherort: gesamte Bibliothek"));
  {
    auto *device = new QListWidgetItem(m_navSidebar);
    device->setText(QStringLiteral("Lokal (Gerät)"));
    device->setToolTip(QStringLiteral("Speicherort: lokal auf diesem Gerät"));
    device->setIcon(createModernIcon(QStringLiteral("device"),
                                     libraryNavTint(QStringLiteral("device"))));
    device->setData(Qt::UserRole + 11, QStringLiteral("device"));
    device->setData(Qt::UserRole + 1, false);
    device->setData(Qt::UserRole + 5, QStringLiteral("smart_device"));
    device->setData(Qt::UserRole + 10, StoragePrefs::ensureLocalLibraryRoot());
    device->setData(Qt::UserRole + 2, rootCountStr);
    device->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  }
  if (StoragePrefs::hasCloudTarget()) {
    auto *cloud = new QListWidgetItem(m_navSidebar);
    cloud->setText(QStringLiteral("Cloud (Wolke)"));
    cloud->setToolTip(QStringLiteral("Speicherort: verknüpfte Cloud"));
    cloud->setIcon(createModernIcon(QStringLiteral("cloud"),
                                    libraryNavTint(QStringLiteral("cloud"))));
    cloud->setData(Qt::UserRole + 11, QStringLiteral("cloud"));
    cloud->setData(Qt::UserRole + 1, false);
    cloud->setData(Qt::UserRole + 5, QStringLiteral("smart_cloud"));
    const QString cloudPath = StoragePrefs::primaryLinkedCloudPath();
    if (!cloudPath.isEmpty())
      cloud->setData(Qt::UserRole + 10, cloudPath);
    cloud->setData(Qt::UserRole + 2,
                   cloudPath.isEmpty()
                       ? QString()
                       : QString::number(folderEntryCount(cloudPath)));
    cloud->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  }
  addItem(QStringLiteral("Papierkorb"), QStringLiteral("trash"));
  if (auto *trash = m_navSidebar->item(m_navSidebar->count() - 1))
    trash->setToolTip(QStringLiteral("Speicherort: Papierkorb"));
  // Favoriten live only in the Main OrgBar chips (no duplicate sidebar row).
#else
  addItem(QStringLiteral("Favoriten"), QStringLiteral("star"));
  addItem(QStringLiteral("Bibliothek"), QStringLiteral("home"));
  addItem(QStringLiteral("Papierkorb"), QStringLiteral("trash"));
  addItem(QStringLiteral("ORDNER"), QString(), true);
  addItem(QStringLiteral("Blop Notizen"), QStringLiteral("folder"));
  addItem(QStringLiteral("Gerät"), QStringLiteral("device"));

  // Cloud sync folders (Google Drive / Nextcloud / … / custom).
  {
    auto *cloudsHeader = new QListWidgetItem(m_navSidebar);
    cloudsHeader->setText(QStringLiteral("Cloud-Speicher"));
    cloudsHeader->setData(Qt::UserRole + 1, true); // header
    cloudsHeader->setData(Qt::UserRole + 4, QStringLiteral("clouds_header"));
    cloudsHeader->setFlags(Qt::ItemIsEnabled);

    const QVector<CloudStorageEntry> clouds = CloudStorageStore::load();
    for (const CloudStorageEntry &e : clouds) {
      auto *item = new QListWidgetItem(m_navSidebar);
      item->setText(e.name);
      item->setIcon(createModernIcon(CloudStorageStore::iconForType(e.type),
                                     libraryNavTint(CloudStorageStore::iconForType(e.type))));
      item->setData(Qt::UserRole + 11, CloudStorageStore::iconForType(e.type));
      item->setData(Qt::UserRole + 5, QStringLiteral("clouds_item"));
      item->setData(Qt::UserRole + 9, 1); // indent under Cloud-Speicher
      item->setData(Qt::UserRole + 12, e.id);
      item->setData(Qt::UserRole + 13, e.type);
      if (!e.path.isEmpty() && StoragePrefs::isUsableFilesystemDir(e.path))
        item->setData(Qt::UserRole + 10, e.path);
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
      const bool apiType =
          e.type == QLatin1String("googledrive") ||
          e.type == QLatin1String("nextcloud") ||
          e.type == QLatin1String("onedrive");
      item->setToolTip(
          apiType ? QStringLiteral(
                        "Anmelden im Browser → BlopNotizen in Blop")
                  : (e.webConnected
                         ? QStringLiteral(
                               "Im System-Browser öffnen "
                               "(Cookies & gespeicherte Passwörter)")
                         : QStringLiteral(
                               "Tippen — Anmeldung im System-Browser")));
    }

    auto *addCloud = new QListWidgetItem(m_navSidebar);
    addCloud->setText(QStringLiteral("Eigene Cloud hinzufügen…"));
    addCloud->setIcon(
        createModernIcon(QStringLiteral("cloud"),
                         libraryNavTint(QStringLiteral("cloud"))));
    addCloud->setData(Qt::UserRole + 11, QStringLiteral("cloud"));
    addCloud->setData(Qt::UserRole + 5, QStringLiteral("clouds_add"));
    addCloud->setData(Qt::UserRole + 9, 1); // indent under Cloud-Speicher
    addCloud->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  }
#endif

  // Select Alle / Bibliothek by default.
  m_navSidebar->setCurrentRow(0);
  connect(m_navSidebar, &QListWidget::itemClicked, this,
          &MainWindow::onNavItemClicked);
  BlopScroll::makeListFitContents(m_navSidebar);
#ifndef Q_OS_ANDROID
  // Recent notes list kept for API refresh but hidden — Explorer covers browse.
  m_sidebarNotesList = new QListWidget(mid);
  m_sidebarNotesList->setObjectName(QStringLiteral("SidebarNotesList"));
  m_sidebarNotesList->hide();
  connect(m_sidebarNotesList, &QListWidget::itemClicked, this,
          [this](QListWidgetItem *item) {
            if (!item)
              return;
            const QString path = item->data(Qt::UserRole).toString();
            if (!path.isEmpty() && QFileInfo(path).isFile())
              openNotePath(path);
          });
  refreshSidebarNotesList();

  // INTEGRATIONEN body (title lives on the splitter pane).
  auto *cloudBody = new QWidget(mid);
  cloudBody->setObjectName(QStringLiteral("SidebarCloudBody"));
  auto *cloudBodyLay = new QVBoxLayout(cloudBody);
  cloudBodyLay->setContentsMargins(0, 0, 0, 0);
  cloudBodyLay->setSpacing(0);
  m_sidebarCloudList = new QListWidget(cloudBody);
  m_sidebarCloudList->setObjectName(QStringLiteral("SidebarCloudList"));
  m_sidebarCloudList->setFrameShape(QFrame::NoFrame);
  m_sidebarCloudList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_sidebarCloudList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_sidebarCloudList->setSpacing(1);
  refreshSidebarCloudSectionChrome();
  connect(m_sidebarCloudList, &QListWidget::itemClicked, this,
          [this](QListWidgetItem *item) {
            if (!item)
              return;
            const QString role = item->data(Qt::UserRole + 5).toString();
            if (role == QLatin1String("clouds_add")) {
              QDialog dlg(this);
              dlg.setWindowTitle(QStringLiteral("Cloud-Speicher verbinden"));
              dlg.setMinimumWidth(UiScale::dp(280));
              auto *lay = new QVBoxLayout(&dlg);
              lay->setContentsMargins(UiScale::dp(16), UiScale::dp(16),
                                     UiScale::dp(16), UiScale::dp(16));
              lay->setSpacing(UiScale::dp(8));
              const QString types[] = {
                  QStringLiteral("googledrive"), QStringLiteral("nextcloud"),
                  QStringLiteral("onedrive"), QStringLiteral("dropbox"),
                  QStringLiteral("icloud")};
              for (const QString &type : types) {
                auto *btn = new QPushButton(
                    CloudStorageStore::displayNameForType(type), &dlg);
                btn->setCursor(Qt::PointingHandCursor);
                btn->setStyleSheet(BlopTheme::secondaryButtonQss());
                lay->addWidget(btn);
                connect(btn, &QPushButton::clicked, &dlg, [this, type, &dlg]() {
                  QVector<CloudStorageEntry> entries =
                      CloudStorageStore::load();
                  CloudStorageEntry chosen;
                  bool found = false;
                  for (const CloudStorageEntry &e : entries) {
                    if (e.type == type || e.id == type) {
                      chosen = e;
                      found = true;
                      break;
                    }
                  }
                  if (!found) {
                    chosen.id = type;
                    chosen.type = type;
                    chosen.name = CloudStorageStore::displayNameForType(type);
                    chosen.webUrl = CloudStorageStore::defaultWebUrl(type);
                    CloudStorageStore::upsert(chosen);
                  }
                  dlg.accept();
                  openCloudIntegration(chosen);
                  refreshSidebarCloudList();
                });
              }
              dlg.exec();
              return;
            }
            if (role != QLatin1String("clouds_item"))
              return;
            const QString id = item->data(Qt::UserRole + 12).toString();
            QVector<CloudStorageEntry> entries = CloudStorageStore::load();
            CloudStorageEntry e;
            if (CloudStorageEntry *found =
                    CloudStorageStore::findMutable(entries, id))
              e = *found;
            else {
              e.id = id;
              e.name = item->text();
              e.type = item->data(Qt::UserRole + 13).toString();
              e.path = item->data(Qt::UserRole + 10).toString();
            }
            openCloudIntegration(e);
          });
  cloudBodyLay->addWidget(m_sidebarCloudList);
  refreshSidebarCloudList();

  m_libraryTagsPanel = new LibraryTagsPanel(mid);
  m_libraryTagsPanel->setSidebarMode(true);
  m_libraryTagsPanel->setAccentColor(m_currentAccentColor);
  m_libraryTagsPanel->setCollapsed(false);
  connect(m_libraryTagsPanel, &LibraryTagsPanel::filterChanged, this,
          [this](const QStringList &) { applyLibraryFilters(); });
  connect(m_libraryTagsPanel, &LibraryTagsPanel::catalogChanged, this,
          [this]() {
            applyLibraryFilters();
            rebuildPageSettingsTags();
          });
  m_libraryTagsPanel->reload();

  m_sidebarSegNav = makeSidebarSplitterPane(
      QStringLiteral("ORTE"), QStringLiteral("SidebarNavHeaderLabel"),
      m_navSidebar);
  m_sidebarSegCloud = makeSidebarSplitterPane(
      QStringLiteral("INTEGRATIONEN"), QStringLiteral("SidebarCloudHeader"),
      cloudBody);
  if (QLabel *cloudHdr = m_sidebarSegCloud->findChild<QLabel *>(
          QStringLiteral("SidebarCloudHeader"))) {
    cloudHdr->setToolTip(
        QStringLiteral("Drive / Nextcloud / OneDrive: Anmelden im Browser, "
                       "danach BlopNotizen in Blop.\n"
                       "Andere Clouds: Web-Adresse im System-Browser."));
  }
  m_sidebarSegTags = m_libraryTagsPanel;
  m_sidebarSegNav->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  m_sidebarSegCloud->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  m_sidebarSegTags->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

  auto *column = new QWidget(mid);
  column->setObjectName(QStringLiteral("LibrarySidebarColumn"));
  auto *colLay = new QVBoxLayout(column);
  colLay->setContentsMargins(0, 0, 0, 0);
  colLay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));
  colLay->addWidget(m_sidebarSegNav, 0);
  colLay->addWidget(m_sidebarSegTags, 0);
  colLay->addWidget(m_sidebarSegCloud, 0);
  colLay->addStretch(1);
  midLay->addWidget(column, 1);
  m_sidebarMidSplitter = nullptr;
  refreshSidebarCloudSectionChrome();
#else
  midLay->addWidget(m_navSidebar);
  midLay->addStretch(1);
  // Tags — Drawboard-style collapsible section in the left nav.
  if (!m_libraryTagsPanel) {
    m_libraryTagsPanel = new LibraryTagsPanel(mid);
    m_libraryTagsPanel->setSidebarMode(true);
    m_libraryTagsPanel->setAccentColor(m_currentAccentColor);
    connect(m_libraryTagsPanel, &LibraryTagsPanel::filterChanged, this,
            [this](const QStringList &) { applyLibraryFilters(); });
    connect(m_libraryTagsPanel, &LibraryTagsPanel::catalogChanged, this,
            [this]() {
              applyLibraryFilters();
              rebuildPageSettingsTags();
            });
  }
  if (UiScale::isAndroidPhoneUi(this)) {
    m_libraryTagsPanel->hide();
  } else {
    midLay->insertWidget(midLay->count() - 1, m_libraryTagsPanel, 0);
  }
#endif
  updateSidebarBadges();
  midScroll->setWidget(mid);
  layout->addWidget(midScroll, 1);
#ifdef Q_OS_ANDROID
  QTimer::singleShot(0, mid, [mid]() {
    const int h = mid->sizeHint().height();
    if (h > 0)
      mid->setMinimumHeight(h);
  });
#endif

#ifndef Q_OS_ANDROID
  m_libraryExplorer = new LibraryExplorerTree(
      m_sidebarNavCard ? static_cast<QWidget *>(m_sidebarNavCard)
                       : (m_sidebarNavPanel ? m_sidebarNavPanel
                                            : m_sidebarContainer));
  m_libraryExplorer->setRootPath(m_rootPath);
  m_libraryExplorer->setAccentColor(m_currentAccentColor);
  m_libraryExplorer->hide();
  layout->addWidget(m_libraryExplorer, 1);
  connect(m_libraryExplorer, &LibraryExplorerTree::pathSelected, this,
          [this](const QString &path) {
            if (path.isEmpty())
              return;
            const QFileInfo fi(path);
            if (fi.isDir()) {
              navigateLibraryToPath(path);
              if (m_libraryDetail)
                m_libraryDetail->setPath(QString());
              return;
            }
            if (m_libraryDetail)
              m_libraryDetail->setPath(path);
          });
  connect(m_libraryExplorer, &LibraryExplorerTree::pathActivated, this,
          [this](const QString &path) {
            if (path.isEmpty())
              return;
            const QFileInfo fi(path);
            if (fi.isDir()) {
              navigateLibraryToPath(path);
              return;
            }
            openNotePath(path);
          });
  connect(m_libraryExplorer, &LibraryExplorerTree::newFolderRequested, this,
          &MainWindow::onCreateFolder);
  connect(m_libraryExplorer, &LibraryExplorerTree::newNoteInFolderRequested,
          this, [this](const QString &folder) {
            m_noteCreateDir = folder;
            onNewPage();
          });
  connect(m_libraryExplorer, &LibraryExplorerTree::contextMenuRequested, this,
          [this](const QString &path, const QPoint &globalPos) {
            if (path.isEmpty() || !m_fileModel)
              return;
            QModelIndex idx = m_fileModel->index(path);
            if (!idx.isValid()) {
              m_fileModel->setRootPath(m_fileModel->rootPath());
              idx = m_fileModel->index(path);
            }
            if (idx.isValid())
              showContextMenu(globalPos, idx, true);
          });
  connect(m_libraryExplorer, &LibraryExplorerTree::movePathsRequested, this,
          [this](const QStringList &sources, const QString &destDir) {
            moveLibraryPaths(sources, destDir);
          });
  applyLibrarySidebarMode();
#endif

#ifdef Q_OS_ANDROID
  // --- BOTTOM: quiet account + settings row (phone drawer only) ---
  QWidget *bottomBar = new QWidget(m_sidebarContainer);
  bottomBar->setObjectName("BottomBar");
  bottomBar->setStyleSheet("QWidget#BottomBar { border-top: none; background: transparent; }");
  bottomBar->setFixedHeight(70);

  QHBoxLayout *bottomLay = new QHBoxLayout(bottomBar);
  bottomLay->setContentsMargins(10, 8, 10, 8);
  bottomLay->setSpacing(8);

  QString username =
      QSettings("Blop", "BlopApp").value("username", "Gast").toString();
  QString initial = username.isEmpty() ? "G" : username.left(1).toUpper();

  m_lblSidebarAvatar = new QLabel(initial, bottomBar);
  m_lblSidebarAvatar->setFixedSize(30, 30);
  m_lblSidebarAvatar->setStyleSheet(BlopTheme::themed(
      "background: rgba(124,92,252,0.28);"
      "border-radius: 10px; color: white; font-weight: 700; font-size: 12px;"));
  m_lblSidebarAvatar->setAlignment(Qt::AlignCenter);
  bottomLay->addWidget(m_lblSidebarAvatar);

  QVBoxLayout *userCol = new QVBoxLayout();
  userCol->setSpacing(1);
  m_lblSidebarUser =
      new QLabel(username.isEmpty() ? "Gast" : username, bottomBar);
  m_lblSidebarUser->setStyleSheet(BlopTheme::themed(
      "font-size: 12px; font-weight: 600; color: #E0E0E0; "
      "background: transparent;"));
  m_lblSidebarUser->setMaximumWidth(118);
  m_lblSidebarUser->setWordWrap(false);
  userCol->addWidget(m_lblSidebarUser);

  m_btnSidebarSettings = new QPushButton("Einstellungen", bottomBar);
  m_btnSidebarSettings->setFocusPolicy(Qt::NoFocus);
  m_btnSidebarSettings->setCursor(Qt::PointingHandCursor);
  m_btnSidebarSettings->setStyleSheet(BlopTheme::themed(
      "QPushButton { background: transparent; color: rgba(180,188,215,0.70); border: none; "
      "font-size: 11px; padding: 0; text-align: left; } "
      "QPushButton:hover { color: #C4B5FF; }"));
  connect(m_btnSidebarSettings, &QPushButton::clicked, this,
          &MainWindow::onOpenSettings);
  userCol->addWidget(m_btnSidebarSettings);

  m_lblCloudSyncStatus = new QLabel(bottomBar);
  m_lblCloudSyncStatus->setObjectName(QStringLiteral("cloudSyncStatus"));
  m_lblCloudSyncStatus->setWordWrap(true);
  m_lblCloudSyncStatus->setMaximumWidth(118);
  m_lblCloudSyncStatus->setStyleSheet(BlopTheme::themed(
      QStringLiteral("font-size: 10px; font-weight: 500; color: rgba(180,188,215,0.62); "
                     "background: transparent;")));
  userCol->addWidget(m_lblCloudSyncStatus);

  bottomLay->addLayout(userCol);
  bottomLay->addStretch();

  layout->addWidget(bottomBar);
#endif

  m_sidebarContainer->setParent(this);
  {
    QRect r = sidebarPushContentRect();
    int h = r.height();
    if (h <= 0)
      h = qMax(100, height() - r.y());
    m_sidebarContainer->setGeometry(r.x(), r.y(), 0, h);
  }
  m_sidebarContainer->hide();

#ifdef Q_OS_ANDROID
  m_androidSidebarScrim = new QWidget(this);
  m_androidSidebarScrim->setObjectName(QStringLiteral("AndroidSidebarScrim"));
  m_androidSidebarScrim->setStyleSheet(
      QStringLiteral("background-color: rgba(0,0,0,0.45);"));
  m_androidSidebarScrim->hide();
  m_androidSidebarScrim->installEventFilter(this);
#endif
  refreshCloudSyncStatus();
}

#ifdef Q_OS_ANDROID
void MainWindow::updateAndroidSidebarScrimGeometry() {
  if (!m_androidSidebarScrim || !m_centralContainer)
    return;
  QRect hostRect = m_centralContainer->geometry();
  const int topInset = UiScale::safeTopPx(this);
  const int bottomInset = UiScale::safeBottomPx(this);
  // v3.18.7: scrim must also clear the full chrome (status-bar inset
  // + chip row), not just the inset — otherwise it dims the chrome
  // and intercepts touches that should hit the home button / chips.
  const int chromeH = (m_androidHeader && m_androidHeader->isVisible())
                          ? m_androidHeader->height()
                          : topInset;
  const int topOffset = qMax(chromeH, topInset);
  hostRect.adjust(0, topOffset, 0, -bottomInset);
  m_androidSidebarScrim->setGeometry(hostRect);
}
#endif

void MainWindow::setLibraryRootFromSource(const QModelIndex &sourceIndex) {
  if (!m_fileListView || !m_fileModel)
    return;
  if (!sourceIndex.isValid())
    return;
  // QFileSystemModel often reports rowCount==0 until the directory is fetched.
  if (m_fileModel->canFetchMore(sourceIndex))
    m_fileModel->fetchMore(sourceIndex);

  const QString path = m_fileModel->filePath(sourceIndex);
  const QFileInfo pathFi(path);
  // LibraryFilterProxy hides `.Papierkorb` as a tile, so mapFromSource is
  // invalid for it. Bind the view to the source model while browsing trash.
  const bool trashFolder =
      pathFi.fileName() == QLatin1String(".Papierkorb") ||
      pathFi.fileName().compare(QStringLiteral("Papierkorb"),
                                Qt::CaseInsensitive) == 0;
  if (trashFolder) {
    if (m_fileListView->model() != m_fileModel)
      m_fileListView->setModel(m_fileModel);
    m_fileListView->setRootIndex(sourceIndex);
  } else if (m_libraryProxy) {
    if (m_fileListView->model() != m_libraryProxy)
      m_fileListView->setModel(m_libraryProxy);
    QModelIndex proxyRoot = m_libraryProxy->mapFromSource(sourceIndex);
    if (!proxyRoot.isValid()) {
      // Proxy may lag one filter refresh behind; retry once.
      m_libraryProxy->invalidate();
      proxyRoot = m_libraryProxy->mapFromSource(sourceIndex);
    }
    if (proxyRoot.isValid()) {
      m_fileListView->setRootIndex(proxyRoot);
      if (m_libraryProxy->canFetchMore(proxyRoot))
        m_libraryProxy->fetchMore(proxyRoot);
    } else
      qWarning() << "setLibraryRootFromSource: invalid proxy root for" << path;
  } else {
    m_fileListView->setRootIndex(sourceIndex);
  }
  if (m_fileListView) {
    m_fileListView->show();
    m_fileListView->viewport()->update();
  }
  if (m_emptyStateHost)
    m_emptyStateHost->hide();
  // setModel() replaces the selection model — reconnect every time.
  wireLibrarySelectionModel();
}

void MainWindow::navigateLibraryToPath(const QString &path) {
  if (!m_fileModel || !m_fileListView || path.isEmpty())
    return;
  if (StoragePrefs::isNonFilesystemPath(path))
    return;
  const QFileInfo fi(path);
  if (!fi.isDir())
    return;
  // Opening a folder should always reveal its contents — Favorites/Recent/
  // Untagged filters would otherwise look like "navigation is broken".
  // Skip while Favorites flat-mode is active (navigate would also yank the
  // QStandardItemModel back onto the filesystem proxy).
  if (m_libraryCloudNotesMode)
    setLibraryCloudNotesMode(false);
  if (m_libraryFavoritesMode) {
    setLibraryFavoritesMode(false);
  }
  if (m_libraryOrgBar &&
      m_libraryOrgBar->smartView() != LibraryOrgBar::SmartView::All)
    m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
  const QString abs = fi.absoluteFilePath();
  m_pendingLibraryRootPath = abs;
  const QModelIndex fromSet = m_fileModel->setRootPath(abs);
  const QModelIndex idx =
      fromSet.isValid() ? fromSet : m_fileModel->index(abs);
  setLibraryRootFromSource(idx);
  updateOverviewBackButton();
  updateLibraryHeader();
  updateSidebarBadges();
  updateGrid();
}

void MainWindow::updateLibraryHeader() {
  if (!m_fileModel)
    return;
  if (m_libraryCloudNotesMode) {
    if (m_lblLibraryTitle) {
      QString title = m_cloudNotesDisplayName.isEmpty()
                          ? QStringLiteral("Cloud")
                          : m_cloudNotesDisplayName;
      if (!m_cloudNotesFolderNames.isEmpty())
        title = m_cloudNotesFolderNames.last();
      // Elide long Drive folder names so "+ Neue Notiz" keeps min-width 120.
      const QFontMetrics fm(m_lblLibraryTitle->font());
      m_lblLibraryTitle->setText(
          fm.elidedText(title, Qt::ElideRight, UiScale::dp(220)));
      m_lblLibraryTitle->setToolTip(title);
    }
    if (m_lblLibrarySubtitle) {
      const int n = m_cloudNotesModel ? m_cloudNotesModel->rowCount() : 0;
      if (m_cloudNotesFolderNames.isEmpty()) {
        m_lblLibrarySubtitle->setText(
            QStringLiteral("%1 · %2 Einträge")
                .arg(m_cloudNotesDisplayName.isEmpty()
                         ? QStringLiteral("Cloud")
                         : m_cloudNotesDisplayName)
                .arg(n));
      } else {
        m_lblLibrarySubtitle->setText(
            QStringLiteral("%1 · %2 · %3 Einträge")
                .arg(m_cloudNotesDisplayName)
                .arg(m_cloudNotesFolderNames.join(QStringLiteral(" / ")))
                .arg(n));
      }
    }
    if (m_btnEmptyTrash)
      m_btnEmptyTrash->setVisible(false);
    if (m_btnLibraryNewNote)
      m_btnLibraryNewNote->setVisible(true);
    return;
  }
  if (m_libraryFavoritesMode) {
    if (m_lblLibraryTitle)
      m_lblLibraryTitle->setText(QStringLiteral("Favoriten"));
    if (m_btnEmptyTrash)
      m_btnEmptyTrash->setVisible(false);
    if (m_btnLibraryNewNote)
      m_btnLibraryNewNote->setVisible(false);
    return;
  }
  QString folderPath = m_fileModel->rootPath();
  if (m_fileListView) {
    const QModelIndex viewRoot = m_fileListView->rootIndex();
    if (viewRoot.isValid()) {
      if (m_fileListView->model() == m_libraryProxy && m_libraryProxy) {
        const QModelIndex src = m_libraryProxy->mapToSource(viewRoot);
        if (src.isValid())
          folderPath = m_fileModel->filePath(src);
      } else if (m_fileListView->model() == m_fileModel) {
        folderPath = m_fileModel->filePath(viewRoot);
      }
    }
  }
  const QFileInfo fi(folderPath);
  const bool atRoot =
      QFileInfo(folderPath).canonicalFilePath() ==
          QFileInfo(m_rootPath).canonicalFilePath() ||
      folderPath == m_rootPath;
  const bool inTrash =
      fi.fileName() == QLatin1String(".Papierkorb") ||
      folderPath.contains(QStringLiteral("/.Papierkorb")) ||
      folderPath.contains(QStringLiteral("\\.Papierkorb"));
  if (m_lblLibraryTitle) {
    if (inTrash)
      m_lblLibraryTitle->setText(QStringLiteral("Papierkorb"));
    else
      m_lblLibraryTitle->setText(atRoot ? QStringLiteral("Notizen")
                                        : fi.fileName());
  }
  if (m_btnEmptyTrash)
    m_btnEmptyTrash->setVisible(inTrash);
  if (m_btnLibraryNewNote)
    m_btnLibraryNewNote->setVisible(!inTrash && !m_libraryFavoritesMode);
  if (m_lblLibrarySubtitle) {
    QDir dir(folderPath);
    const int count =
        dir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
                      QDir::Hidden)
            .count();
    if (inTrash) {
      m_lblLibrarySubtitle->setText(
          QStringLiteral("%1 gelöschte Einträge").arg(count));
    } else if (atRoot) {
      m_lblLibrarySubtitle->setText(
          QStringLiteral("Bibliothek · %1 Einträge · %2")
              .arg(count)
              .arg(StoragePrefs::modeLabel(StoragePrefs::mode())));
    } else {
      const QString rel = QDir(m_rootPath).relativeFilePath(folderPath);
      m_lblLibrarySubtitle->setText(
          QStringLiteral("%1 · %2 Einträge · %3")
              .arg(rel.isEmpty() ? folderPath : rel)
              .arg(count)
              .arg(StoragePrefs::modeLabel(StoragePrefs::mode())));
    }
  }
}

void MainWindow::refreshFavoritesModel() {
  if (!m_favoritesModel)
    m_favoritesModel = new QStandardItemModel(this);
  m_favoritesModel->clear();
  const QString needle =
      m_overviewSearchBar ? m_overviewSearchBar->text().trimmed() : QString();
  for (const QString &raw : LibraryOrgStore::favoritePaths()) {
    const QString path = QFileInfo(raw).absoluteFilePath();
    if (path.isEmpty() || !QFileInfo::exists(path))
      continue;
    const QFileInfo fi(path);
    if (!needle.isEmpty() &&
        !fi.fileName().contains(needle, Qt::CaseInsensitive))
      continue;
    auto *item = new QStandardItem(fi.fileName());
    item->setData(path, Qt::UserRole);
    item->setEditable(false);
    const bool isDir = fi.isDir();
    const QPixmap pm =
        NotePreviewIcon::pixmapForPath(path, isDir, UiScale::dp(96));
    if (!pm.isNull())
      item->setIcon(QIcon(pm));
    m_favoritesModel->appendRow(item);
  }
}

void MainWindow::setLibraryFavoritesMode(bool on) {
  if (m_libraryFavoritesMode == on &&
      (!on || (m_fileListView && m_fileListView->model() == m_favoritesModel)))
    return;
  if (on && m_libraryCloudNotesMode)
    setLibraryCloudNotesMode(false);
  m_libraryFavoritesMode = on;
  if (!m_fileListView)
    return;
  if (on) {
    refreshFavoritesModel();
    m_fileListView->setModel(m_favoritesModel);
    m_fileListView->setRootIndex(QModelIndex());
    wireLibrarySelectionModel();
    // Favorites is rail-driven — don't leave ORTE "Alle Notizen" blue.
    if (m_navSidebar)
      m_navSidebar->clearSelection();
  } else if (!m_libraryCloudNotesMode && m_libraryProxy) {
    m_fileListView->setModel(m_libraryProxy);
    wireLibrarySelectionModel();
    if (m_fileModel) {
      const QString restore = !m_pendingLibraryRootPath.isEmpty()
                                  ? m_pendingLibraryRootPath
                                  : m_rootPath;
      const QModelIndex idx = m_fileModel->index(restore);
      if (idx.isValid())
        setLibraryRootFromSource(idx);
    }
    // Reselect Alle Notizen under ORTE when leaving favorites.
    if (m_navSidebar) {
      for (int i = 0; i < m_navSidebar->count(); ++i) {
        QListWidgetItem *it = m_navSidebar->item(i);
        if (!it)
          continue;
        const QString t = it->text();
        if (t == QLatin1String("Alle Notizen") ||
            t == QLatin1String("Alle") || t == QLatin1String("Bibliothek") ||
            t == QLatin1String("Blop Notizen")) {
          m_navSidebar->setCurrentItem(it);
          break;
        }
      }
    }
  }
  updateLibraryHeader();
  updateSidebarBadges();
  updateGrid();
}

void MainWindow::refreshCloudNotesModel() {
  if (!m_cloudNotesModel)
    m_cloudNotesModel = new QStandardItemModel(this);
  m_cloudNotesModel->clear();
  if (m_cloudNotesProviderType.isEmpty())
    return;
  const QString needle =
      m_overviewSearchBar ? m_overviewSearchBar->text().trimmed() : QString();
  const QString cacheRoot =
      QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
          .filePath(QStringLiteral("cloud-cache/%1").arg(m_cloudNotesProviderType));
  QDir().mkpath(cacheRoot);
  const QVector<CloudRemoteItem> items = CloudLinkHub::instance().listNotes(
      m_cloudNotesProviderType, m_cloudNotesFolderId);
  // Folders first, then files (API order may already do this).
  QVector<CloudRemoteItem> folders;
  QVector<CloudRemoteItem> files;
  for (const CloudRemoteItem &it : items) {
    if (it.name.isEmpty())
      continue;
    if (!needle.isEmpty() &&
        !it.name.contains(needle, Qt::CaseInsensitive))
      continue;
    if (it.isFolder)
      folders.append(it);
    else
      files.append(it);
  }
  auto appendItem = [&](const CloudRemoteItem &it) {
    const QString localPath =
        it.isFolder ? QString()
                    : QDir(cacheRoot).filePath(
                          QString(it.id).replace(QLatin1Char('/'),
                                                 QLatin1Char('_')));
    auto *item = new QStandardItem(it.name);
    item->setData(localPath, Qt::UserRole);
    item->setData(it.id, Qt::UserRole + 12);
    item->setData(m_cloudNotesProviderType, Qt::UserRole + 13);
    item->setData(it.isFolder, Qt::UserRole + 14);
    item->setData(it.mimeType, Qt::UserRole + 15);
    if (it.modified.isValid())
      item->setData(it.modified.toMSecsSinceEpoch(), Qt::UserRole + 16);
    if (it.created.isValid())
      item->setData(it.created.toMSecsSinceEpoch(), Qt::UserRole + 17);
    if (it.sizeBytes >= 0)
      item->setData(it.sizeBytes, Qt::UserRole + 18);
    item->setEditable(false);
    // Prefer Blop note preview when already cached; otherwise Drive-style type.
    QPixmap pm;
    if (!it.isFolder && QFileInfo::exists(localPath) &&
        (localPath.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive) ||
         localPath.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive) ||
         localPath.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive))) {
      pm = NotePreviewIcon::pixmapForPath(localPath, false, UiScale::dp(96));
    }
    if (pm.isNull())
      pm = NotePreviewIcon::pixmapForCloud(it.name, it.mimeType, it.isFolder,
                                           UiScale::dp(96));
    if (!pm.isNull())
      item->setIcon(QIcon(pm));
    if (it.modified.isValid())
      item->setToolTip(it.name + QLatin1Char('\n') +
                       it.modified.toLocalTime().toString(
                           QStringLiteral("dd.MM.yyyy HH:mm")));
    else
      item->setToolTip(it.name);
    m_cloudNotesModel->appendRow(item);
  };
  for (const CloudRemoteItem &it : folders)
    appendItem(it);
  for (const CloudRemoteItem &it : files)
    appendItem(it);
}

void MainWindow::enterCloudFolder(const QString &folderId,
                                  const QString &folderName) {
  if (!m_libraryCloudNotesMode || folderId.isEmpty())
    return;
  m_cloudNotesFolderStack.append(m_cloudNotesFolderId);
  m_cloudNotesFolderNames.append(
      folderName.isEmpty() ? folderId : folderName);
  m_cloudNotesFolderId = folderId;
  flashLibraryStatus(QStringLiteral("Lade Ordner…"));
  refreshCloudNotesModel();
  updateLibraryHeader();
  updateOverviewBackButton();
  updateSidebarBadges();
  updateGrid();
}

void MainWindow::cloudNavigateUp() {
  if (!m_libraryCloudNotesMode)
    return;
  if (m_cloudNotesFolderStack.isEmpty())
    return;
  m_cloudNotesFolderId = m_cloudNotesFolderStack.takeLast();
  if (!m_cloudNotesFolderNames.isEmpty())
    m_cloudNotesFolderNames.removeLast();
  refreshCloudNotesModel();
  updateLibraryHeader();
  updateOverviewBackButton();
  updateSidebarBadges();
  updateGrid();
  if (m_libraryDetail)
    m_libraryDetail->clearSelection();
}

void MainWindow::syncCloudDetailFromIndex(const QModelIndex &index) {
  if (!m_libraryDetail)
    return;
  if (!m_libraryCloudNotesMode || !index.isValid()) {
    m_libraryDetail->clearSelection();
    return;
  }
  LibraryDetailPanel::CloudInfo info;
  info.remoteId = index.data(Qt::UserRole + 12).toString();
  info.name = index.data(Qt::DisplayRole).toString();
  info.mimeType = index.data(Qt::UserRole + 15).toString();
  info.isFolder = index.data(Qt::UserRole + 14).toBool();
  info.providerLabel = m_cloudNotesDisplayName;
  {
    const qint64 modMs = index.data(Qt::UserRole + 16).toLongLong();
    if (modMs > 0)
      info.modified = QDateTime::fromMSecsSinceEpoch(modMs);
    const qint64 creMs = index.data(Qt::UserRole + 17).toLongLong();
    if (creMs > 0)
      info.created = QDateTime::fromMSecsSinceEpoch(creMs);
    if (index.data(Qt::UserRole + 18).isValid())
      info.sizeBytes = index.data(Qt::UserRole + 18).toLongLong();
  }
  m_libraryDetail->setCloudItem(info);
}

void MainWindow::wireLibrarySelectionModel() {
#ifndef Q_OS_ANDROID
  if (!m_fileListView || !m_fileListView->selectionModel())
    return;
  // setModel() replaces the selection model — reconnect every time.
  // UniqueConnection cannot be used with lambdas.
  QItemSelectionModel *selection = m_fileListView->selectionModel();
  disconnect(selection, nullptr, this, nullptr);
  connect(selection, &QItemSelectionModel::currentChanged, this,
          [this](const QModelIndex &current, const QModelIndex &) {
            if (!m_libraryDetail || !m_fileListView)
              return;
            if (!current.isValid()) {
              m_libraryDetail->clearSelection();
              return;
            }
            if (m_libraryCloudNotesMode) {
              syncCloudDetailFromIndex(current);
              return;
            }
            if (m_libraryFavoritesMode) {
              m_libraryDetail->setPath(current.data(Qt::UserRole).toString());
              return;
            }
            QString path;
            if (m_fileListView->model() == m_fileModel && m_fileModel) {
              path = m_fileModel->filePath(current);
            } else if (m_libraryProxy && m_fileModel) {
              const QModelIndex src = m_libraryProxy->mapToSource(current);
              if (src.isValid())
                path = m_fileModel->filePath(src);
            }
            if (!path.isEmpty())
              m_libraryDetail->setPath(path);
            else
              m_libraryDetail->clearSelection();
          });
  connect(selection, &QItemSelectionModel::selectionChanged, this,
          [this](const QItemSelection &, const QItemSelection &) {
            if (!m_fileListView || !m_libraryDetail)
              return;
            updateLibraryBulkBar();
#ifndef Q_OS_ANDROID
            if (m_libraryListHeader && m_fileListView->model()) {
              const int total = m_fileListView->model()->rowCount();
              const int sel =
                  m_fileListView->selectionModel()->selectedIndexes().size();
              if (total <= 0 || sel <= 0)
                m_libraryListHeader->setMasterChecked(false);
              else if (sel >= total)
                m_libraryListHeader->setMasterChecked(true);
              else
                m_libraryListHeader->setMasterTristate(Qt::PartiallyChecked);
            }
#endif
          });
#endif
}

void MainWindow::openCloudLibraryItem(const QModelIndex &index) {
  if (!index.isValid())
    return;
  if (index.data(Qt::UserRole + 14).toBool()) {
    enterCloudFolder(index.data(Qt::UserRole + 12).toString(),
                     index.data(Qt::DisplayRole).toString());
    return;
  }
  const QString mime = index.data(Qt::UserRole + 15).toString();
  const QString remoteId = index.data(Qt::UserRole + 12).toString();
  // Google Workspace → im Browser bearbeiten.
  if (mime.startsWith(QLatin1String("application/vnd.google-apps.")) &&
      mime != QLatin1String("application/vnd.google-apps.folder") &&
      !remoteId.isEmpty()) {
    QDesktopServices::openUrl(
        QUrl(QStringLiteral("https://drive.google.com/open?id=%1")
                 .arg(remoteId)));
    return;
  }
  const QString path = ensureCloudNoteCached(index);
  if (path.isEmpty())
    return;
  const QString suf = QFileInfo(path).suffix().toLower();
  if (suf == QLatin1String("bnote") || suf == QLatin1String("blop") ||
      suf == QLatin1String("struct")) {
    openNotePath(path);
    return;
  }
  if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
    flashLibraryStatus(QStringLiteral("Kein Programm für diese Datei."));
}

void MainWindow::renameCloudLibraryItem(const QModelIndex &index) {
  if (!index.isValid() || m_cloudNotesProviderType.isEmpty())
    return;
  const QString remoteId = index.data(Qt::UserRole + 12).toString();
  const QString oldName = index.data(Qt::DisplayRole).toString();
  if (remoteId.isEmpty() || oldName.isEmpty())
    return;
  const QString neu = BlopDialogs::promptText(
      this, QStringLiteral("Umbenennen"), QStringLiteral("Neuer Name:"),
      oldName);
  if (neu.trimmed().isEmpty() || neu.trimmed() == oldName)
    return;
  flashLibraryStatus(QStringLiteral("Benenne um…"));
  if (!CloudLinkHub::instance().renameRemote(m_cloudNotesProviderType, remoteId,
                                             neu.trimmed())) {
    const QString err = CloudLinkHub::instance().lastError();
    flashLibraryStatus(err.isEmpty() ? QStringLiteral("Umbenennen fehlgeschlagen.")
                                     : err);
    return;
  }
  refreshCloudNotesModel();
  updateLibraryHeader();
  updateSidebarBadges();
  updateGrid();
  flashLibraryStatus(QStringLiteral("Umbenannt."));
  if (m_libraryDetail)
    m_libraryDetail->clearSelection();
}

void MainWindow::deleteCloudLibraryItems() {
  if (!m_libraryCloudNotesMode || !m_fileListView || !m_cloudNotesModel)
    return;
  QModelIndexList idxs;
  if (m_fileListView->selectionModel())
    idxs = m_fileListView->selectionModel()->selectedIndexes();
  if (idxs.isEmpty()) {
    const QModelIndex cur = m_fileListView->currentIndex();
    if (cur.isValid())
      idxs.append(cur);
  }
  if (idxs.isEmpty())
    return;
  QStringList names;
  QStringList ids;
  for (const QModelIndex &idx : idxs) {
    if (!idx.isValid())
      continue;
    const QString id = idx.data(Qt::UserRole + 12).toString();
    const QString name = idx.data(Qt::DisplayRole).toString();
    if (id.isEmpty() || ids.contains(id))
      continue;
    ids.append(id);
    names.append(name);
  }
  if (ids.isEmpty())
    return;
  const QString msg =
      ids.size() == 1
          ? QStringLiteral("„%1“ wirklich in der Cloud löschen?")
                .arg(names.first())
          : QStringLiteral("%1 Einträge wirklich in der Cloud löschen?")
                .arg(ids.size());
  if (!BlopDialogs::confirm(this, QStringLiteral("Löschen"), msg))
    return;
  int ok = 0;
  for (const QString &id : ids) {
    if (CloudLinkHub::instance().deleteRemote(m_cloudNotesProviderType, id))
      ++ok;
  }
  refreshCloudNotesModel();
  updateLibraryHeader();
  updateSidebarBadges();
  updateGrid();
  if (m_libraryDetail)
    m_libraryDetail->clearSelection();
  flashLibraryStatus(ok == ids.size()
                         ? QStringLiteral("%1 gelöscht").arg(ok)
                         : QStringLiteral("%1 von %2 gelöscht").arg(ok).arg(ids.size()));
}

void MainWindow::createCloudFolder() {
  if (!m_libraryCloudNotesMode || m_cloudNotesProviderType.isEmpty())
    return;
  const QString name = BlopDialogs::promptText(
      this, QStringLiteral("Neuer Ordner"), QStringLiteral("Name:"),
      QStringLiteral("Neuer Ordner"));
  if (name.trimmed().isEmpty())
    return;
  flashLibraryStatus(QStringLiteral("Erstelle Ordner…"));
  if (!CloudLinkHub::instance().createFolder(
          m_cloudNotesProviderType, m_cloudNotesFolderId, name.trimmed())) {
    const QString err = CloudLinkHub::instance().lastError();
    flashLibraryStatus(err.isEmpty() ? QStringLiteral("Ordner anlegen fehlgeschlagen.")
                                     : err);
    return;
  }
  refreshCloudNotesModel();
  updateLibraryHeader();
  updateSidebarBadges();
  updateGrid();
  flashLibraryStatus(QStringLiteral("Ordner erstellt."));
}

void MainWindow::showCloudContextMenu(const QPoint &globalPos,
                                      const QModelIndex &index) {
  QMenu menu(this);
  menu.setStyleSheet(blopWebMenuStyleSheet());
  if (index.isValid()) {
    const bool isFolder = index.data(Qt::UserRole + 14).toBool();
    menu.addAction(isFolder ? QStringLiteral("Öffnen")
                            : QStringLiteral("Öffnen / Bearbeiten"),
                   this, [this, index]() { openCloudLibraryItem(index); });
    menu.addAction(QStringLiteral("Umbenennen"), this,
                   [this, index]() { renameCloudLibraryItem(index); });
    menu.addAction(QStringLiteral("Löschen"), this,
                   [this, index]() {
                     if (m_fileListView && m_fileListView->selectionModel()) {
                       m_fileListView->setCurrentIndex(index);
                       m_fileListView->selectionModel()->select(
                           index, QItemSelectionModel::ClearAndSelect);
                     }
                     deleteCloudLibraryItems();
                   });
    menu.addSeparator();
  }
  menu.addAction(QStringLiteral("Neuer Ordner"), this,
                 [this]() { createCloudFolder(); });
  menu.addAction(QStringLiteral("Aktualisieren"), this, [this]() {
    flashLibraryStatus(QStringLiteral("Aktualisiere…"));
    refreshCloudNotesModel();
    updateLibraryHeader();
    updateSidebarBadges();
    updateGrid();
  });
  menu.exec(globalPos);
}

QString MainWindow::ensureCloudNoteCached(const QModelIndex &index) {
  if (!index.isValid())
    return {};
  if (index.data(Qt::UserRole + 14).toBool())
    return {}; // folder — use enterCloudFolder
  const QString localPath = index.data(Qt::UserRole).toString();
  const QString remoteId = index.data(Qt::UserRole + 12).toString();
  const QString type = index.data(Qt::UserRole + 13).toString();
  if (localPath.isEmpty() || remoteId.isEmpty() || type.isEmpty())
    return {};
  if (QFileInfo::exists(localPath) && QFileInfo(localPath).size() > 0)
    return localPath;
  flashLibraryStatus(QStringLiteral("Lade %1…")
                         .arg(QFileInfo(localPath).fileName()));
  if (!CloudLinkHub::instance().fetchNote(type, remoteId, localPath)) {
    const QString err = CloudLinkHub::instance().lastError();
    flashLibraryStatus(err.isEmpty() ? QStringLiteral("Download fehlgeschlagen.")
                                     : err);
    return {};
  }
  return localPath;
}

void MainWindow::setLibraryCloudNotesMode(bool on, const QString &providerType,
                                          const QString &displayName) {
  if (on) {
    if (providerType.isEmpty())
      return;
    if (m_libraryFavoritesMode)
      setLibraryFavoritesMode(false);
    m_cloudNotesProviderType = providerType;
    m_cloudNotesDisplayName =
        displayName.isEmpty()
            ? CloudStorageStore::displayNameForType(providerType)
            : displayName;
    m_cloudNotesFolderId.clear();
    m_cloudNotesFolderStack.clear();
    m_cloudNotesFolderNames.clear();
    m_libraryCloudNotesMode = true;
    if (!m_fileListView)
      return;
    flashLibraryStatus(QStringLiteral("Lade Dateien…"));
    refreshCloudNotesModel();
    m_fileListView->setModel(m_cloudNotesModel);
    m_fileListView->setRootIndex(QModelIndex());
    wireLibrarySelectionModel();
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    if (m_btnLibraryNewNote) {
      m_btnLibraryNewNote->setToolTip(
          QStringLiteral("Neuen Ordner in der Cloud anlegen"));
      m_btnLibraryNewNote->setText(QStringLiteral("+ Neue Notiz"));
      m_btnLibraryNewNote->setMinimumWidth(UiScale::dp(120));
    }
    // Mark matching INTEGRATIONEN provider as selected.
    if (m_sidebarCloudList) {
      m_sidebarCloudList->clearSelection();
      for (int i = 0; i < m_sidebarCloudList->count(); ++i) {
        QListWidgetItem *it = m_sidebarCloudList->item(i);
        if (!it)
          continue;
        if (it->data(Qt::UserRole + 13).toString() == providerType) {
          m_sidebarCloudList->setCurrentItem(it);
          break;
        }
      }
    }
    if (m_navSidebar)
      m_navSidebar->clearSelection();
    if (m_libraryDetail)
      m_libraryDetail->clearSelection();
  } else {
    if (!m_libraryCloudNotesMode)
      return;
    m_libraryCloudNotesMode = false;
    m_cloudNotesProviderType.clear();
    m_cloudNotesDisplayName.clear();
    m_cloudNotesFolderId.clear();
    m_cloudNotesFolderStack.clear();
    m_cloudNotesFolderNames.clear();
    if (m_btnLibraryNewNote)
      m_btnLibraryNewNote->setToolTip(QStringLiteral("Neue Notiz (Ctrl+N)"));
    if (m_sidebarCloudList)
      m_sidebarCloudList->clearSelection();
    if (m_libraryDetail)
      m_libraryDetail->clearSelection();
    if (!m_fileListView)
      return;
    if (!m_libraryFavoritesMode && m_libraryProxy) {
      m_fileListView->setModel(m_libraryProxy);
      wireLibrarySelectionModel();
      if (m_fileModel) {
        const QString restore = !m_pendingLibraryRootPath.isEmpty()
                                    ? m_pendingLibraryRootPath
                                    : m_rootPath;
        const QModelIndex idx = m_fileModel->index(restore);
        if (idx.isValid())
          setLibraryRootFromSource(idx);
      }
    }
  }
  updateLibraryHeader();
  updateOverviewBackButton();
  updateSidebarBadges();
  updateGrid();
  refreshSidebarCloudSectionChrome();
}

// Sidecar next to .Papierkorb (not inside it, so item counts stay correct):
// trash file name -> original absolute path.
static QString trashOriginsPath(const QString &trashDir) {
  return QDir(QFileInfo(trashDir).absolutePath())
      .filePath(QStringLiteral(".trash-origins.json"));
}

static QJsonObject readTrashOrigins(const QString &trashDir) {
  QFile f(trashOriginsPath(trashDir));
  if (!f.open(QIODevice::ReadOnly))
    return {};
  return QJsonDocument::fromJson(f.readAll()).object();
}

static void writeTrashOrigins(const QString &trashDir,
                              const QJsonObject &origins) {
  AtomicFile::write(trashOriginsPath(trashDir),
                    QJsonDocument(origins).toJson(QJsonDocument::Compact),
                    QStringLiteral("Papierkorb"));
}

QString MainWindow::movePathToTrash(const QString &absolutePath) {
  if (absolutePath.isEmpty())
    return {};
  const QFileInfo src(absolutePath);
  if (!src.exists())
    return {};
  const QString trashDir =
      QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb"));
  QDir().mkpath(trashDir);
  QString dest = QDir(trashDir).filePath(src.fileName());
  int n = 1;
  while (QFileInfo::exists(dest)) {
    const QString base = src.completeBaseName();
    const QString suf = src.suffix();
    dest = QDir(trashDir).filePath(
        suf.isEmpty() ? QStringLiteral("%1 (%2)").arg(base).arg(n++)
                      : QStringLiteral("%1 (%2).%3").arg(base).arg(n++).arg(suf));
  }
  if (!QFile::rename(absolutePath, dest))
    return {};
  // Keep tags / colour labels with the item while it sits in the trash and
  // remember where it came from so restore can put it back.
  LibraryTagStore::remapPath(absolutePath, dest);
  LibraryOrgStore::remapPath(absolutePath, dest);
  {
    QJsonObject origins = readTrashOrigins(trashDir);
    origins.insert(QFileInfo(dest).fileName(),
                   QFileInfo(absolutePath).absoluteFilePath());
    writeTrashOrigins(trashDir, origins);
  }
  LibraryOrgStore::setFavorite(absolutePath, false);
  LibraryOrgStore::setFavorite(dest, false);
  remapOrCloseEditorTabs(absolutePath, dest);
  // Nudge QFileSystemModel so trash / current folder refresh promptly.
  if (m_fileModel) {
    m_fileModel->setRootPath(m_fileModel->rootPath());
  }
  return dest;
}

bool MainWindow::isPathInLibraryTrash(const QString &absolutePath) const {
  if (absolutePath.isEmpty() || m_rootPath.isEmpty())
    return false;
  const QString trash = QDir::fromNativeSeparators(
      QFileInfo(QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb")))
          .absoluteFilePath());
  const QString abs =
      QDir::fromNativeSeparators(QFileInfo(absolutePath).absoluteFilePath());
  if (abs.isEmpty())
    return false;
  const QString prefix = trash + QLatin1Char('/');
  return QString::compare(abs, trash, Qt::CaseInsensitive) == 0 ||
         abs.startsWith(prefix, Qt::CaseInsensitive);
}

QString MainWindow::restorePathFromTrash(const QString &absolutePath) {
  if (!isPathInLibraryTrash(absolutePath))
    return {};
  const QFileInfo src(absolutePath);
  if (!src.exists())
    return {};
  // Restore to the original folder when it still exists, else library root.
  const QString trashDir =
      QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb"));
  QJsonObject origins = readTrashOrigins(trashDir);
  const QString origin = origins.value(src.fileName()).toString();
  QString targetDir = m_rootPath;
  QString targetName = src.fileName();
  if (!origin.isEmpty()) {
    const QString parentDir = QFileInfo(origin).absolutePath();
    if (QDir(parentDir).exists() && !isPathInLibraryTrash(parentDir))
      targetDir = parentDir;
    targetName = QFileInfo(origin).fileName();
  }
  const QFileInfo nameInfo(targetName);
  QString dest = QDir(targetDir).filePath(targetName);
  int n = 1;
  while (QFileInfo::exists(dest)) {
    const QString base = nameInfo.completeBaseName();
    const QString suf = nameInfo.suffix();
    dest = QDir(targetDir).filePath(
        suf.isEmpty() ? QStringLiteral("%1 (%2)").arg(base).arg(n++)
                      : QStringLiteral("%1 (%2).%3").arg(base).arg(n++).arg(suf));
  }
  if (!QFile::rename(absolutePath, dest))
    return {};
  LibraryTagStore::remapPath(absolutePath, dest);
  LibraryOrgStore::remapPath(absolutePath, dest);
  if (origins.contains(src.fileName())) {
    origins.remove(src.fileName());
    writeTrashOrigins(trashDir, origins);
  }
  LibraryOrgStore::setFavorite(absolutePath, false);
  remapOrCloseEditorTabs(absolutePath, dest);
  if (m_fileModel)
    m_fileModel->setRootPath(m_fileModel->rootPath());
  return dest;
}

bool MainWindow::isLibraryTrashView() const {
  if (m_libraryFavoritesMode || m_rootPath.isEmpty())
    return false;
  QString cur;
  if (m_fileListView && m_fileModel) {
    const QModelIndex viewRoot = m_fileListView->rootIndex();
    if (viewRoot.isValid()) {
      if (m_fileListView->model() == m_libraryProxy && m_libraryProxy) {
        const QModelIndex src = m_libraryProxy->mapToSource(viewRoot);
        if (src.isValid())
          cur = QFileInfo(m_fileModel->filePath(src)).absoluteFilePath();
      } else if (m_fileListView->model() == m_fileModel) {
        cur = QFileInfo(m_fileModel->filePath(viewRoot)).absoluteFilePath();
      }
    }
  }
  if (cur.isEmpty() && m_fileModel)
    cur = QFileInfo(m_fileModel->rootPath()).absoluteFilePath();
  if (cur.isEmpty() && !m_pendingLibraryRootPath.isEmpty())
    cur = QFileInfo(m_pendingLibraryRootPath).absoluteFilePath();
  return !cur.isEmpty() && isPathInLibraryTrash(cur);
}

QStringList MainWindow::selectedLibraryPaths() const {
  QStringList paths;
  if (!m_fileListView || !m_fileListView->selectionModel())
    return paths;
  const QModelIndexList idxs =
      m_fileListView->selectionModel()->selectedIndexes();
  QSet<QString> seen;
  for (const QModelIndex &idx : idxs) {
    if (!idx.isValid())
      continue;
    QString path;
    if (m_libraryCloudNotesMode || m_libraryFavoritesMode) {
      path = idx.data(Qt::UserRole).toString();
    } else if (m_fileListView->model() == m_fileModel && m_fileModel) {
      path = m_fileModel->filePath(idx);
    } else if (m_libraryProxy && m_fileModel) {
      const QModelIndex src = m_libraryProxy->mapToSource(idx);
      if (src.isValid())
        path = m_fileModel->filePath(src);
    }
    if (path.isEmpty() || seen.contains(path))
      continue;
    seen.insert(path);
    paths.append(path);
  }
  return paths;
}

void MainWindow::updateLibraryBulkBar() {
#ifndef Q_OS_ANDROID
  if (!m_libraryBulkBar)
    return;
  const QStringList paths = selectedLibraryPaths();
  const int n = paths.size();
  if (n < 2) {
    m_libraryBulkBar->hide();
    return;
  }
  if (m_lblLibraryBulkCount)
    m_lblLibraryBulkCount->setText(
        QStringLiteral("%1 ausgewählt").arg(n));
  if (m_btnLibraryBulkTag) {
    bool anyNote = false;
    for (const QString &p : paths) {
      if (!QFileInfo(p).isDir()) {
        anyNote = true;
        break;
      }
    }
    m_btnLibraryBulkTag->setEnabled(anyNote);
  }
  if (m_btnLibraryBulkMove)
    m_btnLibraryBulkMove->setEnabled(!isLibraryTrashView());
  m_libraryBulkBar->show();
#endif
}

void MainWindow::promptMoveSelectedLibraryItems() {
  const QStringList paths = selectedLibraryPaths();
  if (paths.isEmpty())
    return;
  const QString start =
      m_rootPath.isEmpty() ? QDir::homePath() : m_rootPath;
  const QString dest = QFileDialog::getExistingDirectory(
      this, QStringLiteral("Zielordner wählen"), start);
  if (dest.isEmpty())
    return;
  if (moveLibraryPaths(paths, dest)) {
    flashLibraryStatus(
        QStringLiteral("%1 verschoben").arg(paths.size()));
    updateLibraryBulkBar();
  }
}

void MainWindow::openSelectedLibraryItem() {
  if (m_libraryCloudNotesMode) {
    if (!m_fileListView)
      return;
    openCloudLibraryItem(m_fileListView->currentIndex());
    return;
  }
  const QStringList paths = selectedLibraryPaths();
  if (paths.isEmpty())
    return;
  const QString path = paths.first();
  const QFileInfo info(path);
  if (!info.exists())
    return;
  if (info.isDir()) {
    setLibraryFavoritesMode(false);
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    navigateLibraryToPath(path);
    return;
  }
  openNotePath(path);
}

void MainWindow::flashLibraryStatus(const QString &text) {
#ifndef Q_OS_ANDROID
  if (!m_lblLibraryStatusFlash)
    return;
  m_lblLibraryStatusFlash->setText(text);
  m_lblLibraryStatusFlash->show();
  QTimer::singleShot(3200, this, [this]() {
    if (m_lblLibraryStatusFlash)
      m_lblLibraryStatusFlash->hide();
  });
#else
  Q_UNUSED(text);
#endif
}

void MainWindow::syncLibraryShellCorners() {
#ifndef Q_OS_ANDROID
  if (!m_overviewContainer)
    return;
  const QString sidebar = BlopStyle::librarySidebar().name(QColor::HexRgb);
  const QString mainBg = BlopStyle::libraryMain().name(QColor::HexRgb);
  const int outer = UiScale::dp(BlopStyle::radiusLgDp());
  // Outer (window) corners only — shared pane edges stay sharp/flush.
  // Desk matches the pane behind each crescent so radii never read as a lift:
  // detail open → white desk under gray Detail; detail closed → sidebar desk
  // under white Main.
  const bool detailInRow = m_libraryDetail != nullptr;
  const bool detailOpen =
      detailInRow && m_libraryDetail->isVisible() &&
      !m_libraryDetail->isCollapsed();
  const QString desk = detailOpen ? mainBg : sidebar;
  // The detail pane owns the window's outer corner. A radius on the main
  // column left a dark crescent against the title bar.
  const int mainRight = detailInRow ? 0 : outer;
  QString shell = QStringLiteral(
      "QWidget#OverviewContainer { background-color: %1; }"
      "QWidget#LibraryBody { background-color: %1; }"
      "QWidget#LibraryMainColumn {"
      "  background-color: %2; border: none;"
      "  border-top-left-radius: 0px; border-bottom-left-radius: 0px;"
      "  border-top-right-radius: %3px; border-bottom-right-radius: %3px;"
      "}")
                      .arg(desk, mainBg)
                      .arg(mainRight);
  if (!m_libraryOverviewChromeQss.isEmpty())
    shell += m_libraryOverviewChromeQss;
  m_overviewContainer->setStyleSheet(shell);
#else
  ;
#endif
}

void MainWindow::deleteSelectedLibraryItems() {
  // Only when library overview is showing.
  if (!m_fileListView || !m_fileListView->isVisible())
    return;
  if (m_rightStack && m_rightStack->currentWidget() != m_overviewContainer)
    return;
  if (m_libraryCloudNotesMode) {
    deleteCloudLibraryItems();
    return;
  }

  const QStringList paths = selectedLibraryPaths();
  if (paths.isEmpty())
    return;

  const bool inTrash = isLibraryTrashView();
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const bool ask =
      st.value(QStringLiteral("ui/confirmDelete"), true).toBool();
  if (ask) {
    const QString title = inTrash ? QStringLiteral("Endgültig löschen")
                                  : QStringLiteral("In Papierkorb");
    const QString msg =
        inTrash
            ? QStringLiteral("%1 Einträge dauerhaft löschen?")
                  .arg(paths.size())
            : QStringLiteral("%1 Einträge in den Papierkorb verschieben?")
                  .arg(paths.size());
    const QString ok = inTrash ? QStringLiteral("Löschen")
                               : QStringLiteral("In Papierkorb");
    if (!BlopDialogs::confirm(this, title, msg, ok, QStringLiteral("Abbrechen")))
      return;
  }

  const int count = paths.size();
  for (const QString &path : paths) {
    if (path.isEmpty())
      continue;
    if (inTrash) {
      if (!QFileInfo(path).isDir())
        StoragePrefs::removeCloudMirrorIfNeeded(path);
      remapOrCloseEditorTabs(path, QString());
      if (m_fileModel) {
        const QModelIndex idx = m_fileModel->index(path);
        if (idx.isValid())
          m_fileModel->remove(idx);
        else if (QFileInfo(path).isDir())
          QDir(path).removeRecursively();
        else
          QFile::remove(path);
      }
    } else {
      if (!QFileInfo(path).isDir())
        StoragePrefs::removeCloudMirrorIfNeeded(path);
      const QString dest = movePathToTrash(path);
      if (dest.isEmpty()) {
        BlopDialogs::notify(
            this, QStringLiteral("Papierkorb"),
            QStringLiteral("„%1“ konnte nicht in den Papierkorb verschoben werden.")
                .arg(QFileInfo(path).fileName()));
      } else {
        remapOrCloseEditorTabs(path, dest);
      }
    }
  }

  if (m_libraryFavoritesMode)
    refreshFavoritesModel();
  updateSidebarBadges();
  applyLibraryFilters();
  updateLibraryHeader();
  if (m_fileListView) {
    m_fileListView->clearSelection();
    m_fileListView->viewport()->update();
  }
  updateLibraryBulkBar();
  if (!inTrash)
    flashLibraryStatus(
        QStringLiteral("%1 in Papierkorb · im Papierkorb: Ctrl+Z stellt wieder her")
            .arg(count));
  else
    flashLibraryStatus(QStringLiteral("%1 endgültig gelöscht").arg(count));
}

QStringList MainWindow::libraryContextTargetPaths(
    const QString &clickedPath) const {
  QStringList paths = selectedLibraryPaths();
  const QString clicked = QFileInfo(clickedPath).absoluteFilePath();
  if (!clicked.isEmpty()) {
    bool hit = false;
    for (const QString &p : paths) {
      if (QString::compare(QFileInfo(p).absoluteFilePath(), clicked,
                           Qt::CaseInsensitive) == 0) {
        hit = true;
        break;
      }
    }
    if (!hit)
      paths = QStringList{clickedPath};
  }
  if (paths.isEmpty() && !clickedPath.isEmpty())
    paths.append(clickedPath);
  return paths;
}

void MainWindow::restoreSelectedLibraryItems() {
  if (!m_fileListView || !m_fileListView->isVisible())
    return;
  if (m_rightStack && m_rightStack->currentWidget() != m_overviewContainer)
    return;
  if (!isLibraryTrashView())
    return;

  const QStringList paths = selectedLibraryPaths();
  if (paths.isEmpty())
    return;

  int ok = 0;
  for (const QString &path : paths) {
    if (!restorePathFromTrash(path).isEmpty())
      ++ok;
  }
  updateSidebarBadges();
  applyLibraryFilters();
  updateLibraryHeader();
  if (m_fileListView) {
    m_fileListView->clearSelection();
    m_fileListView->viewport()->update();
  }
  if (ok > 0)
    flashLibraryStatus(QStringLiteral("%1 wiederhergestellt").arg(ok));
}

void MainWindow::emptyLibraryTrash() {
  if (m_rootPath.isEmpty())
    return;
  const QString trash =
      QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb"));
  QDir trashDir(trash);
  if (!trashDir.exists())
    return;

  const QFileInfoList entries =
      trashDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
                             QDir::Hidden);
  if (entries.isEmpty())
    return;

  if (!BlopDialogs::confirm(
          this, QStringLiteral("Papierkorb leeren"),
          QStringLiteral("%1 Einträge endgültig löschen? Das kann nicht "
                         "rückgängig gemacht werden.")
              .arg(entries.size()),
          QStringLiteral("Leeren"), QStringLiteral("Abbrechen")))
    return;

  for (const QFileInfo &fi : entries) {
    const QString path = fi.absoluteFilePath();
    if (!fi.isDir())
      StoragePrefs::removeCloudMirrorIfNeeded(path);
    if (m_fileModel) {
      const QModelIndex idx = m_fileModel->index(path);
      if (idx.isValid())
        m_fileModel->remove(idx);
      else if (fi.isDir())
        QDir(path).removeRecursively();
      else
        QFile::remove(path);
    } else if (fi.isDir()) {
      QDir(path).removeRecursively();
    } else {
      QFile::remove(path);
    }
    LibraryOrgStore::setFavorite(path, false);
    remapOrCloseEditorTabs(path, QString());
  }
  writeTrashOrigins(trash, QJsonObject());

  updateSidebarBadges();
  applyLibraryFilters();
  updateLibraryHeader();
  if (m_fileListView) {
    m_fileListView->clearSelection();
    m_fileListView->viewport()->update();
  }
}

void MainWindow::applyLibraryFilters() {
  // LibraryFilterProxy lives in an anonymous namespace (no Q_OBJECT), so
  // qobject_cast is illegal — the pointer is always our typed instance.
  if (m_libraryCloudNotesMode) {
    refreshCloudNotesModel();
    updateSidebarBadges();
    updateLibraryHeader();
    return;
  }
  if (m_libraryFavoritesMode) {
    refreshFavoritesModel();
    updateSidebarBadges();
    updateLibraryHeader();
    return;
  }
  auto *proxy = static_cast<LibraryFilterProxy *>(m_libraryProxy);
  if (!proxy)
    return;
  const QString search =
      m_overviewSearchBar ? m_overviewSearchBar->text() : QString();
  const QStringList tags =
      m_libraryTagsPanel ? m_libraryTagsPanel->selectedTags() : QStringList();
  proxy->setSearchText(search);
  proxy->setRequiredTags(tags);
  if (m_libraryOrgBar) {
    proxy->setSmartView(
        static_cast<LibraryFilterProxy::SmartView>(m_libraryOrgBar->smartView()));
  }
  updateSidebarBadges();
  updateLibraryHeader();
}

QString MainWindow::currentEditorNotePath() const {
  if (!m_editorTabs)
    return {};
  QWidget *w = m_editorTabs->currentWidget();
  if (!w)
    return {};
  const QString prop = w->property("filePath").toString();
  if (!prop.isEmpty())
    return prop;
  if (auto *cv = w->findChild<CanvasView *>()) {
    const QString p = cv->property("filePath").toString();
    if (!p.isEmpty())
      return p;
  }
  return {};
}

void MainWindow::rebuildPageSettingsTags() {
  if (!m_tagsContainer || !m_tagsFlowLayout)
    return;

  while (QLayoutItem *child = m_tagsFlowLayout->takeAt(0)) {
    if (QWidget *w = child->widget())
      w->deleteLater();
    delete child;
  }

  const QString path = currentEditorNotePath();
  QStringList assigned = LibraryTagStore::tagsForPath(path);
  const QStringList catalog = LibraryTagStore::catalog();

  auto makeChip = [this](const QString &text, bool active) {
    auto *tag = new QPushButton(text, m_tagsContainer);
    tag->setCursor(Qt::PointingHandCursor);
    tag->setCheckable(true);
    tag->setChecked(active);
    const QString acc = BlopTheme::accentPrimary().name(QColor::HexRgb);
    tag->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background: %1;"
        "  border: 1px solid %2;"
        "  border-radius: %3px;"
        "  color: %4;"
        "  font-size: 11px;"
        "  font-weight: 600;"
        "  padding: 5px 12px;"
        "}"
        "QPushButton:checked {"
        "  background: %5;"
        "  border: 1px solid %6;"
        "  color: %6;"
        "}")
                           .arg(active ? BlopStyle::paperPrimaryLight().name(QColor::HexRgb)
                                       : BlopStyle::paperSurface().name(QColor::HexRgb),
                                active ? acc : BlopStyle::paperBorder().name(QColor::HexRgb),
                                QString::number(UiScale::dp(BlopStyle::radiusMdDp())),
                                BlopStyle::paperInk().name(QColor::HexRgb),
                                BlopStyle::paperPrimaryLight().name(QColor::HexRgb),
                                acc));
    connect(tag, &QPushButton::toggled, this, [this, text](bool on) {
      const QString notePath = currentEditorNotePath();
      if (notePath.isEmpty())
        return;
      QStringList tags = LibraryTagStore::tagsForPath(notePath);
      if (on) {
        bool exists = false;
        for (const QString &t : tags) {
          if (t.compare(text, Qt::CaseInsensitive) == 0) {
            exists = true;
            break;
          }
        }
        if (!exists)
          tags.append(text);
      } else {
        QStringList kept;
        for (const QString &t : tags) {
          if (t.compare(text, Qt::CaseInsensitive) != 0)
            kept.append(t);
        }
        tags = kept;
      }
      LibraryTagStore::setTagsForPath(notePath, tags);
      if (m_libraryTagsPanel)
        m_libraryTagsPanel->reload();
      applyLibraryFilters();
      // Keep in-memory note tags in sync when possible.
      if (m_editorTabs) {
        if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
          if (Note *n = editor->note())
            n->tags = tags;
        }
      }
    });
    m_tagsFlowLayout->addWidget(tag);
  };

  QStringList shown = catalog;
  for (const QString &t : assigned) {
    bool inCat = false;
    for (const QString &c : shown) {
      if (c.compare(t, Qt::CaseInsensitive) == 0) {
        inCat = true;
        break;
      }
    }
    if (!inCat)
      shown.append(t);
  }
  if (shown.isEmpty()) {
    auto *empty = new QLabel(QStringLiteral("Noch keine Tags — rechts in der Bibliothek anlegen."),
                             m_tagsContainer);
    empty->setStyleSheet(
        QStringLiteral("color: rgba(255,255,255,0.45); font-size: 11px;"));
    empty->setWordWrap(true);
    m_tagsFlowLayout->addWidget(empty);
    return;
  }
  for (const QString &t : shown) {
    bool active = false;
    for (const QString &a : assigned) {
      if (a.compare(t, Qt::CaseInsensitive) == 0) {
        active = true;
        break;
      }
    }
    makeChip(t, active);
  }
}

void MainWindow::refreshSidebarNotesList() {
#ifndef Q_OS_ANDROID
  if (!m_sidebarNotesList)
    return;
  m_sidebarNotesList->clear();
  QStringList paths = LibraryOrgStore::recentPaths(8);
  if (paths.isEmpty() && !m_rootPath.isEmpty()) {
    QDir dir(m_rootPath);
    const QFileInfoList files = dir.entryInfoList(
        QStringList{QStringLiteral("*.bnote"), QStringLiteral("*.blop"),
                    QStringLiteral("*.struct")},
        QDir::Files, QDir::Time);
    for (const QFileInfo &fi : files) {
      paths.append(fi.absoluteFilePath());
      if (paths.size() >= 8)
        break;
    }
  }
  for (const QString &path : paths) {
    const QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile())
      continue;
    const QString name = fi.fileName();
    const bool isNote =
        name.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive);
    if (!isNote)
      continue;
    const QString abs = fi.absoluteFilePath();
    if (abs.contains(QLatin1String("/.blop-embeds/")) ||
        abs.contains(QLatin1String("\\.blop-embeds\\")))
      continue;
    QString title = fi.completeBaseName();
    QString dateStr;
    const QDateTime dt = fi.lastModified();
    if (dt.isValid()) {
      const QDate d = dt.date();
      const QDate today = QDate::currentDate();
      if (d == today)
        dateStr = QStringLiteral("Heute, %1")
                      .arg(dt.toString(QStringLiteral("HH:mm")));
      else if (d == today.addDays(-1))
        dateStr = QStringLiteral("Gestern, %1")
                      .arg(dt.toString(QStringLiteral("HH:mm")));
      else
        dateStr = QLocale().toString(d, QStringLiteral("d. MMM"));
    }
    auto *item = new QListWidgetItem(m_sidebarNotesList);
    item->setData(Qt::UserRole, path);
    item->setData(Qt::UserRole + 1, dateStr);
    item->setText(title);
    item->setToolTip(path);
    item->setSizeHint(QSize(0, UiScale::dp(30)));
  }
  // Custom paint: title left, relative date right (K NOTIZEN rows).
  if (!m_sidebarNotesList->itemDelegate() ||
      !m_sidebarNotesList->property("kNotesDelegate").toBool()) {
    class NotesRowDelegate : public QStyledItemDelegate {
    public:
      using QStyledItemDelegate::QStyledItemDelegate;
      void paint(QPainter *p, const QStyleOptionViewItem &opt,
                 const QModelIndex &idx) const override {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        QRect r = opt.rect.adjusted(8, 1, -8, -1);
        if (opt.state & QStyle::State_Selected) {
          const QColor acc = BlopTheme::accentPrimary();
          p->setPen(QPen(acc, 1.0));
          QColor fill = acc;
          fill.setAlpha(36);
          p->setBrush(fill);
          p->drawRoundedRect(r, 6, 6);
        } else if (opt.state & QStyle::State_MouseOver) {
          p->setPen(Qt::NoPen);
          p->setBrush(QColor(255, 255, 255, 12));
          p->drawRoundedRect(r, 6, 6);
        }
        const QString title = idx.data(Qt::DisplayRole).toString();
        const QString date = idx.data(Qt::UserRole + 1).toString();
        QFont f = opt.font;
        f.setPointSize(qMax(10, f.pointSize()));
        p->setFont(f);
        p->setPen(QColor(0xD5, 0xD8, 0xE0));
        const int dateW = date.isEmpty()
                              ? 0
                              : p->fontMetrics().horizontalAdvance(date) + 4;
        QRect titleR = r.adjusted(6, 0, -dateW - 8, 0);
        p->drawText(titleR, Qt::AlignVCenter | Qt::AlignLeft,
                    p->fontMetrics().elidedText(title, Qt::ElideRight,
                                                titleR.width()));
        if (!date.isEmpty()) {
          p->setPen(QColor(0x8A, 0x90, 0xA0));
          QFont df = f;
          df.setPointSize(qMax(9, f.pointSize() - 1));
          p->setFont(df);
          p->drawText(r.adjusted(0, 0, -6, 0), Qt::AlignVCenter | Qt::AlignRight,
                      date);
        }
        p->restore();
      }
    };
    m_sidebarNotesList->setItemDelegate(new NotesRowDelegate(m_sidebarNotesList));
    m_sidebarNotesList->setProperty("kNotesDelegate", true);
  }
  BlopScroll::makeListFitContents(m_sidebarNotesList);
#endif
}

void MainWindow::refreshSidebarCloudList() {
#ifndef Q_OS_ANDROID
  if (!m_sidebarCloudList)
    return;
  m_sidebarCloudList->clear();
  const QVector<CloudStorageEntry> clouds = CloudStorageStore::load();
  for (const CloudStorageEntry &e : clouds) {
    const bool linked =
        e.webConnected || e.apiConnected ||
        (!e.path.isEmpty() && StoragePrefs::isUsableFilesystemDir(e.path));
    if (!linked)
      continue;
    auto *item = new QListWidgetItem(m_sidebarCloudList);
    item->setText(e.name.isEmpty() ? CloudStorageStore::displayNameForType(e.type)
                                   : e.name);
    const QString iconKey = CloudStorageStore::iconForType(e.type);
    item->setIcon(createModernIcon(iconKey, libraryNavTint(iconKey)));
    item->setData(Qt::UserRole + 11, iconKey);
    item->setData(Qt::UserRole + 5, QStringLiteral("clouds_item"));
    item->setData(Qt::UserRole + 12, e.id);
    item->setData(Qt::UserRole + 13, e.type);
    if (!e.path.isEmpty() && StoragePrefs::isUsableFilesystemDir(e.path))
      item->setData(Qt::UserRole + 10, e.path);
    {
      const bool apiType =
          e.type == QLatin1String("googledrive") ||
          e.type == QLatin1String("nextcloud") ||
          e.type == QLatin1String("onedrive");
      item->setToolTip(
          apiType ? QStringLiteral(
                        "Anmelden im Browser → BlopNotizen in Blop browsen.")
                  : (e.webConnected
                         ? QStringLiteral(
                               "Im System-Browser öffnen "
                               "(Cookies & Passwörter).")
                         : QStringLiteral(
                               "Anmeldung im System-Browser.")));
    }
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  }
  auto *addCloud = new QListWidgetItem(m_sidebarCloudList);
  addCloud->setText(QStringLiteral("+ Cloud verbinden"));
  addCloud->setIcon(
      createModernIcon(QStringLiteral("cloud"),
                       libraryNavTint(QStringLiteral("cloud"))));
  addCloud->setData(Qt::UserRole + 11, QStringLiteral("cloud"));
  addCloud->setData(Qt::UserRole + 5, QStringLiteral("clouds_add"));
  addCloud->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  BlopScroll::makeListFitContents(m_sidebarCloudList);
  // Re-select active Drive/provider after list rebuild.
  if (m_libraryCloudNotesMode && !m_cloudNotesProviderType.isEmpty()) {
    for (int i = 0; i < m_sidebarCloudList->count(); ++i) {
      QListWidgetItem *it = m_sidebarCloudList->item(i);
      if (it &&
          it->data(Qt::UserRole + 13).toString() == m_cloudNotesProviderType) {
        m_sidebarCloudList->setCurrentItem(it);
        break;
      }
    }
  }
#endif
}

void MainWindow::updateSidebarBadges() {
  const int rootCount = folderEntryCount(m_rootPath);
  QString rootCountStr = QString::number(rootCount);
  const QString trashPath =
      QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb"));
  int trashCount = 0;
  if (QDir(trashPath).exists()) {
    trashCount = QDir(trashPath)
                     .entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
                                QDir::Hidden)
                     .count();
  }
  for (int i = 0; i < m_navSidebar->count(); ++i) {
    QListWidgetItem *item = m_navSidebar->item(i);
    if (item->text() == QStringLiteral("Alle") ||
        item->text() == QStringLiteral("Alle Notizen") ||
        item->text() == QStringLiteral("Bibliothek") ||
        item->text() == QStringLiteral("Lokal (Gerät)") ||
        item->text() == QStringLiteral("Gerät") ||
        item->text() == QStringLiteral("Blop Notizen")) {
      item->setData(Qt::UserRole + 2, rootCountStr);
    } else if (item->text() == QStringLiteral("Wolke") ||
               item->text() == QStringLiteral("Cloud (Wolke)")) {
      const QString cloudPath = StoragePrefs::primaryLinkedCloudPath();
      if (!cloudPath.isEmpty()) {
        const int n = folderEntryCount(cloudPath);
        item->setData(Qt::UserRole + 2,
                      n > 0 ? QString::number(n) : QString());
        item->setData(Qt::UserRole + 10, cloudPath);
      }
    } else if (item->text() == QStringLiteral("Favoriten")) {
      item->setData(Qt::UserRole + 2,
                    QString::number(LibraryOrgStore::favoritePaths().size()));
    } else if (item->text() == QStringLiteral("Papierkorb")) {
      item->setData(Qt::UserRole + 2,
                    trashCount > 0 ? QString::number(trashCount) : QString());
    }
  }
  refreshSidebarNotesList();
#ifndef Q_OS_ANDROID
  // Keep ORDNER folder counts fresh after library changes.
  for (int i = 0; i < m_navSidebar->count(); ++i) {
    QListWidgetItem *item = m_navSidebar->item(i);
    if (!item || item->data(Qt::UserRole + 5).toString() !=
                     QLatin1String("ordner_item"))
      continue;
    const QString path = item->data(Qt::UserRole + 10).toString();
    if (path.isEmpty())
      continue;
    const int n = folderEntryCount(path);
    item->setData(Qt::UserRole + 2, n > 0 ? QString::number(n) : QString());
  }
#endif

  if (m_emptyStateHost && m_fileListView && m_fileModel) {
    int visible = 0;
    int total = 0;
    bool favoritesEmpty = false;
    bool cloudEmpty = false;
    if (m_libraryCloudNotesMode && m_cloudNotesModel) {
      visible = m_cloudNotesModel->rowCount();
      total = visible;
      cloudEmpty = true;
    } else if (m_libraryFavoritesMode && m_favoritesModel) {
      visible = m_favoritesModel->rowCount();
      total = LibraryOrgStore::favoritePaths().size();
      favoritesEmpty = true;
    } else {
      const QModelIndex viewRoot = m_fileListView->rootIndex();
      if (m_fileListView->model() == m_fileModel) {
        visible = m_fileModel->rowCount(viewRoot);
        total = visible;
      } else {
        visible = m_libraryProxy ? m_libraryProxy->rowCount(viewRoot)
                                 : m_fileModel->rowCount(viewRoot);
        QModelIndex sourceRoot = viewRoot;
        if (m_libraryProxy && viewRoot.isValid())
          sourceRoot = m_libraryProxy->mapToSource(viewRoot);
        else if (m_libraryProxy && !viewRoot.isValid())
          sourceRoot = m_fileModel->index(m_fileModel->rootPath());
        total = m_fileModel->rowCount(sourceRoot);
      }
    }
    if (visible == 0) {
      const bool searchActive =
          m_overviewSearchBar &&
          !m_overviewSearchBar->text().trimmed().isEmpty();
      const bool filtered =
          favoritesEmpty ? false
                         : (cloudEmpty ? searchActive : (total > 0));
      const bool trashEmpty =
          !favoritesEmpty && !cloudEmpty && !filtered && isLibraryTrashView();
      if (m_lblEmptyTitle) {
        m_lblEmptyTitle->setText(
            cloudEmpty
                ? (filtered ? QStringLiteral("Keine Treffer")
                            : QStringLiteral("Ordner ist leer"))
                : (favoritesEmpty
                       ? QStringLiteral("Keine Favoriten")
                       : (trashEmpty ? QStringLiteral("Papierkorb ist leer")
                                     : (filtered ? QStringLiteral("Keine Treffer")
                                                 : QStringLiteral(
                                                       "Noch keine Notizen")))));
      }
      if (m_lblEmptySubtitle) {
        m_lblEmptySubtitle->setText(
            cloudEmpty
                ? (filtered
                       ? QStringLiteral(
                             "Suche zurücksetzen, um alle Dateien zu sehen.")
                       : QStringLiteral(
                             "In diesem Cloud-Ordner liegen noch keine Dateien."))
                : (favoritesEmpty
                       ? QStringLiteral(
                             "Klicke auf das Stern-Symbol (☆) neben einer Notiz "
                             "oder über das Rechtsklick-Menü, um sie hier "
                             "anzuheften.")
                       : (trashEmpty
                              ? QStringLiteral(
                                    "Gelöschte Notizen erscheinen hier. Mit Entf "
                                    "verschiebst du Auswahl in den Papierkorb.")
                              : (filtered
                                     ? QStringLiteral(
                                           "Filter oder Suche zurücksetzen, um "
                                           "wieder alles zu sehen.")
                                     : QStringLiteral(
                                           "Lege deine erste Notiz an — oder "
                                           "ziehe Dateien hierher.")))));
      }
      if (m_lblEmptyIcon) {
        if (favoritesEmpty) {
          QPixmap pm(UiScale::dp(48), UiScale::dp(48));
          pm.fill(Qt::transparent);
          QPainter p(&pm);
          p.setRenderHint(QPainter::Antialiasing, true);
          const QColor ink(0xCB, 0xD5, 0xE1);
          p.setPen(Qt::NoPen);
          p.setBrush(ink);
          const QPointF c(UiScale::dp(24), UiScale::dp(24));
          QPolygonF star;
          for (int i = 0; i < 5; ++i) {
            const qreal a = -M_PI / 2 + i * 2 * M_PI / 5;
            star << QPointF(c.x() + qCos(a) * 16, c.y() + qSin(a) * 16);
            const qreal b = a + M_PI / 5;
            star << QPointF(c.x() + qCos(b) * 7, c.y() + qSin(b) * 7);
          }
          p.drawPolygon(star);
          m_lblEmptyIcon->setPixmap(pm);
          m_lblEmptyIcon->show();
        } else {
          m_lblEmptyIcon->hide();
        }
      }
      if (m_btnEmptyCta) {
        if (trashEmpty) {
          m_btnEmptyCta->setVisible(false);
        } else if (cloudEmpty && !filtered) {
          m_btnEmptyCta->setText(QStringLiteral("Zurück zu Alle"));
          m_btnEmptyCta->setVisible(true);
        } else {
          m_btnEmptyCta->setText(filtered ? QStringLiteral("Zurück zu Alle")
                                          : QStringLiteral("Notiz erstellen"));
          m_btnEmptyCta->setVisible(!favoritesEmpty || filtered);
        }
      }
      m_emptyStateHost->show();
      m_fileListView->hide();
    } else if (m_emptyStateHost->isVisible()) {
      m_emptyStateHost->hide();
      m_fileListView->show();
    }
  }
}

void MainWindow::onNavItemClicked(QListWidgetItem *item) {
  if (!item)
    return;
  bool isHeader = item->data(Qt::UserRole + 1).toBool();
  if (isHeader) {
#ifndef Q_OS_ANDROID
    // K: ORDNER header (and its "+") creates a folder. Header rows are
    // otherwise inert, so treat the whole row as the create affordance.
    if (item->text() == QStringLiteral("ORDNER")) {
      onCreateFolder();
      return;
    }
#endif
    return;
  }
  if (item->text() == QStringLiteral("Favoriten")) {
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::Favorites);
    setLibraryFavoritesMode(true);
    switchToApp(true);
    onBackToOverview();
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
  if (item->text() == QStringLiteral("Alle") ||
      item->text() == QStringLiteral("Alle Notizen") ||
      item->text() == QStringLiteral("Bibliothek")) {
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    if (m_libraryCloudNotesMode)
      setLibraryCloudNotesMode(false);
    setLibraryFavoritesMode(false);
    navigateLibraryToPath(m_rootPath);
    switchToApp(true);
    onBackToOverview();
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
  if (item->text() == QStringLiteral("Gerät") ||
      item->data(Qt::UserRole + 5).toString() == QLatin1String("smart_device")) {
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    setLibraryFavoritesMode(false);
    QString local = item->data(Qt::UserRole + 10).toString();
    if (local.isEmpty())
      local = StoragePrefs::ensureLocalLibraryRoot();
    if (local.isEmpty())
      local = m_rootPath;
    navigateLibraryToPath(local);
    switchToApp(true);
    onBackToOverview();
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
  if (item->text() == QStringLiteral("Wolke") ||
      item->data(Qt::UserRole + 5).toString() == QLatin1String("smart_cloud")) {
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    setLibraryFavoritesMode(false);
    QString cloud = item->data(Qt::UserRole + 10).toString();
    if (cloud.isEmpty())
      cloud = StoragePrefs::primaryLinkedCloudPath();
    if (cloud.isEmpty()) {
      const QVector<CloudStorageEntry> entries = CloudStorageStore::load();
      if (!entries.isEmpty())
        openCloudIntegration(entries.first());
      return;
    }
    navigateLibraryToPath(cloud);
    switchToApp(true);
    onBackToOverview();
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
  if (item->text() == QStringLiteral("Papierkorb")) {
    const QString trash = QDir(m_rootPath).filePath(QStringLiteral(".Papierkorb"));
    QDir().mkpath(trash);
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    setLibraryFavoritesMode(false);
    if (m_overviewSearchBar)
      m_overviewSearchBar->clear();
    navigateLibraryToPath(trash);
    // Force a second fetch so newly trashed files appear immediately.
    if (m_fileModel) {
      const QModelIndex trashIdx = m_fileModel->index(trash);
      if (trashIdx.isValid()) {
        if (m_fileModel->canFetchMore(trashIdx))
          m_fileModel->fetchMore(trashIdx);
        setLibraryRootFromSource(trashIdx);
      }
    }
    applyLibraryFilters();
    updateLibraryHeader();
    switchToApp(true);
    onBackToOverview();
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
  const QString cloudRole = item->data(Qt::UserRole + 5).toString();
  if (cloudRole == QLatin1String("clouds_add")) {
    const QString label = BlopDialogs::promptText(
        this, QStringLiteral("Eigene Cloud"),
        QStringLiteral("Anzeigename:"), QStringLiteral("Meine Cloud"));
    if (label.isEmpty())
      return;
    const QString url = BlopDialogs::promptText(
        this, QStringLiteral("Eigene Cloud"),
        QStringLiteral("Web-Adresse (https://cloud.example.com):"),
        QStringLiteral("https://"));
    if (url.trimmed().isEmpty())
      return;
    QVector<CloudStorageEntry> entries = CloudStorageStore::load();
    CloudStorageEntry e;
    e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    e.name = label;
    e.type = QStringLiteral("custom");
    e.webUrl = QUrl::fromUserInput(url.trimmed()).toString();
    entries.append(e);
    CloudStorageStore::save(entries);
    int insertAt = m_navSidebar->count();
    for (int i = 0; i < m_navSidebar->count(); ++i) {
      if (m_navSidebar->item(i)->data(Qt::UserRole + 5).toString() ==
          QLatin1String("clouds_add")) {
        insertAt = i;
        break;
      }
    }
    auto *navItem = new QListWidgetItem();
    navItem->setText(e.name);
    navItem->setIcon(createModernIcon(QStringLiteral("cloud"),
                                      BlopTheme::textSecondary()));
    navItem->setData(Qt::UserRole + 11, QStringLiteral("cloud"));
    navItem->setData(Qt::UserRole + 5, QStringLiteral("clouds_item"));
    navItem->setData(Qt::UserRole + 12, e.id);
    navItem->setData(Qt::UserRole + 13, e.type);
    navItem->setToolTip(e.webUrl);
    navItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    m_navSidebar->insertItem(insertAt, navItem);
    openCloudIntegration(e);
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }

  if (cloudRole == QLatin1String("clouds_item")) {
    const QString id = item->data(Qt::UserRole + 12).toString();
    QVector<CloudStorageEntry> entries = CloudStorageStore::load();
    CloudStorageEntry e;
    if (CloudStorageEntry *found = CloudStorageStore::findMutable(entries, id))
      e = *found;
    else {
      e.id = id;
      e.name = item->text();
      e.type = item->data(Qt::UserRole + 13).toString();
      e.path = item->data(Qt::UserRole + 10).toString();
    }
    openCloudIntegration(e);
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }

  QString path = item->data(Qt::UserRole + 10).toString();
  bool isExpandable = item->data(Qt::UserRole + 6).toBool();

  if (!path.isEmpty() && QFileInfo(path).isDir()) {
    const bool alreadyHere =
        QFileInfo(m_fileModel->rootPath()).canonicalFilePath() ==
        QFileInfo(path).canonicalFilePath();
    navigateLibraryToPath(path);
    if (isExpandable) {
      const bool expanded = item->data(Qt::UserRole + 3).toBool();
      if (!expanded || alreadyHere)
        toggleFolderContent(item);
    }
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }

  if (!path.isEmpty() && QFileInfo(path).isFile()) {
    onFileDoubleClicked(m_fileModel->index(path));
    return;
  }

  if (item->text() == QStringLiteral("Gerät")) {
    navigateLibraryToPath(m_rootPath);
#ifdef Q_OS_ANDROID
    onToggleSidebar();
#endif
    return;
  }
}

void MainWindow::toggleFolderContent(QListWidgetItem *parentItem) {
  bool isExpanded = parentItem->data(Qt::UserRole + 3).toBool();
  QString parentPath = parentItem->data(Qt::UserRole + 10).toString();
  if (parentPath.isEmpty()) {
    if (parentItem->text() == QStringLiteral("Blop Notizen") ||
        parentItem->text() == QStringLiteral("Alle") ||
        parentItem->text() == QStringLiteral("Bibliothek"))
      parentPath = m_rootPath;
    else
      return;
  }
  int currentDepth = parentItem->data(Qt::UserRole + 9).toInt();
  if (isExpanded) {
    int row = m_navSidebar->row(parentItem) + 1;
    while (row < m_navSidebar->count()) {
      QListWidgetItem *child = m_navSidebar->item(row);
      int childDepth = child->data(Qt::UserRole + 9).toInt();
      if (childDepth > currentDepth)
        delete m_navSidebar->takeItem(row);
      else
        break;
    }
    parentItem->setData(Qt::UserRole + 3, false);
  } else {
    QDir dir(parentPath);
    // K ORDNER tree lists folders only — notes live in the grid / NOTIZEN list.
    QFileInfoList list = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot,
                                           QDir::Name);
    int insertRow = m_navSidebar->row(parentItem) + 1;
    for (const QFileInfo &info : list) {
      if (info.fileName().startsWith(QLatin1Char('.')))
        continue;
      QListWidgetItem *child = new QListWidgetItem();
      child->setText(info.fileName());
      child->setData(Qt::UserRole + 10, info.absoluteFilePath());
      child->setData(Qt::UserRole + 9, currentDepth + 1);
      child->setData(Qt::UserRole + 8, parentItem->text());
      child->setData(Qt::UserRole + 5, QStringLiteral("ordner_item"));
      child->setIcon(createModernIcon("folder", libraryNavTint("folder")));
      child->setData(Qt::UserRole + 11, QStringLiteral("folder"));
      child->setData(Qt::UserRole + 6, true);
      child->setData(Qt::UserRole + 3, false);
      const int n = folderEntryCount(info.absoluteFilePath());
      if (n > 0)
        child->setData(Qt::UserRole + 2, QString::number(n));
      child->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
      m_navSidebar->insertItem(insertRow++, child);
    }
    parentItem->setData(Qt::UserRole + 3, true);
  }
}

int MainWindow::folderEntryCount(const QString &dirPath) const {
  QDir dir(dirPath);
  if (!dir.exists())
    return 0;
  int n = 0;
  const QFileInfoList entries =
      dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
  for (const QFileInfo &fi : entries) {
    if (fi.fileName().startsWith(QLatin1Char('.')))
      continue;
    if (fi.isDir()) {
      ++n;
      continue;
    }
    const QString name = fi.fileName();
    if (name.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive))
      ++n;
  }
  return n;
}

void MainWindow::rebuildOrdnerTree() {
#ifndef Q_OS_ANDROID
  if (!m_navSidebar)
    return;
  // Remove existing ORDNER children (between ORDNER header and NOTIZEN / tags).
  int ordnerHeaderRow = -1;
  for (int i = 0; i < m_navSidebar->count(); ++i) {
    QListWidgetItem *it = m_navSidebar->item(i);
    if (it && it->data(Qt::UserRole + 1).toBool() &&
        it->text() == QStringLiteral("ORDNER")) {
      ordnerHeaderRow = i;
      break;
    }
  }
  if (ordnerHeaderRow < 0)
    return;
  int row = ordnerHeaderRow + 1;
  while (row < m_navSidebar->count()) {
    QListWidgetItem *it = m_navSidebar->item(row);
    if (!it)
      break;
    if (it->data(Qt::UserRole + 1).toBool())
      break;
    if (it->data(Qt::UserRole + 5).toString() == QLatin1String("clouds_header") ||
        it->data(Qt::UserRole + 5).toString() == QLatin1String("clouds_item") ||
        it->data(Qt::UserRole + 5).toString() == QLatin1String("clouds_add"))
      break;
    // Stop before Favoriten/Bibliothek/Papierkorb if somehow reordered.
    if (it->text() == QStringLiteral("Favoriten") ||
        it->text() == QStringLiteral("Bibliothek") ||
        it->text() == QStringLiteral("Papierkorb"))
      break;
    if (it->data(Qt::UserRole + 5).toString() == QLatin1String("ordner_item") ||
        it->data(Qt::UserRole + 6).toBool() ||
        it->text() == QStringLiteral("Blop Notizen")) {
      delete m_navSidebar->takeItem(row);
      continue;
    }
    break;
  }

  if (m_rootPath.isEmpty())
    return;
  QDir root(m_rootPath);
  const QFileInfoList dirs =
      root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  int insertRow = ordnerHeaderRow + 1;
  for (const QFileInfo &info : dirs) {
    if (info.fileName().startsWith(QLatin1Char('.')))
      continue;
    auto *item = new QListWidgetItem();
    item->setText(info.fileName());
    item->setIcon(createModernIcon(QStringLiteral("folder"),
                                   libraryNavTint(QStringLiteral("folder"))));
    item->setData(Qt::UserRole + 11, QStringLiteral("folder"));
    item->setData(Qt::UserRole + 10, info.absoluteFilePath());
    item->setData(Qt::UserRole + 9, 0);
    item->setData(Qt::UserRole + 6, true);
    item->setData(Qt::UserRole + 3, false);
    item->setData(Qt::UserRole + 5, QStringLiteral("ordner_item"));
    item->setData(Qt::UserRole + 1, false);
    const int n = folderEntryCount(info.absoluteFilePath());
    if (n > 0)
      item->setData(Qt::UserRole + 2, QString::number(n));
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    m_navSidebar->insertItem(insertRow++, item);
  }
  // If the library is empty of visible folders, keep a quiet root folder row.
  bool anyVisible = false;
  for (const QFileInfo &info : dirs) {
    if (!info.fileName().startsWith(QLatin1Char('.'))) {
      anyVisible = true;
      break;
    }
  }
  if (!anyVisible) {
    auto *rootItem = new QListWidgetItem();
    rootItem->setText(QStringLiteral("Blop Notizen"));
    rootItem->setIcon(createModernIcon(QStringLiteral("folder"),
                                       libraryNavTint(QStringLiteral("folder"))));
    rootItem->setData(Qt::UserRole + 11, QStringLiteral("folder"));
    rootItem->setData(Qt::UserRole + 10, m_rootPath);
    rootItem->setData(Qt::UserRole + 9, 0);
    rootItem->setData(Qt::UserRole + 6, true);
    rootItem->setData(Qt::UserRole + 3, false);
    rootItem->setData(Qt::UserRole + 5, QStringLiteral("ordner_item"));
    rootItem->setData(Qt::UserRole + 2,
                      QString::number(folderEntryCount(m_rootPath)));
    rootItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    m_navSidebar->insertItem(insertRow, rootItem);
  }
#endif
}

QString MainWindow::noteWriteDirectory() const {
  QString root = StoragePrefs::noteWriteRoot(m_rootPath);
  if (!root.isEmpty())
    return root;
  // CloudOnly without a link — fall back to local so create never hard-fails,
  // but callers should prompt the user to link a provider.
  return m_rootPath;
}

void MainWindow::runStudyJavaScript(const QString &js) {
  if (js.isEmpty())
    return;
#ifdef Q_OS_ANDROID
  emit injectToken(js);
#else
#ifdef BLOP_HAS_WEBENGINE
  if (m_studyWebView && m_studyWebView->page())
    m_studyWebView->page()->runJavaScript(js);
#else
  Q_UNUSED(js);
#endif
#endif
}

void MainWindow::refreshCloudSyncStatus(const QString &flash) {
  if (!m_lblCloudSyncStatus)
    return;
  QString base;
  const auto mode = StoragePrefs::mode();
  const bool linked = StoragePrefs::hasCloudTarget();
  switch (mode) {
  case StoragePrefs::Mode::CloudOnly:
    base = linked ? QStringLiteral("Nur Cloud · verbunden")
                  : QStringLiteral("Cloud nicht verknüpft");
    break;
  case StoragePrefs::Mode::LocalAndCloud:
    base = linked ? QStringLiteral("Lokal + Cloud · Spiegel aktiv")
                  : QStringLiteral("Lokal + Cloud · Ordner fehlt");
    break;
  case StoragePrefs::Mode::LocalOnly:
  default:
    base = QStringLiteral("Nur lokal");
    break;
  }
  m_lblCloudSyncStatus->setText(flash.isEmpty() ? base : flash);
  m_lblCloudSyncStatus->setToolTip(
      StoragePrefs::modeHint(mode) +
      (linked ? QStringLiteral("\n%1").arg(StoragePrefs::primaryLinkedCloudPath())
              : QString()));
  if (!flash.isEmpty())
    QTimer::singleShot(2800, this, [this]() { refreshCloudSyncStatus(); });
}

void MainWindow::setLibraryBusy(bool busy, const QString &text) {
  if (!m_overviewContainer)
    return;
  if (!busy) {
    if (m_libraryBusyOverlay)
      m_libraryBusyOverlay->hide();
    return;
  }
  if (!m_libraryBusyOverlay) {
    m_libraryBusyOverlay = new QWidget(m_overviewContainer);
    m_libraryBusyOverlay->setObjectName(QStringLiteral("LibraryBusyOverlay"));
    m_libraryBusyOverlay->setStyleSheet(
        QStringLiteral("background-color: rgba(10, 8, 20, 0.62);"));
    auto *lay = new QVBoxLayout(m_libraryBusyOverlay);
    lay->setAlignment(Qt::AlignCenter);
    auto *lbl = new QLabel(m_libraryBusyOverlay);
    lbl->setObjectName(QStringLiteral("LibraryBusyLabel"));
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setStyleSheet(QStringLiteral(
        "color: #E0E0E0; font-size: 14px; font-weight: 600; background: transparent;"));
    lay->addWidget(lbl);
  }
  if (auto *lbl = m_libraryBusyOverlay->findChild<QLabel *>(
          QStringLiteral("LibraryBusyLabel")))
    lbl->setText(text.isEmpty() ? QStringLiteral("Notiz wird geladen…") : text);
  m_libraryBusyOverlay->setGeometry(m_overviewContainer->rect());
  m_libraryBusyOverlay->show();
  m_libraryBusyOverlay->raise();
}

void MainWindow::switchToStrukturChrome() {
  switchToApp(true);
  if (m_rightStack) {
    const int editorIdx = m_rightStack->indexOf(m_editorContainer);
#ifdef Q_OS_ANDROID
    m_rightStack->setCurrentIndex(editorIdx);
#else
    crossfadeStackTo(m_rightStack, editorIdx);
#endif
  }
  if (m_documentTabBar)
    m_documentTabBar->setNoteChromeMode(true);
  if (m_floatingTools)
    m_floatingTools->hide();
  if (m_radialFab)
    m_radialFab->hide();
  if (m_toolPropertiesPanel)
    m_toolPropertiesPanel->hide();
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->hide();
  if (m_noteToolbars)
    m_noteToolbars->setVisible(false);
#ifndef Q_OS_ANDROID
  if (m_pageBookmarkRail)
    m_pageBookmarkRail->hide();
  if (m_isSidebarOpen)
    animateSidebar(false);
  else if (m_sidebarNavPanel)
    m_sidebarNavPanel->setVisible(false);
#endif
  // Title bar / surfaces follow NoteChrome (= BlopTheme); no draw tools.
  applyNoteChromeTheme();
  updateSidebarState();
  syncStrukturBackPill();
}

void MainWindow::switchToEditorChrome() {
  switchToApp(true);
  if (m_rightStack) {
    const int editorIdx = m_rightStack->indexOf(m_editorContainer);
#ifdef Q_OS_ANDROID
    m_rightStack->setCurrentIndex(editorIdx);
#else
    crossfadeStackTo(m_rightStack, editorIdx);
#endif
  }
  if (m_documentTabBar)
    m_documentTabBar->setNoteChromeMode(true);
#ifndef Q_OS_ANDROID
  // Note open: keep only the icon rail as the L-leg — fold the library list.
  if (m_isSidebarOpen)
    animateSidebar(false);
  else if (m_sidebarNavPanel)
    m_sidebarNavPanel->setVisible(false);
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    tb->setStudioToolbarVariant(ModernToolbar::loadPersistedStudioVariant(),
                                false);
  }
#endif
  applyNoteChromeTheme();
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->hide();
  setActiveTool(m_activeToolType);
  updateSidebarState();
#ifndef Q_OS_ANDROID
  positionDrawboardToolbar();
  if (m_noteToolbars) {
    m_noteToolbars->applyStyle();
    positionNoteToolbars();
    syncNoteToolbarUndoState();
  }
#endif
  QTimer::singleShot(0, this, [this]() { fillAccessibleNames(this); });
#ifndef Q_OS_ANDROID
  // Studio J: A4 sheet centered on #F5F5F5 surround (not edge-to-edge bleed).
  if (auto *view = currentNoteView())
    QTimer::singleShot(0, view, [view]() {
      if (view)
        view->fitPage();
    });
  // Optional: start undocked (J float rail) for studio verification.
  if (qEnvironmentVariableIsSet("BLOP_STUDIO_FLOAT")) {
    if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
      QTimer::singleShot(50, this, [this, tb]() {
        if (!tb)
          return;
        tb->setDockMode(false);
        positionDrawboardToolbar();
      });
    }
  }
#endif
}

void MainWindow::openLoadedA4Note(const QString &path, const QString &fileName,
                                 Note note) {
  if (note.tags.isEmpty())
    note.tags = LibraryTagStore::tagsForPath(path);
  else
    LibraryTagStore::setTagsForPath(path, note.tags);
  NoteEditor *editor = new NoteEditor(this);
  editor->setProperty("filePath", path);
  Note *heapNote = new Note(std::move(note));
  editor->setNote(heapNote);
  if (editor->view()) {
    editor->view()->setPenOnlyMode(m_penOnlyMode);
    editor->view()->setProperty("viewStateKey", path);
    const int pendingPage = m_pendingOpenPageIndex;
    m_pendingOpenPageIndex = -1;
    QTimer::singleShot(0, editor->view(), [v = editor->view(), path, pendingPage]() {
      if (!v)
        return;
      v->restoreViewState(path);
#ifndef Q_OS_ANDROID
      if (!NoteChrome::isDark())
        v->fitPage();
#endif
      if (pendingPage >= 0)
        v->scrollToPage(pendingPage, false);
    });
  }
  editor->onSaveRequested = [this, path, editor](Note *n) {
    if (!n)
      return;
    LibraryTagStore::setTagsForPath(path, n->tags);
    // Edits in another note must not silently replace an unsaved pending one.
    if (pendingA4SaveValid() && m_pendingA4SaveNote != n &&
        m_pendingA4SavePath != path)
      flushPendingA4Save();
    m_pendingA4SaveNote = n;
    m_pendingA4SaveOwner = editor;
    m_pendingA4SavePath = path;
    const bool force = editor->property("forceSave").toBool();
    editor->setProperty("forceSave", false);
    if (force) {
      if (m_a4SaveDebounce)
        m_a4SaveDebounce->stop();
      Note copy = *n;
      const QString p = path;
      saveA4Async(copy, p);
    } else {
      QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      const int ms = st.value(QStringLiteral("ui/autoSaveMs"), 1500).toInt();
      if (ms < 0)
        return;
      if (ms == 0) {
        if (m_a4SaveDebounce)
          m_a4SaveDebounce->stop();
        Note copy = *n;
        const QString p = path;
        saveA4Async(copy, p);
      } else if (m_a4SaveDebounce) {
        m_a4SaveDebounce->start();
      }
    }
  };
  editor->onOpenNoteOptionsRequested = [this]() {
    if (!m_pageSettingsOverlay)
      return;
    if (!m_pageSettingsOverlay->isVisible())
      setPageSettingsOverlayVisible(true);
  };
  editor->onOpenPageManagerRequested = [this]() { onTogglePageManager(); };
  m_editorTabs->addTab(editor, fileName);
  m_editorTabs->setCurrentWidget(editor);
  addNoteTab(QFileInfo(fileName).baseName());
}

void MainWindow::runWhenStartupIdle(std::function<void()> fn) {
  if (!m_onboardingOpen) {
    fn();
    return;
  }
  QTimer::singleShot(400, this, [this, fn = std::move(fn)]() mutable {
    runWhenStartupIdle(std::move(fn));
  });
}

void MainWindow::showOnboardingWizard(bool force) {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  if (!force && st.value(QStringLiteral("ui/onboardingDone"), false).toBool())
    return;
  m_onboardingOpen = true;
  OnboardingWizard dlg(this);
  // Der Wizard ist ein eigenstaendiges rahmenloses Vollbild-Fenster (eigene
  // Fenster-Controls, Intro-Video, fitToHost). Ihn in eine BlopModal-Karte
  // einzubetten strippt genau diese Window-Flags und quetscht die Intro-
  // Sequenz in eine kleine Karte — darum hier bewusst exec() statt
  // BlopModal::execBlocking.
  dlg.exec();
  m_onboardingOpen = false;
  if (dlg.wasCompleted()) {
    // Finished without signing in -> continue as guest (Notes unlocked).
    const QString user = st.value(QStringLiteral("username")).toString();
    if (isPlaceholderStudyUser(user)) {
      st.setValue(QStringLiteral("auth/guestMode"), true);
      updateSidebarUser(QString());
    }
    applyStoragePrefsToLibrary();
  }
}

void MainWindow::applyStoragePrefsToLibrary() {
  // Notes may live under a different root after mode/folder change — flush and
  // close open tabs so we never keep editors bound to the previous tree.
  flushAllOpenEditors();
  if (m_editorTabs) {
    while (m_editorTabs->count() > 0)
      closeEditorTabAt(m_editorTabs->count() - 1);
  }

  StoragePrefs::ensureLocalLibraryRoot();
  m_rootPath = StoragePrefs::ensureLocalLibraryRoot();
  StrukturDocument::migrateLegacyRootEmbeds(m_rootPath);

  if (m_fileModel)
    m_fileModel->setRootPath(m_rootPath);

  setLibraryFavoritesMode(false);

  QString browseRoot = m_rootPath;
  const StoragePrefs::Mode mode = StoragePrefs::mode();
  if (mode == StoragePrefs::Mode::CloudOnly) {
    const QString cloud = StoragePrefs::noteWriteRoot(m_rootPath);
    if (!cloud.isEmpty())
      browseRoot = cloud;
  }

  if (m_fileListView && m_fileModel) {
    navigateLibraryToPath(browseRoot);
  } else {
    // Early boot / rare path: at least keep model root coherent.
    navigateLibraryToPath(m_rootPath);
  }

  refreshSidebarNotesList();
  updateSidebarBadges();
  updateLibraryHeader();
  refreshCloudSyncStatus();
  refreshSidebarCloudList();
  applyLibraryFilters();
}

void MainWindow::mirrorNoteIfNeeded(const QString &notePath) {
  // Mirroring (especially the API/HTTP path) spins a nested event loop. Queue
  // and serialize it so rapid saves coalesce and no mirror re-enters another.
  if (notePath.isEmpty())
    return;
  m_mirrorQueue.insert(notePath);
  if (m_mirrorBusy || m_mirrorScheduled)
    return;
  m_mirrorScheduled = true;
  QTimer::singleShot(400, this, [this]() {
    m_mirrorScheduled = false;
    m_mirrorBusy = true;
    while (!m_mirrorQueue.isEmpty()) {
      const QString p = *m_mirrorQueue.constBegin();
      m_mirrorQueue.remove(p);
      mirrorNoteNow(p);
    }
    m_mirrorBusy = false;
  });
}

void MainWindow::mirrorNoteNow(const QString &notePath) {
  const auto mode = StoragePrefs::mode();
  const bool api = CloudLinkHub::instance().primaryUsesApi();
  if (mode != StoragePrefs::Mode::LocalAndCloud &&
      !(mode == StoragePrefs::Mode::CloudOnly && api)) {
    refreshCloudSyncStatus();
    return;
  }
  if (!api && StoragePrefs::primaryLinkedCloudPath().isEmpty()) {
    refreshCloudSyncStatus();
    return;
  }
  const bool ok = StoragePrefs::mirrorNoteToCloudIfNeeded(notePath);
  const QString fail = CloudLinkHub::instance().lastError();
  refreshCloudSyncStatus(ok ? QStringLiteral("Notiz gespiegelt")
                            : (fail.isEmpty()
                                   ? QStringLiteral("Spiegeln fehlgeschlagen")
                                   : fail));
}

void MainWindow::onNewPage() {
  const QString createDir = m_noteCreateDir;
  m_noteCreateDir.clear();
  if (StoragePrefs::mode() == StoragePrefs::Mode::CloudOnly &&
      !StoragePrefs::hasCloudTarget()) {
    BlopDialogs::notify(
        this, QStringLiteral("Cloud-Speicher"),
        QStringLiteral(
            "Speicher-Modus ist „Nur Cloud“, aber kein Sync-Ordner ist "
            "verknüpft.\n\nÖffne Einstellungen → Speicher und verknüpfe "
            "Google Drive, Nextcloud oder einen anderen Ordner."));
    return;
  }
  auto createNote = [this, createDir](const QString &name, int format,
                                     const A4LayoutDialogResult &layoutResult,
                                     const QStringList &tags = QStringList()) {
    const QString writeRoot =
        (!createDir.isEmpty() && QFileInfo(createDir).isDir())
            ? QFileInfo(createDir).absoluteFilePath()
            : noteWriteDirectory();
    auto defaultPaper = []() -> QColor {
      QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      if (st.value(QStringLiteral("ui/defaultPageColor"),
                   QStringLiteral("light"))
              .toString() == QLatin1String("dark"))
        return QColor(0x16, 0x18, 0x1E);
      return QColor(252, 250, 245);
    };
    QString safeName = name;
    safeName.replace("/", "_").replace("\\", "_");
    const bool isInfinite = (format == 0);
    const bool isStruktur = (format == 2);

    if (isStruktur) {
      QString path = writeRoot + "/" + safeName + ".struct";
      int n = 1;
      while (QFileInfo::exists(path)) {
        path = writeRoot + "/" + safeName + " (" +
               QString::number(n++) + ").struct";
      }
      StrukturDocument doc = StrukturDocument::createEmpty(name);
      if (!StrukturDocument::save(doc, path)) {
        BlopDialogs::notify(
            this, QStringLiteral("Notiz erstellen"),
            QStringLiteral("Struktur-Dokument konnte nicht angelegt werden:\n%1")
                .arg(path));
        return;
      }
      mirrorNoteIfNeeded(path);
      if (!tags.isEmpty())
        LibraryTagStore::setTagsForPath(QFileInfo(path).absoluteFilePath(), tags);
      openNotePath(QFileInfo(path).absoluteFilePath());
      return;
    }

    if (isInfinite) {
      // Legacy unendliche Leinwand (.blop -> CanvasView)
      QString path = writeRoot + "/" + safeName + ".blop";
      {
        int n = 1;
        while (QFileInfo::exists(path))
          path = writeRoot + "/" + safeName + " (" +
                 QString::number(n++) + ").blop";
      }
      QFile file(path);
      if (!file.open(QIODevice::WriteOnly)) {
        BlopDialogs::notify(
            this, QStringLiteral("Notiz erstellen"),
            QStringLiteral("Datei konnte nicht angelegt werden:\n%1")
                .arg(path));
        return;
      }
      QDataStream out(&file);
      PageStyle style = PageStyle::Squared;
      switch (layoutResult.backgroundType) {
      case 0:
        style = PageStyle::Blank;
        break;
      case 1:
        style = PageStyle::Lined;
        break;
      case 3:
        style = PageStyle::Dotted;
        break;
      default:
        style = PageStyle::Squared;
        break;
      }
      const QColor paper = layoutResult.paperColor.isValid()
                               ? layoutResult.paperColor
                               : defaultPaper();
      out << (quint32)0xB10B0005;
      out << isInfinite;
      out << (qint32)style;
      out << (qint32)40;
      out << paper;
      out << (int)0;
      out << (qint32)0;
      file.close();
      mirrorNoteIfNeeded(path);
      if (!tags.isEmpty())
        LibraryTagStore::setTagsForPath(QFileInfo(path).absoluteFilePath(), tags);
      openNotePath(QFileInfo(path).absoluteFilePath());
      if (CanvasView *cv = getCurrentCanvas()) {
        cv->setPageColor(paper);
        cv->setPageStyle(style);
        cv->setGridSize(40);
      }
      return;
    }

    // Modernes A4-Notizheft (.bnote -> MultiPageNoteView)
    QString path = writeRoot + "/" + safeName + ".bnote";
    {
      // Never overwrite an existing note with the same name.
      int n = 1;
      while (QFileInfo::exists(path))
        path = writeRoot + "/" + safeName + " (" +
               QString::number(n++) + ").bnote";
    }
    Note note;
    note.id = QUuid::createUuid().toString();
    note.title = name;
    NotePage p;
    p.paperColor = layoutResult.paperColor.isValid() ? layoutResult.paperColor
                                                      : defaultPaper();
    p.backgroundType = qBound(0, layoutResult.backgroundType, 4);
    note.pages.append(p);
    if (!NoteManager::saveNote(note, path)) {
      BlopDialogs::notify(
          this, QStringLiteral("Notiz erstellen"),
          QStringLiteral("Notiz konnte nicht gespeichert werden:\n%1")
              .arg(path));
      return;
    }
    mirrorNoteIfNeeded(path);
    if (!tags.isEmpty())
      LibraryTagStore::setTagsForPath(QFileInfo(path).absoluteFilePath(), tags);
    openNotePath(QFileInfo(path).absoluteFilePath());
  };

  NewNoteDialog dlg(this);
  // Pick startet kompakt; Dialog wächst intern nach Formatwahl.
  BlopModal::Mode mode = BlopModal::Mode::Float;
  int preferredW = UiScale::dp(520);
  if (UiScale::isAndroidPhoneUi(this)) {
    mode = BlopModal::Mode::BottomSheet;
    preferredW = UiScale::androidScreenWidthPx(this);
  } else if (UiScale::isAndroidTablet(this)) {
    preferredW = qMax(UiScale::dp(520),
                      int(UiScale::androidScreenWidthPx(this) * 0.55));
  }
  if (BlopModal::execBlocking(this, &dlg, mode, preferredW) !=
      QDialog::Accepted)
    return;
  A4LayoutDialogResult layoutResult;
  layoutResult.accepted = true;
  layoutResult.backgroundType = dlg.backgroundType();
  {
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    const QColor fallback =
        st.value(QStringLiteral("ui/defaultPageColor"), QStringLiteral("light"))
                    .toString() == QLatin1String("dark")
            ? QColor(0x16, 0x18, 0x1E)
            : QColor(252, 250, 245);
    layoutResult.paperColor =
        dlg.paperColor().isValid() ? dlg.paperColor() : fallback;
  }
  createNote(dlg.getNoteName(), dlg.createFormat(), layoutResult,
             dlg.selectedTags());
}

void MainWindow::onCreateFolder() {
  if (m_libraryCloudNotesMode) {
    createCloudFolder();
    return;
  }
#ifdef Q_OS_ANDROID
  auto calcAndroidCardSize = [this](QWidget *host, int minW, int maxW, int minH,
                                    int maxH, qreal wRatio,
                                    qreal hRatio) -> QSize {
    const int hostW = host ? host->width() : width();
    const int hostH = host ? host->height() : height();
    const int w = qBound(UiScale::dp(minW),
                         int(qreal(qMax(1, hostW)) * wRatio), UiScale::dp(maxW));
    const int h = qBound(UiScale::dp(minH),
                         int(qreal(qMax(1, hostH)) * hRatio), UiScale::dp(maxH));
    return QSize(w, h);
  };

  auto *overlay = new QWidget(this);
  overlay->setAttribute(Qt::WA_DeleteOnClose, true);
  overlay->setObjectName(QStringLiteral("AndroidTransientOverlay"));
  overlay->setStyleSheet("background-color: rgba(0,0,0,150);");
  overlay->setGeometry(androidSafeOverlayRect(this));
  overlay->show();
  overlay->raise();

  auto *card = new QFrame(overlay);
  card->setStyleSheet(BlopTheme::themed(
      "QFrame { background-color: #1E1E1E; border: 1px solid #3A3A48; border-radius: 10px; }"
      "QLabel { color: #DDD; border: none; background: transparent; }"
      "QLineEdit { background: #252526; color: #E0E0E0; border: 1px solid #444; border-radius: 8px; padding: 8px; font-size: 14px; }"
      "QLineEdit:focus { border: 1px solid #7C5CFC; }"));
  const QSize folderCardSize =
      calcAndroidCardSize(overlay, 280, 440, 170, 240, 0.86, 0.34);
  card->setFixedSize(folderCardSize);
  card->move((overlay->width() - folderCardSize.width()) / 2,
             (overlay->height() - folderCardSize.height()) / 2);
  card->show();
  card->raise();

  auto *layout = new QVBoxLayout(card);
  layout->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()));
  layout->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));
  auto *title = new QLabel(QStringLiteral("Neuer Ordner"), card);
  title->setStyleSheet(BlopTheme::themed(
      "font-size: 16px; font-weight: bold; color: #E0E0E0;"));
  layout->addWidget(title);
  auto *edit = new QLineEdit(card);
  edit->setPlaceholderText(QStringLiteral("Neuer Ordner"));
  edit->setFocus();
  layout->addWidget(edit);
  auto *actions = new QHBoxLayout();
  actions->setSpacing(UiScale::dp(10));
  auto *btnCancel = new QPushButton(QStringLiteral("Abbrechen"), card);
  btnCancel->setMinimumHeight(UiScale::dp(48));
  btnCancel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  btnCancel->setStyleSheet(BlopTheme::themed(
      "QPushButton { background: #262237; color: #E0DBFF; border: 1px solid #3A3550; border-radius: 12px; font-weight: 700; font-size: 15px; padding: 10px 12px; }"
      "QPushButton:hover { background: #312C45; }"));
  auto *btnOk = new QPushButton(QStringLiteral("Erstellen"), card);
  btnOk->setMinimumHeight(UiScale::dp(48));
  btnOk->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  btnOk->setStyleSheet(BlopTheme::themed(
      "QPushButton { background: #7C5CFC; color: white; border: none; border-radius: 12px; padding: 10px 12px; font-weight: 700; font-size: 15px; }"
      "QPushButton:hover { background: #957AFF; }"));
  actions->addWidget(btnCancel);
  actions->addWidget(btnOk);
  layout->addLayout(actions);
  connect(btnCancel, &QPushButton::clicked, overlay, &QWidget::close);
  connect(btnOk, &QPushButton::clicked, this, [this, overlay, edit]() {
    const QString text = edit->text().trimmed();
    if (!text.isEmpty())
      m_fileModel->mkdir(m_fileModel->index(m_fileModel->rootPath()), text);
    if (overlay)
      overlay->close();
  });
  overlay->raise();
  card->raise();
  return;
#endif
  bool ok;
  QString text = BlopDialogs::promptText(this, QStringLiteral("Neuer Ordner"),
                                         QStringLiteral("Name:"),
                                         QStringLiteral("Neuer Ordner"));
  ok = !text.isEmpty();
  if (ok && !text.isEmpty()) {
    m_fileModel->mkdir(m_fileModel->index(m_fileModel->rootPath()), text);
#ifndef Q_OS_ANDROID
    rebuildOrdnerTree();
    updateSidebarBadges();
#endif
  }
}

QString MainWindow::duplicateLibraryItem(const QString &srcPath) {
  const QFileInfo info(srcPath);
  if (!info.exists() || isPathInLibraryTrash(srcPath))
    return {};
  const QString dir = info.absolutePath();
  const QString base = info.completeBaseName();
  const QString suf = info.suffix();
  const bool isDir = info.isDir();
  auto candidate = [&](int n) {
    QString name = n == 0 ? base + QStringLiteral(" Kopie")
                          : base + QStringLiteral(" Kopie %1").arg(n + 1);
    if (!isDir && !suf.isEmpty())
      name += QLatin1Char('.') + suf;
    return QDir(dir).filePath(name);
  };
  int n = 0;
  QString dst = candidate(0);
  while (QFileInfo::exists(dst))
    dst = candidate(++n);

  bool ok = false;
  if (isDir) {
    ok = copyRecursive(srcPath, dst);
  } else if (suf.compare(QLatin1String("bnote"), Qt::CaseInsensitive) == 0) {
    Note note;
    if (NoteManager::loadNote(srcPath, note)) {
      note.id = QUuid::createUuid().toString();
      if (!note.title.isEmpty())
        note.title += QStringLiteral(" Kopie");
      ok = NoteManager::saveNote(note, dst);
    }
  } else if (suf.compare(QLatin1String("struct"), Qt::CaseInsensitive) == 0) {
    StrukturDocument doc;
    if (StrukturDocument::load(srcPath, doc)) {
      doc.id = QUuid::createUuid().toString();
      if (!doc.title.isEmpty())
        doc.title += QStringLiteral(" Kopie");
      // Embedded notes are private to a document: give the copy its own.
      auto cloneEmbed = [&](StrukturEmbedBlock &e) {
        if (e.notePath.isEmpty())
          return;
        const QString abs = StrukturDocument::absoluteNotePath(srcPath, e.notePath);
        const QFileInfo ef(abs);
        if (!ef.exists())
          return;
        const QString embDir = QDir(dir).filePath(QStringLiteral(".blop-embeds"));
        QDir().mkpath(embDir);
        int k = 0;
        QString target;
        do {
          target = QDir(embDir).filePath(
              ef.completeBaseName() + QStringLiteral(" Kopie") +
              (k ? QStringLiteral(" %1").arg(k + 1) : QString()) +
              QStringLiteral(".") + ef.suffix());
          ++k;
        } while (QFileInfo::exists(target));
        if (QFile::copy(abs, target))
          e.notePath = StrukturDocument::storeNotePath(dst, target);
      };
      for (StrukturBlock &b : doc.blocks) {
        cloneEmbed(b.embed);
        for (StrukturEmbedBlock &c : b.columns)
          cloneEmbed(c);
        for (StrukturGridItem &gi : b.items)
          cloneEmbed(gi.embed);
      }
      ok = StrukturDocument::save(doc, dst);
    }
  } else {
    ok = QFile::copy(srcPath, dst);
  }
  if (!ok) {
    BlopDialogs::notify(this, QStringLiteral("Duplizieren"),
                        QStringLiteral("„%1“ konnte nicht dupliziert werden.")
                            .arg(info.fileName()));
    return {};
  }
  LibraryTagStore::setTagsForPath(QFileInfo(dst).absoluteFilePath(),
                                  LibraryTagStore::tagsForPath(srcPath));
  mirrorNoteIfNeeded(dst);
  if (m_fileModel)
    m_fileModel->setRootPath(m_fileModel->rootPath());
  updateSidebarBadges();
  applyLibraryFilters();
  updateLibraryHeader();
  return dst;
}

void MainWindow::performCopy(const QModelIndex &index) {
  QString srcPath = m_fileModel->filePath(index);
  QFileInfo info(srcPath);
  QString newName = info.baseName() + " Copy";
  if (!info.suffix().isEmpty())
    newName += "." + info.suffix();
  QString dstPath = info.dir().filePath(newName);
  int i = 1;
  while (QFile::exists(dstPath)) {
    newName = info.baseName() + QString(" Copy %1").arg(i++);
    if (!info.suffix().isEmpty())
      newName += "." + info.suffix();
    dstPath = info.dir().filePath(newName);
  }
  if (info.isDir()) {
    copyRecursive(srcPath, dstPath);
  } else {
    QFile::copy(srcPath, dstPath);
  }
}

bool MainWindow::copyRecursive(const QString &src, const QString &dst) {
  QDir dir(src);
  if (!dir.exists())
    return false;
  QDir().mkpath(dst);
  for (const QString &entry :
       dir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
    QString srcItem = src + "/" + entry;
    QString dstItem = dst + "/" + entry;
    if (QFileInfo(srcItem).isDir()) {
      if (!copyRecursive(srcItem, dstItem))
        return false;
    } else {
      if (!QFile::copy(srcItem, dstItem))
        return false;
    }
  }
  return true;
}

void MainWindow::onNavigateUp() {
  if (m_libraryCloudNotesMode) {
    cloudNavigateUp();
    return;
  }
  if (!m_fileListView || !m_fileModel)
    return;
  QModelIndex current = m_fileListView->rootIndex();
  if (!current.isValid())
    return;
  QModelIndex parent = current.parent();
  QString parentPath = m_rootPath;
  if (m_libraryProxy) {
    const QModelIndex src = m_libraryProxy->mapToSource(
        parent.isValid() ? parent : current);
    if (src.isValid()) {
      if (parent.isValid())
        parentPath = m_fileModel->filePath(src);
      else
        parentPath = QFileInfo(m_fileModel->filePath(src)).absolutePath();
    }
  }
  // Never climb above the Blop library root via the overview back button.
  const QString rootCanon = QFileInfo(m_rootPath).canonicalFilePath();
  const QString parentCanon = QFileInfo(parentPath).canonicalFilePath();
  if (parentCanon.isEmpty() ||
      (!rootCanon.isEmpty() && !parentCanon.startsWith(rootCanon)))
    parentPath = m_rootPath;
  navigateLibraryToPath(parentPath);
}

void MainWindow::updateOverviewBackButton() {
  if (!btnBackOverview)
    return;
  if (m_libraryCloudNotesMode) {
    btnBackOverview->setVisible(!m_cloudNotesFolderStack.isEmpty());
    updateLibraryHeader();
    return;
  }
  // Trash is a top-level smart view — no orphan "<" above the title.
  if (isLibraryTrashView() || m_libraryFavoritesMode) {
    btnBackOverview->setVisible(false);
    updateLibraryHeader();
    return;
  }
  if (!m_fileListView || !m_fileModel)
    return;
  QString folderPath = m_fileModel->rootPath();
  if (m_libraryProxy) {
    const QModelIndex proxyRoot = m_fileListView->rootIndex();
    if (proxyRoot.isValid()) {
      const QModelIndex src = m_libraryProxy->mapToSource(proxyRoot);
      if (src.isValid())
        folderPath = m_fileModel->filePath(src);
    }
  }
  const QString cur = QFileInfo(folderPath).canonicalFilePath();
  const QString root = QFileInfo(m_rootPath).canonicalFilePath();
  const bool canGoUp = !cur.isEmpty() && !root.isEmpty() && cur != root;
  btnBackOverview->setVisible(canGoUp);
  updateLibraryHeader();
}

void MainWindow::setupRightSidebar() {
  m_pageSettingsOverlay = new QWidget(m_editorCenterWidget);
  m_pageSettingsOverlay->setObjectName(QStringLiteral("PageSettingsOverlay"));
  m_pageSettingsOverlay->setAttribute(Qt::WA_StyledBackground, true);
  m_pageSettingsOverlay->setStyleSheet(
      QStringLiteral("QWidget#PageSettingsOverlay { background-color: %1; }")
          .arg(BlopTheme::scrimColor().name(QColor::HexArgb)));
  m_pageSettingsOverlay->hide();
  m_pageSettingsOverlay->installEventFilter(this);

  auto *outerLay = new QVBoxLayout(m_pageSettingsOverlay);
  outerLay->setContentsMargins(24, 32, 24, 32);
  outerLay->setSpacing(0);
  outerLay->addStretch(1);
  auto *midRow = new QHBoxLayout();
  midRow->addStretch(1);

  m_pageSettingsCard = new QWidget(m_pageSettingsOverlay);
  m_pageSettingsCard->setObjectName(QStringLiteral("PageSettingsCard"));
  m_pageSettingsCard->setProperty("blopOwnsBackground", true);
  m_pageSettingsCard->setProperty("blopForcePaper", true);
  m_pageSettingsCard->setMinimumWidth(UiScale::dp(520));
  m_pageSettingsCard->setMinimumHeight(UiScale::dp(420));
  const int radLg = UiScale::dp(BlopStyle::radiusLgDp());
  m_pageSettingsCard->setStyleSheet(
      QStringLiteral("QWidget#PageSettingsCard { background: %1; border: 1px solid %2; "
                     "border-radius: %3px; }")
          .arg(BlopStyle::paperSurface().name(QColor::HexRgb),
               BlopStyle::paperBorder().name(QColor::HexRgb),
               QString::number(radLg)));

  QVBoxLayout *mainLayout = new QVBoxLayout(m_pageSettingsCard);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->setSpacing(0);

  // =========================================================================
  // HEADER — white Light surface
  // =========================================================================
  QWidget *headerWidget = new QWidget(m_pageSettingsCard);
  headerWidget->setObjectName(QStringLiteral("PageSettingsHeader"));
  headerWidget->setAttribute(Qt::WA_StyledBackground, true);
  headerWidget->setFixedHeight(UiScale::dp(52));
  QHBoxLayout *header = new QHBoxLayout(headerWidget);
  header->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()), 0,
                              UiScale::dp(BlopStyle::controlGapDp()), 0);
  QLabel *sidebarTitle = new QLabel(QStringLiteral("Seite & Notiz"), headerWidget);
  sidebarTitle->setObjectName(QStringLiteral("PageSettingsTitle"));
  sidebarTitle->setStyleSheet(
      QStringLiteral("color: %1; font-size: 16px; font-weight: 700;"
                     "background: transparent; border: none;")
          .arg(BlopStyle::paperInk().name(QColor::HexRgb)));
  header->addWidget(sidebarTitle);
  header->addStretch();
  ModernButton *closeBtn = new ModernButton(headerWidget);
  closeBtn->setObjectName(QStringLiteral("PageSettingsClose"));
  closeBtn->setIcon(createModernIcon("close", BlopStyle::paperInkMuted()));
  closeBtn->setFixedSize(UiScale::dp(BlopStyle::touchTargetMinDp()),
                         UiScale::dp(BlopStyle::touchTargetMinDp()));
  closeBtn->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  connect(closeBtn, &QAbstractButton::clicked, this, [this]() {
    setPageSettingsOverlayVisible(false);
  });
  header->addWidget(closeBtn);
  mainLayout->addWidget(headerWidget);

  m_lblActiveNote = new QLabel("", m_pageSettingsCard);
  m_lblActiveNote->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; font-weight: 600;"
      "padding: 4px 20px 10px 20px; background: transparent;")
                                     .arg(BlopStyle::paperInkMuted().name(
                                         QColor::HexRgb)));
  m_lblActiveNote->setWordWrap(true);
  mainLayout->addWidget(m_lblActiveNote);

  // =========================================================================
  // BODY — left tab nav + right content stack (~85%/900px modal)
  // =========================================================================
  auto *body = new QWidget(m_pageSettingsCard);
  body->setObjectName(QStringLiteral("PageSettingsBody"));
  auto *bodyLay = new QHBoxLayout(body);
  bodyLay->setContentsMargins(0, 0, 0, 0);
  bodyLay->setSpacing(0);

  auto *navRail = new QWidget(body);
  navRail->setObjectName(QStringLiteral("PageSettingsNav"));
  navRail->setFixedWidth(UiScale::dp(130));
  navRail->setAttribute(Qt::WA_StyledBackground, true);
  auto *navLay = new QVBoxLayout(navRail);
  navLay->setContentsMargins(UiScale::dp(8), UiScale::dp(8), UiScale::dp(8),
                             UiScale::dp(16));
  navLay->setSpacing(UiScale::dp(4));

  auto makeNav = [navRail](const QString &text) {
    auto *b = new QPushButton(text, navRail);
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setAutoDefault(false);
    b->setStyleSheet(BlopStyle::paperSideNavQss());
    return b;
  };
  m_pageSettingsNavOptions = makeNav(QStringLiteral("Optionen"));
  m_pageSettingsNavTools = makeNav(QStringLiteral("Werkzeuge"));
  m_pageSettingsNavTags = makeNav(QStringLiteral("Tags"));
  m_pageSettingsNavOptions->setChecked(true);
  auto *navGroup = new QButtonGroup(this);
  navGroup->setExclusive(true);
  navGroup->addButton(m_pageSettingsNavOptions, 0);
  navGroup->addButton(m_pageSettingsNavTools, 1);
  navGroup->addButton(m_pageSettingsNavTags, 2);
  navLay->addWidget(m_pageSettingsNavOptions);
  navLay->addWidget(m_pageSettingsNavTools);
  navLay->addWidget(m_pageSettingsNavTags);
  navLay->addStretch(1);
  bodyLay->addWidget(navRail);

  auto *contentCol = new QWidget(body);
  contentCol->setObjectName(QStringLiteral("PageSettingsContent"));
  auto *contentLay = new QVBoxLayout(contentCol);
  contentLay->setContentsMargins(0, 0, 0, 0);
  contentLay->setSpacing(0);

  auto *settingsStack = new QStackedWidget(contentCol);
  m_pageSettingsTabs = settingsStack;
  contentLay->addWidget(settingsStack, 1);
  bodyLay->addWidget(contentCol, 1);
  mainLayout->addWidget(body, 1);

  connect(navGroup, &QButtonGroup::idClicked, this, [this](int id) {
    if (m_pageSettingsTabs)
      m_pageSettingsTabs->setCurrentIndex(id);
  });

  // -------------------------------------------------------------------------
  // PAGE 0: OPTIONEN
  // -------------------------------------------------------------------------
  QWidget *tabOptions = new QWidget();
  m_pageSettingsTabOptions = tabOptions;
  QVBoxLayout *optLayoutMain = new QVBoxLayout(tabOptions);
  optLayoutMain->setContentsMargins(0, 0, 0, 0);

  QScrollArea *optScroll = new QScrollArea(tabOptions);
  optScroll->setWidgetResizable(true);
  optScroll->setFrameShape(QFrame::NoFrame);
  optScroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");
  OverlayScrollIndicator::install(optScroll);

  QWidget *optContent = new QWidget();
  optContent->setStyleSheet("background: transparent;");
  QVBoxLayout *optLayout = new QVBoxLayout(optContent);
  optLayout->setContentsMargins(UiScale::dp(24), UiScale::dp(20),
                                UiScale::dp(24), UiScale::dp(20));
  optLayout->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  auto sectionLabel = [&](const QString &text, QWidget *sectionParent) -> QLabel * {
    QLabel *lbl = new QLabel(text, sectionParent);
    lbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 10px; font-weight: 700;"
        "letter-spacing: 0.5px; background: transparent;")
                           .arg(BlopStyle::paperInkMuted().name(QColor::HexRgb)));
    return lbl;
  };

  // --- Seiten-Optionen ---
  optLayout->addWidget(sectionLabel(QStringLiteral("SEITE"), optContent));

  // Format is fixed at creation — show read-only status instead of dead toggles.
  auto *formatHint = new QLabel(optContent);
  formatHint->setObjectName(QStringLiteral("pageSettingsFormatHint"));
  formatHint->setWordWrap(true);
  formatHint->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  formatHint->setMinimumWidth(0);
  formatHint->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; font-weight: 400;"
      "background: transparent; padding: 2px 0 6px 0;")
                                .arg(BlopStyle::paperInkMuted().name(
                                    QColor::HexRgb)));
  optLayout->addWidget(formatHint);
  m_btnFormatInfinite = new QPushButton(QStringLiteral("Unendlich"), optContent);
  m_btnFormatInfinite->setCheckable(true);
  m_btnFormatInfinite->setEnabled(false);
  m_btnFormatInfinite->hide();
  m_btnFormatA4 = new QPushButton(QStringLiteral("DIN A4"), optContent);
  m_btnFormatA4->setCheckable(true);
  m_btnFormatA4->setEnabled(false);
  m_btnFormatA4->hide();
  QButtonGroup *grp = new QButtonGroup(this);
  grp->addButton(m_btnFormatInfinite);
  grp->addButton(m_btnFormatA4);
  grp->setExclusive(true);

  QLabel *lblLayout = new QLabel(QStringLiteral("Layout:"), optContent);
  lblLayout->setObjectName(QStringLiteral("pageSettingsLayoutLabel"));
  lblLayout->hide(); // section SEITE is enough; chips speak for themselves
  optLayout->addWidget(lblLayout);
  m_btnStyleBlank = new QPushButton(QStringLiteral("Leer"));
  m_btnStyleLined = new QPushButton(QStringLiteral("Liniert"));
  m_btnStyleSquared = new QPushButton(QStringLiteral("Kariert"));
  m_btnStyleDotted = new QPushButton(QStringLiteral("Punktiert"));
  m_btnStyleBlank->setCheckable(true);
  m_btnStyleLined->setCheckable(true);
  m_btnStyleSquared->setCheckable(true);
  m_btnStyleDotted->setCheckable(true);
  m_btnStyleBlank->setCursor(Qt::PointingHandCursor);
  m_btnStyleLined->setCursor(Qt::PointingHandCursor);
  m_btnStyleSquared->setCursor(Qt::PointingHandCursor);
  m_btnStyleDotted->setCursor(Qt::PointingHandCursor);
  m_btnStyleBlank->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnStyleLined->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnStyleSquared->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnStyleDotted->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  // Final colors come from refreshPageSettingsTheme() (NoteChrome).
  m_grpPageStyle = new QButtonGroup(this);
  m_grpPageStyle->addButton(m_btnStyleBlank, (int)PageStyle::Blank);
  m_grpPageStyle->addButton(m_btnStyleLined, (int)PageStyle::Lined);
  m_grpPageStyle->addButton(m_btnStyleSquared, (int)PageStyle::Squared);
  m_grpPageStyle->addButton(m_btnStyleDotted, (int)PageStyle::Dotted);
  m_grpPageStyle->setExclusive(true);
  connect(m_grpPageStyle,
          &QButtonGroup::buttonToggled,
          this, &MainWindow::onPageStyleButtonToggled);
  QWidget *styleBtnsContainer = new QWidget(optContent);
  styleBtnsContainer->setObjectName(QStringLiteral("pageSettingsStyleRow"));
  QHBoxLayout *styleBtnsLayout = new QHBoxLayout(styleBtnsContainer);
  styleBtnsLayout->setContentsMargins(0, 0, 0, 0);
  styleBtnsLayout->setSpacing(UiScale::dp(8));
  styleBtnsLayout->addWidget(m_btnStyleBlank);
  styleBtnsLayout->addWidget(m_btnStyleLined);
  styleBtnsLayout->addWidget(m_btnStyleSquared);
  styleBtnsLayout->addWidget(m_btnStyleDotted);
  optLayout->addWidget(styleBtnsContainer);

#ifndef Q_OS_ANDROID
  // --- Seitenleisten-Layout (hide / move) ---
  optLayout->addWidget(
      sectionLabel(QStringLiteral("SEITENLEISTE"), optContent));
  auto *cbLeftRail = new QCheckBox(
      QStringLiteral("Linke Werkzeugleiste anzeigen"), optContent);
  cbLeftRail->setObjectName(QStringLiteral("pageSettingsLeftRailVisible"));
  cbLeftRail->setChecked(m_noteLeftRailPrefVisible);
  cbLeftRail->setStyleSheet(
      QStringLiteral("QCheckBox { color: %1; background: transparent; "
                     "spacing: 8px; font-size: 12px; min-height: %2px; }"
                     "QCheckBox::indicator { width: 16px; height: 16px; }")
          .arg(BlopStyle::paperInk().name(QColor::HexRgb),
               QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 8))));
  connect(cbLeftRail, &QCheckBox::toggled, this, [this](bool on) {
    m_noteLeftRailPrefVisible = on;
    persistPageChromePrefs();
    applyPageChromePrefs();
  });
  optLayout->addWidget(cbLeftRail);

  auto *cbPages = new QCheckBox(
      QStringLiteral("Seiten-Reiter anzeigen"), optContent);
  cbPages->setObjectName(QStringLiteral("pageSettingsPagesVisible"));
  cbPages->setChecked(m_pageBookmarkRailPref);
  connect(cbPages, &QCheckBox::toggled, this, [this](bool on) {
    if (m_pageBookmarkRail) {
      setPageBookmarkRailPref(on);
      return;
    }
    if (!m_pageThumbnailSidebar)
      return;
    if (on) {
      m_pageThumbnailSidebar->setCollapsed(false);
      m_pageThumbnailSidebar->show();
      m_pageThumbnailSidebar->rebuild();
      if (m_noteLeftRail)
        m_noteLeftRail->setPagesExpanded(true);
    } else {
      m_pageThumbnailSidebar->setCollapsed(true);
      m_pageThumbnailSidebar->hide();
      if (m_noteLeftRail)
        m_noteLeftRail->setPagesExpanded(false);
    }
    positionNoteChrome();
  });
  optLayout->addWidget(cbPages);

  auto *lblEdge = new QLabel(QStringLiteral("Position:"), optContent);
  lblEdge->setObjectName(QStringLiteral("pageSettingsRailEdgeLabel"));
  lblEdge->setStyleSheet(
      QStringLiteral("color: %1; font-size: 11px; background: transparent;")
          .arg(BlopStyle::paperInkMuted().name(QColor::HexRgb)));
  optLayout->addWidget(lblEdge);
  auto *edgeRow = new QWidget(optContent);
  auto *edgeLay = new QHBoxLayout(edgeRow);
  edgeLay->setContentsMargins(0, 0, 0, 0);
  edgeLay->setSpacing(12);
  auto *rLeft = new QRadioButton(QStringLiteral("Links"), edgeRow);
  auto *rRight = new QRadioButton(QStringLiteral("Rechts"), edgeRow);
  const QString radioCss = QStringLiteral(
      "QRadioButton { color: %1; background: transparent; "
      "font-size: 12px; spacing: 6px; min-height: %2px; }")
      .arg(BlopStyle::paperInk().name(QColor::HexRgb),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 8)));
  rLeft->setStyleSheet(radioCss);
  rRight->setStyleSheet(radioCss);
  rLeft->setChecked(!m_pageRailOnRight);
  rRight->setChecked(m_pageRailOnRight);
  auto *edgeGroup = new QButtonGroup(edgeRow);
  edgeGroup->addButton(rLeft, 0);
  edgeGroup->addButton(rRight, 1);
  connect(edgeGroup, &QButtonGroup::idClicked, this, [this](int id) {
    m_pageRailOnRight = (id == 1);
    persistPageChromePrefs();
    positionNoteChrome();
  });
  edgeLay->addWidget(rLeft);
  edgeLay->addWidget(rRight);
  edgeLay->addStretch();
  optLayout->addWidget(edgeRow);
#endif

  QLabel *lblGrid = new QLabel(QStringLiteral("Rasterabstand (px):"), optContent);
  lblGrid->setObjectName(QStringLiteral("pageSettingsGridLabel"));
  optLayout->addWidget(lblGrid);
  m_sliderGridSpacing = new QSlider(Qt::Horizontal);
  m_sliderGridSpacing->setObjectName(QStringLiteral("pageSettingsGridSlider"));
  m_sliderGridSpacing->setRange(10, 80);
  m_sliderGridSpacing->setValue(40);
  // Styled in refreshPageSettingsTheme().
  connect(m_sliderGridSpacing, &QSlider::valueChanged, this,
          &MainWindow::onPageGridSpacingSliderChanged);
  optLayout->addWidget(m_sliderGridSpacing);

  QLabel *lblPageColor = new QLabel(QStringLiteral("THEMA"), optContent);
  lblPageColor->setObjectName(QStringLiteral("pageSettingsColorLabel"));
  lblPageColor->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 10px; font-weight: 700;"
      "letter-spacing: 0.5px; background: transparent;")
                                  .arg(BlopStyle::paperInkMuted().name(
                                      QColor::HexRgb)));
  optLayout->addWidget(lblPageColor);
  m_btnColorWhite = new QPushButton(QStringLiteral("Hell"));
  m_btnColorWhite->setCheckable(true);
  m_btnColorWhite->setChecked(NoteChrome::isDark() == false);
  m_btnColorWhite->setCursor(Qt::PointingHandCursor);
  m_btnColorWhite->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnColorWhite->setFixedHeight(UiScale::dp(60));
  connect(m_btnColorWhite, &QPushButton::clicked, this, [this]() {
    NoteChrome::setMode(NoteChrome::Mode::Light);
    setPageColor(false);
    refreshPageSettingsTheme();
    applyThemeRefresh();
  });
  m_btnColorDark = new QPushButton(QStringLiteral("Dunkel"));
  m_btnColorDark->setCheckable(true);
  m_btnColorDark->setChecked(NoteChrome::isDark());
  m_btnColorDark->setCursor(Qt::PointingHandCursor);
  m_btnColorDark->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnColorDark->setFixedHeight(UiScale::dp(60));
  connect(m_btnColorDark, &QPushButton::clicked, this, [this]() {
    NoteChrome::setMode(NoteChrome::Mode::Dark);
    setPageColor(true);
    refreshPageSettingsTheme();
    applyThemeRefresh();
  });
  QButtonGroup *grpColor = new QButtonGroup(this);
  grpColor->addButton(m_btnColorWhite);
  grpColor->addButton(m_btnColorDark);
  grpColor->setExclusive(true);
  auto *themeRow = new QWidget(optContent);
  themeRow->setObjectName(QStringLiteral("pageSettingsThemeRow"));
  auto *themeLay = new QHBoxLayout(themeRow);
  themeLay->setContentsMargins(0, 0, 0, 0);
  themeLay->setSpacing(UiScale::dp(12));
  themeLay->addWidget(m_btnColorWhite, 1);
  themeLay->addWidget(m_btnColorDark, 1);
  optLayout->addWidget(themeRow);

  optLayout->addWidget(sectionLabel(QStringLiteral("EINGABE"), optContent));
  m_btnInputPen = new QPushButton(QStringLiteral("Nur Stift\n(1 Finger scrollt)"));
  m_btnInputPen->setCheckable(true);
  m_btnInputPen->setChecked(true);
  m_btnInputPen->setCursor(Qt::PointingHandCursor);
  m_btnInputPen->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnInputPen->setMinimumHeight(UiScale::dp(48));
  connect(m_btnInputPen, &QPushButton::clicked,
          [this]() { updateInputMode(true); });
  m_btnInputTouch = new QPushButton(QStringLiteral("Touch & Stift\n(2 Finger scrollen)"));
  m_btnInputTouch->setCheckable(true);
  m_btnInputTouch->setCursor(Qt::PointingHandCursor);
  m_btnInputTouch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_btnInputTouch->setMinimumHeight(UiScale::dp(48));
  connect(m_btnInputTouch, &QPushButton::clicked,
          [this]() { updateInputMode(false); });
  QButtonGroup *grpInput = new QButtonGroup(this);
  grpInput->addButton(m_btnInputPen);
  grpInput->addButton(m_btnInputTouch);
  grpInput->setExclusive(true);
  auto *inputRow = new QWidget(optContent);
  inputRow->setObjectName(QStringLiteral("pageSettingsInputRow"));
  auto *inputLay = new QHBoxLayout(inputRow);
  inputLay->setContentsMargins(0, 0, 0, 0);
  inputLay->setSpacing(UiScale::dp(8));
  inputLay->addWidget(m_btnInputPen);
  inputLay->addWidget(m_btnInputTouch);
  optLayout->addWidget(inputRow);

  optLayout->addWidget(
      new QLabel(QStringLiteral("UI-Profil:"), optContent));
  m_comboProfiles = new QComboBox();
  m_comboProfiles->setCursor(Qt::PointingHandCursor);
  for (const auto &p : m_profileManager->profiles()) {
    m_comboProfiles->addItem(p.name, p.id);
  }
  m_comboProfiles->setCurrentText(m_currentProfile.name);
  connect(m_comboProfiles, &QComboBox::currentIndexChanged,
          [this](int) {
            QString id = m_comboProfiles->currentData().toString();
            m_profileManager->setCurrentProfile(id);
          });
  connect(m_profileManager, &UiProfileManager::listChanged, [this]() {
    m_comboProfiles->blockSignals(true);
    m_comboProfiles->clear();
    for (const auto &p : m_profileManager->profiles()) {
      m_comboProfiles->addItem(p.name, p.id);
    }
    int idx = m_comboProfiles->findData(m_currentProfile.id);
    if (idx != -1)
      m_comboProfiles->setCurrentIndex(idx);
    m_comboProfiles->blockSignals(false);
  });
  optLayout->addWidget(m_comboProfiles);

  // Phone bottom-pill hides toolbar-scale controls.
  const bool phoneToolbarActive =
      qobject_cast<AndroidPhoneToolbar *>(m_floatingTools) != nullptr;
  QLabel *lblToolbarSize = new QLabel(QStringLiteral("Toolbar-Größe:"), optContent);
  optLayout->addWidget(lblToolbarSize);
  m_sliderToolbarScale = new QSlider(Qt::Horizontal);
  m_sliderToolbarScale->setRange(50, 150);
  m_sliderToolbarScale->setValue(100);
  // Styled in refreshPageSettingsTheme().
  connect(m_sliderToolbarScale, &QSlider::valueChanged, [this](int val) {
    ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
    if (tb)
      tb->setScale(val / 100.0);
  });
  if (phoneToolbarActive) {
    lblToolbarSize->hide();
    m_sliderToolbarScale->hide();
    m_sliderToolbarScale->setToolTip(
        "Toolbar-Skala auf Android Phones fest (Bottom-Pille).");
  }
  optLayout->addWidget(m_sliderToolbarScale);

  if (!phoneToolbarActive)
    optLayout->addStretch();
  optScroll->setWidget(optContent);
  optLayoutMain->addWidget(optScroll);
  BlopScroll::enableFingerScroll(optScroll);

  settingsStack->addWidget(tabOptions);


  // -------------------------------------------------------------------------
  // PAGE 1: WERKZEUGE (toolbar layout + Rest-Einstellungen der Werkzeuge)
  // -------------------------------------------------------------------------
  QWidget *tabTools = new QWidget();
  m_pageSettingsTabTools = tabTools;
  QVBoxLayout *toolsLayoutMain = new QVBoxLayout(tabTools);
  toolsLayoutMain->setContentsMargins(0, 0, 0, 0);

  QScrollArea *toolsScroll = new QScrollArea(tabTools);
  toolsScroll->setWidgetResizable(true);
  toolsScroll->setFrameShape(QFrame::NoFrame);
  toolsScroll->setStyleSheet(
      "QScrollArea { background: transparent; border: none; }");
  OverlayScrollIndicator::install(toolsScroll);

  QWidget *toolsContent = new QWidget();
  toolsContent->setStyleSheet("background: transparent;");
  // Never let the content force a horizontal scrollbar inside the sheet;
  // rows must always fit the visible column width.
  toolsContent->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  QVBoxLayout *toolsLayout = new QVBoxLayout(toolsContent);
  toolsLayout->setContentsMargins(UiScale::dp(24), UiScale::dp(20),
                                  UiScale::dp(24), UiScale::dp(20));
  toolsLayout->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  toolsLayout->addWidget(
      sectionLabel(QStringLiteral("WERKZEUGLEISTE"), toolsContent));

  // Note toolbar style + scale. Phone bottom-pill hides both.
  const bool phoneToolbarActiveTools =
      qobject_cast<AndroidPhoneToolbar *>(m_floatingTools) != nullptr;
  QLabel *lblToolbarStyle =
      new QLabel(QStringLiteral("Werkzeugleisten-Layout:"), toolsContent);
  lblToolbarStyle->setObjectName(QStringLiteral("pageSettingsToolbarLabel"));
  toolsLayout->addWidget(lblToolbarStyle);

  // Keep combo for Android profile parity / refreshPageSettingsTheme styling,
  // but hide it on desktop in favor of the segment picker.
  m_comboToolbarStyle = new QComboBox();
  m_comboToolbarStyle->addItems(
      {QStringLiteral("Klassisch"), QStringLiteral("A Labels"),
       QStringLiteral("B Flach"), QStringLiteral("C Radial"),
       QStringLiteral("D Vertikal")});
  m_comboToolbarStyle->setCursor(Qt::PointingHandCursor);
  m_comboToolbarStyle->hide();

  // Narrow side padding so all segments keep their full labels in the
  // available column width.
  const QString toolSegQss =
      BlopStyle::paperSegmentQss() +
      QStringLiteral(
          "QPushButton { padding-left: 4px; padding-right: 4px; }");

#ifndef Q_OS_ANDROID
  auto *variantRow = new QWidget(toolsContent);
  variantRow->setObjectName(QStringLiteral("pageSettingsStudioVariantRow"));
  auto *variantLay = new QHBoxLayout(variantRow);
  variantLay->setContentsMargins(0, 0, 0, 0);
  variantLay->setSpacing(UiScale::dp(6));
  auto *bgVariant = new QButtonGroup(this);
  bgVariant->setExclusive(true);
  // Desktop: pick the note toolbar that is actually rendered
  // (NoteToolbarHost), same options as Settings > Aussehen.
  const int savedVariant = static_cast<int>(noteToolbarStyle());
  const QList<QPair<int, QString>> opts = {
      {0, QStringLiteral("Balken")},
      {1, QStringLiteral("Floating")},
      {2, QStringLiteral("Radiant")},
      {3, QStringLiteral("Wiss.")},
  };
  for (const auto &o : opts) {
    auto *b = new QPushButton(o.second, variantRow);
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp() - 4));
    b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    b->setMinimumWidth(0);
    b->setStyleSheet(toolSegQss);
    bgVariant->addButton(b, o.first);
    if (o.first == savedVariant)
      b->setChecked(true);
    variantLay->addWidget(b);
  }
  connect(bgVariant, &QButtonGroup::idClicked, this, [this](int id) {
    setNoteToolbarStyle(static_cast<NoteToolbarStyle>(id));
    if (m_noteToolbars) {
      m_noteToolbars->applyStyle();
      positionNoteToolbars();
      syncNoteToolbarUndoState();
    }
  });
  toolsLayout->addWidget(variantRow);
#else
  connect(m_comboToolbarStyle, &QComboBox::currentIndexChanged,
          [this](int index) {
            ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
            if (!tb)
              return;
            if (index <= 0) {
              tb->setStyle(ModernToolbar::Normal);
              if (m_radialFab)
                m_radialFab->hide();
            } else {
              tb->setStyle(ModernToolbar::Radial);
              tb->setRadialType(index == 1 ? ModernToolbar::FullCircle
                                           : ModernToolbar::HalfEdge);
              if (m_radialFab)
                m_radialFab->setVisible(true);
            }
            positionNoteChrome();
          });
  toolsLayout->addWidget(m_comboToolbarStyle);
#endif
  if (phoneToolbarActiveTools) {
    lblToolbarStyle->hide();
#ifndef Q_OS_ANDROID
    if (auto *row = toolsContent->findChild<QWidget *>(
            QStringLiteral("pageSettingsStudioVariantRow")))
      row->hide();
#endif
    if (m_comboToolbarStyle)
      m_comboToolbarStyle->hide();
  }

  // Aus/An-Segmentzeile (K/J-Sprache wie der Rest des Sheets).
  auto makeToggleRow = [&](const QString &label, bool on,
                           QWidget *parent) -> QPair<QPushButton *, QPushButton *> {
    QLabel *lbl = new QLabel(label, parent);
    lbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 11px; background: transparent;")
                           .arg(BlopStyle::paperInkMuted().name(
                               QColor::HexRgb)));
    toolsLayout->addWidget(lbl);
    auto *row = new QWidget(parent);
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(UiScale::dp(6));
    auto *bOff = new QPushButton(QStringLiteral("Aus"), row);
    auto *bOn = new QPushButton(QStringLiteral("An"), row);
    auto *bg = new QButtonGroup(row);
    bg->setExclusive(true);
    bg->addButton(bOff, 0);
    bg->addButton(bOn, 1);
    for (QPushButton *b : {bOff, bOn}) {
      b->setCheckable(true);
      b->setCursor(Qt::PointingHandCursor);
      b->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp() - 4));
      b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
      b->setMinimumWidth(0);
      b->setStyleSheet(toolSegQss);
      lay->addWidget(b);
    }
    (on ? bOn : bOff)->setChecked(true);
    toolsLayout->addWidget(row);
    return {bOff, bOn};
  };

  {
    const auto pair =
        makeToggleRow(QStringLiteral("MINT-Werkzeuge"),
                      noteMintToolsVisible(), toolsContent);
    connect(pair.second, &QPushButton::clicked, this, [this]() {
      if (m_noteToolbars)
        m_noteToolbars->setMintToolsVisible(true);
      else
        setNoteMintToolsVisible(true);
    });
    connect(pair.first, &QPushButton::clicked, this, [this]() {
      if (m_noteToolbars)
        m_noteToolbars->setMintToolsVisible(false);
      else
        setNoteMintToolsVisible(false);
    });
  }
  {
    const auto pair =
        makeToggleRow(QStringLiteral("Eigenschaften-Panel"),
                      m_toolPropertiesVisible, toolsContent);
    connect(pair.second, &QPushButton::clicked, this,
            [this]() { setToolPropertiesVisible(true); });
    connect(pair.first, &QPushButton::clicked, this,
            [this]() { setToolPropertiesVisible(false); });
  }

  // Rest-Einstellungen pro Werkzeug (alles ausser Farbe/Staerke — die
  // leben im Schnell-Panel der Leisten).
  const ToolMode toolModes[] = {ToolMode::Pen,        ToolMode::Pencil,
                                ToolMode::Highlighter, ToolMode::Eraser,
                                ToolMode::Lasso,       ToolMode::Text,
                                ToolMode::StickyNote};
  for (const ToolMode mode : toolModes) {
    const QVector<NoteToolSettings::Group> groups =
        NoteToolSettings::overlayGroupsFor(mode);
    if (groups.isEmpty())
      continue;
    toolsLayout->addWidget(sectionLabel(
        NoteToolSettings::modelFor(mode).title.toUpper(), toolsContent));
    for (const NoteToolSettings::Group &g : groups) {
      QLabel *lbl = new QLabel(g.title, toolsContent);
      lbl->setStyleSheet(QStringLiteral(
          "color: %1; font-size: 11px; background: transparent;")
                             .arg(BlopStyle::paperInkMuted().name(
                                 QColor::HexRgb)));
      toolsLayout->addWidget(lbl);
      auto *row = new QWidget(toolsContent);
      auto *lay = new QHBoxLayout(row);
      lay->setContentsMargins(0, 0, 0, 0);
      lay->setSpacing(UiScale::dp(6));
      auto *bg = new QButtonGroup(row);
      bg->setExclusive(true);
      const int sel = NoteToolSettings::selectedIndex(
          g, ToolManager::instance().configFor(mode));
      for (int i = 0; i < g.opts.size(); ++i) {
        auto *b = new QPushButton(g.opts[i].label, row);
        b->setObjectName(QStringLiteral("toolOpt:%1:%2:%3")
                             .arg(int(mode))
                             .arg(g.key)
                             .arg(i));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp() - 4));
        b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        b->setMinimumWidth(0);
        b->setStyleSheet(toolSegQss);
        bg->addButton(b, i);
        if (i == sel)
          b->setChecked(true);
        lay->addWidget(b);
        connect(b, &QPushButton::clicked, this,
                [mode, g, i]() { NoteToolSettings::apply(mode, g, i); });
      }
      toolsLayout->addWidget(row);
    }
  }

  toolsLayout->addStretch();
  toolsScroll->setWidget(toolsContent);
  toolsLayoutMain->addWidget(toolsScroll);
  BlopScroll::enableFingerScroll(toolsScroll);
  settingsStack->addWidget(tabTools);

  // Nach Wechsel der Werkzeug-Optionen (Schnell-Panel, Ringe, …) die
  // Checked-Zustaende dieses Tabs nachziehen.
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &) { refreshToolOptionButtons(); });


  // -------------------------------------------------------------------------
  // PAGE 2: TAGS & META
  // -------------------------------------------------------------------------
  QWidget *tabTags = new QWidget();
  m_pageSettingsTabTags = tabTags;
  QVBoxLayout *tagsLayoutMain = new QVBoxLayout(tabTags);
  tagsLayoutMain->setContentsMargins(UiScale::dp(24), UiScale::dp(20),
                                     UiScale::dp(24), UiScale::dp(20));
  tagsLayoutMain->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  // Tags Section — wired to LibraryTagStore (same catalog as library shelf).
  tagsLayoutMain->addWidget(sectionLabel(QStringLiteral("TAGS"), tabTags));
  
  m_tagsContainer = new QWidget(tabTags);
  m_tagsContainer->setStyleSheet("background: transparent;");
  m_tagsFlowLayout = new QHBoxLayout(m_tagsContainer);
  m_tagsFlowLayout->setContentsMargins(0, 0, 0, 0);
  m_tagsFlowLayout->setSpacing(6);
  m_tagsFlowLayout->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  tagsLayoutMain->addWidget(m_tagsContainer);

  QPushButton *btnAddTag = new QPushButton(QStringLiteral("+ Neuer Tag"), tabTags);
  btnAddTag->setObjectName(QStringLiteral("pageSettingsAddTag"));
  btnAddTag->setFixedHeight(UiScale::dp(36));
  btnAddTag->setCursor(Qt::PointingHandCursor);
  btnAddTag->setStyleSheet(BlopStyle::paperOutlineChipQss());
  connect(btnAddTag, &QPushButton::clicked, this, [this]() {
    const QString raw = BlopDialogs::promptText(
        this, QStringLiteral("Neuer Tag"), QStringLiteral("Tag-Name:"));
    if (raw.isEmpty())
      return;
    if (!LibraryTagStore::addTagToCatalog(raw))
      return;
    const QString path = currentEditorNotePath();
    if (!path.isEmpty()) {
      QStringList tags = LibraryTagStore::tagsForPath(path);
      const QString n = LibraryTagStore::normalize(raw);
      bool exists = false;
      for (const QString &t : tags) {
        if (t.compare(n, Qt::CaseInsensitive) == 0) {
          exists = true;
          break;
        }
      }
      if (!exists)
        tags.append(n);
      LibraryTagStore::setTagsForPath(path, tags);
    }
    if (m_libraryTagsPanel)
      m_libraryTagsPanel->reload();
    rebuildPageSettingsTags();
    applyLibraryFilters();
  });
  tagsLayoutMain->addWidget(btnAddTag);
  rebuildPageSettingsTags();

  // Meta Section
  tagsLayoutMain->addSpacing(12);
  tagsLayoutMain->addWidget(sectionLabel(QStringLiteral("NOTIZ INFO"), tabTags));

  auto makeMetaRow = [&](const QString &label, const QString &value) -> QLabel* {
    QWidget *row = new QWidget(tabTags);
    QHBoxLayout *rowLay = new QHBoxLayout(row);
    rowLay->setContentsMargins(0, 0, 0, 0);
    rowLay->setSpacing(6);
    QLabel *lbl = new QLabel(label, row);
    lbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 11px; background: transparent;")
                           .arg(BlopStyle::paperInkMuted().name(QColor::HexRgb)));
    QLabel *val = new QLabel(value, row);
    val->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 11px; font-weight: 500; background: transparent;")
                           .arg(BlopStyle::paperInk().name(QColor::HexRgb)));
    rowLay->addWidget(lbl);
    rowLay->addStretch();
    rowLay->addWidget(val);
    tagsLayoutMain->addWidget(row);
    return val;
  };
  m_lblMetaCreated  = makeMetaRow(QStringLiteral("Erstellt:"), QStringLiteral("—"));
  m_lblMetaModified = makeMetaRow(QStringLiteral("Geändert:"), QStringLiteral("—"));

  tagsLayoutMain->addStretch();
  settingsStack->addWidget(tabTags);

  midRow->addWidget(m_pageSettingsCard, 0, Qt::AlignHCenter | Qt::AlignVCenter);
  midRow->addStretch(1);
  outerLay->addLayout(midRow);
  outerLay->addStretch(1);

  // v3.18.5: apply theme-aware styles to all inner controls after the
  // sheet is fully constructed. Light/Dark switches re-run this same
  // method via applyThemeRefresh().
  refreshPageSettingsTheme();
}

void MainWindow::refreshPageSettingsTheme() {
  // Themengetreue Karte: BlopOverlay-Tokens, Editor-Akzent (#5B9DFF) fuer
  // Nav-Auswahl, Segmente, Slider und Checkboxen.
  if (!m_pageSettingsCard)
    return;
  const auto kCtx = BlopOverlay::Context::Editor;
  const QString surfaceBg =
      BlopOverlay::css(BlopOverlay::cardColor());
  const QString appBg = BlopOverlay::css(BlopOverlay::inputBg());
  const QString surfaceMuted = BlopOverlay::css(BlopOverlay::inputBg());
  const QString textPrimary = BlopOverlay::css(BlopOverlay::textPrimary());
  const QString textSecondary =
      BlopOverlay::css(BlopOverlay::textSecondary());
  const QString border = BlopOverlay::css(BlopOverlay::borderColor());
  const QString accent = BlopOverlay::css(BlopOverlay::accent(kCtx));
  const QString accentSoft = BlopOverlay::css(BlopOverlay::accentSoft(kCtx));
  const int radLg = UiScale::dp(BlopOverlay::kDialogRadiusDp);

  m_pageSettingsCard->setAttribute(Qt::WA_StyledBackground, true);
  m_pageSettingsCard->setProperty("blopOwnsBackground", true);
  // Paper sheet in Light and Dark — BlopModal host must match (not dark elevated).
  m_pageSettingsCard->setProperty("blopForcePaper", true);
  m_pageSettingsCard->setProperty("blopNoteChrome", false);
  m_pageSettingsCard->setStyleSheet(QStringLiteral(
      "QWidget#PageSettingsCard { background: %1; border: 1px solid %2;"
      "  border-radius: %3px; }")
      .arg(surfaceBg, border, QString::number(radLg)));

  if (auto *hdr = m_pageSettingsCard->findChild<QWidget *>(
          QStringLiteral("PageSettingsHeader"))) {
    hdr->setStyleSheet(QStringLiteral(
        "QWidget#PageSettingsHeader {"
        "  background: %1;"
        "  border-top-left-radius: %2px;"
        "  border-top-right-radius: %2px;"
        "  border-bottom: 1px solid %3;"
        "}")
                           .arg(surfaceBg, QString::number(radLg), border));
  }
  if (auto *title = m_pageSettingsCard->findChild<QLabel *>(
          QStringLiteral("PageSettingsTitle"))) {
    title->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 16px; font-weight: 700;"
        "background: transparent; border: none;")
                             .arg(textPrimary));
  }
  if (auto *nav = m_pageSettingsCard->findChild<QWidget *>(
          QStringLiteral("PageSettingsNav"))) {
    nav->setStyleSheet(QStringLiteral(
        "QWidget#PageSettingsNav {"
        "  background: %1;"
        "  border-right: 1px solid %2;"
        "  border-bottom-left-radius: %3px;"
        "}")
                           .arg(appBg, border, QString::number(radLg)));
  }
  if (auto *content = m_pageSettingsCard->findChild<QWidget *>(
          QStringLiteral("PageSettingsContent"))) {
    content->setStyleSheet(QStringLiteral(
        "QWidget#PageSettingsContent { background: %1;"
        "  border-bottom-right-radius: %2px; }")
                               .arg(surfaceBg, QString::number(radLg)));
  }

  // Nav-Auswahl: weiche Akzent-Fuellung + Akzent-Randleiste (Editor-Kontext).
  const QString navQss = QStringLiteral(
      "QPushButton {"
      "  background: transparent; color: %1; border: none;"
      "  border-left: 3px solid transparent; border-radius: %2px;"
      "  text-align: left; padding: 12px 14px; font-size: 13px;"
      "  font-weight: 600; min-height: %3px; }"
      "QPushButton:checked {"
      "  background: %4; color: %5; border-left: 3px solid %5; }"
      "QPushButton:hover:!checked { background: %6; color: %7; }")
      .arg(textSecondary,
           QString::number(UiScale::dp(BlopStyle::radiusMdDp())),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp())),
           accentSoft, accent,
           BlopOverlay::css(BlopOverlay::hoverFill()), textPrimary);
  if (m_pageSettingsNavOptions)
    m_pageSettingsNavOptions->setStyleSheet(navQss);
  if (m_pageSettingsNavTools)
    m_pageSettingsNavTools->setStyleSheet(navQss);
  if (m_pageSettingsNavTags)
    m_pageSettingsNavTags->setStyleSheet(navQss);

  if (m_pageSettingsTabOptions)
    m_pageSettingsTabOptions->setStyleSheet(
        QStringLiteral("background: %1;").arg(surfaceBg));
  if (m_pageSettingsTabTools)
    m_pageSettingsTabTools->setStyleSheet(
        QStringLiteral("background: %1;").arg(surfaceBg));
  if (m_pageSettingsTabTags)
    m_pageSettingsTabTags->setStyleSheet(
        QStringLiteral("background: %1;").arg(surfaceBg));

  if (m_lblActiveNote) {
    m_lblActiveNote->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; font-weight: 600;"
        "padding: 4px 20px 10px 20px; background: transparent;")
        .arg(textSecondary));
  }

  const QString segmentBtnQss = BlopOverlay::segmentQss(kCtx);
  for (QPushButton *b : {m_btnFormatInfinite, m_btnFormatA4, m_btnStyleBlank,
                          m_btnStyleLined, m_btnStyleSquared, m_btnStyleDotted}) {
    if (b) {
      b->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp() - 4));
      b->setStyleSheet(segmentBtnQss);
    }
  }
  // Theme-Kacheln (Hell/Dunkel): Kartenflaeche + Akzent-Rahmen im Checked.
  const QString themeTileQss = QStringLiteral(
      "QPushButton {"
      "  background: %1; color: %2; border: 2px solid %3;"
      "  border-radius: %4px; padding: 10px 12px; min-height: %5px;"
      "  max-height: %5px; font-size: 14px; font-weight: 700;"
      "  text-align: center; }"
      "QPushButton:checked {"
      "  background: %6; color: %7; border: 2px solid %7; }"
      "QPushButton:hover:!checked { background: %8; border-color: %7; }")
      .arg(surfaceMuted, textPrimary, border, QString::number(radLg),
           QString::number(UiScale::dp(60)), accentSoft, accent,
           BlopOverlay::css(BlopOverlay::hoverFill()));
  if (m_btnColorWhite) {
    m_btnColorWhite->setFixedHeight(UiScale::dp(60));
    m_btnColorWhite->setStyleSheet(themeTileQss);
  }
  if (m_btnColorDark) {
    m_btnColorDark->setFixedHeight(UiScale::dp(60));
    m_btnColorDark->setStyleSheet(themeTileQss);
  }
  const QString inputBtnQss =
      segmentBtnQss + QStringLiteral("QPushButton { text-align: left; }");
  if (m_btnInputPen) m_btnInputPen->setStyleSheet(inputBtnQss);
  if (m_btnInputTouch) m_btnInputTouch->setStyleSheet(inputBtnQss);
  if (auto *variantRow = m_pageSettingsCard->findChild<QWidget *>(
          QStringLiteral("pageSettingsStudioVariantRow"))) {
    const QString toolSegQss =
        segmentBtnQss + QStringLiteral(
                            "QPushButton { padding-left: 4px;"
                            " padding-right: 4px; }");
    for (auto *b : variantRow->findChildren<QPushButton *>())
      b->setStyleSheet(toolSegQss);
  }

  if (m_btnColorWhite && m_btnColorDark) {
    QSignalBlocker b1(m_btnColorWhite);
    QSignalBlocker b2(m_btnColorDark);
    m_btnColorWhite->setChecked(!NoteChrome::isDark());
    m_btnColorDark->setChecked(NoteChrome::isDark());
  }

  const QString comboQss = QStringLiteral(
      "QComboBox { background: %1; color: %2; border: 1px solid %3;"
      "  padding: 8px 10px; border-radius: %5px; font-size: 12px;"
      "  min-height: %6px; }"
      "QComboBox::drop-down { border: 0px; }"
      "QComboBox QAbstractItemView { background: %1; color: %2;"
      "  selection-background-color: %4; selection-color: %2; }")
      .arg(surfaceBg, textPrimary, border, accentSoft,
           QString::number(UiScale::dp(BlopStyle::radiusMdDp())),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 8)));
  if (m_comboToolbarStyle) m_comboToolbarStyle->setStyleSheet(comboQss);
  if (m_comboProfiles) m_comboProfiles->setStyleSheet(comboQss);

  const QString sliderQss = QStringLiteral(
      "QSlider::groove:horizontal { border: 1px solid %1; height: 8px;"
      "  background: %2; margin: 2px 0; border-radius: 4px; }"
      "QSlider::sub-page:horizontal { background: %3; border-radius: 4px; }"
      "QSlider::handle:horizontal { background: #FFFFFF; border: 2px solid %3;"
      "  width: 18px; height: 18px; margin: -7px 0; border-radius: 9px; }")
      .arg(border, surfaceMuted, accent);
  if (m_sliderGridSpacing) m_sliderGridSpacing->setStyleSheet(sliderQss);
  if (m_sliderToolbarScale) m_sliderToolbarScale->setStyleSheet(sliderQss);

  const QString checkQss = QStringLiteral(
      "QCheckBox { color: %1; background: transparent; spacing: 10px;"
      "  font-size: 13px; min-height: %4px; }"
      "QCheckBox::indicator { width: 18px; height: 18px; border-radius: 4px;"
      "  border: 1.5px solid %2; background: %3; }"
      "QCheckBox::indicator:checked {"
      "  background: %5; border: 1.5px solid %5;"
      "  image: url(:/assets/check_white.svg); }")
      .arg(textPrimary, border, surfaceBg,
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 4)),
           accent);
  const QString radioQss = QStringLiteral(
      "QRadioButton { color: %1; background: transparent; font-size: 13px;"
      "  spacing: 8px; min-height: %4px; }"
      "QRadioButton::indicator { width: 16px; height: 16px; border-radius: 8px;"
      "  border: 1.5px solid %2; background: %3; }"
      "QRadioButton::indicator:checked {"
      "  background: %5; border: 1.5px solid %5;"
      "  image: url(:/assets/radio_dot_white.svg); }")
      .arg(textPrimary, border, surfaceBg,
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 4)),
           accent);
  for (QCheckBox *cb : m_pageSettingsCard->findChildren<QCheckBox *>())
    cb->setStyleSheet(checkQss);
  for (QRadioButton *rb : m_pageSettingsCard->findChildren<QRadioButton *>())
    rb->setStyleSheet(radioQss);

  // + Tag Chip: Outline-Style aus den Overlay-Tokens, Hover = Akzent.
  if (auto *addTag = m_pageSettingsCard->findChild<QPushButton *>(
          QStringLiteral("pageSettingsAddTag")))
    addTag->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background: transparent; color: %1; border: 1px solid %2;"
        "  border-radius: %3px; padding: 10px 12px; min-height: %4px;"
        "  font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: %5; border-color: %6; color: %6; }"
        "QPushButton:pressed { background: %5; }")
        .arg(textPrimary, border,
             QString::number(UiScale::dp(BlopStyle::radiusMdDp())),
             QString::number(UiScale::dp(BlopStyle::touchTargetMinDp() - 4)),
             accentSoft, accent));

  for (QLabel *lbl : m_pageSettingsCard->findChildren<QLabel *>()) {
    if (lbl == m_lblActiveNote)
      continue;
    if (lbl->objectName() == QStringLiteral("PageSettingsTitle"))
      continue;
    if (lbl->objectName() == QStringLiteral("pageSettingsFormatHint"))
      continue;
    const QString existing = lbl->styleSheet();
    if (existing.contains(QStringLiteral("font-weight: 700")) &&
        existing.contains(QStringLiteral("letter-spacing"))) {
      lbl->setStyleSheet(QStringLiteral(
          "color: %1; font-size: 10px; font-weight: 700;"
          "letter-spacing: 0.5px; background: transparent;")
          .arg(textSecondary));
    } else if (!existing.isEmpty() || lbl->text().endsWith(QStringLiteral(":"))) {
      lbl->setStyleSheet(QStringLiteral(
          "color: %1; background: transparent; font-size: 12px;")
          .arg(textPrimary));
    }
  }

  if (style()) {
    style()->unpolish(m_pageSettingsCard);
    style()->polish(m_pageSettingsCard);
  }
  m_pageSettingsCard->update();
}

void MainWindow::updateInputMode(bool penOnly) {
  m_penOnlyMode = penOnly;
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->setPenMode(penOnly);
  } else if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
    if (editor->view())
      editor->view()->setPenOnlyMode(penOnly);
  }
}

void MainWindow::onPageStyleButtonToggled(QAbstractButton *button,
                                          bool checked) {
  if (!checked)
    return;
  PageStyle style = (PageStyle)m_grpPageStyle->id(button);
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->setPageStyle(style);
    cv->setGridSize(m_sliderGridSpacing->value());
  }
}

void MainWindow::onPageGridSpacingSliderChanged(int value) {
  m_gridSpacingTimer->start();
}
void MainWindow::applyDelayedGridSpacing() {
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->setGridSize(m_sliderGridSpacing->value());
  }
}

void MainWindow::animateSidebar(bool show) {
  QRect r = sidebarPushContentRect();
  int containerHeight = r.height();
  if (containerHeight <= 0)
    containerHeight = qMax(100, height() - r.y());

  const int fullW = effectiveSidebarWidthPx();
#ifndef Q_OS_ANDROID
  // Desktop: fold to the icon rail (never width 0) so expand stays reachable.
  const int collapsedW = collapsedSidebarWidthPx();
  const int endW = show ? fullW : collapsedW;
#else
  const int endW = show ? fullW : 0;
#endif

  // Cancel any in-flight fold so we never accumulate fighting animations.
  const int animGen = ++m_sidebarAnimGeneration;
  if (m_sidebarAnim) {
    QObject::disconnect(m_sidebarAnim, nullptr, this, nullptr);
    m_sidebarAnim->stop();
    m_sidebarAnim->deleteLater();
    m_sidebarAnim.clear();
  }
  // Heal a stuck animating flag if the previous QObject was destroyed early.
  m_sidebarAnimating = false;

  if (m_sidebarContainer) {
    // Layout min-size otherwise blocks setGeometry from shrinking to 0 —
    // that was the "only folds a few pixels" bug. Also clear a collapsed
    // fixed-width lock before expanding.
    m_sidebarContainer->setMinimumSize(0, 0);
    m_sidebarContainer->setMaximumWidth(qMax(fullW, endW));
#ifndef Q_OS_ANDROID
    // collapsedW exists only on desktop (icon rail); Android animates 0 → fullW.
    if (show)
      m_sidebarContainer->setFixedWidth(
          qMax(collapsedW, m_sidebarContainer->width()));
#endif
    if (QLayout *lay = m_sidebarContainer->layout())
      lay->setSizeConstraint(QLayout::SetNoConstraint);
    m_sidebarContainer->setAttribute(Qt::WA_LayoutUsesWidgetRect, true);
  }

  m_sidebarAnimating = true;

  if (show) {
#ifndef Q_OS_ANDROID
    // Dashboard is rail-only; never inflate the nav panel into rail width
    // (that crushed labels over the home widgets at startup).
    const bool showNav =
        m_shellStack && m_shellStack->currentIndex() == 1;
    m_isSidebarOpen = showNav;
    if (m_sidebarNavPanel)
      m_sidebarNavPanel->setVisible(showNav);
    if (showNav)
      applyLibrarySidebarMode();
    const int fromW =
        (m_sidebarContainer && m_sidebarContainer->isVisible())
            ? qMax(collapsedW, m_sidebarContainer->width())
            : collapsedW;
    m_sidebarContainer->setGeometry(r.x(), r.y(), fromW, containerHeight);
#else
    m_isSidebarOpen = true;
    m_sidebarContainer->setGeometry(r.x(), r.y(), 0, containerHeight);
#endif
    m_sidebarContainer->raise();
    m_sidebarContainer->show();
#ifndef Q_OS_ANDROID
    if (m_titleBarWidget)
      m_titleBarWidget->raise();
#endif
#ifdef Q_OS_ANDROID
    // Never show the scrim at drawer width 0 — a stalled animation would
    // leave a permanent black glass pane over Notes with no way to tap it
    // closed (tap handler lives on the scrim, but the drawer never appears).
    if (m_androidSidebarScrim) {
      updateAndroidSidebarScrimGeometry();
      m_androidSidebarScrim->hide();
    }
#endif
  } else {
    m_sidebarContainer->raise();
    m_sidebarContainer->show();
  }

  auto *anim = new QVariantAnimation(this);
  m_sidebarAnim = anim;
  anim->setDuration(BlopMotion::kEmphasis);
  anim->setEasingCurve(BlopMotion::kEaseStandard);
#ifndef Q_OS_ANDROID
  const int startW =
      show ? (m_sidebarContainer ? m_sidebarContainer->width() : collapsedW)
           : (m_sidebarContainer ? m_sidebarContainer->width() : fullW);
#else
  const int startW = show ? 0
                          : (m_sidebarContainer ? m_sidebarContainer->width()
                                                : fullW);
#endif
  anim->setStartValue(startW);
  anim->setEndValue(endW);
  connect(anim, &QVariantAnimation::valueChanged, this,
          [this, fullW, endW](const QVariant &v) {
            const int w = qBound(0, v.toInt(), qMax(fullW, endW));
            QRect r2 = sidebarPushContentRect();
            int h2 = r2.height();
            if (h2 <= 0)
              h2 = qMax(100, height() - r2.y());
#ifdef Q_OS_ANDROID
            if (m_androidSidebarScrim) {
              updateAndroidSidebarScrimGeometry();
              m_androidSidebarScrim->setVisible(w > 0);
              m_androidSidebarScrim->raise();
            }
#else
            if (m_desktopSidebarPushSpacer)
              m_desktopSidebarPushSpacer->setFixedWidth(w);
            setTitleBarSidebarInset(w);
#endif
            if (m_sidebarContainer) {
              m_sidebarContainer->setMaximumWidth(qMax(w, 1));
              m_sidebarContainer->setFixedWidth(w);
              m_sidebarContainer->setGeometry(r2.x(), r2.y(), w, h2);
            }
#ifdef Q_OS_ANDROID
            if (m_androidSidebarScrim)
              m_androidSidebarScrim->raise();
            if (m_sidebarContainer)
              m_sidebarContainer->raise();
#else
            if (m_titleBarWidget)
              m_titleBarWidget->raise();
#endif
            // Keep docked toolbar fully visible while sidebar animates.
            if (m_floatingTools) {
              if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
                if (m_editorCenterWidget) {
                  const int h = phone->preferredHeightPx();
                  const int margin = UiScale::dp(8);
                  const int avail =
                      qMax(UiScale::dp(180), m_editorCenterWidget->width());
                  const int dockW = qMin(avail - 2 * margin, UiScale::dp(360));
                  const int y = qMax(0, m_editorCenterWidget->height() - h -
                                            UiScale::safeBottomPx(this) -
                                            UiScale::dp(8));
                  phone->setGeometry((avail - dockW) / 2, y, dockW, h);
                  phone->raise();
                }
              } else if (ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
                if (tb->isDockedMode() && m_editorCenterWidget)
                  positionDrawboardToolbar();
              }
            }
          });
  connect(anim, &QVariantAnimation::finished, this,
          [this, show, fullW, endW, animGen]() {
    if (animGen != m_sidebarAnimGeneration)
      return; // superseded by a newer toggle
    m_sidebarAnimating = false;
    m_sidebarAnim.clear();
    if (m_sidebarContainer) {
      m_sidebarContainer->setMaximumWidth(qMax(fullW, endW));
      m_sidebarContainer->setMinimumWidth(0);
      // Clear fixed-width lock from the animation ticks.
      m_sidebarContainer->setMinimumSize(0, 0);
      m_sidebarContainer->setMaximumHeight(QWIDGETSIZE_MAX);
    }
    if (show) {
#ifndef Q_OS_ANDROID
      const bool showNav =
          m_shellStack && m_shellStack->currentIndex() == 1;
      m_isSidebarOpen = showNav;
      if (m_sidebarNavPanel)
        m_sidebarNavPanel->setVisible(showNav);
      if (showNav)
        applyLibrarySidebarMode();
#else
      m_isSidebarOpen = true;
#endif
      syncSidebarPushLayout();
#ifdef Q_OS_ANDROID
      if (m_androidSidebarScrim) {
        updateAndroidSidebarScrimGeometry();
        const int finalW = m_sidebarContainer ? m_sidebarContainer->width() : 0;
        if (finalW > UiScale::dp(8)) {
          m_androidSidebarScrim->show();
          m_androidSidebarScrim->raise();
        } else {
          // Animation produced no usable drawer — drop the glass pane.
          m_androidSidebarScrim->hide();
          m_isSidebarOpen = false;
        }
      }
      if (m_sidebarContainer)
        m_sidebarContainer->raise();
#endif
    } else {
      m_isSidebarOpen = false;
#ifdef Q_OS_ANDROID
      if (m_sidebarContainer)
        m_sidebarContainer->hide();
      if (m_androidSidebarScrim)
        m_androidSidebarScrim->hide();
#else
      // Keep the icon rail; only the nav panel folds away.
      if (m_sidebarNavPanel)
        m_sidebarNavPanel->setVisible(false);
      if (m_sidebarContainer) {
        m_sidebarContainer->show();
        m_sidebarContainer->raise();
      }
      if (m_titleBarWidget)
        m_titleBarWidget->raise();
      syncSidebarPushLayout();
#endif
    }
    updateGrid();
    updateSidebarState();
    refreshSidebarToggleButton();
  });
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::animateSidebarWidth(int targetWidthPx) {
#ifndef Q_OS_ANDROID
  if (!m_sidebarContainer || !m_isSidebarOpen || m_sidebarAnimating)
    return;
  QRect r = sidebarPushContentRect();
  int containerHeight = r.height();
  if (containerHeight <= 0)
    containerHeight = qMax(100, height() - r.y());

  const int fullW = qMax(0, targetWidthPx);
  const int startW = qBound(0, m_sidebarContainer->width(), fullW);

  const int animGen = ++m_sidebarAnimGeneration;
  if (m_sidebarAnim) {
    QObject::disconnect(m_sidebarAnim, nullptr, this, nullptr);
    m_sidebarAnim->stop();
    m_sidebarAnim->deleteLater();
    m_sidebarAnim.clear();
  }

  if (m_sidebarContainer) {
    m_sidebarContainer->setMinimumSize(0, 0);
    m_sidebarContainer->setMaximumWidth(qMax(fullW, startW));
    if (QLayout *lay = m_sidebarContainer->layout())
      lay->setSizeConstraint(QLayout::SetNoConstraint);
  }

  m_sidebarAnimating = true;
  auto *anim = new QVariantAnimation(this);
  m_sidebarAnim = anim;
  anim->setDuration(BlopMotion::kStandard);
  anim->setEasingCurve(BlopMotion::kEaseStandard);
  anim->setStartValue(startW);
  anim->setEndValue(fullW);
  connect(anim, &QVariantAnimation::valueChanged, this,
          [this, fullW](const QVariant &v) {
            const int w = qBound(0, v.toInt(), fullW);
            QRect r2 = sidebarPushContentRect();
            int h2 = r2.height();
            if (h2 <= 0)
              h2 = qMax(100, height() - r2.y());
            if (m_desktopSidebarPushSpacer)
              m_desktopSidebarPushSpacer->setFixedWidth(w);
            setTitleBarSidebarInset(w);
            if (m_sidebarContainer) {
              m_sidebarContainer->setMaximumWidth(qMax(w, 1));
              m_sidebarContainer->setFixedWidth(w);
              m_sidebarContainer->setGeometry(r2.x(), r2.y(), w, h2);
            }
          });
  connect(anim, &QVariantAnimation::finished, this,
          [this, fullW, animGen]() {
            if (animGen != m_sidebarAnimGeneration)
              return;
            m_sidebarAnimating = false;
            m_sidebarAnim.clear();
            if (m_sidebarContainer) {
              m_sidebarContainer->setMaximumWidth(fullW);
              m_sidebarContainer->setMinimumSize(0, 0);
            }
            syncSidebarPushLayout();
            updateSidebarState();
          });
  anim->start(QAbstractAnimation::DeleteWhenStopped);
#else
  Q_UNUSED(targetWidthPx);
#endif
}

void MainWindow::onToggleSidebar() {
#ifdef Q_OS_ANDROID
  const bool inNotesMode = m_mainContentStack && m_mainContentStack->currentIndex() == 0;
  if (!inNotesMode)
    return;
  // Debounce: Android touch events can fire clicked() twice (press+release propagation).
  static QElapsedTimer sidebarToggleCooldown;
  if (sidebarToggleCooldown.isValid() && sidebarToggleCooldown.elapsed() < 400)
    return;
  sidebarToggleCooldown.start();
#endif
  // Heal visibility/flag desync from interrupted animations or legacy width-0 folds.
  if (m_sidebarAnimating && m_sidebarAnim.isNull())
    m_sidebarAnimating = false;
#ifndef Q_OS_ANDROID
  // Never fight an in-flight fold — queue by superseding via animateSidebar.
  const int railW = collapsedSidebarWidthPx();
  bool visuallyOpen = false;
  if (m_sidebarContainer && m_sidebarContainer->isVisible()) {
    const bool navUp = m_sidebarNavPanel && m_sidebarNavPanel->isVisible();
    visuallyOpen =
        navUp && m_sidebarContainer->width() > railW + UiScale::dp(8);
  }
  m_isSidebarOpen = visuallyOpen;
  // Notes library only: expanding on the dashboard is a no-op (rail-only width).
  const bool notesApp = m_shellStack && m_shellStack->currentIndex() == 1;
  if (!visuallyOpen && !notesApp) {
    switchToApp(true);
  }
#else
  if (m_sidebarContainer) {
    if (m_sidebarContainer->isVisible() &&
        m_sidebarContainer->width() > UiScale::dp(8))
      m_isSidebarOpen = true;
    else
      m_isSidebarOpen = false;
  }
#endif
  animateSidebar(!m_isSidebarOpen);
#ifndef Q_OS_ANDROID
  if (m_titleBarWidget)
    m_titleBarWidget->raise();
  // If animation is a no-op (already at target), still re-sync push geometry.
  if (!m_sidebarAnimating)
    syncSidebarPushLayout();
#endif
}

void MainWindow::ensureNotesLibrarySidebar() {
  if (m_authNavigationLocked || UiScale::usePhoneBurgerMenu(this))
    return;
  if (!m_shellStack || m_shellStack->currentIndex() != 1)
    return;
  if (m_rightStack && m_rightStack->currentWidget() == m_editorContainer)
    return;
  if (m_isSidebarOpen)
    return;
  animateSidebar(true);
}

void MainWindow::switchToApp(bool notesApp) {
  if (!m_shellStack)
    return;
#ifndef Q_OS_ANDROID
  const int sidebarWidthBefore =
      (m_sidebarContainer && m_isSidebarOpen) ? m_sidebarContainer->width() : 0;
#endif
  const int idx = notesApp ? 1 : 0;
#ifndef Q_OS_ANDROID
  crossfadeStackTo(m_shellStack, idx);
#else
  m_shellStack->setCurrentIndex(idx);
#endif
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  st.setValue(QStringLiteral("ui/lastApp"),
              notesApp ? QStringLiteral("notes") : QStringLiteral("dashboard"));
#ifndef Q_OS_ANDROID
  if (m_sidebarNavPanel)
    m_sidebarNavPanel->setVisible(notesApp);
  if (m_libraryIconRail)
    m_libraryIconRail->setActiveId(notesApp ? QStringLiteral("library")
                                            : QStringLiteral("home"));
#endif
  if (!notesApp && m_dashboardPage)
    m_dashboardPage->refresh();
#ifndef Q_OS_ANDROID
  if (m_isSidebarOpen && m_sidebarContainer && sidebarWidthBefore > 0) {
    const int targetW = effectiveSidebarWidthPx();
    if (targetW != sidebarWidthBefore)
      animateSidebarWidth(targetW);
    else
      syncSidebarPushLayout();
  } else {
    syncSidebarPushLayout();
  }
#else
  syncSidebarPushLayout();
#endif
  updateSidebarState();
  if (notesApp)
    ensureNotesLibrarySidebar();
#ifndef Q_OS_ANDROID
  else if (!m_isSidebarOpen && !m_authNavigationLocked &&
           !UiScale::usePhoneBurgerMenu(this))
    animateSidebar(true);
#endif
#ifndef Q_OS_ANDROID
  refreshNoteTitleChrome(false);
  if (m_sidebarContainer) {
    m_sidebarContainer->setStyleSheet(
        QStringLiteral(
            "QWidget#SidebarContainer {"
            "  background-color: %1;"
            "  border: none;"
            "}")
            .arg(BlopShell::frameColor().name(QColor::HexRgb)));
  }
#endif
}
void MainWindow::updateSidebarState() {
  // When the Study WebView is active, we must not treat the UI as "editor"
  // even if the last Notes tab was an editor.
  bool inNotesMode = true;
  if (m_mainContentStack)
    inNotesMode = (m_mainContentStack->currentIndex() == 0);
  const bool inEditorStack =
      inNotesMode && m_rightStack &&
      (m_rightStack->currentWidget() == m_editorContainer);
  const bool dashboardHome = inNotesMode && m_shellStack &&
                             m_shellStack->currentIndex() == 0;
  const bool workspaceTab = editorTabIsWorkspace(
      m_editorTabs ? m_editorTabs->currentWidget() : nullptr);
  bool isEditor = inEditorStack && !workspaceTab && !m_settingsShellActive;
  // Used for small UI morph animation when entering note editing.
  const bool prevIsEditor = m_lastIsEditor;
  const bool shouldMorphTopButtons =
      isEditor && !prevIsEditor && !m_isSidebarOpen;
  if (m_noteBottomChrome) {
    // Phone UI: page/zoom live in thumbnails + pinch; undo lives in the
    // phone toolbar. Never show the desktop notch here.
    const bool phoneUi =
        qobject_cast<AndroidPhoneToolbar *>(m_floatingTools) != nullptr;
#ifndef Q_OS_ANDROID
    // Desktop studio mix: K/J toolbar replaces the legacy bottom chrome entirely.
    const bool studioDesktop = !phoneUi;
#else
    const auto *studioTb = qobject_cast<ModernToolbar *>(m_floatingTools);
    const bool studioDesktop =
        studioTb && studioTb->isStudioChrome() && !phoneUi;
#endif
    m_noteBottomChrome->setVisible(isEditor && !phoneUi && !studioDesktop);
  }
  if (isEditor)
    updateNoteBottomChrome();
  if (m_floatingTools) {
    m_floatingTools->setVisible(isEditor && !m_noteToolbars);
  }
#ifndef Q_OS_ANDROID
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->hide();
#else
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->setVisible(isEditor);
#endif
  if (m_noteToolbars) {
    const bool strukturTab =
        m_editorTabs &&
        qobject_cast<StrukturNoteEditor *>(m_editorTabs->currentWidget());
    const bool show = isEditor && !strukturTab;
    m_noteToolbars->setVisible(show);
    if (show) {
      positionNoteToolbars();
      syncNoteToolbarUndoState();
    }
  }
  syncStrukturBackPill();
  if (m_penPresetBar) {
    m_penPresetBar->hide();
  }
  if (m_editorTitleControls) {
    m_editorTitleControls->setVisible(isEditor);
  }
#ifndef Q_OS_ANDROID
  // Mode switch lives in the K sidebar header when the drawer is open.
  const bool hasOpenNotes = m_editorTabs && m_editorTabs->count() > 0;
  const bool inEditorWithTabs = isEditor && hasOpenNotes;
  if (m_titleBarWidget)
    m_titleBarWidget->setFixedHeight(UiScale::dp(44));
  if (m_libraryIconRail) {
    if (dashboardHome)
      m_libraryIconRail->setLogoToolTip(QStringLiteral("Dashboard"));
    else if (m_isSidebarOpen)
      m_libraryIconRail->setLogoToolTip(
          QStringLiteral("Seitenleiste einklappen"));
    else
      m_libraryIconRail->setLogoToolTip(
          QStringLiteral("Seitenleiste aufklappen"));
  }
  if (m_topNavControls)
    m_topNavControls->setVisible(true);
  // Note tabs live only in the editor. Library and Settings stay clear of them.
  const bool tabsInLibraryChrome = false;
  if (m_titleBarSep) {
    const bool libraryChrome = inNotesMode && !isEditor;
    m_titleBarSep->setVisible(!dashboardHome && !libraryChrome &&
                              !inEditorWithTabs);
  }
  // Keep the mode dropdown ("Notizen ▾" / "Study ▾") in both modes — Study
  // previously hid it and only showed a broken white "+" square.
  if (m_btnMode)
    m_btnMode->setVisible(!m_isSidebarOpen && !inEditorWithTabs &&
                          !tabsInLibraryChrome && !m_authNavigationLocked);
  // Desktop: URL-add lives in the mode menu; hide the orphan "+" tile.
  if (m_btnAddWebBookmark)
    m_btnAddWebBookmark->setVisible(false);
  if (m_btnNewTab) {
    m_btnNewTab->setFixedSize(UiScale::dp(28), UiScale::dp(28));
    m_btnNewTab->setVisible(inEditorWithTabs && !m_authNavigationLocked);
  }
  if (m_btnSidebarNewNote) {
    m_btnSidebarNewNote->setEnabled(!m_authNavigationLocked);
    m_btnSidebarNewNote->setVisible(inNotesMode && !m_settingsShellActive);
  }
  if (m_documentTabBar) {
    const bool showTabs =
        isEditor && hasOpenNotes && !m_authNavigationLocked;
    m_documentTabBar->setVisible(showTabs);
    m_documentTabBar->setHomeVisible(false);
    if (showTabs)
      m_documentTabBar->setHomeActive(false);
  }
  // Login/auth: keep B + "Blop" as a quiet left brand; hide orphan-B-only.
  // Library + Settings shell: brand when sidebar is closed (same as Übersicht).
  const bool showTabsInLibrary = false;
  const bool railVisible =
      m_libraryIconRail && m_libraryIconRail->isVisible();
  const bool showBrand =
      !railVisible &&
      (m_authNavigationLocked ||
       (inNotesMode && !m_isSidebarOpen && !inEditorWithTabs &&
        !showTabsInLibrary));
  if (m_lblBrand)
    m_lblBrand->setVisible(showBrand && !m_brandIsBanner);
  if (m_titleBrandMark)
    m_titleBrandMark->setVisible(showBrand);
#ifndef Q_OS_ANDROID
  if (m_noteLeftRail)
    m_noteLeftRail->hide();
#else
  if (m_noteLeftRail)
    m_noteLeftRail->setVisible(inNotesMode && isEditor &&
                               m_noteLeftRailPrefVisible);
  if (m_noteLeftRail && m_noteLeftRail->isVisible())
    m_noteLeftRail->setPageFeaturesVisible(currentNoteView() != nullptr);
  // When the icon strip is hidden, still allow the pages panel if it was open.
  if (m_pageThumbnailSidebar && inNotesMode && isEditor) {
    if (!m_noteLeftRailPrefVisible && m_pageThumbnailSidebar->isCollapsed())
      m_pageThumbnailSidebar->hide();
  }
#endif

  // Keep studio layout: do not force Normal when variant C (Radial) is active.
  if (isEditor) {
    if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
#ifndef Q_OS_ANDROID
      using V = ModernToolbar::StudioToolbarVariant;
      if (tb->studioToolbarVariant() == V::ComplexRadial) {
        if (tb->currentStyle() != ModernToolbar::Radial)
          tb->applyStudioToolbarVariant();
        positionDrawboardToolbar();
      } else {
        if (tb->currentStyle() != ModernToolbar::Normal)
          tb->setStyle(ModernToolbar::Normal);
        if (tb->currentStyle() == ModernToolbar::Normal)
          positionDrawboardToolbar();
      }
#else
      if (tb->currentStyle() == ModernToolbar::Normal)
        positionDrawboardToolbar();
#endif
    }
    if (m_toolPropertiesPanel)
      m_toolPropertiesPanel->setVisible(m_toolPropertiesVisible);
  } else if (m_toolPropertiesPanel) {
    m_toolPropertiesPanel->hide();
  }

  // FAB: desktop uses ModernToolbar radial for variant C — hide duplicate FAB.
  if (m_radialFab) {
    bool showFab = false;
#ifndef Q_OS_ANDROID
    Q_UNUSED(inNotesMode);
    Q_UNUSED(isEditor);
#else
    if (inNotesMode && isEditor) {
      if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools))
        showFab = (tb->currentStyle() == ModernToolbar::Radial);
    }
#endif
    m_radialFab->setVisible(showFab);
  }

  bool hasA4Pages = false;
  if (isEditor && m_editorTabs) {
    if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget()))
      hasA4Pages = (editor->view() != nullptr);
  }
  if (m_pageThumbnailSidebar) {
#ifndef Q_OS_ANDROID
    // Studio drawer: only visible when the user opens it via the page pill.
    const bool wantPages = inNotesMode && isEditor && hasA4Pages;
    if (m_pageBookmarkRail)
      m_pageBookmarkRail->hide();
    if (!wantPages) {
      m_pageThumbnailSidebar->hide();
    } else if (!m_pageThumbnailSidebar->isCollapsed() &&
               m_pageThumbnailSidebar->isVisible()) {
      if (auto *view = currentNoteView())
        m_pageThumbnailSidebar->setNoteView(view);
      m_pageThumbnailSidebar->rebuild();
    } else {
      m_pageThumbnailSidebar->hide();
    }
#else
    const bool pagesWantedByRail =
        !m_noteLeftRail || !m_noteLeftRail->isVisible() ||
        m_noteLeftRail->pagesExpanded();
    const bool wantPages =
        inNotesMode && isEditor && hasA4Pages && pagesWantedByRail;
    // Respect an intentional collapse — never force-expand here (that left a
    // stubborn stub strip when the user tried to fold the pages rail).
    const bool showPages =
        wantPages && !m_pageThumbnailSidebar->isCollapsed();
    m_pageThumbnailSidebar->setVisible(showPages);
    if (showPages)
      m_pageThumbnailSidebar->rebuild();
#endif
  }
  if (isEditor) {
    // Keep library sidebar state as the user left it (hamburger toggles).
    positionNoteChrome();
  }
  if (m_titleSearchBar)
    m_titleSearchBar->hide();
  {
    bool showNoteOverflow = false;
    if (isEditor && m_editorTabs) {
      // A4 NoteEditor and infinite CanvasView both get the title-bar ⋯.
      if (qobject_cast<NoteEditor *>(m_editorTabs->currentWidget()) ||
          getCurrentCanvas())
        showNoteOverflow = true;
    }
    if (m_btnEditorNoteOverflow)
      m_btnEditorNoteOverflow->setVisible(inNotesMode && showNoteOverflow);
    refreshEditorThemeToggle();
#ifndef Q_OS_ANDROID
    // Stub bell stays hidden until real notifications exist.
    if (m_btnTitleBarBell)
      m_btnTitleBarBell->hide();
#endif
    // Pages toggle lives on the left rail — hide redundant title-bar pill.
    if (m_btnTitleBarPageManager)
      m_btnTitleBarPageManager->setVisible(false);
  }
#endif
  
  if (m_isSidebarOpen) {
    m_sidebarStrip->hide();
    if (btnEditorMenu)
      btnEditorMenu->hide();
    // Keep Android top-bar buttons visible even when the left sidebar is open.
    // Continue below so isEditor/overview visibility logic is applied.
    m_lastIsEditor = isEditor;
  }
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
#ifdef Q_OS_ANDROID
  if (m_btnAndroidHome)
    m_btnAndroidHome->setVisible(inNotesMode);
  // Overview: floating menu next to welcome; Editor: compact hamburger in top bar
  if (!inNotesMode) {
    m_sidebarStrip->hide();
    if (btnEditorMenu)
      btnEditorMenu->hide();
    if (m_btnAndroidHome)
      m_btnAndroidHome->hide();
    if (m_btnAndroidToolbarMenu)
      m_btnAndroidToolbarMenu->hide();
    if (m_btnAndroidToolbarPageManager)
      m_btnAndroidToolbarPageManager->hide();
    if (m_btnAndroidToolbarExport)
      m_btnAndroidToolbarExport->hide();
    if (m_androidTopSearchBar) {
      m_androidTopSearchBar->clear();
      m_androidTopSearchBar->hide();
    }
    if (m_documentTabBar)
      m_documentTabBar->hide();
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->setVisible(false);
    if (m_btnAndroidNotes)
      m_btnAndroidNotes->show();
    if (m_btnAndroidStudy)
      m_btnAndroidStudy->show();
    if (m_btnAndroidAddWebBookmark)
      m_btnAndroidAddWebBookmark->setVisible(true);
    syncAndroidHeaderGeometry(this);
  } else if (isEditor) {
    if (ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
      // Avoid random floating state on Android.
      tb->setDockMode(true);
      tb->setDraggable(false);
    }
    m_sidebarStrip->hide();
    if (btnEditorMenu)
      btnEditorMenu->hide();
    if (m_btnAndroidToolbarMenu)
      m_btnAndroidToolbarMenu->setVisible(!m_isSidebarOpen);
    // Page manager lives in note overflow; keep header calm for document tabs.
    if (m_btnAndroidToolbarPageManager)
      m_btnAndroidToolbarPageManager->setVisible(false);
    if (m_btnAndroidToolbarExport)
      m_btnAndroidToolbarExport->setVisible(true);
    if (m_androidTopSearchBar)
      m_androidTopSearchBar->hide();
    // Editor: document tabs replace Notizen/Study pills as primary chrome.
    if (m_documentTabBar)
      m_documentTabBar->setVisible(true);
    if (m_btnAndroidNotes)
      m_btnAndroidNotes->hide();
    if (m_btnAndroidStudy)
      m_btnAndroidStudy->hide();
    if (m_btnAndroidAddWebBookmark)
      m_btnAndroidAddWebBookmark->hide();
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->setVisible(currentNoteView() != nullptr);
    syncAndroidHeaderGeometry(this);

    if (shouldMorphTopButtons) {
      auto animateScale = [](ModernButton *btn) {
        if (!btn)
          return;
        btn->setButtonScale(0.70);
        btn->update();
        QPropertyAnimation *a =
            new QPropertyAnimation(btn, "buttonScale", btn);
        a->setDuration(BlopMotion::kStandard);
        a->setStartValue(0.70);
        a->setEndValue(1.0);
        a->setEasingCurve(BlopMotion::kEaseOvershoot);
        a->start(QAbstractAnimation::DeleteWhenStopped);
      };
      animateScale(m_btnAndroidToolbarExport);
    }
  } else {
    m_sidebarStrip->setVisible(!UiScale::usePhoneBurgerMenu(this));
    // Kein zweites Burger-Menü auf der Übersicht: Navigation nur über Top-Leiste + schmalen Strip.
    if (btnEditorMenu)
      btnEditorMenu->hide();
    // Ein Hamburger: in der Top-Leiste (nicht doppelt neben „Willkommen“).
    if (m_btnAndroidToolbarMenu)
      m_btnAndroidToolbarMenu->setVisible(
          !m_isSidebarOpen && !UiScale::usePhoneBurgerMenu(this));
    if (m_btnAndroidToolbarPageManager)
      m_btnAndroidToolbarPageManager->setVisible(false);
    if (m_btnAndroidToolbarExport)
      m_btnAndroidToolbarExport->setVisible(false);
    if (m_androidTopSearchBar) {
      m_androidTopSearchBar->clear();
      m_androidTopSearchBar->hide();
    }
    if (m_documentTabBar)
      m_documentTabBar->hide();
    if (m_btnAndroidNotes)
      m_btnAndroidNotes->show();
    if (m_btnAndroidStudy)
      m_btnAndroidStudy->show();
    if (m_btnAndroidAddWebBookmark)
      m_btnAndroidAddWebBookmark->setVisible(false);
    if (m_pageThumbnailSidebar)
      m_pageThumbnailSidebar->setVisible(false);
    if (m_pageSettingsOverlay && m_pageSettingsOverlay->isVisible())
      setPageSettingsOverlayVisible(false);
    syncAndroidHeaderGeometry(this);
  }
#else
  m_sidebarStrip->hide();
    if (btnEditorMenu) {
    // Notes library only — never on the Dashboard (rail-only there).
    const bool notesLibrary =
        inNotesMode && m_shellStack && m_shellStack->currentIndex() == 1;
    const bool showMenu =
        (notesLibrary || isEditor) && !m_isSidebarOpen && !m_authNavigationLocked;
    btnEditorMenu->setVisible(showMenu);
    if (auto *pad = m_titleBarWidget
                        ? m_titleBarWidget->findChild<QWidget *>(
                              QStringLiteral("TitleBarSidebarTogglePad"))
                        : nullptr)
      pad->setVisible(showMenu);
    if (showMenu) {
      refreshSidebarToggleButton();
      syncSidebarToggleOverlayGeometry();
    }
  }
  if (btnOverviewMenu)
    btnOverviewMenu->hide();
#endif

  if (m_phoneLibraryNav) {
    const bool phoneUi = UiScale::isAndroidPhoneUi(this);
    // Phone rework: bottom nav replaces the pill. Tablet/desktop burger keeps it.
    const bool showPill = !phoneUi && UiScale::usePhoneBurgerMenu(this) &&
                          inNotesMode && !isEditor && !m_authNavigationLocked;
    m_phoneLibraryNav->setPillVisible(showPill);
  }

  if (m_overviewSearchBar) {
#ifndef Q_OS_ANDROID
    // Desktop: library search lives in the notes header (not the title bar).
    m_overviewSearchBar->setVisible(inNotesMode && !isEditor &&
                                    !m_settingsShellActive);
#else
    const bool phoneUi = UiScale::isAndroidPhoneUi(this);
    const bool hideOverviewSearch =
        !phoneUi && UiScale::usePhoneBurgerMenu(this) && inNotesMode &&
        !isEditor;
    m_overviewSearchBar->setVisible(!hideOverviewSearch && inNotesMode &&
                                    !isEditor);
#endif
  }

  if (UiScale::usePhoneBurgerMenu(this) || UiScale::isAndroidPhoneUi(this)) {
    if (m_sidebarStrip)
      m_sidebarStrip->hide();
    // Bottom pill owns navigation — hide the top-left hamburger to avoid a
    // duplicate control (and stale click targets after toggling the pref).
    if (btnEditorMenu)
      btnEditorMenu->hide();
    if (btnOverviewMenu)
      btnOverviewMenu->hide();
#ifdef Q_OS_ANDROID
    if (m_btnAndroidToolbarMenu)
      m_btnAndroidToolbarMenu->setVisible(false);
    if (m_androidSidebarScrim)
      m_androidSidebarScrim->hide();
#endif
    if (m_isSidebarOpen) {
      m_isSidebarOpen = false;
      if (m_sidebarContainer)
        m_sidebarContainer->hide();
      syncSidebarPushLayout();
    }
  }

#ifdef Q_OS_ANDROID
  if (UiScale::isAndroidPhoneUi(this)) {
    if (m_btnAndroidNotes)
      m_btnAndroidNotes->hide();
    if (m_btnAndroidStudy)
      m_btnAndroidStudy->hide();
    if (m_btnAndroidAddWebBookmark)
      m_btnAndroidAddWebBookmark->hide();
    if (m_btnAndroidToolbarMenu)
      m_btnAndroidToolbarMenu->hide();
    if (!isEditor) {
      if (m_btnAndroidHome)
        m_btnAndroidHome->hide();
      if (m_btnAndroidToolbarExport)
        m_btnAndroidToolbarExport->hide();
      if (m_btnAndroidToolbarPageManager)
        m_btnAndroidToolbarPageManager->hide();
    } else if (m_btnAndroidHome) {
      m_btnAndroidHome->show();
    }
    syncAndroidHeaderGeometry(this);
  }
#endif

  m_lastIsEditor = isEditor;
#ifndef Q_OS_ANDROID
  // Dashboard / overview never keep NoteChrome title colors — even if a note
  // tab still has noteChromeMode latched from a previous edit session.
  const bool titleNoteChrome =
      isEditor && m_documentTabBar && m_documentTabBar->noteChromeMode();
  refreshNoteTitleChrome(titleNoteChrome);
#endif
#ifdef Q_OS_ANDROID
  refreshAndroidTopChrome();
  if (m_mainContentStack)
    applyAndroidTabStyles(m_mainContentStack->currentIndex());
#endif
  syncPhoneShell();
}

void MainWindow::setToolPropertiesVisible(bool on) {
  m_toolPropertiesVisible = on;
  if (m_toolPropertiesPanel) {
    m_toolPropertiesPanel->setVisible(m_toolPropertiesVisible);
    if (m_toolPropertiesVisible)
      m_toolPropertiesPanel->syncFromToolManager();
  }
  positionNoteChrome();
  if (m_toolPropertiesPanel && m_toolPropertiesVisible)
    m_toolPropertiesPanel->raise();
}

void MainWindow::setPageSettingsOverlayVisible(bool show) {
  // v3.17.0: route through BlopModal. On Android phones this gives us a
  // proper bottom-sheet (rounded top corners, drag-to-dismiss); on desktop
  // and tablets we get a centered card with backdrop fade-in. The legacy
  // m_pageSettingsOverlay scrim is no longer used -- BlopModal supplies
  // its own backdrop and outside-tap dismissal.
  if (!m_pageSettingsCard)
    return;

  if (show) {
    if (m_pageSettingsModal)
      return; // already presented
    syncPageSettingsPanelFromEditor();
    rebuildPageSettingsTags();
    refreshToolOptionButtons();
    // BlopModal sizes the card; keep a 520dp floor so content does not clip.
    m_pageSettingsCard->setMinimumWidth(UiScale::dp(520));
    m_pageSettingsCard->setMaximumWidth(QWIDGETSIZE_MAX);
    m_pageSettingsCard->setMaximumHeight(QWIDGETSIZE_MAX);
    m_pageSettingsCard->setMinimumHeight(0);
    m_pageSettingsCard->setProperty("blopOwnsBackground", true);
    // Keep Light paper surface — BlopModal host matches via blopOwnsBackground.
    refreshPageSettingsTheme();
    m_pageSettingsCard->show();
#ifndef Q_OS_ANDROID
    // Desktop: compact centered card (540 preferred, min 520).
    m_pageSettingsModal = BlopModal::present(this, m_pageSettingsCard,
                                             BlopModal::Mode::Card);
    if (m_pageSettingsModal) {
      const int targetW = qMin(UiScale::dp(540),
                               qMax(UiScale::dp(520), int(width() * 0.72)));
      m_pageSettingsCard->setMinimumWidth(UiScale::dp(520));
      m_pageSettingsCard->setMinimumHeight(0);
      m_pageSettingsModal->setPreferredCardWidth(targetW);
#else
    m_pageSettingsModal = BlopModal::present(this, m_pageSettingsCard,
                                             BlopModal::Mode::Auto);
    if (m_pageSettingsModal) {
      m_pageSettingsModal->setPreferredCardWidth(UiScale::dp(360));
#endif
      connect(m_pageSettingsModal, &BlopModal::dismissed, this, [this]() {
        if (m_pageSettingsCard && m_pageSettingsOverlay) {
          // Re-parent the card back to its original home so the next show
          // finds it where setupRightSidebar() expects.
          m_pageSettingsCard->setParent(m_pageSettingsOverlay);
          m_pageSettingsCard->hide();
        }
        m_pageSettingsModal = nullptr;
      });
    }
  } else {
    if (m_pageSettingsModal) {
      m_pageSettingsModal->dismiss();
    }
  }
}

void MainWindow::showPageSettingsTab(int index) {
  if (!m_pageSettingsTabs)
    return;
  index = qBound(0, index, m_pageSettingsTabs->count() - 1);
  setPageSettingsOverlayVisible(true);
  m_pageSettingsTabs->setCurrentIndex(index);
  if (m_pageSettingsNavOptions)
    m_pageSettingsNavOptions->setChecked(index == 0);
  if (m_pageSettingsNavTools)
    m_pageSettingsNavTools->setChecked(index == 1);
  if (m_pageSettingsNavTags)
    m_pageSettingsNavTags->setChecked(index == 2);
}

void MainWindow::refreshToolOptionButtons() {
  // toolOpt:<mode>:<group.key>:<optIndex> — Checked aus der ToolConfig lesen.
  if (!m_pageSettingsCard)
    return;
  const auto buttons = m_pageSettingsCard->findChildren<QAbstractButton *>(
      QRegularExpression(QStringLiteral("^toolOpt:")));
  for (QAbstractButton *b : buttons) {
    const QStringList parts = b->objectName().split(QLatin1Char(':'));
    if (parts.size() != 4)
      continue;
    const ToolMode mode = static_cast<ToolMode>(parts[1].toInt());
    const QString key = parts[2];
    const int optIndex = parts[3].toInt();
    for (const NoteToolSettings::Group &g :
         NoteToolSettings::modelFor(mode).groups) {
      if (g.key != key)
        continue;
      const int sel = NoteToolSettings::selectedIndex(
          g, ToolManager::instance().configFor(mode));
      QSignalBlocker blocker(b);
      b->setChecked(sel == optIndex);
      break;
    }
  }
}

void MainWindow::debugSnapshotToolOverlay(const QString &dir) {
  auto log = [dir](const QString &msg) {
    QFile f(QDir(dir).filePath(QStringLiteral("tools.log")));
    if (f.open(QIODevice::Append | QIODevice::Text))
      f.write((msg + QLatin1Char('\n')).toUtf8());
  };
  auto wait = [](int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
  };
  log(QStringLiteral("19 overlay-verify"));
  showPageSettingsTab(1); // Werkzeuge
  wait(400);
  if (m_pageSettingsCard)
    m_pageSettingsCard->grab().save(
        QDir(dir).filePath(QStringLiteral("t19_overlay_tools.png")));

  auto &mgr = ToolManager::instance();
  const ToolMode vtools[] = {ToolMode::Pen,        ToolMode::Pencil,
                             ToolMode::Highlighter, ToolMode::Eraser,
                             ToolMode::Lasso,       ToolMode::Text,
                             ToolMode::StickyNote};
  QHash<int, ToolConfig> savedCfg;
  for (ToolMode vm : vtools)
    savedCfg.insert(int(vm), mgr.configFor(vm));
  int vpass = 0, vfail = 0;
  const QList<QAbstractButton *> btns =
      m_pageSettingsCard
          ? m_pageSettingsCard->findChildren<QAbstractButton *>(
                QRegularExpression(QStringLiteral("^toolOpt:")))
          : QList<QAbstractButton *>();
  for (QAbstractButton *b : btns) {
    const QStringList parts = b->objectName().split(QLatin1Char(':'));
    if (parts.size() != 4)
      continue;
    const ToolMode mode = static_cast<ToolMode>(parts[1].toInt());
    const QString key = parts[2];
    const int opt = parts[3].toInt();
    b->click();
    wait(60);
    bool ok = false;
    for (const NoteToolSettings::Group &g :
         NoteToolSettings::modelFor(mode).groups)
      if (g.key == key) {
        ok = NoteToolSettings::selectedIndex(g, mgr.configFor(mode)) == opt;
        break;
      }
    if (ok)
      ++vpass;
    else {
      ++vfail;
      log(QStringLiteral("19 FAIL %1").arg(b->objectName()));
    }
  }
  for (ToolMode vm : vtools) {
    mgr.configFor(vm) = savedCfg.value(int(vm));
    if (mgr.activeTool() && mgr.activeToolMode() == vm)
      mgr.activeTool()->setConfig(savedCfg.value(int(vm)));
  }
  refreshToolOptionButtons();
  log(QStringLiteral("19 overlay-verify done: pass=%1 fail=%2")
          .arg(vpass)
          .arg(vfail));
  setPageSettingsOverlayVisible(false);
  wait(200);

  // ⋯-Tile anklicken und das NoteToolMenuPopup vermessen.
  NoteToolbarBase *tb = nullptr;
  for (NoteToolbarBase *c : findChildren<NoteToolbarBase *>())
    if (c->isVisible())
      tb = c;
  int moreIdx = -1;
  if (tb)
    for (int i = 0; i < tb->debugTileCount(); ++i)
      if (tb->debugTileInfo(i).startsWith(QLatin1String("More "))) {
        moreIdx = i;
        break;
      }
  if (moreIdx >= 0) {
    tb->debugClickTile(moreIdx);
    wait(450);
  }
  NoteToolMenuPopup *mp = nullptr;
  for (QWidget *w : QApplication::topLevelWidgets())
    if (NoteToolMenuPopup *cand = qobject_cast<NoteToolMenuPopup *>(w))
      if (cand->isVisible()) {
        mp = cand;
        break;
      }
  if (mp) {
    log(QStringLiteral("19 more-popup tiles=%1").arg(mp->debugTileCount()));
    mp->grab().save(QDir(dir).filePath(QStringLiteral("t19_more_popup.png")));
    mp->closePopup();
  } else {
    log(QStringLiteral("19 more-popup MISSING (tileIdx=%1)").arg(moreIdx));
  }
}

void MainWindow::syncPageSettingsPanelFromEditor() {
  if (!m_editorTabs)
    return;
  QWidget *current = m_editorTabs->currentWidget();
  CanvasView *cv = getCurrentCanvas();
  NoteEditor *editor = qobject_cast<NoteEditor *>(current);
  const bool canvasNote = (cv != nullptr);
  const bool a4Note = (editor != nullptr);
  const bool strukturNote =
      qobject_cast<StrukturNoteEditor *>(current) != nullptr;

  if (m_pageSettingsCard) {
    if (auto *hint = m_pageSettingsCard->findChild<QLabel *>(
            QStringLiteral("pageSettingsFormatHint"))) {
      QString formatName;
      if (a4Note)
        formatName = QStringLiteral("DIN A4");
      else if (strukturNote)
        formatName = QStringLiteral("Struktur");
      else if (cv)
        formatName = cv->isInfinite() ? QStringLiteral("Unendlich")
                                      : QStringLiteral("DIN A4");
      else
        formatName = QStringLiteral("—");
      hint->setText(
          QStringLiteral(
              "Format: %1 — wird beim Anlegen festgelegt und kann hier nicht "
              "geändert werden.")
              .arg(formatName));
      hint->setVisible(true);
    }
  }

  // Canvas-only page chrome looks unfinished on A4 notes (no-op buttons).
  auto setNamedVisible = [&](const char *objectName) {
    if (!m_pageSettingsCard)
      return;
    if (QWidget *w = m_pageSettingsCard->findChild<QWidget *>(
            QString::fromLatin1(objectName)))
      w->setVisible(canvasNote);
  };
  setNamedVisible("pageSettingsLayoutLabel");
  setNamedVisible("pageSettingsStyleRow");
  setNamedVisible("pageSettingsGridLabel");
  setNamedVisible("pageSettingsGridSlider");
  // Theme Light|Dark always available while a note is open (NoteChrome).
  if (auto *themeLbl = m_pageSettingsCard
          ? m_pageSettingsCard->findChild<QWidget *>(
                QStringLiteral("pageSettingsColorLabel"))
          : nullptr)
    themeLbl->setVisible(true);
  if (auto *themeRow = m_pageSettingsCard
          ? m_pageSettingsCard->findChild<QWidget *>(
                QStringLiteral("pageSettingsThemeRow"))
          : nullptr)
    themeRow->setVisible(true);
  if (m_btnColorWhite)
    m_btnColorWhite->setVisible(true);
  if (m_btnColorDark)
    m_btnColorDark->setVisible(true);

#ifndef Q_OS_ANDROID
  if (m_pageSettingsCard) {
    if (auto *cb = m_pageSettingsCard->findChild<QCheckBox *>(
            QStringLiteral("pageSettingsLeftRailVisible"))) {
      QSignalBlocker b(cb);
      cb->setChecked(m_noteLeftRailPrefVisible);
    }
    if (auto *cb = m_pageSettingsCard->findChild<QCheckBox *>(
            QStringLiteral("pageSettingsPagesVisible"))) {
      QSignalBlocker b(cb);
      cb->setChecked(m_pageBookmarkRailPref);
    }
  }
#endif

  if (cv) {
    bool inf = cv->isInfinite();
    m_btnFormatInfinite->setChecked(inf);
    m_btnFormatA4->setChecked(!inf);
    m_btnInputPen->setChecked(m_penOnlyMode);
    m_btnInputTouch->setChecked(!m_penOnlyMode);
    // App theme (NoteChrome), not canvas paper — Hell lightens chrome + Struktur.
    const bool isDark = NoteChrome::isDark();
    m_btnColorDark->setChecked(isDark);
    m_btnColorWhite->setChecked(!isDark);
    int styleId = (int)cv->pageStyle();
    QAbstractButton *styleBtn = m_grpPageStyle->button(styleId);
    if (styleBtn)
      styleBtn->setChecked(true);
    m_sliderGridSpacing->blockSignals(true);
    m_sliderGridSpacing->setValue(cv->gridSize());
    m_sliderGridSpacing->blockSignals(false);
  } else if (editor) {
    m_btnFormatInfinite->setChecked(false);
    m_btnFormatA4->setChecked(true);
    m_btnInputPen->setChecked(m_penOnlyMode);
    m_btnInputTouch->setChecked(!m_penOnlyMode);
    const bool isDark = NoteChrome::isDark();
    if (m_btnColorDark)
      m_btnColorDark->setChecked(isDark);
    if (m_btnColorWhite)
      m_btnColorWhite->setChecked(!isDark);
    Q_UNUSED(a4Note);
  } else {
    const bool isDark = NoteChrome::isDark();
    if (m_btnColorDark)
      m_btnColorDark->setChecked(isDark);
    if (m_btnColorWhite)
      m_btnColorWhite->setChecked(!isDark);
  }
  ModernToolbar *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
  if (tb) {
    if (tb->currentStyle() == ModernToolbar::Normal) {
      m_comboToolbarStyle->setCurrentIndex(0);
    } else {
      if (tb->radialType() == ModernToolbar::FullCircle)
        m_comboToolbarStyle->setCurrentIndex(1);
      else
        m_comboToolbarStyle->setCurrentIndex(2);
    }
    if (m_sliderToolbarScale)
      m_sliderToolbarScale->setValue(tb->scale() * 100);
  }
}

void MainWindow::onEditorNoteOverflowMenu() {
  if (!m_editorTabs)
    return;

#ifdef Q_OS_ANDROID
  QWidget *anchor = m_btnAndroidToolbarExport;
#else
  QWidget *anchor = m_btnEditorNoteOverflow;
#endif
  if (!anchor)
    return;

  if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())) {
    editor->showOverflowMenuFromAnchor(anchor);
    return;
  }

  // Infinite CanvasView notes: previously Android header ⋯ was a dead button
  // because only NoteEditor was handled. Offer the working in-window actions.
  CanvasView *cv = getCurrentCanvas();
  if (!cv)
    return;

  const QPoint globalPos =
      anchor->mapToGlobal(QPoint(anchor->width() / 2, anchor->height()));
  QList<BlopInWindowMenu::Item> items;
  items.append({QStringLiteral("Optionen && Tags…"),
                SelectionMenuIcons::gearIcon(),
                [this]() { setPageSettingsOverlayVisible(true); },
                false, false, false, QStringLiteral("settings_pill")});
  items.append({QString(), QIcon(), {}, false, true});
  items.append({QStringLiteral("An Breite anpassen"),
                SelectionMenuIcons::fitWidthIcon(),
                [this, cv]() {
                  if (cv) {
                    cv->fitToWidth();
                    updateNoteBottomChrome();
                  }
                }});
  items.append({QStringLiteral("Ganze Seite / Inhalt"),
                SelectionMenuIcons::fitPageIcon(),
                [this, cv]() {
                  if (cv) {
                    cv->fitPage();
                    updateNoteBottomChrome();
                  }
                },
                false, false, false, QStringLiteral("fit_page")});
#ifdef Q_OS_ANDROID
  items.append({QString(), QIcon(), {}, false, true});
  items.append({QStringLiteral("Als PDF exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString dir = QStandardPaths::writableLocation(
                      QStandardPaths::DocumentsLocation);
                  QDir().mkpath(dir);
                  const QString path =
                      dir +
                      QStringLiteral("/Blop_%1.pdf")
                          .arg(QDateTime::currentDateTime().toString(
                              QStringLiteral("yyyyMMdd_HHmmss")));
                  const bool ok = cv->exportToPDF(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("PDF gespeichert:\n%1").arg(path)
                         : QStringLiteral("PDF-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("file_output")});
  items.append({QStringLiteral("Als Bild exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString dir = QStandardPaths::writableLocation(
                      QStandardPaths::PicturesLocation);
                  QDir().mkpath(dir);
                  const QString path =
                      dir +
                      QStringLiteral("/Blop_%1.png")
                          .arg(QDateTime::currentDateTime().toString(
                              QStringLiteral("yyyyMMdd_HHmmss")));
                  const bool ok = cv->exportToImage(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("Bild gespeichert:\n%1").arg(path)
                         : QStringLiteral("Bild-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("image")});
  items.append({QStringLiteral("PDF importieren"), QIcon(), [this, cv]() {
                  if (!cv)
                    return;
                  AndroidContentPicker::instance().pickOpen(
                      {QStringLiteral("application/pdf")},
                      [this, cv](const QString &localPath) {
                        if (localPath.isEmpty() || !cv)
                          return;
                        const bool ok = cv->importPdfIntoCanvas(localPath);
                        BlopDialogs::notify(
                            this,
                            ok ? QStringLiteral("Importiert")
                               : QStringLiteral("Fehler"),
                            ok ? QStringLiteral(
                                     "PDF wurde in die unendliche Seite "
                                     "eingefügt.")
                               : QStringLiteral(
                                     "PDF konnte nicht importiert werden."));
                      });
                },
                false, false, false, QStringLiteral("file_input")});
  BlopInWindowMenu::show(this, globalPos, items,
                         BlopOverlay::Context::Editor);
#else
  // Desktop infinite: same export/options actions as the floating ⋯.
  items.append({QString(), QIcon(), {}, false, true});
  items.append({QStringLiteral("Als PDF exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString path = QFileDialog::getSaveFileName(
                      this, QStringLiteral("Als PDF exportieren"),
                      QStandardPaths::writableLocation(
                          QStandardPaths::DocumentsLocation) +
                          QStringLiteral("/Blop.pdf"),
                      QStringLiteral("PDF Dokument (*.pdf)"));
                  if (path.isEmpty())
                    return;
                  const bool ok = cv->exportToPDF(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("PDF gespeichert:\n%1").arg(path)
                         : QStringLiteral("PDF-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("file_output")});
  items.append({QStringLiteral("Als Bild exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString path = QFileDialog::getSaveFileName(
                      this, QStringLiteral("Als Bild exportieren"),
                      QStandardPaths::writableLocation(
                          QStandardPaths::PicturesLocation) +
                          QStringLiteral("/Blop.png"),
                      QStringLiteral("PNG Bild (*.png)"));
                  if (path.isEmpty())
                    return;
                  const bool ok = cv->exportToImage(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("Bild gespeichert:\n%1").arg(path)
                         : QStringLiteral("Bild-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("image")});
  BlopInWindowMenu::show(this, globalPos, items,
                         BlopOverlay::Context::Editor);
#endif
}

void MainWindow::onTogglePageManager() {
#ifndef Q_OS_ANDROID
  if (m_pageBookmarkRail) {
    setPageBookmarkRailPref(!m_pageBookmarkRailPref);
    return;
  }
  if (m_pageThumbnailSidebar && m_noteLeftRail) {
    const bool on = !m_noteLeftRail->pagesExpanded();
    m_noteLeftRail->setPagesExpanded(on);
    if (on) {
      m_pageThumbnailSidebar->setCollapsed(false);
      m_pageThumbnailSidebar->show();
      m_pageThumbnailSidebar->rebuild();
    } else {
      m_pageThumbnailSidebar->setCollapsed(true);
      m_pageThumbnailSidebar->hide();
    }
    positionNoteChrome();
    return;
  }
  if (m_pageThumbnailSidebar && m_pageThumbnailSidebar->isVisible()) {
    m_pageThumbnailSidebar->setCollapsed(true);
    m_pageThumbnailSidebar->hide();
    positionNoteChrome();
    return;
  }
#endif
  if (!m_pageManager)
    return;
  if (m_pageManager->isVisible()) {
    m_pageManager->hide();
  } else {
    if (m_isSidebarOpen)
      animateSidebar(false);
    m_pageManager->raise();
    QWidget *current = m_editorTabs->currentWidget();
    MultiPageNoteView *mpv = nullptr;
    if (NoteEditor *editor = qobject_cast<NoteEditor *>(current)) {
      mpv = editor->view();
    } else {
      mpv = qobject_cast<MultiPageNoteView *>(current);
    }
    if (mpv) {
      m_pageManager->setNoteView(mpv);
      // v3.16.1: scrollToPage now takes a `bool animate=true` default arg, so
      // the bare member-function pointer no longer matches the int-only signal
      // signature. Wrap in a lambda that explicitly passes animate=true.
      QObject::disconnect(m_pageManager, &PageManager::pageSelected, nullptr,
                          nullptr);
      connect(m_pageManager, &PageManager::pageSelected, mpv,
              [mpv](int idx) { mpv->scrollToPage(idx, true); });
      QObject::disconnect(m_pageManager, &PageManager::pageOrderChanged, nullptr,
                          nullptr);
      connect(m_pageManager, &PageManager::pageOrderChanged, [mpv, this]() {
        if (mpv->onSaveRequested && mpv->note())
          mpv->onSaveRequested(mpv->note());
      });
      m_pageManager->show();
      m_pageManager->refreshThumbnails();
    }
    // Non-A4 (infinite / Struktur): stay quiet — no dead-end "Nicht verfügbar".
  }
}

namespace {
bool sameNotePath(const QString &a, const QString &b) {
  if (a.isEmpty() || b.isEmpty())
    return false;
  const QFileInfo fa(a);
  const QFileInfo fb(b);
  const QString ca = fa.exists() ? fa.canonicalFilePath() : fa.absoluteFilePath();
  const QString cb = fb.exists() ? fb.canonicalFilePath() : fb.absoluteFilePath();
  return ca.compare(cb, Qt::CaseInsensitive) == 0;
}
} // namespace

void MainWindow::openNotePath(const QString &absolutePath) {
  if (absolutePath.isEmpty() || StoragePrefs::isNonFilesystemPath(absolutePath) ||
      !QFile::exists(absolutePath)) {
    qWarning() << "openNotePath: missing file" << absolutePath;
    const QString name =
        absolutePath.isEmpty()
            ? QStringLiteral("(leer)")
            : QFileInfo(absolutePath).fileName();
    BlopDialogs::notify(
        this, QStringLiteral("Notiz nicht gefunden"),
        QStringLiteral(
            "Die Datei „%1“ ist nicht mehr vorhanden oder der Pfad ist ungültig.\n"
            "Sie wurde vielleicht verschoben, umbenannt oder gelöscht.")
            .arg(name));
    return;
  }
  const QString abs = QFileInfo(absolutePath).absoluteFilePath();
  // Focus an already-open editor tab (Struktur embeds / re-open).
  if (m_editorTabs) {
    for (int i = 0; i < m_editorTabs->count(); ++i) {
      QWidget *w = m_editorTabs->widget(i);
      if (!w)
        continue;
      QString tabPath = w->property("filePath").toString();
      if (tabPath.isEmpty()) {
        if (auto *cv = w->findChild<CanvasView *>())
          tabPath = cv->property("filePath").toString();
      }
      if (!sameNotePath(tabPath, abs))
        continue;
      m_editorTabs->setCurrentIndex(i);
      if (m_documentTabBar)
        m_documentTabBar->setCurrentIndex(i);
      if (auto *se = qobject_cast<StrukturNoteEditor *>(w))
        se->refreshAllEmbeds();
      else if (auto *ne = qobject_cast<NoteEditor *>(w)) {
        if (ne->view() && m_pendingOpenPageIndex >= 0) {
          const int page = m_pendingOpenPageIndex;
          m_pendingOpenPageIndex = -1;
          QTimer::singleShot(0, ne->view(), [v = ne->view(), page]() {
            if (v)
              v->scrollToPage(page, true);
          });
        }
        switchToEditorChrome();
      }
      switchToApp(true);
      if (m_rightStack) {
        const int editorIdx = m_rightStack->indexOf(m_editorContainer);
        if (editorIdx >= 0)
          m_rightStack->setCurrentIndex(editorIdx);
      }
      return;
    }
  }
  if (!m_fileModel) {
    qWarning() << "openNotePath: file model not ready";
    return;
  }
  // Ensure Notes mode + overview root can resolve the index.
  if (m_modeSelector && m_modeSelector->currentIndex() != 0) {
    QSignalBlocker blocker(m_modeSelector);
    m_modeSelector->setCurrentIndex(0);
    applyModeChange(0);
  }
  // Do not setRootPath here: that would retarget the library at .blop-embeds.
  QModelIndex parentIdx =
      m_fileModel->index(QFileInfo(abs).absolutePath());
  if (parentIdx.isValid() && m_fileModel->canFetchMore(parentIdx))
    m_fileModel->fetchMore(parentIdx);
  QModelIndex openIdx = m_fileModel->index(abs);
  if (!openIdx.isValid())
    openIdx = m_fileModel->index(absolutePath);
  if (openIdx.isValid()) {
    onFileDoubleClicked(openIdx);
    return;
  }
  // Hidden embed notes are often not in the model yet. Open .bnote directly.
  if (QFileInfo(abs).suffix().compare(QLatin1String("bnote"),
                                      Qt::CaseInsensitive) == 0) {
    if (!m_openingNotePath.isEmpty())
      return;
    m_openingNotePath = abs;
    setLibraryBusy(true, QStringLiteral("Notiz wird geladen…"));
    QPointer<MainWindow> self(this);
    const QString fileName = QFileInfo(abs).fileName();
    m_noteManager.loadNoteAsync(
        abs, [self, abs, fileName](bool ok, Note note) {
          if (!self)
            return;
          self->m_openingNotePath.clear();
          self->setLibraryBusy(false);
          if (!ok) {
            BlopDialogs::notify(
                self, QStringLiteral("Notiz öffnen"),
                QStringLiteral("Datei konnte nicht geladen werden:\n%1")
                    .arg(abs));
            return;
          }
          self->openLoadedA4Note(abs, fileName, std::move(note));
          self->switchToEditorChrome();
          self->syncStrukturBackPill();
        });
    return;
  }
  qWarning() << "openNotePath: cannot resolve model index for" << absolutePath;
}

#ifndef Q_OS_ANDROID
namespace {

QString thoughtLinksStorePath(const QString &hubPath) {
  return QFileInfo(hubPath).absolutePath() +
         QStringLiteral("/.Gedankenfäden-links.json");
}

QStringList loadThoughtLinks(const QString &hubPath) {
  QFile f(thoughtLinksStorePath(hubPath));
  if (!f.open(QIODevice::ReadOnly))
    return {};
  const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
  if (!doc.isObject())
    return {};
  const QJsonArray arr = doc.object().value(QStringLiteral("links")).toArray();
  QStringList out;
  for (const QJsonValue &v : arr) {
    const QString p = QFileInfo(v.toString()).absoluteFilePath();
    if (!p.isEmpty() && QFileInfo::exists(p) && !out.contains(p))
      out.append(p);
  }
  return out;
}

void saveThoughtLinks(const QString &hubPath, const QStringList &paths) {
  QJsonArray arr;
  for (const QString &p : paths) {
    const QString abs = QFileInfo(p).absoluteFilePath();
    if (!abs.isEmpty())
      arr.append(abs);
  }
  QJsonObject root;
  root.insert(QStringLiteral("links"), arr);
  QFile f(thoughtLinksStorePath(hubPath));
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
    return;
  f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

class ThoughtThreadsGraphHost : public QWidget {
public:
  explicit ThoughtThreadsGraphHost(MainWindow *mw, const QString &hubPath,
                                   QWidget *parent = nullptr)
      : QWidget(parent), m_mw(mw), m_hubPath(hubPath) {
    setMinimumSize(UiScale::dp(440), UiScale::dp(340));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::ArrowCursor);
    setContextMenuPolicy(Qt::DefaultContextMenu);
    m_pinned = loadThoughtLinks(hubPath);
    rebuildNodes();
  }

  QStringList pinnedPaths() const { return m_pinned; }

  bool addLink(const QString &path) {
    const QString abs = QFileInfo(path).absoluteFilePath();
    if (abs.isEmpty() || !QFileInfo::exists(abs) || QFileInfo(abs).isDir())
      return false;
    const QString hubAbs = QFileInfo(m_hubPath).absoluteFilePath();
    if (QString::compare(abs, hubAbs, Qt::CaseInsensitive) == 0)
      return false;
    if (m_pinned.contains(abs))
      return false;
    m_pinned.append(abs);
    saveThoughtLinks(m_hubPath, m_pinned);
    rebuildNodes();
    update();
    return true;
  }

  bool removeLink(const QString &path) {
    const QString abs = QFileInfo(path).absoluteFilePath();
    if (!m_pinned.removeAll(abs))
      return false;
    saveThoughtLinks(m_hubPath, m_pinned);
    rebuildNodes();
    update();
    return true;
  }

protected:
  void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);
    layoutNodes();
  }

  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor ink = BlopTheme::textPrimary();
    const QColor muted = BlopTheme::textSecondary();
    const QColor accent = BlopTheme::accentPrimary();
    const QColor soft = BlopTheme::surfaceMuted();
    const QColor line = BlopTheme::borderSubtle();

    p.fillRect(rect(), soft);

    const QPointF hub = m_hubRect.center();
    p.setPen(QPen(line, 1.5));
    for (const Node &n : m_nodes) {
      if (n.isHub)
        continue;
      p.setPen(QPen(n.pinned ? accent : line, n.pinned ? 2.0 : 1.5));
      p.drawLine(hub, n.rect.center());
    }

    auto drawNode = [&](const Node &n) {
      const QRectF r = n.rect;
      p.setPen(QPen(n.isHub ? accent : (n.pinned ? accent : line),
                    n.isHub || n.pinned ? 2.0 : 1.0));
      p.setBrush(n.isHub ? accent.lighter(145) : BlopTheme::surfaceElevated());
      p.drawRoundedRect(r, UiScale::dp(12), UiScale::dp(12));
      p.setPen(n.isHub ? accent.darker(140) : ink);
      QFont f = font();
      f.setBold(n.isHub || n.pinned);
      f.setPixelSize(UiScale::dp(n.isHub ? 13 : 11));
      p.setFont(f);
      p.drawText(r.adjusted(UiScale::dp(8), UiScale::dp(4), -UiScale::dp(8),
                            -UiScale::dp(4)),
                 Qt::AlignCenter | Qt::TextWordWrap, n.title);
    };

    for (const Node &n : m_nodes) {
      if (!n.isHub)
        drawNode(n);
    }
    for (const Node &n : m_nodes) {
      if (n.isHub)
        drawNode(n);
    }

    p.setPen(muted);
    QFont hint = font();
    hint.setPixelSize(UiScale::dp(11));
    p.setFont(hint);
    p.drawText(QRect(UiScale::dp(12), height() - UiScale::dp(28),
                     width() - UiScale::dp(24), UiScale::dp(20)),
               Qt::AlignCenter,
               QStringLiteral(
                   "Klick öffnet · Rechtsklick löst Verknüpfung · Hub = Leinwand"));
  }

  void mousePressEvent(QMouseEvent *e) override {
    if (!m_mw || e->button() != Qt::LeftButton)
      return;
    for (const Node &n : m_nodes) {
      if (n.isHub || !n.rect.contains(e->position()))
        continue;
      if (!n.path.isEmpty())
        m_mw->openNotePath(n.path);
      return;
    }
  }

  void contextMenuEvent(QContextMenuEvent *e) override {
    for (const Node &n : m_nodes) {
      if (n.isHub || !n.pinned || !n.rect.contains(e->pos()))
        continue;
      QMenu menu(this);
      menu.setStyleSheet(blopWebMenuStyleSheet());
      QAction *rm = menu.addAction(QStringLiteral("Verknüpfung entfernen"));
      if (menu.exec(e->globalPos()) == rm)
        removeLink(n.path);
      return;
    }
  }

private:
  struct Node {
    QString path;
    QString title;
    QRectF rect;
    bool isHub{false};
    bool pinned{false};
  };

  void rebuildNodes() {
    m_nodes.clear();
    Node hub;
    hub.title = QStringLiteral("Gedankenfäden");
    hub.path = m_hubPath;
    hub.isHub = true;
    m_nodes.append(hub);

    QStringList paths = m_pinned;
    for (const QString &f : LibraryOrgStore::favoritePaths()) {
      if (!paths.contains(f))
        paths.append(f);
    }
    for (const QString &r : LibraryOrgStore::recentPaths(12)) {
      if (!paths.contains(r))
        paths.append(r);
    }

    const QString hubAbs = QFileInfo(m_hubPath).absoluteFilePath();
    int added = 0;
    for (const QString &raw : paths) {
      if (added >= 12)
        break;
      const QString abs = QFileInfo(raw).absoluteFilePath();
      if (abs.isEmpty() || !QFileInfo::exists(abs) || QFileInfo(abs).isDir())
        continue;
      if (QString::compare(abs, hubAbs, Qt::CaseInsensitive) == 0)
        continue;
      if (QFileInfo(abs).fileName().startsWith(QLatin1String("Gedankenfäden")))
        continue;
      Node n;
      n.path = abs;
      n.title = QFileInfo(abs).completeBaseName();
      if (n.title.isEmpty())
        n.title = QFileInfo(abs).fileName();
      n.pinned = m_pinned.contains(abs);
      m_nodes.append(n);
      ++added;
    }
    layoutNodes();
  }

  void layoutNodes() {
    if (m_nodes.isEmpty())
      return;
    const QRectF area = QRectF(rect()).adjusted(UiScale::dp(16), UiScale::dp(16),
                                                -UiScale::dp(16),
                                                -UiScale::dp(36));
    const QPointF c = area.center();
    const qreal hubW = UiScale::dp(128);
    const qreal hubH = UiScale::dp(48);
    m_hubRect = QRectF(c.x() - hubW / 2, c.y() - hubH / 2, hubW, hubH);
    m_nodes[0].rect = m_hubRect;

    const int satellites = m_nodes.size() - 1;
    if (satellites <= 0)
      return;
    const qreal rx = qMax(qreal(UiScale::dp(110)), area.width() * 0.38);
    const qreal ry = qMax(qreal(UiScale::dp(90)), area.height() * 0.34);
    const qreal nw = UiScale::dp(104);
    const qreal nh = UiScale::dp(44);
    for (int i = 0; i < satellites; ++i) {
      const qreal tau = 6.28318530717958647692; // 2π
      const qreal ang = -1.57079632679489661923 + (tau * i) / qMax(1, satellites);
      const QPointF pt(c.x() + rx * qCos(ang), c.y() + ry * qSin(ang));
      m_nodes[i + 1].rect =
          QRectF(pt.x() - nw / 2, pt.y() - nh / 2, nw, nh);
    }
  }

  MainWindow *m_mw{nullptr};
  QString m_hubPath;
  QStringList m_pinned;
  QRectF m_hubRect;
  QVector<Node> m_nodes;
};

} // namespace

void MainWindow::openThoughtThreadsCanvas() {
  const QString dir = noteWriteDirectory();
  if (dir.isEmpty()) {
    BlopDialogs::notify(this, QStringLiteral("Gedankenfäden"),
                        QStringLiteral("Kein Notizordner verfügbar."));
    return;
  }
  const QString path = dir + QStringLiteral("/Gedankenfäden.blop");
  if (!QFile::exists(path)) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
      BlopDialogs::notify(
          this, QStringLiteral("Gedankenfäden"),
          QStringLiteral("Leinwand konnte nicht angelegt werden:\n%1").arg(path));
      return;
    }
    QDataStream out(&file);
    out << (quint32)0xB10B0005;
    out << true; // infinite canvas
    out << (qint32)PageStyle::Dotted;
    out << (qint32)40;
    out << UIStyles::PageBackground;
    out << (int)0;
    out << (qint32)0;
    file.close();
    mirrorNoteIfNeeded(path);
  }
  const QString abs = QFileInfo(path).absoluteFilePath();
  openNotePath(abs);
  if (m_libraryIconRail)
    m_libraryIconRail->setActiveId(QStringLiteral("network"));

  QDialog dlg(this);
  dlg.setWindowTitle(QStringLiteral("Gedankenfäden"));
  dlg.setModal(true);
  dlg.setMinimumSize(UiScale::dp(520), UiScale::dp(420));
  auto *lay = new QVBoxLayout(&dlg);
  lay->setContentsMargins(UiScale::dp(12), UiScale::dp(12), UiScale::dp(12),
                          UiScale::dp(12));
  lay->setSpacing(UiScale::dp(8));
  auto *title = new QLabel(QStringLiteral("Dein Notiz-Graph"), &dlg);
  title->setStyleSheet(QStringLiteral(
      "font-size: 16px; font-weight: 700; background: transparent;"));
  lay->addWidget(title);
  auto *sub = new QLabel(
      QStringLiteral(
          "Verknüpfte Notizen (gespeichert) plus Favoriten und Zuletzt — "
          "Klick öffnet, Rechtsklick entfernt eine Verknüpfung."),
      &dlg);
  sub->setWordWrap(true);
  sub->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; background: transparent;")
                         .arg(BlopTheme::textSecondary().name(QColor::HexRgb)));
  lay->addWidget(sub);
  auto *graph = new ThoughtThreadsGraphHost(this, abs, &dlg);
  lay->addWidget(graph, 1);

  auto *row = new QHBoxLayout();
  auto *btnAdd = new QPushButton(QStringLiteral("Notiz verknüpfen…"), &dlg);
  btnAdd->setCursor(Qt::PointingHandCursor);
  QObject::connect(btnAdd, &QPushButton::clicked, &dlg, [this, graph, &dlg]() {
    const QString pick = QFileDialog::getOpenFileName(
        &dlg, QStringLiteral("Notiz verknüpfen"), noteWriteDirectory(),
        QStringLiteral("Blop-Notizen (*.bnote *.blop *.struct);;Alle Dateien (*)"));
    if (pick.isEmpty())
      return;
    if (!graph->addLink(pick)) {
      BlopDialogs::notify(
          &dlg, QStringLiteral("Gedankenfäden"),
          QStringLiteral("Notiz konnte nicht verknüpft werden "
                         "(bereits verknüpft oder ungültig)."));
    }
  });
  row->addWidget(btnAdd);
  row->addStretch(1);
  auto *bbox = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
  bbox->button(QDialogButtonBox::Close)->setText(QStringLiteral("Schließen"));
  row->addWidget(bbox);
  lay->addLayout(row);
  QObject::connect(bbox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  QObject::connect(bbox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  BlopModal::execBlocking(this, &dlg);
}
#endif

#ifndef Q_OS_ANDROID
QString MainWindow::assistantIpc(const QString &message) {
  const QString msg = message.trimmed();
  auto tabIndex = [this](const QString &path) -> int {
    if (!m_editorTabs || path.isEmpty())
      return -1;
    const QString abs = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < m_editorTabs->count(); ++i) {
      QWidget *w = m_editorTabs->widget(i);
      if (!w)
        continue;
      QString tabPath = w->property("filePath").toString();
      if (tabPath.isEmpty()) {
        if (auto *cv = w->findChild<CanvasView *>())
          tabPath = cv->property("filePath").toString();
      }
      if (sameNotePath(tabPath, abs))
        return i;
    }
    return -1;
  };
  auto stateFor = [&](const QString &path) -> QString {
    const int idx = tabIndex(path);
    if (idx < 0)
      return QStringLiteral("CLOSED");
    const bool current = m_editorTabs && m_editorTabs->currentIndex() == idx;
    const bool pending =
        current && ((m_autoSaveTimer && m_autoSaveTimer->isActive()) ||
                    (m_a4SaveDebounce && m_a4SaveDebounce->isActive()));
    return pending ? QStringLiteral("DIRTY") : QStringLiteral("CLEAN");
  };
  if (msg.startsWith(QLatin1String("STATUS ")))
    return stateFor(msg.mid(7).trimmed());
  if (msg.startsWith(QLatin1String("CLOSE "))) {
    const int idx = tabIndex(msg.mid(6).trimmed());
    if (idx >= 0)
      closeEditorTabAt(idx);
    return QStringLiteral("OK");
  }
  if (msg.startsWith(QLatin1String("OPENFILE "))) {
    // Second launch with a file argument: focus the window and show the note
    // without closing/reloading an already open tab.
    const QString path = msg.mid(9).trimmed();
    DesktopDeepLink::bringWindowToFront(this);
    const int idx = tabIndex(path);
    if (idx >= 0 && m_editorTabs)
      m_editorTabs->setCurrentIndex(idx);
    else if (QFileInfo::exists(path))
      openNotePath(path);
    return QStringLiteral("OK");
  }
  if (msg.startsWith(QLatin1String("OPEN "))) {
    const QString path = msg.mid(5).trimmed();
    if (stateFor(path) == QLatin1String("DIRTY"))
      return QStringLiteral("DIRTY");
    const int idx = tabIndex(path);
    if (idx >= 0)
      closeEditorTabAt(idx);
    DesktopDeepLink::bringWindowToFront(this);
    openNotePath(path);
    return QStringLiteral("OK");
  }
  handleDesktopDeepLinkMessage(msg);
  return QStringLiteral("OK");
}

void MainWindow::handleDesktopDeepLinkMessage(const QString &message) {
  const QString msg = message.trimmed();
  DesktopDeepLink::bringWindowToFront(this);
  if (msg.isEmpty() || msg == QLatin1String("ACTIVATE"))
    return;
  if (!msg.startsWith(QStringLiteral("blop:"), Qt::CaseInsensitive))
    return;
  const QUrl url(msg);
  GoogleAuthManager::instance().handleDesktopOAuthDeepLink(url);

  // Let the Study/login web page show a "completing login" indicator while
  // the desktop bridge claim is polled.
  runStudyJavaScript(QStringLiteral(
      "try { document.dispatchEvent(new CustomEvent('blop-oauth-pending')); }"
      "catch (e) { console.error('blop-oauth-pending dispatch failed', e); }"));
}
#endif

void MainWindow::onFileDoubleClicked(const QModelIndex &index) {
  BlopDiag::recordUiAction(QStringLiteral("open_note"));
  if (m_fileModel->isDir(index)) {
    navigateLibraryToPath(m_fileModel->filePath(index));
  } else {
    QString path = m_fileModel->filePath(index);
    if (!path.contains(QLatin1String("/.blop-embeds/")) &&
        !path.contains(QLatin1String("\\.blop-embeds\\")))
      LibraryOrgStore::touchRecent(path);
    QString fileName = index.data().toString();
    bool isBinary = false;
    {
      QFile f(path);
      if (f.open(QIODevice::ReadOnly)) {
        QDataStream in(&f);
        quint32 magic;
        in >> magic;
        if (magic == 0xB10B0001 || magic == 0xB10B0002 || magic == 0xB10B0003 ||
            magic == 0xB10B0004 || magic == 0xB10B0005)
          isBinary = true;
        f.close();
      }
    }
    if (!isBinary && path.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive))
      isBinary = true;

    if (isBinary) {
      CanvasView *canvas = new CanvasView(this);

      // WICHTIG: Manager verbinden
      if (m_toolManager)
        canvas->setToolManager(m_toolManager);

      canvas->setPenColor(m_penColor);
      canvas->setPenWidth(m_penWidth);
      canvas->setPenMode(m_penOnlyMode);
      canvas->setFilePath(path);
      canvas->loadFromFile();
      connect(canvas, &CanvasView::contentModified, this,
              &MainWindow::onContentModified);

      // Wrapper widget so we can overlay a 3-dot action button on top of the canvas
      QWidget *canvasWrapper = new QWidget(this);
      canvasWrapper->setContentsMargins(0,0,0,0);
      canvasWrapper->setStyleSheet(
          QStringLiteral("background-color: %1;")
              .arg(NoteChrome::canvasBg().name(QColor::HexRgb)));
      QVBoxLayout *cwLay = new QVBoxLayout(canvasWrapper);
      cwLay->setContentsMargins(0,0,0,0);
      cwLay->setSpacing(0);
      cwLay->addWidget(canvas);

#ifndef Q_OS_ANDROID
      // Floating 3-dot note action button (top-right, pinned via Move).
      // Desktop-only: on Android the same actions are exposed via
      // m_btnAndroidToolbarExport (header `more_pill`) which calls into
      // MainWindow::onEditorNoteOverflowMenu -> NoteEditor::showOverflowMenuFromAnchor.
      // Keeping the canvas-floating button on Android would (a) duplicate the
      // header `more_pill` visually and (b) crash because the click handler
      // below uses menu->exec / QFileDialog / QMessageBox / QInputDialog,
      // which are all top-level widgets on Android's single-window surface.
      QPushButton *noteBtn = new QPushButton("\u22EF", canvasWrapper);
      noteBtn->setFixedSize(36, 36);
      noteBtn->setCursor(Qt::PointingHandCursor);
      noteBtn->setToolTip("Notiz-Aktionen");
      noteBtn->setAttribute(Qt::WA_TranslucentBackground);
      noteBtn->setStyleSheet(
          "QPushButton {"
          "  background: rgba(30,30,50,0.80);"
          "  border: 1px solid rgba(108,92,231,0.55);"
          "  border-radius: 8px; color: #A0A0C8;"
          "  font-size: 18px; font-weight: 700;"
          "}"
          "QPushButton:hover {"
          "  background: rgba(108,92,231,0.90);"
          "  color: white;"
          "}");
      noteBtn->raise();
      // Position it once the wrapper is laid out
      QObject::connect(canvas, &QGraphicsView::destroyed, noteBtn, [noteBtn](){
          noteBtn->deleteLater();
      });
      // We use a real-time resize connection through an event filter lambda wrapper:
      auto *posUpdater = new QObject(canvasWrapper);
      QObject::connect(canvasWrapper, &QWidget::destroyed, posUpdater, [posUpdater](){
          posUpdater->deleteLater();
      });
      // Position on first show via single-shot timer
      QTimer::singleShot(0, noteBtn, [noteBtn, canvasWrapper](){
          noteBtn->move(canvasWrapper->width() - noteBtn->width() - 12, 12);
          noteBtn->raise();
      });
      QString capPath = path;
      connect(noteBtn, &QPushButton::clicked, this, [this, canvas, capPath](){
          QMenu *menu = new QMenu(this);
          menu->setAttribute(Qt::WA_DeleteOnClose);
          menu->setStyleSheet(BlopOverlay::menuQss());
          const QColor menuInk = BlopOverlay::textPrimary();
          auto *actLayout = menu->addAction(
              createModernIcon(QStringLiteral("layout_rows"), menuInk),
              QStringLiteral("Seitenlayout..."));
          auto *actOptions = menu->addAction(
              createModernIcon(QStringLiteral("settings_pill"), menuInk),
              QStringLiteral("Optionen && Tags..."));
          menu->addSeparator();
          auto *actPdf = menu->addAction(
              createModernIcon(QStringLiteral("file_output"), menuInk),
              QStringLiteral("Als PDF exportieren"));
          auto *actImg = menu->addAction(
              createModernIcon(QStringLiteral("image"), menuInk),
              QStringLiteral("Als Bild exportieren"));
          menu->addSeparator();
          auto *actImportPdf = menu->addAction(
              createModernIcon(QStringLiteral("file_input"), menuInk),
              QStringLiteral("PDF importieren"));
          auto *actShareUser = menu->addAction(
              createModernIcon(QStringLiteral("share"), menuInk),
              QStringLiteral("Mit Username teilen..."));
          auto *actCreateLink = menu->addAction(
              createModernIcon(QStringLiteral("link"), menuInk),
              QStringLiteral("Share-Link erstellen..."));
          auto *actImportLink = menu->addAction(
              createModernIcon(QStringLiteral("import"), menuInk),
              QStringLiteral("Datei aus Link importieren..."));
          auto *chosen = menu->exec(QCursor::pos());
          QFileInfo fi(capPath);
          if (chosen == actLayout || chosen == actOptions) {
              setPageSettingsOverlayVisible(true);
          } else if (chosen == actPdf) {
              QString out = QFileDialog::getSaveFileName(this, "Als PDF exportieren",
                  fi.baseName() + ".pdf", "PDF (*.pdf)");
              if (!out.isEmpty()) {
                  bool ok = canvas->exportToPDF(out);
                  if (ok) BlopDialogs::notify(this, QStringLiteral("Exportiert"),
                                              QStringLiteral("PDF gespeichert!"));
                  else    BlopDialogs::notify(this, QStringLiteral("Fehler"),
                                              QStringLiteral("PDF fehlgeschlagen."));
              }
          } else if (chosen == actImg) {
              QString out = QFileDialog::getSaveFileName(this, "Als Bild exportieren",
                  fi.baseName() + ".png", "Bilder (*.png *.jpg)");
              if (!out.isEmpty()) {
                  bool ok = canvas->exportToImage(out);
                  if (ok) BlopDialogs::notify(this, QStringLiteral("Exportiert"),
                                              QStringLiteral("Bild gespeichert!"));
                  else    BlopDialogs::notify(this, QStringLiteral("Fehler"),
                                              QStringLiteral("Bild fehlgeschlagen."));
              }
          } else if (chosen == actImportPdf) {
              QString in = QFileDialog::getOpenFileName(this, "PDF importieren",
                  QString(), "PDF (*.pdf)");
              if (!in.isEmpty()) {
                  bool ok = canvas->importPdfIntoCanvas(in);
                  if (ok) BlopDialogs::notify(this, QStringLiteral("Importiert"),
                                              QStringLiteral("PDF wurde in die unendliche Seite eingefügt."));
                  else    BlopDialogs::notify(this, QStringLiteral("Fehler"),
                                              QStringLiteral("PDF konnte nicht importiert werden."));
              }
          } else if (chosen == actShareUser) {
              const QString username =
                  QSettings("Blop", "BlopApp").value("username").toString().trimmed();
              if (username.isEmpty()) {
                  BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                                      QStringLiteral("Bitte zuerst in Blop Study anmelden."));
                  return;
              }
              const QString localPath = capPath;
              QString fileId = resolveCloudFileId(this, m_netManager, username, localPath);
              if (fileId.isEmpty()) {
                  fileId = BlopDialogs::promptText(
                      this, QStringLiteral("Cloud-Datei-ID"),
                      QStringLiteral("Datei-ID im Blop-Study-Cloudspeicher:"),
                      fi.baseName()).trimmed();
                  if (fileId.isEmpty()) return;
              } else {
                  BlopDialogs::notify(this, QStringLiteral("Cloud-Datei erkannt"),
                                      QStringLiteral("Automatisch erkannt: %1").arg(fileId));
              }
              const QString target = BlopDialogs::promptText(
                  this, QStringLiteral("Zielnutzer"),
                  QStringLiteral("Username des Empfängers:"), QString()).trimmed();
              if (target.isEmpty()) return;
              const QString message = BlopDialogs::promptText(
                  this, QStringLiteral("Nachricht (optional)"),
                  QStringLiteral("Begleitnachricht:"), QString());

              QNetworkRequest req(QUrl(kBlopStudyUrl + "/api/shares/username"));
              req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
              studySessionHeader(req);
              QJsonObject payload{
                  {"username", username},
                  {"file_id", fileId},
                  {"target_username", target},
                  {"message", message},
              };
              QNetworkReply *reply = m_netManager->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
              QEventLoop loop;
              connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
              loop.exec();
              const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
              const QByteArray raw = replyBody(reply);
              if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
                  BlopDialogs::notify(this, QStringLiteral("Teilen fehlgeschlagen"),
                                      QStringLiteral("Serverantwort (%1):\n%2")
                                          .arg(status).arg(QString::fromUtf8(raw)));
              } else {
                  BlopDialogs::notify(this, QStringLiteral("Request gesendet"),
                                      QStringLiteral("Die Freigabeanfrage wurde an den Zielnutzer gesendet."));
              }
              reply->deleteLater();
          } else if (chosen == actCreateLink) {
              const QString username =
                  QSettings("Blop", "BlopApp").value("username").toString().trimmed();
              if (username.isEmpty()) {
                  BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                                      QStringLiteral("Bitte zuerst in Blop Study anmelden."));
                  return;
              }
              const QString localPath = capPath;
              QString fileId = resolveCloudFileId(this, m_netManager, username, localPath);
              if (fileId.isEmpty()) {
                  fileId = BlopDialogs::promptText(
                      this, QStringLiteral("Cloud-Datei-ID"),
                      QStringLiteral("Datei-ID im Blop-Study-Cloudspeicher:"),
                      fi.baseName()).trimmed();
                  if (fileId.isEmpty()) return;
              } else {
                  BlopDialogs::notify(this, QStringLiteral("Cloud-Datei erkannt"),
                                      QStringLiteral("Automatisch erkannt: %1").arg(fileId));
              }
              bool ok = false;
              const int expiresDays = BlopDialogs::promptInt(
                  this, QStringLiteral("Gültigkeit"),
                  QStringLiteral("Link gültig für (Tage):"), 7, 1, 30, &ok);
              if (!ok) return;
              const int maxUses = BlopDialogs::promptInt(
                  this, QStringLiteral("Nutzungslimit"),
                  QStringLiteral("Maximale Nutzungen:"), 1, 1, 100, &ok);
              if (!ok) return;

              QNetworkRequest req(QUrl(kBlopStudyUrl + "/api/shares/link"));
              req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
              studySessionHeader(req);
              QJsonObject payload{
                  {"username", username},
                  {"file_id", fileId},
                  {"expires_in_days", expiresDays},
                  {"max_uses", maxUses},
              };
              QNetworkReply *reply = m_netManager->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
              QEventLoop loop;
              connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
              loop.exec();
              const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
              const QByteArray raw = replyBody(reply);
              if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
                  BlopDialogs::notify(this, QStringLiteral("Link fehlgeschlagen"),
                                      QStringLiteral("Serverantwort (%1):\n%2")
                                          .arg(status).arg(QString::fromUtf8(raw)));
                  reply->deleteLater();
                  return;
              }
              const QJsonDocument doc = QJsonDocument::fromJson(raw);
              const QString link = doc.object().value("url").toString();
              if (!link.isEmpty())
                  QGuiApplication::clipboard()->setText(link);
              BlopDialogs::notify(this, QStringLiteral("Link erstellt"),
                                  link.isEmpty()
                                      ? QStringLiteral("Share-Link wurde erstellt.")
                                      : QStringLiteral("Share-Link wurde erstellt und kopiert:\n%1").arg(link));
              reply->deleteLater();
          } else if (chosen == actImportLink) {
              const QString username =
                  QSettings("Blop", "BlopApp").value("username").toString().trimmed();
              if (username.isEmpty()) {
                  BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                                      QStringLiteral("Bitte zuerst in Blop Study anmelden."));
                  return;
              }
              QString linkOrToken = BlopDialogs::promptText(
                  this, QStringLiteral("Share-Link"),
                  QStringLiteral("Share-Link oder Token einfügen:"), QString()).trimmed();
              if (linkOrToken.isEmpty()) return;
              if (linkOrToken.contains(QStringLiteral("/"))) {
                  const QString marker = QStringLiteral("/share/");
                  const int pos = linkOrToken.lastIndexOf(marker);
                  if (pos >= 0) linkOrToken = linkOrToken.mid(pos + marker.size());
                  else linkOrToken = linkOrToken.section('/', -1).trimmed();
              }
              const QString targetFolderId = chooseCloudFolderId(this, m_netManager, username);
              if (targetFolderId.isEmpty()) return;

              const QString encodedToken = QString::fromUtf8(QUrl::toPercentEncoding(linkOrToken));
              QNetworkRequest req(QUrl(kBlopStudyUrl + "/api/shares/link/" + encodedToken + "/import"));
              req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
              studySessionHeader(req);
              QJsonObject payload{
                  {"username", username},
                  {"folder_id", targetFolderId},
              };
              QNetworkReply *reply = m_netManager->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
              QEventLoop loop;
              connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
              loop.exec();
              const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
              const QByteArray raw = replyBody(reply);
              if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
                  BlopDialogs::notify(this, QStringLiteral("Import fehlgeschlagen"),
                                      QStringLiteral("Serverantwort (%1):\n%2")
                                          .arg(status).arg(QString::fromUtf8(raw)));
              } else {
                  BlopDialogs::notify(this, QStringLiteral("Import erfolgreich"),
                                      QStringLiteral("Die geteilte Datei wurde in dein Konto importiert."));
              }
              reply->deleteLater();
          }
      });
#endif // !Q_OS_ANDROID

      m_editorTabs->addTab(canvasWrapper, fileName);
      m_editorTabs->setCurrentWidget(canvasWrapper);
      addNoteTab(QFileInfo(fileName).baseName());
    } else {
      QFileInfo fi(path);
      if (fi.suffix().toLower() == "struct") {
        // Reuse an already-open Struktur tab instead of duplicating.
        for (int i = 0; i < m_editorTabs->count(); ++i) {
          QWidget *w = m_editorTabs->widget(i);
          if (w && w->property("filePath").toString() ==
                       QFileInfo(path).absoluteFilePath()) {
            m_editorTabs->setCurrentIndex(i);
            if (m_documentTabBar)
              m_documentTabBar->setCurrentIndex(i);
            if (auto *se = qobject_cast<StrukturNoteEditor *>(w))
              se->refreshAllEmbeds();
            switchToStrukturChrome();
            return;
          }
        }
        auto *editor = new StrukturNoteEditor(this);
        editor->setProperty("filePath", QFileInfo(path).absoluteFilePath());
        editor->loadDocument(QFileInfo(path).absoluteFilePath());
        editor->onOpenEmbed = [this, source = QPointer<StrukturNoteEditor>(editor)](
                                  const QString &notePath, int pageIndex) {
          m_pendingOpenPageIndex = pageIndex;
          // A4 notes load async: remember the source first, resolve the tab
          // in syncStrukturBackPill() once the note is current.
          if (source)
            showStrukturBackPill(source, notePath);
          openNotePath(notePath);
        };
        editor->onCreateLinkedNote = [this, path](const QString &title) -> QString {
          QString safe = title;
          safe.replace(QLatin1Char('/'), QLatin1Char('_'))
              .replace(QLatin1Char('\\'), QLatin1Char('_'));
          if (safe.isEmpty())
            safe = QStringLiteral("Eingebettete Notiz");
          // Hide from the library: store under .blop-embeds next to the .struct.
          const QString parentDir = QFileInfo(path).absolutePath();
          const QString dir =
              parentDir + QLatin1Char('/') + QStringLiteral(".blop-embeds");
          QDir().mkpath(dir);
          QString outPath = dir + QLatin1Char('/') + safe + QStringLiteral(".bnote");
          int n = 1;
          while (QFileInfo::exists(outPath)) {
            outPath = dir + QLatin1Char('/') + safe + QStringLiteral(" (") +
                      QString::number(n++) + QStringLiteral(").bnote");
          }
          Note note;
          note.id = QUuid::createUuid().toString();
          note.title = title;
          NotePage p;
          p.paperColor = UIStyles::PageBackground;
          p.backgroundType = 1; // lined
          note.pages.append(p);
          if (!NoteManager::saveNote(note, outPath))
            return QString();
          mirrorNoteIfNeeded(outPath);
          return QFileInfo(outPath).absoluteFilePath();
        };
        editor->onAppendPage = [this](const QString &notePath) -> int {
          Note note;
          if (!NoteManager::loadNote(notePath, note))
            return -1;
          NotePage p;
          p.paperColor = UIStyles::PageBackground;
          p.backgroundType = note.pages.isEmpty() ? 1 : note.pages.last().backgroundType;
          if (!note.pages.isEmpty() && note.pages.last().paperColor.isValid())
            p.paperColor = note.pages.last().paperColor;
          note.pages.append(p);
          if (!NoteManager::saveNote(note, notePath))
            return -1;
          mirrorNoteIfNeeded(notePath);
          return note.pages.size() - 1;
        };
        m_editorTabs->addTab(editor, fileName);
        m_editorTabs->setCurrentWidget(editor);
        addNoteTab(QFileInfo(fileName).baseName());
        switchToStrukturChrome();
        return;
      } else if (fi.suffix().toLower() == "md" || fi.suffix().toLower() == "txt") {
        MarkdownEditor *mdEditor = new MarkdownEditor(this);
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
          mdEditor->setText(QString::fromUtf8(f.readAll()));
          f.close();
        }
        mdEditor->onSaveRequested = [path](const QString &text) {
          QFile f(path);
          if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            f.write(text.toUtf8());
            f.close();
          }
        };
        m_editorTabs->addTab(mdEditor, fileName);
        m_editorTabs->setCurrentWidget(mdEditor);
        addNoteTab(QFileInfo(fileName).baseName());
      } else {
        if (!m_openingNotePath.isEmpty())
          return;
        m_openingNotePath = path;
        setLibraryBusy(true, QStringLiteral("Notiz wird geladen…"));
        QPointer<MainWindow> self(this);
        m_noteManager.loadNoteAsync(
            path, [self, path, fileName](bool ok, Note note) {
              if (!self)
                return;
              self->m_openingNotePath.clear();
              self->setLibraryBusy(false);
              if (!ok) {
                BlopDialogs::notify(
                    self, QStringLiteral("Notiz öffnen"),
                    QStringLiteral("Datei konnte nicht geladen werden:\n%1")
                        .arg(path));
                return;
              }
              self->openLoadedA4Note(path, fileName, std::move(note));
              self->switchToEditorChrome();
              self->syncStrukturBackPill();
            });
        return;
      }
    }
    switchToEditorChrome();
  }
}

void MainWindow::flushPendingA4Save() {
  if (!pendingA4SaveValid()) return;
  if (m_a4SaveDebounce) m_a4SaveDebounce->stop();
  Note copy = *m_pendingA4SaveNote;
  const QString p = m_pendingA4SavePath;
  m_pendingA4SaveNote = nullptr;
  m_pendingA4SavePath.clear();
  saveA4Async(copy, p);
}

void MainWindow::onBackToOverview() {
  if (auto *view = currentNoteView())
    view->persistViewState(view->property("viewStateKey").toString());
  flushPendingA4Save();
  if (m_documentTabBar)
    m_documentTabBar->setNoteChromeMode(false);
  refreshNoteTitleChrome(false);
  applyLibraryNoteFrame(false);
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->hide();
  if (m_rightStack) {
    const int overviewIdx = m_rightStack->indexOf(m_overviewContainer);
#ifdef Q_OS_ANDROID
    m_rightStack->setCurrentIndex(overviewIdx);
#else
    crossfadeStackTo(m_rightStack, overviewIdx);
#endif
  }
  // Stay in Notes app when returning from editor; refresh dashboard if visible.
  if (m_shellStack && m_shellStack->currentIndex() == 0 && m_dashboardPage)
    m_dashboardPage->refresh();
  updateSidebarState();
  ensureNotesLibrarySidebar();
#ifdef Q_OS_ANDROID
  const auto transientOverlays = findChildren<QWidget *>(
      QStringLiteral("AndroidTransientOverlay"), Qt::FindDirectChildrenOnly);
  for (QWidget *overlay : transientOverlays) {
    if (overlay && overlay->isVisible())
      overlay->close();
  }
  syncAndroidHeaderGeometry(this);
  if (m_androidHeader)
    m_androidHeader->raise();
#endif
}
void MainWindow::assignTagsForNotePath(const QString &path) {
  assignTagsForNotePaths(QStringList{path});
}

void MainWindow::assignTagsForNotePaths(const QStringList &paths) {
  if (paths.isEmpty())
    return;
  const QString primary = paths.first();
  QStringList catalog = LibraryTagStore::catalog();
  if (catalog.isEmpty()) {
    LibraryTagStore::addTagToCatalog(QStringLiteral("Projekt"));
    LibraryTagStore::addTagToCatalog(QStringLiteral("Entwurf"));
    catalog = LibraryTagStore::catalog();
  }
  const QStringList current = LibraryTagStore::tagsForPath(primary);

  QDialog dlg(this);
  dlg.setWindowTitle(paths.size() > 1
                         ? QStringLiteral("Tags zuweisen (%1)").arg(paths.size())
                         : QStringLiteral("Tags zuweisen"));
  dlg.setModal(true);
  dlg.setMinimumWidth(UiScale::dp(280));
  auto *lay = new QVBoxLayout(&dlg);
  auto *hint = new QLabel(
      paths.size() > 1
          ? QStringLiteral(
                "Hake Tags an — sie gelten für alle %1 ausgewählten Notizen.")
                .arg(paths.size())
          : QStringLiteral(
                "Hake Tags an, um sie an diese Notiz zu hängen."),
      &dlg);
  hint->setWordWrap(true);
  lay->addWidget(hint);
  QList<QCheckBox *> boxes;
  for (const QString &tag : catalog) {
    auto *cb = new QCheckBox(tag, &dlg);
    for (const QString &c : current) {
      if (c.compare(tag, Qt::CaseInsensitive) == 0) {
        cb->setChecked(true);
        break;
      }
    }
    boxes.append(cb);
    lay->addWidget(cb);
  }
  auto *bbox =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  bbox->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Fertig"));
  bbox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Abbrechen"));
  lay->addWidget(bbox);
  QObject::connect(bbox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  QObject::connect(bbox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  if (BlopModal::execBlocking(this, &dlg) != QDialog::Accepted)
    return;
  QStringList next;
  for (QCheckBox *cb : boxes) {
    if (cb && cb->isChecked())
      next.append(cb->text());
  }
  for (const QString &path : paths) {
    if (path.isEmpty() || QFileInfo(path).isDir())
      continue;
    LibraryTagStore::setTagsForPath(path, next);
  }
  if (m_libraryTagsPanel)
    m_libraryTagsPanel->reload();
  applyLibraryFilters();
  if (m_fileListView)
    m_fileListView->viewport()->update();
}

void MainWindow::showContextMenu(const QPoint &globalPos,
                                 const QModelIndex &index,
                                 bool explorerExtras) {
  BlopDiag::recordUiAction(QStringLiteral("ctx_menu_show"));
  if (!index.isValid())
    return;

  // Library view may hand us a proxy index — always normalize to the
  // QFileSystemModel source index before path lookups / open / rename.
  QModelIndex sourceIndex = index;
  if (m_libraryProxy && index.model() == m_libraryProxy)
    sourceIndex = m_libraryProxy->mapToSource(index);
  if (!sourceIndex.isValid())
    return;

  // Shared with desktop (exec) and Android (in-window menu). Lambdas capture a
  // QPersistentModelIndex so action bodies stay safe if the QFileSystemModel
  // refreshes its internal nodes between menu-open and the user picking an
  // item (the file watcher can fire at any time on Android).
  const QPersistentModelIndex persistent(sourceIndex);

  // Cloud share action lambdas – shared between the desktop QMenu and the
  // Android BlopInWindowMenu so the logic lives in exactly one place.
  auto doShareUser = [this, persistent]() {
    if (!persistent.isValid()) return;
    const QString username =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username")).toString().trimmed();
    if (username.isEmpty()) {
      BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                          QStringLiteral("Bitte zuerst in Blop Study anmelden."));
      return;
    }
    const QString localPath = m_fileModel->filePath(QModelIndex(persistent));
    QString fileId = resolveCloudFileId(this, m_netManager, username, localPath);
    if (fileId.isEmpty()) {
      fileId = BlopDialogs::promptText(
                   this, QStringLiteral("Cloud-Datei-ID"),
                   QStringLiteral("Datei-ID im Blop-Study-Cloudspeicher:"),
                   QFileInfo(localPath).baseName()).trimmed();
      if (fileId.isEmpty()) return;
    } else {
      BlopDialogs::notify(this, QStringLiteral("Cloud-Datei erkannt"),
                          QStringLiteral("Automatisch erkannt: %1").arg(fileId));
    }
    const QString target = BlopDialogs::promptText(
        this, QStringLiteral("Zielnutzer"),
        QStringLiteral("Username des Empfängers:"), QString()).trimmed();
    if (target.isEmpty()) return;
    const QString message = BlopDialogs::promptText(
        this, QStringLiteral("Nachricht (optional)"),
        QStringLiteral("Begleitnachricht:"), QString());
    QUrl url(kBlopStudyUrl + "/api/shares/username");
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    studySessionHeader(req);
    QJsonObject payload{
        {QStringLiteral("username"), username},
        {QStringLiteral("file_id"), fileId},
        {QStringLiteral("target_username"), target},
        {QStringLiteral("message"), message},
    };
    QNetworkReply *reply = m_netManager->post(
        req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray raw = replyBody(reply);
    if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
      BlopDialogs::notify(this, QStringLiteral("Teilen fehlgeschlagen"),
                          QStringLiteral("Serverantwort (%1):\n%2")
                              .arg(status).arg(QString::fromUtf8(raw)));
    } else {
      BlopDialogs::notify(this, QStringLiteral("Request gesendet"),
                          QStringLiteral("Die Freigabeanfrage wurde an den Zielnutzer gesendet."));
    }
    reply->deleteLater();
  };

  auto doCreateLink = [this, persistent]() {
    if (!persistent.isValid()) return;
    const QString username =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username")).toString().trimmed();
    if (username.isEmpty()) {
      BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                          QStringLiteral("Bitte zuerst in Blop Study anmelden."));
      return;
    }
    const QString localPath = m_fileModel->filePath(QModelIndex(persistent));
    QString fileId = resolveCloudFileId(this, m_netManager, username, localPath);
    if (fileId.isEmpty()) {
      fileId = BlopDialogs::promptText(
                   this, QStringLiteral("Cloud-Datei-ID"),
                   QStringLiteral("Datei-ID im Blop-Study-Cloudspeicher:"),
                   QFileInfo(localPath).baseName()).trimmed();
      if (fileId.isEmpty()) return;
    } else {
      BlopDialogs::notify(this, QStringLiteral("Cloud-Datei erkannt"),
                          QStringLiteral("Automatisch erkannt: %1").arg(fileId));
    }
    bool ok = false;
    const int expiresDays = BlopDialogs::promptInt(
        this, QStringLiteral("Gültigkeit"),
        QStringLiteral("Link gültig für (Tage):"), 7, 1, 30, &ok);
    if (!ok) return;
    const int maxUses = BlopDialogs::promptInt(
        this, QStringLiteral("Nutzungslimit"),
        QStringLiteral("Maximale Nutzungen:"), 1, 1, 100, &ok);
    if (!ok) return;
    QUrl url(kBlopStudyUrl + "/api/shares/link");
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    studySessionHeader(req);
    QJsonObject payload{
        {QStringLiteral("username"), username},
        {QStringLiteral("file_id"), fileId},
        {QStringLiteral("expires_in_days"), expiresDays},
        {QStringLiteral("max_uses"), maxUses},
    };
    QNetworkReply *reply = m_netManager->post(
        req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray raw = replyBody(reply);
    if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
      BlopDialogs::notify(this, QStringLiteral("Link fehlgeschlagen"),
                          QStringLiteral("Serverantwort (%1):\n%2")
                              .arg(status).arg(QString::fromUtf8(raw)));
      reply->deleteLater();
      return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    const QString link = doc.object().value(QStringLiteral("url")).toString();
    if (!link.isEmpty())
      QGuiApplication::clipboard()->setText(link);
    BlopDialogs::notify(this, QStringLiteral("Link erstellt"),
                        link.isEmpty()
                            ? QStringLiteral("Share-Link wurde erstellt.")
                            : QStringLiteral("Share-Link wurde erstellt und kopiert:\n%1").arg(link));
    reply->deleteLater();
  };

  auto doImportLink = [this]() {
    const QString username =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username")).toString().trimmed();
    if (username.isEmpty()) {
      BlopDialogs::notify(this, QStringLiteral("Nicht angemeldet"),
                          QStringLiteral("Bitte zuerst in Blop Study anmelden."));
      return;
    }
    QString linkOrToken = BlopDialogs::promptText(
        this, QStringLiteral("Share-Link"),
        QStringLiteral("Share-Link oder Token einfügen:"), QString()).trimmed();
    if (linkOrToken.isEmpty()) return;
    if (linkOrToken.contains(QStringLiteral("/"))) {
      const QString marker = QStringLiteral("/share/");
      const int pos = linkOrToken.lastIndexOf(marker);
      if (pos >= 0)
        linkOrToken = linkOrToken.mid(pos + marker.size());
      else
        linkOrToken = linkOrToken.section('/', -1).trimmed();
    }
    const QString targetFolderId = chooseCloudFolderId(this, m_netManager, username);
    if (targetFolderId.isEmpty()) return;
    const QString encodedToken = QString::fromUtf8(QUrl::toPercentEncoding(linkOrToken));
    QUrl url(kBlopStudyUrl + "/api/shares/link/" + encodedToken + "/import");
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    studySessionHeader(req);
    QJsonObject payload{
        {QStringLiteral("username"), username},
        {QStringLiteral("folder_id"), targetFolderId},
    };
    QNetworkReply *reply = m_netManager->post(
        req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray raw = replyBody(reply);
    if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
      BlopDialogs::notify(this, QStringLiteral("Import fehlgeschlagen"),
                          QStringLiteral("Serverantwort (%1):\n%2")
                              .arg(status).arg(QString::fromUtf8(raw)));
    } else {
      BlopDialogs::notify(this, QStringLiteral("Import erfolgreich"),
                          QStringLiteral("Die geteilte Datei wurde in dein Konto importiert."));
    }
    reply->deleteLater();
  };

  const auto populateMenu = [this, persistent, doShareUser, doCreateLink,
                             doImportLink, explorerExtras](QMenu *menu) {
    const QColor menuInk = BlopOverlay::textPrimary();
    auto act = [this, menu, menuInk](const QString &glyph, const QString &text,
                                   std::function<void()> fn) {
      QAction *a = menu->addAction(
          createModernIcon(glyph, menuInk), text);
      QObject::connect(a, &QAction::triggered, this, [fn]() { fn(); });
      return a;
    };
    const QString pathEarly = m_fileModel->filePath(QModelIndex(persistent));
    const bool isDirEarly = m_fileModel->isDir(QModelIndex(persistent));
    if (explorerExtras && !isPathInLibraryTrash(pathEarly)) {
      const QString folder =
          isDirEarly ? pathEarly : QFileInfo(pathEarly).absolutePath();
      act(QStringLiteral("plus"), QStringLiteral("Neue Notiz hier"),
          [this, folder]() {
                        navigateLibraryToPath(folder);
                        onNewPage();
                      });
      act(QStringLiteral("folder"), QStringLiteral("Neuer Ordner hier"),
          [this, folder]() {
                        navigateLibraryToPath(folder);
                        onCreateFolder();
                      });
      menu->addSeparator();
    }

    act(QStringLiteral("open"), QStringLiteral("Öffnen"), [this, persistent]() {
      if (!persistent.isValid()) return;
      onFileDoubleClicked(QModelIndex(persistent));
    });
    act(QStringLiteral("pencil"), QStringLiteral("Umbenennen"), [this, persistent]() {
      if (!persistent.isValid()) return;
      startRename(QModelIndex(persistent));
    });
    if (!isPathInLibraryTrash(pathEarly)) {
      act(QStringLiteral("copy"), QStringLiteral("Duplizieren"), [this, pathEarly]() {
        duplicateLibraryItem(pathEarly);
      });
    }

    const QString path = pathEarly;
    const bool isDir = isDirEarly;
    const bool inTrash = isPathInLibraryTrash(path);
    const QStringList targets = libraryContextTargetPaths(path);
    const int n = targets.size();

    if (inTrash) {
      menu->addSeparator();
      act(
          QStringLiteral("undo"),
          n > 1 ? QStringLiteral("Wiederherstellen (%1)").arg(n)
                : QStringLiteral("Wiederherstellen"),
          [this, targets]() {
            for (const QString &p : targets)
              restorePathFromTrash(p);
            updateSidebarBadges();
            applyLibraryFilters();
            updateLibraryHeader();
            if (m_fileListView) {
              m_fileListView->clearSelection();
              m_fileListView->viewport()->update();
            }
          });
      act(QStringLiteral("trash"), QStringLiteral("Papierkorb leeren\u2026"),
          [this]() { emptyLibraryTrash(); });
      menu->addSeparator();
      act(
          QStringLiteral("trash"),
          n > 1 ? QStringLiteral("Endgültig löschen (%1)").arg(n)
                : QStringLiteral("Endgültig löschen"),
          [this, targets]() {
            QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
            const bool ask =
                st.value(QStringLiteral("ui/confirmDelete"), true).toBool();
            if (ask &&
                !BlopDialogs::confirm(
                    this, QStringLiteral("Endgültig löschen"),
                    QStringLiteral("%1 Einträge dauerhaft löschen?")
                        .arg(targets.size()),
                    QStringLiteral("Löschen"), QStringLiteral("Abbrechen")))
              return;
            for (const QString &p : targets) {
              if (p.isEmpty())
                continue;
              if (!QFileInfo(p).isDir())
                StoragePrefs::removeCloudMirrorIfNeeded(p);
              if (m_fileModel) {
                const QModelIndex idx = m_fileModel->index(p);
                if (idx.isValid())
                  m_fileModel->remove(idx);
                else if (QFileInfo(p).isDir())
                  QDir(p).removeRecursively();
                else
                  QFile::remove(p);
              }
            }
            updateSidebarBadges();
            applyLibraryFilters();
            updateLibraryHeader();
            if (m_fileListView) {
              m_fileListView->clearSelection();
              m_fileListView->viewport()->update();
            }
          });
      return;
    }

    if (!isDir) {
      const bool fav = LibraryOrgStore::isFavorite(path);
      const QStringList noteTargets = [&]() {
        QStringList out;
        for (const QString &p : targets) {
          if (!p.isEmpty() && !QFileInfo(p).isDir())
            out.append(p);
        }
        return out.isEmpty() ? QStringList{path} : out;
      }();
      const int nn = noteTargets.size();
      act(
          QStringLiteral("star"),
          nn > 1
              ? (fav ? QStringLiteral("Aus Favoriten entfernen (%1)").arg(nn)
                     : QStringLiteral("Zu Favoriten (%1)").arg(nn))
              : (fav ? QStringLiteral("Aus Favoriten entfernen")
                     : QStringLiteral("Zu Favoriten")),
          [this, noteTargets, fav]() {
            for (const QString &p : noteTargets)
              LibraryOrgStore::setFavorite(p, !fav);
            if (m_fileListView)
              m_fileListView->viewport()->update();
            applyLibraryFilters();
          });

      QMenu *colorMenu = menu->addMenu(
          nn > 1 ? QStringLiteral("Farb-Label (%1)").arg(nn)
                 : QStringLiteral("Farb-Label"));
      const LibraryOrgStore::ColorLabel current =
          LibraryOrgStore::colorLabel(path);
      auto addColor = [&](LibraryOrgStore::ColorLabel label) {
        QAction *a = colorMenu->addAction(LibraryOrgStore::labelDisplayName(label));
        a->setCheckable(true);
        a->setChecked(current == label);
        QObject::connect(a, &QAction::triggered, this,
                         [this, noteTargets, label]() {
                           for (const QString &p : noteTargets)
                             LibraryOrgStore::setColorLabel(p, label);
                           if (m_fileListView)
                             m_fileListView->viewport()->update();
                         });
      };
      addColor(LibraryOrgStore::ColorLabel::None);
      addColor(LibraryOrgStore::ColorLabel::Rose);
      addColor(LibraryOrgStore::ColorLabel::Amber);
      addColor(LibraryOrgStore::ColorLabel::Lime);
      addColor(LibraryOrgStore::ColorLabel::Sky);
      addColor(LibraryOrgStore::ColorLabel::Violet);
      addColor(LibraryOrgStore::ColorLabel::Slate);

      act(
          QStringLiteral("tag"),
          nn > 1 ? QStringLiteral("Tags zuweisen\u2026 (%1)").arg(nn)
                 : QStringLiteral("Tags zuweisen\u2026"),
          [this, noteTargets]() { assignTagsForNotePaths(noteTargets); });
    }

    menu->addSeparator();
    act(QStringLiteral("share"), QStringLiteral("Mit Username teilen\u2026"), doShareUser);
    act(QStringLiteral("link"), QStringLiteral("Share-Link erstellen\u2026"), doCreateLink);
    act(QStringLiteral("import"), QStringLiteral("Datei aus Link importieren\u2026"), doImportLink);
    act(
        QStringLiteral("trash"),
        n > 1 ? QStringLiteral("In Papierkorb (%1)").arg(n)
              : QStringLiteral("Löschen"),
        [this, targets]() {
          QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
          const bool ask =
              st.value(QStringLiteral("ui/confirmDelete"), true).toBool();
          if (ask &&
              !BlopDialogs::confirm(
                  this, QStringLiteral("In Papierkorb"),
                  QStringLiteral("%1 Einträge in den Papierkorb verschieben?")
                      .arg(targets.size()),
                  QStringLiteral("In Papierkorb"), QStringLiteral("Abbrechen")))
            return;
          for (const QString &notePath : targets) {
            if (notePath.isEmpty())
              continue;
            if (!QFileInfo(notePath).isDir())
              StoragePrefs::removeCloudMirrorIfNeeded(notePath);
            const QString dest = movePathToTrash(notePath);
            if (dest.isEmpty()) {
              BlopDialogs::notify(
                  this, QStringLiteral("Papierkorb"),
                  QStringLiteral("„%1“ konnte nicht in den Papierkorb verschoben werden.")
                      .arg(QFileInfo(notePath).fileName()));
            } else {
              remapOrCloseEditorTabs(notePath, dest);
            }
          }
          updateSidebarBadges();
          applyLibraryFilters();
          updateLibraryHeader();
          if (m_fileListView) {
            m_fileListView->clearSelection();
            m_fileListView->viewport()->update();
          }
        });
  };

#ifdef Q_OS_ANDROID
  // QMenu allocates a top-level QWindow whose backing-store creation calls
  // QOpenGLContext::makeCurrent. When QtAndroidAccessibility holds the
  // EGL surface lock (TalkBack & friends on Android 16) Qt's deadlock
  // protector aborts the process. We confirmed this in v3.16.7 with a
  // tombstone showing this exact stack. Use the in-window QFrame menu
  // replacement instead -- no top-level QWindow, no EGL allocation.
  QList<BlopInWindowMenu::Item> items;
  items.append({QStringLiteral("Öffnen"), QIcon(),
                [this, persistent]() {
                  if (!persistent.isValid()) return;
                  onFileDoubleClicked(QModelIndex(persistent));
                }, false, false, false, QStringLiteral("open")});
  items.append({QStringLiteral("Umbenennen"), QIcon(),
                [this, persistent]() {
                  if (!persistent.isValid()) return;
                  startRename(QModelIndex(persistent));
                }, false, false, false, QStringLiteral("pencil")});
  if (!isPathInLibraryTrash(m_fileModel->filePath(QModelIndex(persistent)))) {
    items.append({QStringLiteral("Duplizieren"), QIcon(),
                  [this, persistent]() {
                    if (!persistent.isValid()) return;
                    duplicateLibraryItem(
                        m_fileModel->filePath(QModelIndex(persistent)));
                  }, false, false, false, QStringLiteral("copy")});
  }
  {
    const QString path = m_fileModel->filePath(QModelIndex(persistent));
    const bool inTrash = isPathInLibraryTrash(path);
    const QStringList targets = libraryContextTargetPaths(path);
    const int n = targets.size();
    if (inTrash) {
      items.append({QString(), QIcon(), {}, false, true});
      items.append(
          {n > 1 ? QStringLiteral("Wiederherstellen (%1)").arg(n)
                 : QStringLiteral("Wiederherstellen"),
           QIcon(),
           [this, targets]() {
             for (const QString &p : targets)
               restorePathFromTrash(p);
             updateSidebarBadges();
             applyLibraryFilters();
             updateLibraryHeader();
             if (m_fileListView) {
               m_fileListView->clearSelection();
               m_fileListView->viewport()->update();
             }
           },
           false, false, false, QStringLiteral("undo")});
      items.append({QStringLiteral("Papierkorb leeren\u2026"), QIcon(),
                    [this]() { emptyLibraryTrash(); },
                    false, false, false, QStringLiteral("trash")});
      items.append({QString(), QIcon(), {}, false, true});
      items.append(
          {n > 1 ? QStringLiteral("Endgültig löschen (%1)").arg(n)
                 : QStringLiteral("Endgültig löschen"),
           QIcon(),
           [this, targets]() {
             if (!BlopDialogs::confirm(
                     this, QStringLiteral("Endgültig löschen"),
                     QStringLiteral("%1 Einträge dauerhaft löschen?")
                         .arg(targets.size()),
                     QStringLiteral("Löschen"), QStringLiteral("Abbrechen")))
               return;
             for (const QString &p : targets) {
               if (p.isEmpty())
                 continue;
               if (!QFileInfo(p).isDir())
                 StoragePrefs::removeCloudMirrorIfNeeded(p);
               if (m_fileModel) {
                 const QModelIndex idx = m_fileModel->index(p);
                 if (idx.isValid())
                   m_fileModel->remove(idx);
                 else if (QFileInfo(p).isDir())
                   QDir(p).removeRecursively();
                 else
                   QFile::remove(p);
               }
             }
             updateSidebarBadges();
             applyLibraryFilters();
             updateLibraryHeader();
           },
           true, false, false, QStringLiteral("trash")});
      BlopInWindowMenu::show(this, globalPos, items);
      return;
    }
    if (!m_fileModel->isDir(QModelIndex(persistent))) {
      QStringList noteTargets;
      for (const QString &p : targets) {
        if (!p.isEmpty() && !QFileInfo(p).isDir())
          noteTargets.append(p);
      }
      if (noteTargets.isEmpty())
        noteTargets.append(path);
      const int nn = noteTargets.size();
      const bool fav = LibraryOrgStore::isFavorite(path);
      items.append(
          {nn > 1
               ? (fav ? QStringLiteral("Aus Favoriten entfernen (%1)").arg(nn)
                      : QStringLiteral("Zu Favoriten (%1)").arg(nn))
               : (fav ? QStringLiteral("Aus Favoriten entfernen")
                      : QStringLiteral("Zu Favoriten")),
           QIcon(),
           [this, noteTargets, fav]() {
             for (const QString &p : noteTargets)
               LibraryOrgStore::setFavorite(p, !fav);
             if (m_fileListView)
               m_fileListView->viewport()->update();
             applyLibraryFilters();
           },
           false, false, false, QStringLiteral("star")});
      items.append(
          {nn > 1 ? QStringLiteral("Tags zuweisen\u2026 (%1)").arg(nn)
                  : QStringLiteral("Tags zuweisen\u2026"),
           QIcon(),
           [this, noteTargets]() { assignTagsForNotePaths(noteTargets); },
           false, false, false, QStringLiteral("tag")});
    }
  }
  items.append({QString(), QIcon(), {}, false, true});
  items.append({QStringLiteral("Mit Username teilen\u2026"), QIcon(), doShareUser, false, false, false, QStringLiteral("share")});
  items.append({QStringLiteral("Share-Link erstellen\u2026"), QIcon(), doCreateLink, false, false, false, QStringLiteral("link")});
  items.append({QStringLiteral("Datei aus Link importieren\u2026"), QIcon(), doImportLink, false, false, false, QStringLiteral("import")});
  items.append({QString(), QIcon(), {}, false, true});
  {
    const QString path = m_fileModel->filePath(QModelIndex(persistent));
    const QStringList targets = libraryContextTargetPaths(path);
    const int n = targets.size();
    items.append(
        {n > 1 ? QStringLiteral("In Papierkorb (%1)").arg(n)
               : QStringLiteral("Löschen"),
         QIcon(),
         [this, targets]() {
           if (!BlopDialogs::confirm(
                   this, QStringLiteral("In Papierkorb"),
                   QStringLiteral("%1 Einträge in den Papierkorb verschieben?")
                       .arg(targets.size()),
                   QStringLiteral("In Papierkorb"), QStringLiteral("Abbrechen")))
             return;
           for (const QString &notePath : targets) {
             if (notePath.isEmpty())
               continue;
             if (!QFileInfo(notePath).isDir())
               StoragePrefs::removeCloudMirrorIfNeeded(notePath);
             const QString dest = movePathToTrash(notePath);
             if (dest.isEmpty()) {
               BlopDialogs::notify(
                   this, QStringLiteral("Papierkorb"),
                   QStringLiteral("„%1“ konnte nicht in den Papierkorb verschoben werden.")
                       .arg(QFileInfo(notePath).fileName()));
             } else {
               remapOrCloseEditorTabs(notePath, dest);
             }
           }
           updateSidebarBadges();
           applyLibraryFilters();
           updateLibraryHeader();
         },
         true, false, false, QStringLiteral("trash")});
  }
  BlopInWindowMenu::show(this, globalPos, items);
#else
  QMenu menu(this);
  populateMenu(&menu);
  menu.setStyleSheet(blopWebMenuStyleSheet());
  menu.exec(globalPos);
#endif
}

void MainWindow::startRename(const QModelIndex &index) {
  m_indexToRename = index;
  showRenameOverlay(index.data().toString());
}
void MainWindow::showRenameOverlay(const QString &currentName) {
  const QString oldPath =
      m_indexToRename.isValid() && m_fileModel
          ? m_fileModel->filePath(m_indexToRename)
          : currentName;
  const QFileInfo oldFi(oldPath);
  const bool isDir = oldFi.isDir();
  const QString origSuffix = oldFi.suffix();
  const QString baseSeed = oldFi.exists()
                               ? oldFi.completeBaseName()
                               : QFileInfo(currentName).completeBaseName();

  auto *form = new QWidget();
  form->setObjectName(QStringLiteral("RenameForm"));
  auto *lay = new QVBoxLayout(form);
  lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()),
                       UiScale::dp(BlopStyle::edgeInsetDp()));
  lay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));

  auto *title = new QLabel(QStringLiteral("Umbenennen"), form);
  title->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 16px; font-weight: 700; background: transparent;")
                           .arg(BlopStyle::paperInk().name(QColor::HexRgb)));
  lay->addWidget(title);

  auto *edit = new QLineEdit(baseSeed, form);
  edit->setObjectName(QStringLiteral("RenameInput"));
  edit->setFixedHeight(UiScale::dp(38));
  edit->setStyleSheet(QStringLiteral(
      "QLineEdit {"
      "  background: #FFFFFF; color: %1;"
      "  border: 1px solid %2; border-radius: 8px;"
      "  padding: 0 12px; font-size: 14px;"
      "}"
      "QLineEdit:focus { border: 1.5px solid #2563EB; }")
                          .arg(BlopStyle::paperInk().name(QColor::HexRgb),
                               BlopStyle::paperBorder().name(QColor::HexRgb)));
  lay->addWidget(edit);

  auto *row = new QHBoxLayout();
  row->setSpacing(UiScale::dp(10));
  row->addStretch(1);
  const QString btnBaseQss = QStringLiteral(
      "QPushButton {"
      "  border-radius: 8px; padding: 0 16px;"
      "  font-size: 13px; font-weight: 600;"
      "  min-height: 0; max-height: %1px;"
      "}");
  auto *btnCancel = new QPushButton(QStringLiteral("Abbrechen"), form);
  btnCancel->setCursor(Qt::PointingHandCursor);
  btnCancel->setFixedHeight(UiScale::dp(36));
  btnCancel->setStyleSheet(
      btnBaseQss.arg(UiScale::dp(36)) +
      QStringLiteral(
          "QPushButton {"
          "  background: #FFFFFF; color: %1; border: 1px solid %2;"
          "}"
          "QPushButton:hover { background: #F8FAFC; border-color: %3; }")
          .arg(BlopStyle::paperInk().name(QColor::HexRgb),
               BlopStyle::paperBorder().name(QColor::HexRgb),
               BlopStyle::paperInkMuted().name(QColor::HexRgb)));
  auto *btnOk = new QPushButton(QStringLiteral("Speichern"), form);
  btnOk->setCursor(Qt::PointingHandCursor);
  btnOk->setDefault(true);
  btnOk->setFixedHeight(UiScale::dp(36));
  const QColor acc = BlopTheme::accentPrimary();
  btnOk->setStyleSheet(
      btnBaseQss.arg(UiScale::dp(36)) +
      QStringLiteral(
          "QPushButton {"
          "  background: %1; color: #FFFFFF; border: none;"
          "}"
          "QPushButton:hover { background: %2; }")
          .arg(acc.name(QColor::HexRgb),
               acc.lighter(108).name(QColor::HexRgb)));
  row->addWidget(btnCancel);
  row->addWidget(btnOk);
  lay->addLayout(row);

  BlopModal *modal = BlopModal::present(this, form, BlopModal::Mode::Auto,
                                        QStringLiteral("Umbenennen"));
  if (!modal)
    return;
  modal->setPreferredCardWidth(420);

  auto commit = [this, edit, modal, isDir, origSuffix]() {
    if (!edit || !m_indexToRename.isValid()) {
      if (modal)
        modal->dismiss();
      return;
    }
    QString base = edit->text().trimmed();
    if (base.isEmpty()) {
      if (modal)
        modal->dismiss();
      return;
    }
    // If the user typed an extension, keep only the stem before re-append.
    if (!isDir && base.contains(QLatin1Char('.')))
      base = QFileInfo(base).completeBaseName();
    QString newName = base;
    if (!isDir && !origSuffix.isEmpty())
      newName = base + QLatin1Char('.') + origSuffix;
    else if (!isDir && origSuffix.isEmpty())
      newName = base + QStringLiteral(".bnote");

    const QString oldPath = m_fileModel->filePath(m_indexToRename);
    if (!m_fileModel->setData(m_indexToRename, newName, Qt::EditRole)) {
      BlopDialogs::notify(
          this, QStringLiteral("Umbenennen"),
          QStringLiteral("Umbenennen fehlgeschlagen. Name evtl. ungültig "
                         "oder bereits vergeben."));
      return;
    }
    const QString newPath =
        QFileInfo(oldPath).absolutePath() + QLatin1Char('/') + newName;
    LibraryTagStore::remapPath(oldPath, newPath);
    LibraryOrgStore::remapPath(oldPath, newPath);
    StoragePrefs::renameCloudMirrorIfNeeded(oldPath, newPath);
    remapOrCloseEditorTabs(oldPath, newPath);
    applyLibraryFilters();
    m_indexToRename = QModelIndex();
    if (modal)
      modal->dismiss();
  };

  connect(btnOk, &QPushButton::clicked, form, commit);
  connect(edit, &QLineEdit::returnPressed, form, commit);
  connect(btnCancel, &QPushButton::clicked, modal, &BlopModal::dismiss);
  QTimer::singleShot(0, edit, [edit]() {
    if (edit) {
      edit->setFocus(Qt::OtherFocusReason);
      edit->selectAll();
    }
  });
}

void MainWindow::finishRename() {
  // Legacy Enter-handler kept for callers; rename now commits via BlopModal.
  if (m_indexToRename.isValid() && m_renameInput) {
    const QString newName = m_renameInput->text().trimmed();
    if (!newName.isEmpty()) {
      if (!m_fileModel->setData(m_indexToRename, newName, Qt::EditRole)) {
        BlopDialogs::notify(
            this, QStringLiteral("Umbenennen"),
            QStringLiteral("Umbenennen fehlgeschlagen. Name evtl. ungültig "
                           "oder bereits vergeben."));
        return;
      }
    }
    m_indexToRename = QModelIndex();
  }
  if (m_renameOverlay)
    m_renameOverlay->hide();
}

void MainWindow::showEvent(QShowEvent *event) {
  QMainWindow::showEvent(event);
#ifdef Q_OS_WIN
  // Keep one Blop chrome bar only: never re-enable WS_CAPTION (that draws the
  // native "Blop" title strip above our custom bar). Still request min/max /
  // thick frame so taskbar minimize and edge-resize work while frameless.
  syncWindowsDwmChrome();
#endif
#ifdef Q_OS_ANDROID
  applyAndroidImmersiveUi();
  syncAndroidHeaderGeometry(this);
  if (m_androidHeader)
    m_androidHeader->raise();
  if (m_authNavigationLocked)
    setAndroidNativeLoginGateVisible(true);
  // Guests stay on the native login gate only — never arm Study WebView /
  // startupLoadingOverlay (that produced the full-screen gray cold-start).
#endif
#if defined(BLOP_HAS_WEBENGINE) && !defined(Q_OS_ANDROID)
  if (m_studyWebView) {
    m_studyWebView->updateGeometry();
    m_studyWebView->raise();
  }
#endif
}

void MainWindow::changeEvent(QEvent *event) {
  QMainWindow::changeEvent(event);
#ifdef Q_OS_WIN
  if (event->type() == QEvent::WinIdChange ||
      event->type() == QEvent::WindowStateChange ||
      event->type() == QEvent::ActivationChange) {
    syncWindowsDwmChrome();
    if (m_winControls && event->type() == QEvent::WindowStateChange)
      m_winControls->setMaximized(isMaximized());
  }
#endif
}

void MainWindow::resizeEvent(QResizeEvent *event) {
  QMainWindow::resizeEvent(event);
  updateGrid();
  int fabSize = 56;
  int bottomOffset = 80;
#ifdef Q_OS_ANDROID
  applyAndroidImmersiveUi();
  fabSize = FAB_SIZE_ANDROID;
  bottomOffset = FAB_DISTANCE_FROM_BOTTOM;
  syncAndroidHeaderGeometry(this);
  syncSidebarPushLayout();
  if (m_studyVBoxLayout)
    m_studyVBoxLayout->setContentsMargins(0, 0, 0, 0);
  // Re-clamp embedded Study container to the (possibly rotated) screen width
  // so the Bookmark sheet anchored to parent.left/right stays inside.
  if (m_studyWindowContainer)
    m_studyWindowContainer->setMaximumWidth(
        UiScale::androidScreenWidthPx(this));
  if (m_androidSidebarScrim && m_androidSidebarScrim->isVisible())
    updateAndroidSidebarScrimGeometry();
  if (m_androidOAuthOverlay && m_androidOAuthOverlay->isVisible())
    m_androidOAuthOverlay->setGeometry(androidSafeOverlayRect(this));
  syncAndroidStudyBootOverlayGeometry();
  syncAndroidNativeLoginGateGeometry();
  if (m_androidNativeLoginGate && m_androidNativeLoginGate->isVisible())
    m_androidNativeLoginGate->raise();
  if (m_androidStudyBootOverlay && m_androidStudyBootOverlay->isVisible())
    m_androidStudyBootOverlay->raise();
  if (m_androidHeader && m_mainContentStack && m_mainContentStack->currentIndex() == 0)
    m_androidHeader->raise();
  syncPhoneShell();
#else
  if (isTouchMode())
    bottomOffset = 100;
  syncSidebarPushLayout();
  syncSidebarToggleOverlayGeometry();
  syncPhoneShell();
#endif
  if (m_editorTabs && m_floatingTools) {
    if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
      if (m_editorCenterWidget) {
        const int h = phone->preferredHeightPx();
        const int margin = UiScale::dp(8);
        const int avail =
            qMax(UiScale::dp(180), m_editorCenterWidget->width());
        const int w = qMin(avail - 2 * margin, UiScale::dp(360));
        const int y = qMax(0, m_editorCenterWidget->height() - h -
                                  UiScale::safeBottomPx(this) -
                                  UiScale::dp(8));
        phone->setGeometry((avail - w) / 2, y, w, h);
        phone->raise();
      }
    } else if (ModernToolbar *tb =
                   qobject_cast<ModernToolbar *>(m_floatingTools)) {
      tb->setTopBound(noteHeaderHeight());
      tb->requestAdaptiveReflow();
      // Let the toolbar govern its own dragged docking position seamlessly.
    }
  }
  if (m_pageManager && m_pageManager->isVisible()) {
    if (QWidget *pw = m_pageManager->parentWidget()) {
      m_pageManager->setGeometry(0, 0, pw->width(), pw->height());
    }
  }
  const bool burger = UiScale::usePhoneBurgerMenu(this);
  if (burger != m_lastBurgerNav)
    applyCompactNavPref();
}

void MainWindow::connectSettingsAccountActions(SettingsDialog *dlg) {
  if (!dlg)
    return;
  connect(dlg, &SettingsDialog::studyLoginRequested, this, [this]() {
#ifdef Q_OS_ANDROID
    // Avoid Study WebView while settings tear down (SurfaceView crash).
    // Native Google OAuth is the supported phone login path.
    QTimer::singleShot(350, this, [this]() {
      setAndroidNativeLoginGateVisible(true);
      requestGoogleLogin();
    });
#else
    QTimer::singleShot(280, this, [this]() {
      openStudyAuthPage(QStringLiteral("/login"));
    });
#endif
  });
  connect(dlg, &SettingsDialog::studyRegisterRequested, this, [this]() {
#ifdef Q_OS_ANDROID
    QTimer::singleShot(350, this, [this]() {
      setAndroidNativeLoginGateVisible(true);
      requestGoogleLogin();
    });
#else
    QTimer::singleShot(280, this, [this]() {
      openStudyAuthPage(QStringLiteral("/register"));
    });
#endif
  });
  connect(dlg, &SettingsDialog::googleLoginRequested, this, [this]() {
    QTimer::singleShot(350, this, [this]() {
#ifdef Q_OS_ANDROID
      setAndroidNativeLoginGateVisible(true);
#endif
      requestGoogleLogin();
    });
  });
  connect(dlg, &SettingsDialog::cloudExplorerRequested, this,
          [this](const QString &id, const QString &type, const QString &name,
                 const QString &webUrl) {
            CloudStorageEntry e;
            e.id = id;
            e.type = type.isEmpty() ? id : type;
            e.name = name;
            e.webUrl = webUrl;
            QTimer::singleShot(80, this, [this, e]() {
              openCloudIntegration(e);
            });
          });
}

void MainWindow::openStudyAuthPage(const QString &path) {
  QString dest = path;
#ifdef Q_OS_ANDROID
  if (dest.startsWith(QLatin1String("/login")) &&
      !dest.contains(QLatin1String("native=")))
    dest += dest.contains(QLatin1Char('?')) ? QStringLiteral("&native=1")
                                            : QStringLiteral("?native=1");
#endif
  const QString url = kBlopStudyUrl + dest;
  qInfo() << "MainWindow: openStudyAuthPage" << url;
#ifdef Q_OS_ANDROID
  m_pendingAndroidWebKind = 2;
  m_pendingAndroidWebUrl = url;
  m_pendingCloudBrowserTitle.clear();
  if (m_modeSelector) {
    QSignalBlocker b(m_modeSelector);
    m_modeSelector->setCurrentIndex(1);
  }
  onModeChanged(1);
#else
  selectModeIndex(1);
#if defined(BLOP_HAS_WEBENGINE) && !defined(Q_OS_ANDROID)
  QTimer::singleShot(120, this, [this, url]() {
    if (m_studyWebView)
      m_studyWebView->setUrl(QUrl(url));
  });
#endif
#endif
}

void MainWindow::openEmbeddedCloudBrowser(const CloudStorageEntry &entry) {
  CloudStorageEntry e = entry;
  if ((e.type == QLatin1String("nextcloud") ||
       e.type == QLatin1String("custom")) &&
      e.webUrl.isEmpty()) {
    const QString typed = BlopDialogs::promptText(
        this, e.name.isEmpty() ? QStringLiteral("Cloud-Adresse") : e.name,
        QStringLiteral("Web-Adresse (https://…):"), QStringLiteral("https://"));
    if (typed.trimmed().isEmpty())
      return;
    e.webUrl = QUrl::fromUserInput(typed.trimmed()).toString();
  }
  if (e.webUrl.isEmpty())
    e.webUrl = CloudStorageStore::defaultWebUrl(e.type);
  if (e.webUrl.isEmpty())
    return;
  e.webConnected = true;
  CloudStorageStore::upsert(e);

  // Always the system browser so cookies / saved passwords apply.
  const QUrl url = QUrl::fromUserInput(e.webUrl);
  if (url.isValid())
    QDesktopServices::openUrl(url);
}

void MainWindow::openCloudIntegration(const CloudStorageEntry &entry) {
  CloudStorageEntry e = entry;
  if (e.type.isEmpty())
    e.type = e.id;
  const QString type = e.type;
  const bool apiType =
      type == QLatin1String("googledrive") ||
      type == QLatin1String("nextcloud") || type == QLatin1String("onedrive");

  auto showCloudNotesInGrid = [this](const QString &t, const QString &name) {
#ifndef Q_OS_ANDROID
    // Same FreeGridView as "Alle" — Icon/Detail toggles keep working.
    switchToApp(true);
    onBackToOverview();
    setLibraryCloudNotesMode(true, t, name);
#else
    Q_UNUSED(t);
    Q_UNUSED(name);
    CloudStorageEntry web;
    web.type = t;
    web.name = name;
    web.webUrl = CloudStorageStore::defaultWebUrl(t);
    openEmbeddedCloudBrowser(web);
#endif
  };

  if (!apiType) {
    openEmbeddedCloudBrowser(e);
    return;
  }

#ifndef Q_OS_ANDROID
  if (CloudLinkHub::instance().providerReady(type)) {
    showCloudNotesInGrid(type, e.name);
    return;
  }

  m_pendingCloudNotesType = type;
  m_pendingCloudNotesName =
      e.name.isEmpty() ? CloudStorageStore::displayNameForType(type) : e.name;
  // Wire once: after OAuth in the system browser, fill the normal notes grid.
  static bool cloudNotesWired = false;
  if (!cloudNotesWired) {
    cloudNotesWired = true;
    connect(&CloudLinkHub::instance(), &CloudLinkHub::connectFinished, this,
            [this](const QString &t, bool ok, const QString &detail) {
              if (m_pendingCloudNotesType.isEmpty() ||
                  t != m_pendingCloudNotesType)
                return;
              const QString pendingType = m_pendingCloudNotesType;
              const QString pendingName = m_pendingCloudNotesName;
              m_pendingCloudNotesType.clear();
              m_pendingCloudNotesName.clear();
              if (!ok) {
                if (!detail.isEmpty())
                  BlopDialogs::notify(this, QStringLiteral("Cloud"), detail);
                return;
              }
#ifndef Q_OS_ANDROID
              switchToApp(true);
              onBackToOverview();
              setLibraryCloudNotesMode(true, pendingType, pendingName);
#else
              Q_UNUSED(pendingType);
              Q_UNUSED(pendingName);
#endif
            });
  }
  CloudLinkHub::instance().connectProvider(type, this);
#else
  openEmbeddedCloudBrowser(e);
#endif
}

void MainWindow::closeCloudBrowser() {
#ifdef Q_OS_ANDROID
  m_pendingAndroidWebKind = 0;
  m_pendingAndroidWebUrl.clear();
  m_pendingCloudBrowserTitle.clear();
  if (m_modeSelector) {
    QSignalBlocker b(m_modeSelector);
    m_modeSelector->setCurrentIndex(0);
  }
  onModeChanged(0);
#endif
}

void MainWindow::setupPhoneLibraryNav() {
  if (!m_overviewContainer && !this)
    return;
  const bool phoneUi = UiScale::isAndroidPhoneUi(this);
  const bool burger = UiScale::usePhoneBurgerMenu(this) || phoneUi;
  m_lastBurgerNav = UiScale::usePhoneBurgerMenu(this);
  // Parent to the main window so the bottom pill + sheet work on Dashboard and
  // Notes overview (not only while overviewContainer is the visible page).
  if (burger && !m_phoneLibraryNav) {
    m_phoneLibraryNav = new PhoneLibraryNav(this);
    const QString user =
        QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
            .value(QStringLiteral("username"))
            .toString();
    m_phoneLibraryNav->setAccountName(user);
    connect(m_phoneLibraryNav, &PhoneLibraryNav::menuAction, this,
            &MainWindow::onPhoneNavAction);
    connect(m_phoneLibraryNav, &PhoneLibraryNav::menuAboutToOpen, this, [this]() {
      if (!m_phoneLibraryNav)
        return;
      QStringList recents;
      for (const QString &path : LibraryOrgStore::recentPaths(16)) {
        if (path.isEmpty() || !QFile::exists(path))
          continue;
        recents.append(path);
        if (recents.size() >= 5)
          break;
      }
      QStringList favs;
      for (const QString &path : LibraryOrgStore::favoritePaths()) {
        if (path.isEmpty() || !QFile::exists(path) || recents.contains(path))
          continue;
        favs.append(path);
        if (favs.size() >= 4)
          break;
      }
      m_phoneLibraryNav->setQuickNotePaths(recents, favs);
    });
    connect(m_phoneLibraryNav, &PhoneLibraryNav::searchChanged, this,
            [this](const QString &q) {
              if (m_overviewSearchBar)
                m_overviewSearchBar->setText(q);
            });
  } else if (m_phoneLibraryNav && m_phoneLibraryNav->parentWidget() != this) {
    m_phoneLibraryNav->setParent(this);
  }
  if (burger && m_phoneLibraryNav) {
    // Top hamburger stays hidden in burger mode (bottom pill owns nav).
    auto clearBurgerWires = [this](QAbstractButton *btn) {
      if (!btn || !m_phoneLibraryNav)
        return;
      disconnect(btn, &QAbstractButton::clicked, this,
                 &MainWindow::onToggleSidebar);
      disconnect(btn, &QAbstractButton::clicked, m_phoneLibraryNav,
                 &PhoneLibraryNav::openMenu);
    };
    clearBurgerWires(btnOverviewMenu);
    clearBurgerWires(btnEditorMenu);
#ifdef Q_OS_ANDROID
    clearBurgerWires(m_btnAndroidToolbarMenu);
#endif
  } else {
    if (m_phoneLibraryNav) {
      m_phoneLibraryNav->setPillVisible(false);
      m_phoneLibraryNav->closeMenu();
    }
    auto wireSidebarToggle = [this](QAbstractButton *btn) {
      if (!btn)
        return;
      if (m_phoneLibraryNav)
        disconnect(btn, &QAbstractButton::clicked, m_phoneLibraryNav,
                   &PhoneLibraryNav::openMenu);
      disconnect(btn, &QAbstractButton::clicked, this,
                 &MainWindow::onToggleSidebar);
      connect(btn, &QAbstractButton::clicked, this,
              &MainWindow::onToggleSidebar);
    };
    wireSidebarToggle(btnOverviewMenu);
    wireSidebarToggle(btnEditorMenu);
#ifdef Q_OS_ANDROID
    wireSidebarToggle(m_btnAndroidToolbarMenu);
#endif
  }

  if (phoneUi && m_phoneLibraryNav)
    m_phoneLibraryNav->setSheetOnlyMode(true);

  if (phoneUi && !m_phoneShell) {
    m_phoneShell = new PhoneShell(this);
    connect(m_phoneShell, &PhoneShell::destinationChosen, this,
            [this](PhoneShell::Dest dest) {
              if (dest == PhoneShell::Dest::Dashboard)
                onPhoneNavAction(QStringLiteral("dashboard"));
              else if (dest == PhoneShell::Dest::Notes)
                onPhoneNavAction(QStringLiteral("notes"));
              else
                onPhoneNavAction(QStringLiteral("study"));
            });
    connect(m_phoneShell, &PhoneShell::moreRequested, this, [this]() {
      if (m_phoneLibraryNav)
        m_phoneLibraryNav->openMenu();
    });
    connect(&BlopTheme::instance(), &BlopTheme::themeChanged, m_phoneShell,
            [this]() {
              if (m_phoneShell)
                m_phoneShell->setDestination(m_phoneShell->destination());
            });
  }
  if (m_phoneShell)
    m_phoneShell->setShellVisible(phoneUi && !m_authNavigationLocked);

  if (phoneUi && !m_fabNote) {
    m_fabNote = new QPushButton(QStringLiteral("+"), this);
    m_fabNote->setObjectName(QStringLiteral("PhoneLibraryFab"));
    m_fabNote->setCursor(Qt::PointingHandCursor);
    m_fabNote->setToolTip(QStringLiteral("Notiz erstellen"));
    m_fabNote->setFocusPolicy(Qt::NoFocus);
    const int fab = UiScale::dp(56);
    m_fabNote->setFixedSize(fab, fab);
    m_fabNote->setStyleSheet(QStringLiteral(
        "QPushButton#PhoneLibraryFab {"
        "  background: #5B9DFF; color: #FFFFFF; border: none;"
        "  border-radius: %1px; font-size: 28px; font-weight: 700;"
        "}"
        "QPushButton#PhoneLibraryFab:pressed { background: #3D86F0; }")
                                 .arg(fab / 2));
    connect(m_fabNote, &QPushButton::clicked, this, &MainWindow::onNewPage);
    BlopRipple::attachPressFeedback(m_fabNote, 0.94);
    m_fabNote->hide();
  }
}

void MainWindow::syncLibraryFabGeometry() {
  if (!m_fabNote || !m_fabNote->isVisible())
    return;
  const int s = m_fabNote->width();
  const int margin = UiScale::dp(16);
  const int bottom = PhoneChrome::overlayHeightPx(this) + margin;
  const int x = qMax(margin, width() - margin - s -
                                 UiScale::dp(PhoneChrome::rightReserveDp()));
  const int y = qMax(margin, height() - bottom - s);
  m_fabNote->setGeometry(x, y, s, s);
  m_fabNote->raise();
}

void MainWindow::syncPhoneShell() {
  const bool phone = UiScale::isAndroidPhoneUi(this);
  bool inNotesMode = true;
  if (m_mainContentStack)
    inNotesMode = (m_mainContentStack->currentIndex() == 0);
  const bool inEditorStack =
      inNotesMode && m_rightStack &&
      (m_rightStack->currentWidget() == m_editorContainer);
  const bool workspaceTab = editorTabIsWorkspace(
      m_editorTabs ? m_editorTabs->currentWidget() : nullptr);
  const bool isEditor = inEditorStack && !workspaceTab;
  const bool onDashboard = m_shellStack && m_shellStack->currentIndex() == 0;

  if (m_phoneShell) {
    const bool show =
        phone && !m_authNavigationLocked && !isEditor;
    m_phoneShell->setShellVisible(show);
    if (show) {
      if (!inNotesMode)
        m_phoneShell->setDestination(PhoneShell::Dest::Study);
      else if (onDashboard)
        m_phoneShell->setDestination(PhoneShell::Dest::Dashboard);
      else
        m_phoneShell->setDestination(PhoneShell::Dest::Notes);
      m_phoneShell->syncGeometry();
    }
  }

  if (m_fabNote) {
    const bool showFab = phone && !m_authNavigationLocked && !isEditor &&
                         inNotesMode && !onDashboard;
    m_fabNote->setVisible(showFab);
    if (showFab)
      syncLibraryFabGeometry();
  }
}

void MainWindow::applyCompactNavPref() {
  setupPhoneLibraryNav();
  if (UiScale::usePhoneBurgerMenu(this) && m_isSidebarOpen)
    animateSidebar(false);
  updateSidebarState();
#ifndef Q_OS_ANDROID
  // Force title chrome now — settings toggle must not leave a stale paper bar.
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
  const bool inEditor =
      m_rightStack && m_rightStack->currentWidget() == m_editorContainer &&
      !onDashboard;
  refreshNoteTitleChrome(inEditor && m_documentTabBar &&
                         m_documentTabBar->noteChromeMode());
#endif
}

bool MainWindow::handleAndroidBack() {
  m_lastBackHandledMs = QDateTime::currentMSecsSinceEpoch();
#ifdef Q_OS_ANDROID
  if (m_androidNativeLoginGate && m_androidNativeLoginGate->isVisible()
      && m_googleLoginInFlight) {
    cancelGoogleLogin();
    return true;
  }
#endif
  if (m_phoneLibraryNav && m_phoneLibraryNav->isMenuOpen()) {
    m_phoneLibraryNav->closeMenu();
    return true;
  }

  const auto modals = findChildren<BlopModal *>();
  for (int i = modals.size() - 1; i >= 0; --i) {
    BlopModal *modal = modals.at(i);
    if (modal && modal->isVisible()) {
      modal->dismiss();
      return true;
    }
  }

  if (m_pageSettingsOverlay && m_pageSettingsOverlay->isVisible()) {
    setPageSettingsOverlayVisible(false);
    return true;
  }

  const auto overlays = findChildren<AllPagesOverlay *>();
  for (AllPagesOverlay *overlay : overlays) {
    if (overlay && overlay->isVisible()) {
      overlay->dismiss();
      return true;
    }
  }

  if (m_pageManager && m_pageManager->isVisible()) {
    m_pageManager->hide();
    return true;
  }

  if (m_isSidebarOpen) {
    animateSidebar(false);
    return true;
  }

  const bool inNotesMode =
      !m_mainContentStack || m_mainContentStack->currentIndex() == 0;
  const bool inEditorStack =
      inNotesMode && m_rightStack &&
      m_rightStack->currentWidget() == m_editorContainer;
  if (inEditorStack) {
    onBackToOverview();
    return true;
  }
  if (!inNotesMode) {
    selectModeIndex(0);
    return true;
  }
  return true;
}

void MainWindow::onPhoneNavAction(const QString &id) {
  if (id == QLatin1String("dashboard") || id == QLatin1String("home")) {
    switchToApp(false);
    return;
  }
  if (id == QLatin1String("notes")) {
    selectModeIndex(0);
    switchToApp(true);
    return;
  }
  if (id == QLatin1String("study")) {
    selectModeIndex(1);
    return;
  }
  if (id == QLatin1String("device")) {
    onPhoneNavAction(QStringLiteral("notes"));
    navigateLibraryToPath(m_rootPath);
    return;
  }
  if (id == QLatin1String("tags")) {
    if (m_shellStack && m_shellStack->currentIndex() != 1)
      onPhoneNavAction(QStringLiteral("notes"));
    showPhoneTagsSheet();
    return;
  }
  if (id == QLatin1String("settings")) {
    onOpenSettings();
    return;
  }
  if (id == QLatin1String("new_note")) {
    onNewPage();
    return;
  }
  if (id.startsWith(QLatin1String("note:"))) {
    openNotePath(id.mid(5));
    return;
  }
  if (id == QLatin1String("cloud_add")) {
    const QString typed = BlopDialogs::promptText(
        this, QStringLiteral("Eigene Cloud"),
        QStringLiteral("Web-Adresse (https://…):"), QStringLiteral("https://"));
    if (typed.trimmed().isEmpty())
      return;
    CloudStorageEntry e;
    e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    e.type = QStringLiteral("custom");
    e.name = QStringLiteral("Eigene Cloud");
    e.webUrl = QUrl::fromUserInput(typed.trimmed()).toString();
    CloudStorageStore::upsert(e);
    openEmbeddedCloudBrowser(e);
    return;
  }
  if (id.startsWith(QLatin1String("cloud:"))) {
    const QString cloudId = id.mid(6);
    QVector<CloudStorageEntry> entries = CloudStorageStore::load();
    if (CloudStorageEntry *found =
            CloudStorageStore::findMutable(entries, cloudId))
      openEmbeddedCloudBrowser(*found);
  }
}

void MainWindow::showPhoneTagsSheet() {
  if (!m_libraryTagsPanel)
    return;
  QDialog dlg(this);
  dlg.setWindowTitle(QStringLiteral("Tags"));
  dlg.setModal(true);
  auto *lay = new QVBoxLayout(&dlg);
  lay->setContentsMargins(0, 0, 0, 0);
  QWidget *oldParent = m_libraryTagsPanel->parentWidget();
  m_libraryTagsPanel->setParent(&dlg);
  m_libraryTagsPanel->setSidebarMode(false);
  m_libraryTagsPanel->show();
  lay->addWidget(m_libraryTagsPanel);
  BlopModal::execBlocking(this, &dlg, BlopModal::Mode::BottomSheet);
  m_libraryTagsPanel->setParent(oldParent ? oldParent : this);
  if (UiScale::isAndroidPhoneUi(this))
    m_libraryTagsPanel->hide();
}

void MainWindow::openSettingsSection(int sectionIndex) {
  onOpenSettings();
  if (!m_settingsShellActive || !m_settingsNavList || !m_settingsShellDlg)
    return;
  for (int i = 0; i < m_settingsNavList->count(); ++i) {
    QListWidgetItem *it = m_settingsNavList->item(i);
    if (!it || it->data(Qt::UserRole + 1).toBool())
      continue;
    if (it->data(Qt::UserRole + 5).toString() !=
            QLatin1String("settings_section") ||
        it->data(Qt::UserRole + 12).toInt() != sectionIndex)
      continue;
    m_settingsNavList->setCurrentItem(it);
    m_settingsShellDlg->setSectionIndex(sectionIndex);
    break;
  }
}

void MainWindow::showHelp() {
  HelpDialog dlg(QStringLiteral("Blop %1").arg(QString::fromLatin1(BLOP_VERSION)),
                 this);
  connect(&dlg, &HelpDialog::replayOnboardingRequested, this,
          [this]() { QTimer::singleShot(0, this, [this]() { showOnboardingWizard(true); }); });
  connect(&dlg, &HelpDialog::openSettingsRequested, this,
          [this]() { QTimer::singleShot(0, this, &MainWindow::onOpenSettings); });
#ifdef Q_OS_ANDROID
  BlopModal::execBlocking(this, &dlg, BlopModal::Mode::Card, UiScale::dp(360));
#else
  BlopModal::execBlocking(this, &dlg, BlopModal::Mode::Card, UiScale::dp(520));
#endif
}

void MainWindow::onOpenSettings() {
#ifndef Q_OS_ANDROID
  // Desktop: full app shell (rail + settings sidebar + content), like Hauptmenü.
  openSettingsShell();
  return;
#else
  if (m_isSidebarOpen)
    onToggleSidebar();

  // Phone: BottomSheet. Tablet: same shell as desktop.
  if (!UiScale::isAndroidPhoneUi(this)) {
    openSettingsShell();
    return;
  }

  SettingsDialog dlg(m_profileManager, this);
  dlg.embedInWorkspace(/*asWorkspaceTab=*/false);
  ModernToolbar *toolbar = qobject_cast<ModernToolbar *>(m_floatingTools);
  if (toolbar) {
    bool isRad = (toolbar->currentStyle() == ModernToolbar::Radial);
    bool isHalf = (toolbar->radialType() == ModernToolbar::HalfEdge);
    dlg.setToolbarConfig(isRad, isHalf);
  }
  connect(&dlg, &SettingsDialog::accentColorChanged, this,
          &MainWindow::updateTheme);
  connect(&dlg, &SettingsDialog::studioToolbarVariantChanged, this,
          [this, toolbar](int variant) {
            Q_UNUSED(variant);
            Q_UNUSED(toolbar);
          });
  connect(&dlg, &SettingsDialog::toolbarStyleChanged,
          [this, toolbar](bool radial) {
            if (toolbar)
              toolbar->setStyle(radial ? ModernToolbar::Radial
                                       : ModernToolbar::Normal);
            if (m_radialFab)
              m_radialFab->setVisible(radial);
          });
  connect(&dlg, &SettingsDialog::storagePrefsChanged, this,
          [this]() { applyStoragePrefsToLibrary(); });
  connect(&dlg, &SettingsDialog::onboardingReplayRequested, this,
          [this]() { showOnboardingWizard(true); });
  connect(&dlg, &SettingsDialog::uiLayoutPrefsChanged, this,
          &MainWindow::applyCompactNavPref);
  connect(&dlg, &SettingsDialog::appPrefsChanged, this,
          &MainWindow::applyAutoSavePrefs);
  connect(&dlg, &SettingsDialog::appPrefsChanged, this,
          &MainWindow::applyBrandMark);
  connect(&dlg, &SettingsDialog::appPrefsChanged, this,
          &MainWindow::applyToolHotkeys);
  connect(&dlg, &SettingsDialog::logoutRequested, this, [this]() {
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    st.remove(QStringLiteral("session_id"));
    st.remove(QStringLiteral("username"));
    st.setValue(QStringLiteral("auth/guestMode"), true);
    st.sync();
    const QString clearJs = QStringLiteral(
        "localStorage.removeItem('session_id');"
        "localStorage.removeItem('username');"
        "window.location.href = '/login';");
    QTimer::singleShot(500, this, [this, clearJs]() {
      updateSidebarUser(QString());
      emit injectToken(clearJs);
    });
  });
  connectSettingsAccountActions(&dlg);

  const int sheetW = UiScale::androidScreenWidthPx(this);
  int res = BlopModal::execBlocking(this, &dlg, BlopModal::Mode::BottomSheet,
                                    sheetW);
  if (res == SettingsDialog::EditProfileCode) {
    QString id = dlg.profileIdToEdit();
    UiProfile p = m_profileManager->profileById(id);
    UiProfile original = p;
    ProfileEditorDialog editor(p, this);
    connect(&editor, &ProfileEditorDialog::previewRequested, this,
            &MainWindow::applyProfile);
    if (BlopModal::execBlocking(this, &editor, BlopModal::Mode::BottomSheet,
                                sheetW) == QDialog::Accepted) {
      m_profileManager->updateProfile(editor.getProfile(), true);
      applyProfile(editor.getProfile());
    } else {
      m_profileManager->updateProfile(original, true);
      applyProfile(m_profileManager->currentProfile());
    }
  }
#endif
}

void MainWindow::setPageColor(bool dark) {
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->setPageColor(dark ? UIStyles::SceneBackground
                          : UIStyles::PageBackground);
  }
}

void MainWindow::setActiveTool(CanvasView::ToolType tool) {
  m_activeToolType = tool;

  // FIX: Mapping von CanvasView::ToolType zu ToolMode
  ToolMode tm = ToolMode::Pen;

  switch (tool) {
  case CanvasView::ToolType::Eraser:
    tm = ToolMode::Eraser;
    break;
  case CanvasView::ToolType::Lasso:
    tm = ToolMode::Lasso;
    break;
  case CanvasView::ToolType::Highlighter:
    tm = ToolMode::Highlighter;
    break;
  case CanvasView::ToolType::Select:
    tm = ToolMode::Lasso;
    break; // Select -> Lasso/Hand fallback
  case CanvasView::ToolType::Ruler:
    tm = ToolMode::Ruler;
    break;
  case CanvasView::ToolType::Image:
    tm = ToolMode::Image;
    break;
  case CanvasView::ToolType::Shape:
    tm = ToolMode::Shape;
    break;
  case CanvasView::ToolType::Text:
    tm = ToolMode::Text;
    break;
  case CanvasView::ToolType::Pencil:
    tm = ToolMode::Pencil;
    break;
  case CanvasView::ToolType::StickyNote:
    tm = ToolMode::StickyNote;
    break;
  case CanvasView::ToolType::Hand:
    tm = ToolMode::Hand;
    break;
  case CanvasView::ToolType::Pen:
  default:
    tm = ToolMode::Pen;
    break;
  }

  QWidget *current = m_editorTabs ? m_editorTabs->currentWidget() : nullptr;

  if (m_toolManager) {
    m_toolManager->selectTool(tm);
  }

  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    tb->setToolMode(tm);
  }
  if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    phone->setToolMode(tm);
  }
  // Direct or inside-wrapper
  if (auto *cv = qobject_cast<CanvasView *>(current)) {
    cv->setTool(tool);
  } else if (current) {
    if (auto *cv = current->findChild<CanvasView *>()) {
      cv->setTool(tool);
    } else if (auto *editor = qobject_cast<NoteEditor *>(current)) {
      if (editor->view())
        editor->view()->setToolMode(tm);
    }
  }
}

int MainWindow::noteHeaderHeight() const {
  int h = (m_noteHeader && m_noteHeader->isVisible()) ? m_noteHeader->height() : 0;
  // Desktop J page strip sits in the editor column layout, so floating chrome
  // must not add its height again (that pushed tools below the strip twice).
  return h;
}

int MainWindow::noteChromeThickness() const { return UiScale::dp(48); }

int MainWindow::noteBottomChromeHeight() const {
  // Bottom-edge clearance for Favorites rail / presets.
  // Phone UI uses AndroidPhoneToolbar instead — report that clearance.
  if (auto *phone = qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    if (!phone->isVisible())
      return 0;
    return phone->preferredHeightPx() + UiScale::dp(16) +
           UiScale::safeBottomPx(const_cast<MainWindow *>(this));
  }
  if (!(m_noteBottomChrome && m_noteBottomChrome->isVisible()))
    return 0;
  if (m_noteChromeEdge != NoteChromeEdge::Bottom)
    return 0;
  return m_noteBottomChrome->height();
}

int MainWindow::noteChromeClearanceTop() const {
  if (!(m_noteBottomChrome && m_noteBottomChrome->isVisible()))
    return 0;
  if (m_noteChromeEdge != NoteChromeEdge::Top)
    return 0;
  return m_noteBottomChrome->height();
}

int MainWindow::noteChromeClearanceLeft() const {
  if (!(m_noteBottomChrome && m_noteBottomChrome->isVisible()))
    return 0;
  if (m_noteChromeEdge != NoteChromeEdge::Left)
    return 0;
  return m_noteBottomChrome->width();
}

int MainWindow::noteChromeClearanceRight() const {
  if (!(m_noteBottomChrome && m_noteBottomChrome->isVisible()))
    return 0;
  if (m_noteChromeEdge != NoteChromeEdge::Right)
    return 0;
  return m_noteBottomChrome->width();
}

QRect MainWindow::noteChromeContentRect() const {
  if (!m_editorCenterWidget)
    return {};
  const int W = m_editorCenterWidget->width();
  const int H = m_editorCenterWidget->height();
  int left = 0;
  int top = noteHeaderHeight();
  int right = W;
  int bottom = H;
#ifndef Q_OS_ANDROID
  const bool pagesOnRight = pageRailOnRight();
  if (!pagesOnRight) {
    if (m_noteLeftRail && m_noteLeftRail->isVisible())
      left += m_noteLeftRail->preferredWidth();
    if (m_pageThumbnailSidebar && m_pageThumbnailSidebar->isVisible() &&
        !m_pageThumbnailSidebar->isCollapsed() &&
        !m_pageThumbnailSidebar->isHorizontalStrip())
      left += m_pageThumbnailSidebar->width();
  }
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    if (tb->isVisible() && tb->isDrawboardVerticalRail()) {
      const int railW = tb->preferredRailWidth();
      if (tb->isRailDockedLeft())
        left += railW;
      else
        right -= railW;
    }
  }
  if (pagesOnRight) {
    if (m_pageThumbnailSidebar && m_pageThumbnailSidebar->isVisible() &&
        !m_pageThumbnailSidebar->isCollapsed() &&
        !m_pageThumbnailSidebar->isHorizontalStrip())
      right -= m_pageThumbnailSidebar->width();
    if (m_noteLeftRail && m_noteLeftRail->isVisible())
      right -= m_noteLeftRail->preferredWidth();
  }
#endif
  return QRect(QPoint(left, top), QPoint(qMax(left, right - 1), qMax(top, bottom - 1)));
}

NoteChromeEdge MainWindow::nearestNoteChromeEdge(const QPoint &posInParent) const {
  const QRect content = noteChromeContentRect();
  if (!content.isValid())
    return NoteChromeEdge::Bottom;
  const int dTop = qAbs(posInParent.y() - content.top());
  const int dBottom = qAbs(content.bottom() - posInParent.y());
  const int dLeft = qAbs(posInParent.x() - content.left());
  const int dRight = qAbs(content.right() - posInParent.x());
  const int best = qMin(qMin(dTop, dBottom), qMin(dLeft, dRight));
  if (best == dTop)
    return NoteChromeEdge::Top;
  if (best == dBottom)
    return NoteChromeEdge::Bottom;
  if (best == dLeft)
    return NoteChromeEdge::Left;
  return NoteChromeEdge::Right;
}

void MainWindow::persistNoteChromeEdge() const {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.setValue(QStringLiteral("ui/noteChromeEdge"), int(m_noteChromeEdge));
}

void MainWindow::loadPageChromePrefs() {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  m_noteLeftRailPrefVisible =
      s.value(QStringLiteral("ui/noteLeftRailVisible"), true).toBool();
  m_pageRailOnRight =
      s.value(QStringLiteral("ui/pageRailEdge"), 0).toInt() == 1;
}

void MainWindow::persistPageChromePrefs() const {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.setValue(QStringLiteral("ui/noteLeftRailVisible"), m_noteLeftRailPrefVisible);
  s.setValue(QStringLiteral("ui/pageRailEdge"), m_pageRailOnRight ? 1 : 0);
}

bool MainWindow::noteLeftChromeVisible() const {
  return m_noteLeftRailPrefVisible;
}

bool MainWindow::pageRailOnRight() const { return m_pageRailOnRight; }

void MainWindow::applyPageChromePrefs() {
#ifndef Q_OS_ANDROID
  // Re-apply visibility from prefs when in the note editor.
  updateSidebarState();
  positionNoteChrome();
#endif
}

void MainWindow::setNoteChromeEdge(NoteChromeEdge edge) {
  m_noteChromeEdge = edge;
  persistNoteChromeEdge();
  applyNoteChromeLayoutOrientation();
  refreshNoteChromeStyle();
  positionNoteChrome();
}

void MainWindow::applyNoteChromeLayoutOrientation() {
  if (!m_noteChromeLayout || !m_noteBottomChrome)
    return;
  const bool horiz = noteChromeEdgeIsHorizontal(m_noteChromeEdge);
  m_noteChromeLayout->setDirection(horiz ? QBoxLayout::LeftToRight
                                         : QBoxLayout::TopToBottom);
  if (horiz) {
    m_noteChromeLayout->setContentsMargins(UiScale::dp(8), UiScale::dp(4),
                                           UiScale::dp(8), UiScale::dp(4));
  } else {
    m_noteChromeLayout->setContentsMargins(UiScale::dp(4), UiScale::dp(8),
                                           UiScale::dp(4), UiScale::dp(8));
  }
  if (m_btnNoteChromeGrip) {
    m_btnNoteChromeGrip->setFixedSize(horiz ? UiScale::dp(28) : UiScale::dp(36),
                                      horiz ? UiScale::dp(36) : UiScale::dp(28));
  }
  const auto sizeSep = [&](QFrame *sep) {
    if (!sep)
      return;
    if (horiz)
      sep->setFixedSize(UiScale::dp(1), UiScale::dp(22));
    else
      sep->setFixedSize(UiScale::dp(22), UiScale::dp(1));
  };
  sizeSep(m_noteChromeSep1);
  sizeSep(m_noteChromeSep2);
  if (m_lblNotePage) {
    if (horiz) {
      m_lblNotePage->setMinimumWidth(UiScale::dp(64));
      m_lblNotePage->setMaximumWidth(QWIDGETSIZE_MAX);
    } else {
      m_lblNotePage->setMinimumWidth(0);
      m_lblNotePage->setMaximumWidth(UiScale::dp(40));
      m_lblNotePage->setWordWrap(true);
    }
  }
  if (m_lblNoteZoom) {
    if (horiz) {
      m_lblNoteZoom->setMinimumWidth(UiScale::dp(48));
      m_lblNoteZoom->setMaximumWidth(QWIDGETSIZE_MAX);
    } else {
      m_lblNoteZoom->setMinimumWidth(0);
      m_lblNoteZoom->setMaximumWidth(UiScale::dp(40));
    }
  }
}

void MainWindow::refreshNoteChromeStyle() {
  if (!m_noteBottomChrome)
    return;
  // Soft notch pill — full rounded corners (lightly inset from the window edge).
  const int rad = UiScale::dp(16);
  const QString radiusCss = QStringLiteral("border-radius: %1px;").arg(rad);
  const QString borderCss =
      QStringLiteral("border: 1px solid %1;")
          .arg(NoteChrome::notchBorder().name(QColor::HexRgb));
  m_noteBottomChrome->setGraphicsEffect(nullptr);
  m_noteBottomChrome->setStyleSheet(QStringLiteral(
      "QWidget#NoteBottomChrome {"
      "  background: %1;"
      "  %2"
      "  %3"
      "}"
      "QPushButton {"
      "  background: transparent; color: %4;"
      "  border: none; border-radius: 8px;"
      "  font-size: 12px; font-weight: 600; min-width: 32px; min-height: 32px;"
      "  padding: 0 4px;"
      "}"
      "QPushButton:hover { background: rgba(127,127,127,0.16); color: %5; }"
      "QPushButton:disabled { color: %4; }"
      "QFrame#NoteChromeSep { background: %6; border: none; }"
      "QLabel { background: transparent; color: %4;"
      "  font-size: 12px; font-weight: 600; }")
                                        .arg(NoteChrome::toolbarFill().name(
                                                 QColor::HexRgb),
                                             borderCss, radiusCss,
                                             NoteChrome::textSecondary().name(
                                                 QColor::HexRgb),
                                             NoteChrome::textPrimary().name(
                                                 QColor::HexRgb),
                                             NoteChrome::borderSoft().name(
                                                 QColor::HexRgb)));
#ifndef Q_OS_ANDROID
  // PageHud + ZoomHud share one chrome family (same height/radius/tokens).
  const bool darkHud = NoteChrome::isDark();
  const int hudRad = UiScale::dp(14);
  const auto hudQss = [&](const QString &name) {
    if (darkHud) {
      return QStringLiteral(
                 "QWidget#%1 {"
                 "  background: rgba(38, 38, 38, 0.94);"
                 "  border: 1px solid rgba(255,255,255,0.12);"
                 "  border-radius: %2px;"
                 "}"
                 "QLabel { background: transparent; color: %3;"
                 "  font-size: 12px; font-weight: 600; }"
                 "QPushButton { background: transparent; color: %4; border: none;"
                 " border-radius: 6px; font-size: 14px; font-weight: 600; padding: 0 4px; }"
                 "QPushButton:hover { background: rgba(255,255,255,0.10); }"
                 "QPushButton:disabled { color: rgba(255,255,255,0.28); }"
                 "QFrame#PageHudSep, QFrame#ZoomHudSep, QFrame#ZoomHudUndoSep {"
                 "  background: rgba(255,255,255,0.14); border: none; max-width: 1px;"
                 "}")
          .arg(name, QString::number(hudRad),
               NoteChrome::textPrimary().name(QColor::HexRgb),
               NoteChrome::textSecondary().name(QColor::HexRgb));
    }
    return QStringLiteral(
               "QWidget#%1 {"
               "  background: %2;"
               "  border: 1px solid %3;"
               "  border-radius: %4px;"
               "}"
               "QLabel { background: transparent; color: %5;"
               "  font-size: 12px; font-weight: 600; }"
               "QPushButton { background: transparent; color: %6; border: none;"
               " border-radius: 6px; font-size: 14px; font-weight: 600; padding: 0 4px; }"
               "QPushButton:hover { background: rgba(15,23,42,0.06); }"
               "QPushButton:disabled { color: rgba(15,23,42,0.28); }"
               "QFrame#PageHudSep, QFrame#ZoomHudSep, QFrame#ZoomHudUndoSep {"
               "  background: %3; border: none; max-width: 1px;"
               "}")
        .arg(name, NoteChrome::panelElevated().name(QColor::HexRgb),
             NoteChrome::border().name(QColor::HexRgb), QString::number(hudRad),
             NoteChrome::textPrimary().name(QColor::HexRgb),
             NoteChrome::textSecondary().name(QColor::HexRgb));
  };
  auto ensureHudShadow = [](QWidget *hud, bool dark) {
    if (!hud)
      return;
    auto *shadow = qobject_cast<QGraphicsDropShadowEffect *>(hud->graphicsEffect());
    if (!shadow) {
      shadow = new QGraphicsDropShadowEffect(hud);
      hud->setGraphicsEffect(shadow);
    }
    shadow->setBlurRadius(16);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, dark ? 64 : 40));
  };
  if (m_pageHud) {
    m_pageHud->setFixedHeight(UiScale::dp(36));
    m_pageHud->setStyleSheet(hudQss(QStringLiteral("PageHud")));
    ensureHudShadow(m_pageHud, darkHud);
  }
  if (m_zoomHud) {
    m_zoomHud->setFixedHeight(UiScale::dp(36));
    m_zoomHud->setStyleSheet(hudQss(QStringLiteral("ZoomHud")));
    ensureHudShadow(m_zoomHud, darkHud);
  }
#endif
}

void MainWindow::showNoteChromeEdgeMenu(const QPoint &globalPos) {
  QMenu menu(this);
  menu.setStyleSheet(blopWebMenuStyleSheet());
  auto addEdge = [&](const QString &label, NoteChromeEdge edge) {
    QAction *a = menu.addAction(label);
    a->setCheckable(true);
    a->setChecked(m_noteChromeEdge == edge);
    connect(a, &QAction::triggered, this, [this, edge]() { setNoteChromeEdge(edge); });
  };
  addEdge(QStringLiteral("Oben andocken"), NoteChromeEdge::Top);
  addEdge(QStringLiteral("Unten andocken"), NoteChromeEdge::Bottom);
  addEdge(QStringLiteral("Links andocken"), NoteChromeEdge::Left);
  addEdge(QStringLiteral("Rechts andocken"), NoteChromeEdge::Right);
  menu.exec(globalPos);
}

void MainWindow::positionDrawboardToolbar() {
  auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
  if (!tb || !m_editorCenterWidget)
    return;
  if (tb->isDragging())
    return;

#ifndef Q_OS_ANDROID
  using V = ModernToolbar::StudioToolbarVariant;
  const auto variant = tb->studioToolbarVariant();
  if (variant == V::ComplexRadial ||
      tb->currentStyle() == ModernToolbar::Radial) {
    const int W = m_editorCenterWidget->width();
    const int H = m_editorCenterWidget->height();
    const int s = UiScale::dp(280);
    tb->setMinimumSize(0, 0);
    tb->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    tb->resize(s, s);
    tb->move(qMax(UiScale::dp(12), W - s - UiScale::dp(24)),
             qMax(UiScale::dp(12), H - s - UiScale::dp(24)));
    tb->raise();
    return;
  }
  if (variant == V::VerticalGrid) {
    const int W = m_editorCenterWidget->width();
    const int H = m_editorCenterWidget->height();
    const int railW = UiScale::dp(96);
    const int railH = qMin(UiScale::dp(440), H - UiScale::dp(48));
    tb->setMinimumSize(0, 0);
    tb->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    tb->setFixedWidth(railW);
    tb->setGeometry(W - railW - UiScale::dp(12),
                    noteHeaderHeight() + UiScale::dp(12), railW, railH);
    tb->raise();
    return;
  }
  if (tb->currentStyle() != ModernToolbar::Normal)
    return;
#else
  if (tb->currentStyle() != ModernToolbar::Normal)
    return;
#endif

#ifndef Q_OS_ANDROID
  // Heal inconsistent state: docked studio toolbar must be the K horizontal pill.
  if (tb->isDockedMode() && tb->orientation() != ModernToolbar::Horizontal)
    tb->applyStudioSnappedPill();
#endif

  const int W = m_editorCenterWidget->width();
  const int H = m_editorCenterWidget->height();
  const int edgePad = UiScale::dp(12);

#ifndef Q_OS_ANDROID
  if (tb->isDockedMode()) {
    const int barH = qMax(tb->height(), UiScale::dp(64));
    const int minStudioPillW =
        UiScale::dp(56) * 10 + UiScale::dp(2) * 9 + UiScale::dp(24);
    const int barW = qMin(
        qMax(qMax(tb->calculateMinLength(), minStudioPillW), UiScale::dp(500)),
        W - edgePad * 2);
    tb->setMinimumSize(0, 0);
    tb->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    tb->setFixedHeight(barH);
    tb->setGeometry((W - barW) / 2, H - barH - edgePad, barW, barH);
    tb->raise();
    return;
  }
  const int railW = tb->preferredRailWidth();
  const int railH = qBound(UiScale::dp(260), tb->calculateMinLength(),
                           H - noteHeaderHeight() - edgePad * 2);
  int x = W - railW - edgePad;
  if (tb->isRailDockedLeft())
    x = edgePad;
  const int y = noteHeaderHeight() + edgePad;
  tb->setMinimumSize(0, 0);
  tb->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
  tb->setFixedWidth(railW);
  tb->setGeometry(x, y, railW, railH);
  tb->raise();
  return;
#else
  tb->applyDrawboardVerticalRail();
  const int railW = tb->preferredRailWidth();
  const int topY = noteHeaderHeight();
  const int h = qMax(UiScale::dp(200), H - topY - edgePad);
  int x = edgePad;
  if (!tb->isRailDockedLeft())
    x = qBound(edgePad, W - railW - edgePad, W - railW - edgePad);
  tb->setMinimumSize(0, 0);
  tb->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
  tb->setFixedWidth(railW);
  tb->setGeometry(x, topY, railW, h);
  tb->raise();
#endif
}

void MainWindow::positionNoteChrome() {
  if (!m_editorCenterWidget)
    return;

  const int margin = UiScale::dp(12);
  const int W = m_editorCenterWidget->width();
  const int H = m_editorCenterWidget->height();

#ifndef Q_OS_ANDROID
  int leftX = 0;
  int rightX = W;
  const bool pagesOnRight = pageRailOnRight();

  int favLeft = 0;
  int favRight = 0;
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    if (tb->isVisible() && tb->isDrawboardVerticalRail()) {
      if (tb->isRailDockedLeft())
        favLeft = tb->preferredRailWidth();
      else
        favRight = tb->preferredRailWidth();
    }
  }

  // Desktop note chrome source of truth: NoteToolbarHost + Page/Zoom HUDs.
  // Legacy Modern rail / left rail / bookmark / bottom notch stay off.
  if (m_noteLeftRail)
    m_noteLeftRail->hide();
  if (m_pageBookmarkRail)
    m_pageBookmarkRail->hide();
  if (m_noteBottomChrome)
    m_noteBottomChrome->hide();
  if (m_penPresetBar)
    m_penPresetBar->hide();
  if (auto *legacyTb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    if (m_noteToolbars)
      legacyTb->hide();
  }

  leftX = favLeft;
  rightX = W - favRight;

  // Pill/rail geometry must be current before anchoring the props card.
  positionDrawboardToolbar();
  positionNoteToolbars();
  if (m_pageHud && m_pageHud->isVisible()) {
    m_pageHud->adjustSize();
    // Studio page pill: fixed top-left inset (independent of dock).
    m_pageHud->move(UiScale::dp(16), UiScale::dp(16));
    m_pageHud->raise();
  }
  if (m_pageThumbnailSidebar && m_pageThumbnailSidebar->isVisible() &&
      !m_pageThumbnailSidebar->isCollapsed()) {
    const int drawerW = qMax(m_pageThumbnailSidebar->width(), UiScale::dp(190));
    int top = UiScale::dp(16);
    if (m_pageHud && m_pageHud->isVisible())
      top = m_pageHud->geometry().bottom() + UiScale::dp(10);
    const int bottomPad = UiScale::dp(16);
    const int h = qMax(UiScale::dp(200), H - top - bottomPad);
    m_pageThumbnailSidebar->setFixedWidth(drawerW);
    m_pageThumbnailSidebar->setGeometry(UiScale::dp(16), top, drawerW, h);
    m_pageThumbnailSidebar->raise();
  }
  if (m_zoomHud && m_zoomHud->isVisible()) {
    const bool radiantUndo =
        noteToolbarsActive() &&
        m_noteToolbars->style() == NoteToolbarStyle::Radiant;
    if (m_btnZoomHudUndo)
      m_btnZoomHudUndo->setVisible(radiantUndo);
    if (m_btnZoomHudRedo)
      m_btnZoomHudRedo->setVisible(radiantUndo);
    if (auto *undoSep = m_zoomHud->findChild<QFrame *>(
            QStringLiteral("ZoomHudUndoSep")))
      undoSep->setVisible(radiantUndo);
    m_zoomHud->adjustSize();
    // Prefer intrinsic size; fall back so a zero-size layout still paints.
    if (m_zoomHud->width() < 40 || m_zoomHud->height() < 20)
      m_zoomHud->resize(qMax(m_zoomHud->sizeHint().width(), 200),
                        UiScale::dp(34));
    int zx = qMax(16, W - m_zoomHud->width() - 16);
    int zy = qMax(16, H - m_zoomHud->height() - 16);
    if (noteToolbarsActive()) {
      const QRect tb = m_noteToolbars->activeRect();
      // Radiant: keep ~16px gap left of the fan (bottom: 16).
      if (tb.isValid() && m_noteToolbars->style() == NoteToolbarStyle::Radiant) {
        zx = tb.left() - m_zoomHud->width() - 16;
        zy = qMax(16, H - m_zoomHud->height() - 16);
        // Not enough room left of the wheel: stack the HUD above it instead.
        if (zx < 16) {
          zx = qMax(16, W - m_zoomHud->width() - 16);
          zy = qMax(16, tb.top() - m_zoomHud->height() - 12);
        }
      } else {
        QRect hud(zx, zy, m_zoomHud->width(), m_zoomHud->height());
        if (tb.isValid() && tb.intersects(hud.adjusted(-8, -8, 8, 8))) {
          zx = tb.left() - m_zoomHud->width() - 16;
          if (zx < 16) {
            zx = qMax(16, W - m_zoomHud->width() - 16);
            zy = qMax(16, tb.top() - m_zoomHud->height() - 16);
          }
        }
      }
    }
    m_zoomHud->move(zx, zy);
    m_zoomHud->raise();
  }

  // Tool options float as a light card — beside the J rail or above the K pill.
  // Hide on empty canvas selection so a clipped phantom panel never sticks around.
  bool propsHasSelection = false;
  if (MultiPageNoteView *nv = currentNoteView()) {
    if (QGraphicsScene *sc = nv->scene())
      propsHasSelection = !sc->selectedItems().isEmpty();
  } else if (CanvasView *cv = getCurrentCanvas()) {
    if (QGraphicsScene *sc = cv->scene())
      propsHasSelection = !sc->selectedItems().isEmpty();
  }
  if (m_toolPropertiesPanel && m_toolPropertiesVisible && !propsHasSelection) {
    m_toolPropertiesVisible = false;
    m_toolPropertiesPanel->hide();
  }
  if (m_toolPropertiesPanel && m_toolPropertiesVisible && propsHasSelection) {
    m_toolPropertiesPanel->show();
    m_toolPropertiesPanel->syncFromToolManager();
    const int propsW = m_toolPropertiesPanel->preferredWidth();
    const int propsH = m_toolPropertiesPanel->preferredHeight();
    const int bottomH = noteBottomChromeHeight();
    const int topClear = noteChromeClearanceTop();
    const int propsGap = UiScale::dp(10);
    auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
    const bool studioDockedPill =
        tb && tb->isStudioChrome() && tb->isDockedMode() &&
        tb->orientation() == ModernToolbar::Horizontal;
    const bool besideFloatRail =
        tb && tb->isVisible() && tb->isDrawboardVerticalRail();

    int x = 0;
    int y = 0;
    int panelH = propsH;
    if (studioDockedPill) {
      const QRect pill = tb->geometry();
      const int topLimit =
          noteHeaderHeight() + propsGap + topClear;
      const int spaceAbove = pill.top() - topLimit - propsGap;
      panelH = qMin(propsH, qMax(UiScale::dp(160), spaceAbove));
      x = pill.center().x() - propsW / 2;
      x = qBound(margin + noteChromeClearanceLeft(), x,
                 W - propsW - margin - noteChromeClearanceRight());
      y = pill.top() - panelH - propsGap;
      if (y < topLimit)
        y = topLimit;
    } else if (besideFloatRail) {
      int railW = tb->preferredRailWidth();
      const bool railLeft = tb->isRailDockedLeft();
      if (railLeft) {
        x = leftX + propsGap + noteChromeClearanceLeft();
      } else {
        x = qMax(leftX + margin + noteChromeClearanceLeft(),
                 W - railW - propsW - propsGap - noteChromeClearanceRight());
        if (pagesOnRight)
          x = qMin(x, rightX - propsW - propsGap);
      }
      y = noteHeaderHeight() + propsGap + topClear;
      const int maxH = qMax(0, H - y - bottomH - margin);
      panelH = qMin(propsH, maxH);
    } else if (noteToolbarsActive()) {
      // Desktop float/bar: pin bottom-right inside the editor surface.
      const int bottomClear = UiScale::dp(64) + bottomH;
      panelH = qMin(propsH, qMax(0, H - margin - bottomClear - topClear));
      x = W - propsW - UiScale::dp(16) - noteChromeClearanceRight();
      y = H - panelH - bottomClear;
      if (pagesOnRight)
        x = qMin(x, rightX - propsW - propsGap);
      x = qBound(margin + noteChromeClearanceLeft(), x,
                 W - propsW - margin - noteChromeClearanceRight());
      y = qBound(margin + topClear, y, H - panelH - margin);
    } else {
      int railW = UiScale::dp(64);
      bool railLeft = false;
      if (tb) {
        railW = tb->preferredRailWidth();
        railLeft = tb->isRailDockedLeft();
      }
      if (railLeft) {
        x = leftX + propsGap + noteChromeClearanceLeft();
      } else {
        x = qMax(leftX + margin + noteChromeClearanceLeft(),
                 W - railW - propsW - propsGap - noteChromeClearanceRight());
        if (pagesOnRight)
          x = qMin(x, rightX - propsW - propsGap);
      }
      y = noteHeaderHeight() + propsGap + topClear;
      const int maxH = qMax(0, H - y - bottomH - margin);
      panelH = qMin(propsH, maxH);
      y = qBound(margin + topClear, y, H - panelH - margin);
    }

    if (panelH < UiScale::dp(80)) {
      m_toolPropertiesPanel->hide();
    } else {
      m_toolPropertiesPanel->setGeometry(x, y, propsW, panelH);
      m_toolPropertiesPanel->raise();
      NoteChrome::clampWidgetToParent(m_toolPropertiesPanel,
                                      m_editorCenterWidget, margin);
    }
  } else if (m_toolPropertiesPanel) {
    m_toolPropertiesPanel->hide();
  }
#else
  const int leftX = 0;
  const int rightInset = 0;
  Q_UNUSED(rightInset);
#endif

  if (m_noteBottomChrome && m_noteBottomChrome->isVisible() &&
      !m_noteChromeDragging) {
    // Edge notch — content-sized, lightly inset so radii/borders are not clipped.
    const QRect content = noteChromeContentRect();
    const int thick = noteChromeThickness();
    const int edgePad = UiScale::dp(4);
    const bool a4 = (currentNoteView() != nullptr);
    m_noteBottomChrome->setMinimumSize(0, 0);
    m_noteBottomChrome->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    const QSize hint = m_noteBottomChrome->sizeHint();
    QRect geo;
    switch (m_noteChromeEdge) {
    case NoteChromeEdge::Top: {
      const int pillW =
          qBound(UiScale::dp(200),
                qMax(hint.width(), UiScale::dp(a4 ? 320 : 240)),
                qMax(0, content.width() - 2 * edgePad));
      const int x = content.left() + qMax(edgePad, (content.width() - pillW) / 2);
      geo = QRect(x, content.top() + edgePad, pillW, thick);
      break;
    }
    case NoteChromeEdge::Bottom: {
      const int pillW =
          qBound(UiScale::dp(200),
                qMax(hint.width(), UiScale::dp(a4 ? 320 : 240)),
                qMax(0, content.width() - 2 * edgePad));
      const int x = content.left() + qMax(edgePad, (content.width() - pillW) / 2);
      geo = QRect(x, content.bottom() - thick - edgePad + 1, pillW, thick);
      break;
    }
    case NoteChromeEdge::Left: {
      const int pillH =
          qBound(UiScale::dp(160),
                qMax(hint.height(), UiScale::dp(a4 ? 280 : 200)),
                qMax(0, content.height() - 2 * edgePad));
      const int y = content.top() + qMax(edgePad, (content.height() - pillH) / 2);
      geo = QRect(content.left() + edgePad, y, thick, pillH);
      break;
    }
    case NoteChromeEdge::Right: {
      const int pillH =
          qBound(UiScale::dp(160),
                qMax(hint.height(), UiScale::dp(a4 ? 280 : 200)),
                qMax(0, content.height() - 2 * edgePad));
      const int y = content.top() + qMax(edgePad, (content.height() - pillH) / 2);
      geo = QRect(content.right() - thick - edgePad + 1, y, thick, pillH);
      break;
    }
    }
    m_noteBottomChrome->setGeometry(geo);
    m_noteBottomChrome->raise();
  }

  positionDrawboardToolbar();
  if (m_floatingTools)
    m_floatingTools->raise();
  // Utilities notch sits under the Favorites rail at the corner so the rail
  // owns the bottom-right (or bottom-left) flush edge.
  if (m_noteBottomChrome && m_noteBottomChrome->isVisible())
    m_noteBottomChrome->raise();
  if (m_floatingTools &&
      qobject_cast<ModernToolbar *>(m_floatingTools) &&
      qobject_cast<ModernToolbar *>(m_floatingTools)->isDrawboardVerticalRail())
    m_floatingTools->raise();
  if (m_toolPropertiesPanel && m_toolPropertiesVisible)
    m_toolPropertiesPanel->raise();
  syncPenPresetBarGeometry();

#ifndef Q_OS_ANDROID
  if (m_radialFab && m_radialFab->isVisible() && !m_radialFab->isExpanded()) {
    const int fab = m_radialFab->collapsedSize();
    const int x = qMax(leftX + margin, W - margin - fab);
    const int y = qMax(margin, H - noteBottomChromeHeight() - fab - margin);
    if (m_radialFab->x() <= 0 && m_radialFab->y() <= 0)
      m_radialFab->move(x, y);
    else {
      const int nx = qBound(0, m_radialFab->x(), W - fab);
      const int ny = qBound(0, m_radialFab->y(), H - fab);
      m_radialFab->move(nx, ny);
    }
    m_radialFab->raise();
  }
  if (m_allPagesOverlay && m_allPagesOverlay->isVisible()) {
    m_allPagesOverlay->setGeometry(0, 0, W, H);
    m_allPagesOverlay->raise();
  }
  // Keep page rail + zoom HUD above toolbar chrome; PenStudio on top if open.
  if (m_pageBookmarkRail && m_pageBookmarkRail->isVisible())
    m_pageBookmarkRail->raise();
  if (m_zoomHud && m_zoomHud->isVisible())
    m_zoomHud->raise();
  if (m_penStudio && m_penStudio->isVisible())
    m_penStudio->raise();
#endif
}

void MainWindow::updateNoteBottomChrome() {
  if (!m_noteBottomChrome)
    return;
  // Android phone / simulate: single bottom bar is AndroidPhoneToolbar.
  if (qobject_cast<AndroidPhoneToolbar *>(m_floatingTools)) {
    m_noteBottomChrome->hide();
#ifndef Q_OS_ANDROID
    if (m_pageHud)
      m_pageHud->hide();
    if (m_zoomHud)
      m_zoomHud->hide();
#endif
    return;
  }
  MultiPageNoteView *view = nullptr;
  CanvasView *canvas = nullptr;
  if (m_editorTabs) {
    QWidget *w = m_editorTabs->currentWidget();
    if (auto *editor = qobject_cast<NoteEditor *>(w))
      view = editor->view();
    else if (auto *cv = qobject_cast<CanvasView *>(w))
      canvas = cv;
    else if (w)
      canvas = w->findChild<CanvasView *>();
  }
  if (!view && !canvas) {
    m_noteBottomChrome->hide();
#ifndef Q_OS_ANDROID
    if (m_pageHud)
      m_pageHud->hide();
    if (m_zoomHud)
      m_zoomHud->hide();
#endif
    return;
  }
#ifndef Q_OS_ANDROID
  // Desktop: corner HUDs replace the wide bottom chrome.
  m_noteBottomChrome->hide();
  if (m_pageHud)
    m_pageHud->setVisible(view != nullptr);
  if (m_zoomHud)
    m_zoomHud->setVisible(true);
#else
  m_noteBottomChrome->show();
#endif

  // Page controls only for A4 MultiPage notes — infinite canvas hides them.
  const bool a4 = (view != nullptr);
  if (m_btnNotePagePrev)
    m_btnNotePagePrev->setVisible(a4);
  if (m_btnNotePageNext)
    m_btnNotePageNext->setVisible(a4);
  if (m_lblNotePage)
    m_lblNotePage->setVisible(a4);

  if (view) {
    const int pages = qMax(1, view->pageCount());
    const int cur = qBound(1, view->currentPageIndex() + 1, pages);
    const bool bm = view->isPageBookmarked(view->currentPageIndex());
    if (m_lblNotePage) {
      const bool horiz = noteChromeEdgeIsHorizontal(m_noteChromeEdge);
      if (horiz) {
        m_lblNotePage->setText(
            QStringLiteral("%1%2 of %3")
                .arg(bm ? QStringLiteral("★ ") : QString())
                .arg(cur)
                .arg(pages));
      } else {
        m_lblNotePage->setText(
            QStringLiteral("%1%2/%3")
                .arg(bm ? QStringLiteral("★") : QString())
                .arg(cur)
                .arg(pages));
      }
    }
    if (m_lblNoteZoom)
      m_lblNoteZoom->setText(
          QStringLiteral("%1%").arg(qRound(view->zoomFactor() * 100.0)));
    if (m_lblPageHud) {
      m_lblPageHud->setText(
          QStringLiteral("Seite %1 / %2").arg(cur).arg(pages));
      if (m_pageHud)
        m_pageHud->adjustSize();
    }
    if (m_lblZoomHud)
      m_lblZoomHud->setText(
          QStringLiteral("%1%").arg(qRound(view->zoomFactor() * 100.0)));
    if (m_btnNotePagePrev)
      m_btnNotePagePrev->setEnabled(cur > 1);
    if (m_btnNotePageNext)
      m_btnNotePageNext->setEnabled(cur < pages);
  } else if (canvas) {
    if (m_lblNoteZoom)
      m_lblNoteZoom->setText(
          QStringLiteral("%1%").arg(qRound(canvas->transform().m11() * 100.0)));
    if (m_lblZoomHud)
      m_lblZoomHud->setText(
          QStringLiteral("%1%").arg(qRound(canvas->transform().m11() * 100.0)));
  }
  positionNoteChrome();
}

void MainWindow::syncPenPresetBarGeometry() {
  if (!m_penPresetBar || !m_editorCenterWidget)
    return;
  auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools);
  // Show PenPreset chips in Drawboard when an ink tool is active — presets
  // were previously only visible in docked horizontal mode (looked like dead UI).
  const ToolMode mode = ToolManager::instance().activeToolMode();
  const bool inkTool = (mode == ToolMode::Pen || mode == ToolMode::Pencil ||
                        mode == ToolMode::Highlighter);
  const bool show =
      m_floatingTools && m_floatingTools->isVisible() && tb && inkTool &&
      (tb->isDrawboardVerticalRail() ||
       (tb->currentStyle() == ModernToolbar::Normal && tb->isDockedMode()));
  if (!show) {
    m_penPresetBar->hide();
    return;
  }
  const int h = m_penPresetBar->preferredHeightPx();
  int x = 0;
  int y = 0;
  int w = 0;
  if (tb->isDrawboardVerticalRail()) {
    // Sit above the bottom utilities notch, beside the Favorites rail.
    const int margin = UiScale::dp(16);
    const int edgePad = UiScale::dp(4);
    const int bottomH = noteBottomChromeHeight();
    const int rightClear = noteChromeClearanceRight();
    const int leftClear = noteChromeClearanceLeft();
    const int hostW = m_editorCenterWidget->width();
    const int hostH = m_editorCenterWidget->height();
    w = qMin(UiScale::dp(280),
             qMax(UiScale::dp(160),
                  hostW - tb->width() - rightClear - leftClear - margin * 3));
    if (tb->isRailDockedLeft()) {
      x = tb->x() + tb->width() + margin;
    } else {
      x = hostW - tb->width() - rightClear - w - margin;
    }
    x = qBound(edgePad, x, hostW - w - edgePad);
    y = qMax(noteChromeClearanceTop() + margin,
             hostH - bottomH - h - margin - edgePad);
  } else {
    x = m_floatingTools->x();
    y = m_floatingTools->y() + m_floatingTools->height() + UiScale::dp(6);
    w = m_floatingTools->width();
  }
  m_penPresetBar->setGeometry(x, y, w, h);
  m_penPresetBar->show();
  m_penPresetBar->raise();
  const auto &cfg = ToolManager::instance().config();
  m_penPresetBar->syncActive(mode, cfg.penColor, cfg.penWidth);
}

MultiPageNoteView *MainWindow::currentNoteView() const {
  if (!m_editorTabs)
    return nullptr;
  if (auto *editor = qobject_cast<NoteEditor *>(m_editorTabs->currentWidget()))
    return editor->view();
  return nullptr;
}

void MainWindow::setLibrarySidebarMode(bool explorer) {
#ifndef Q_OS_ANDROID
  m_libraryExplorerMode = explorer;
  QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
      .setValue(QStringLiteral("ui/librarySidebarMode"),
                explorer ? QStringLiteral("explorer")
                         : QStringLiteral("library"));
  if (m_libraryModeGroup) {
    if (auto *b = m_libraryModeGroup->button(explorer ? 1 : 0))
      b->setChecked(true);
  }
  refreshLibraryModeSwitchChrome();
  applyLibrarySidebarMode();
  // Mode switch lives inside the nav panel — open the drawer if folded.
  if (m_shellStack && m_shellStack->currentIndex() == 1 && !m_isSidebarOpen)
    animateSidebar(true);
#else
  Q_UNUSED(explorer);
#endif
}

void MainWindow::applyLibrarySidebarMode() {
#ifndef Q_OS_ANDROID
  // Settings shell replaces mid chrome — never resurrect library search/modes.
  if (m_settingsShellActive) {
    if (m_libraryModeSwitch)
      m_libraryModeSwitch->hide();
    if (m_libraryExplorer)
      m_libraryExplorer->hide();
    if (m_sidebarSearchWrap)
      m_sidebarSearchWrap->hide();
    if (m_sidebarMidScroll)
      m_sidebarMidScroll->show();
    return;
  }
  const bool explorer = m_libraryExplorerMode;
  if (m_sidebarMidScroll)
    m_sidebarMidScroll->setVisible(!explorer);
  if (m_libraryExplorer) {
    m_libraryExplorer->setVisible(explorer);
    if (explorer && !m_rootPath.isEmpty())
      m_libraryExplorer->setRootPath(m_rootPath);
    m_libraryExplorer->setFilterText(m_sidebarSearch ? m_sidebarSearch->text()
                                                    : QString());
  }
  // Keep the search row mounted in both modes so the segment does not jump.
  if (m_sidebarSearchWrap)
    m_sidebarSearchWrap->setVisible(!m_settingsShellActive);
  if (m_sidebarSearch) {
    m_sidebarSearch->setPlaceholderText(
        explorer ? QStringLiteral("Dateien & Ordner filtern...")
                 : QStringLiteral("Bibliothek filtern…"));
  }
  if (m_libraryModeSwitch)
    m_libraryModeSwitch->show();
#else
  Q_UNUSED(m_libraryExplorerMode);
#endif
}

void MainWindow::refreshLibraryModeSwitchChrome() {
#ifndef Q_OS_ANDROID
  if (!m_libraryModeSwitch || !m_libraryModeGroup)
    return;
  const bool dark = BlopTheme::instance().isDark();
  const int segH = UiScale::dp(28);
  const int wrapH = UiScale::dp(34);
  m_libraryModeSwitch->setFixedHeight(wrapH);
  const QString seg = dark
      ? QStringLiteral(
            "QWidget#LibraryModeSwitch {"
            "  background: #181B22; border: none; border-radius: 8px;"
            "  margin-left: 8px; margin-right: 8px;"
            "  min-height: %2px; max-height: %2px;"
            "}"
            "QPushButton#LibraryModeLib, QPushButton#LibraryModeExp {"
            "  background: transparent; color: #9CA3AF; border: none;"
            "  border-radius: 6px; padding: 0 8px;"
            "  font-size: 12px; font-weight: 600;"
            "  min-height: %1px; max-height: %1px;"
            "}"
            "QPushButton#LibraryModeLib:checked,"
            "QPushButton#LibraryModeExp:checked {"
            "  background: #2D3340; color: #F3F4F6; border: none;"
            "}")
            .arg(segH)
            .arg(wrapH)
      : QStringLiteral(
            "QWidget#LibraryModeSwitch {"
            "  background: #E2E8F0; border: none; border-radius: 8px;"
            "  margin-left: 8px; margin-right: 8px;"
            "  min-height: %2px; max-height: %2px;"
            "}"
            "QPushButton#LibraryModeLib, QPushButton#LibraryModeExp {"
            "  background: transparent; color: #475569; border: none;"
            "  border-radius: 6px; padding: 0 8px;"
            "  font-size: 12px; font-weight: 600;"
            "  min-height: %1px; max-height: %1px;"
            "}"
            "QPushButton#LibraryModeLib:checked,"
            "QPushButton#LibraryModeExp:checked {"
            "  background: #FFFFFF; color: #0F172A; font-weight: 600;"
            "}")
            .arg(segH)
            .arg(wrapH);
  m_libraryModeSwitch->setStyleSheet(seg);
  if (m_libraryModeGroup) {
    const auto buttons = m_libraryModeGroup->buttons();
    for (QAbstractButton *b : buttons) {
      b->setFixedHeight(segH);
      if (b->graphicsEffect())
        b->setGraphicsEffect(nullptr);
    }
  }
#else
  ;
#endif
}

void MainWindow::refreshSidebarHeaderChrome() {
#ifndef Q_OS_ANDROID
  const bool darkHeader =
      BlopStyle::libraryTitleBar().lightness() < 148;
  const QString qss =
      BlopStyle::framedChromeIconButtonQss(darkHeader, BlopStyle::radiusMdDp(),
                                         BlopStyle::touchTargetMinDp());
  const QColor iconFg =
      darkHeader ? QColor(0xC8, 0xCD, 0xD8) : BlopStyle::paperInkMuted();
  if (m_btnSidebarNewNote) {
    m_btnSidebarNewNote->setIcon(
        createModernIcon(QStringLiteral("add"), iconFg));
    m_btnSidebarNewNote->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
    m_btnSidebarNewNote->setStyleSheet(qss);
  }
  if (m_closeSidebarBtn) {
    m_closeSidebarBtn->setIcon(
        createModernIcon(QStringLiteral("sidebar_panel"), iconFg));
    m_closeSidebarBtn->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
    m_closeSidebarBtn->setStyleSheet(QStringLiteral(
        "QPushButton#SidebarCollapseBtn {"
        "  background: transparent; border: none; border-radius: 6px;"
        "}"
        "QPushButton#SidebarCollapseBtn:hover {"
        "  background: rgba(255,255,255,0.08); border: none;"
        "}"));
  }
#endif
}

void MainWindow::refreshSidebarCloudSectionChrome() {
#ifndef Q_OS_ANDROID
  const bool darkNav = BlopTheme::instance().isDark();
  const QString muted =
      darkNav ? QStringLiteral("#9AA3B2")
              : BlopStyle::paperInkMuted().name(QColor::HexRgb);
  const QString titleCss =
      QStringLiteral(
          "color: %1; font-size: 10px; font-weight: 700; letter-spacing: 0.8px;"
          " background: transparent; padding: 4px 8px 2px 8px;")
          .arg(muted);
  if (QLabel *cloudHeader =
          findChild<QLabel *>(QStringLiteral("SidebarCloudHeader"))) {
    cloudHeader->setStyleSheet(titleCss);
  }
  if (QLabel *navHeader =
          findChild<QLabel *>(QStringLiteral("SidebarNavHeaderLabel"))) {
    navHeader->setStyleSheet(titleCss);
  }
  if (m_sidebarMidSplitter) {
    QPalette pal = m_sidebarMidSplitter->palette();
    pal.setColor(QPalette::Window, BlopStyle::librarySidebar());
    pal.setColor(QPalette::Base, BlopStyle::librarySidebar());
    m_sidebarMidSplitter->setPalette(pal);
    m_sidebarMidSplitter->update();
  }
  if (m_sidebarCloudList) {
    const QColor a = m_currentAccentColor.isValid() ? m_currentAccentColor
                                                    : BlopTheme::accentPrimary();
    const QString itemInk =
        darkNav ? QStringLiteral("#D5D8E0") : QStringLiteral("#1C1E24");
    const QString itemHover =
        darkNav ? QStringLiteral("rgba(255,255,255,0.06)")
                : QStringLiteral("rgba(0,0,0,0.05)");
    m_sidebarCloudList->setStyleSheet(QStringLiteral(
        "QListWidget#SidebarCloudList { background: transparent; border: none; outline: 0; }"
        "QListWidget#SidebarCloudList::item {"
        "  color: %4; padding: 6px 10px; border-radius: 8px;"
        "  font-weight: 500;"
        "}"
        "QListWidget#SidebarCloudList::item:hover { background: %5; }"
        "QListWidget#SidebarCloudList::item:selected {"
        "  background: rgba(%1,%2,%3,0.18);"
        "  color: %6; font-weight: 600;"
        "  border-left: 3px solid rgb(%1,%2,%3); }")
                                          .arg(a.red())
                                          .arg(a.green())
                                          .arg(a.blue())
                                          .arg(itemInk, itemHover,
                                               a.name(QColor::HexRgb)));
  }
#endif
}

#ifndef Q_OS_ANDROID
QWidget *MainWindow::makeSidebarSplitterPane(const QString &title,
                                             const QString &titleObjectName,
                                             QWidget *body) {
  auto *pane =
      new QWidget(m_sidebarMidHost ? m_sidebarMidHost
                                   : (body ? body->parentWidget() : nullptr));
  pane->setObjectName(QStringLiteral("SidebarSplitterPane"));
  pane->setAttribute(Qt::WA_StyledBackground, true);
  pane->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto *lay = new QVBoxLayout(pane);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(BlopStyle::controlGapDp()));
  if (!title.isEmpty()) {
    auto *lbl = new QLabel(title, pane);
    lbl->setObjectName(titleObjectName);
    lay->addWidget(lbl, 0);
  }
  if (body) {
    body->setParent(pane);
    lay->addWidget(body, 0);
  }
  return pane;
}

void MainWindow::persistLibrarySidebarSplitter() {
  if (!m_sidebarMidSplitter)
    return;
  QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
      .setValue(QStringLiteral("ui/librarySidebarSplitterV2"),
                m_sidebarMidSplitter->saveState());
}

void MainWindow::restoreLibrarySidebarSplitter() {
  if (!m_sidebarMidSplitter)
    return;
  const QByteArray state =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("ui/librarySidebarSplitterV2"))
          .toByteArray();
  if (!state.isEmpty())
    m_sidebarMidSplitter->restoreState(state);
}
#endif

void MainWindow::applyLibraryNoteFrame(bool on) {
#ifndef Q_OS_ANDROID
  const bool frame = on && NoteChrome::isDark();
  // Three-card shell: the nav panel widget is the frame; its body children
  // inside SidebarNavCard all paint the nav-card tone in both modes.
  const QColor well = BlopShell::navCardColor();
  const QColor panel = BlopShell::navCardColor();
  if (m_sidebarNavPanel) {
    m_sidebarNavPanel->setAttribute(Qt::WA_StyledBackground, true);
    m_sidebarNavPanel->setAutoFillBackground(true);
    m_sidebarNavPanel->setStyleSheet(
        QStringLiteral(
            "QWidget#SidebarNavPanel { background: %1; border: none; }")
            .arg(BlopShell::frameColor().name(QColor::HexRgb)));
  }
  if (m_sidebarNavCard) {
    m_sidebarNavCard->setStyleSheet(
        QStringLiteral("QWidget#SidebarNavCard { background: %1; }")
            .arg(BlopShell::navCardColor().name(QColor::HexRgb)));
  }
  if (QWidget *header =
          findChild<QWidget *>(QStringLiteral("SidebarNavHeader"))) {
    // Dark chrome strip continuing the title bar — part of the L-frame.
    header->setStyleSheet(QStringLiteral(
        "QWidget#SidebarNavHeader {"
        "  background: %1; border: none;"
        "}")
                            .arg(BlopShell::frameColor().name(QColor::HexRgb)));
  }
  const auto fill = [frame, well, panel](QWidget *w) {
    if (!w)
      return;
    w->setAutoFillBackground(true);
    QPalette pal = w->palette();
    const QColor c = frame ? well : panel;
    pal.setColor(QPalette::Window, c);
    pal.setColor(QPalette::Base, c);
    w->setPalette(pal);
  };
  const QString wellCss =
      frame ? QStringLiteral("background: %1;").arg(well.name(QColor::HexRgb))
            : QStringLiteral("background: %1;").arg(panel.name(QColor::HexRgb));
  if (m_sidebarMidScroll) {
    fill(m_sidebarMidScroll->viewport());
    fill(m_sidebarMidScroll->widget());
    if (m_sidebarMidScroll->viewport())
      m_sidebarMidScroll->viewport()->setStyleSheet(wellCss);
  }
  if (m_navSidebar) {
    fill(m_navSidebar);
    fill(m_navSidebar->viewport());
    if (m_navSidebar->viewport())
      m_navSidebar->viewport()->setStyleSheet(wellCss);
  }
  if (m_libraryExplorer)
    fill(m_libraryExplorer);
  // Header controls follow title-bar luminance (charcoal strip in Light).
  if (m_sidebarModeBtn) {
    const bool darkHeader =
        BlopStyle::libraryTitleBar().lightness() < 148;
    const QString ink =
        darkHeader ? QStringLiteral("#E8EAF0")
                   : BlopStyle::paperInk().name(QColor::HexRgb);
    m_sidebarModeBtn->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background: transparent; border: none; color: %1;"
        "  font-size: 14px; font-weight: 700; text-align: left; padding: 0;"
        "}"
        "QPushButton:hover { color: %2; }")
                                        .arg(ink, m_currentAccentColor.name(
                                                      QColor::HexRgb)));
  }
  refreshSidebarHeaderChrome();
  refreshLibraryModeSwitchChrome();
#else
  Q_UNUSED(on);
#endif
}

void MainWindow::applyNoteChromeTheme() {
#ifndef Q_OS_ANDROID
  if (m_editorCenterWidget) {
    m_editorCenterWidget->setStyleSheet(
        QStringLiteral("QWidget { background: %1; }")
            .arg(NoteChrome::canvasBg().name(QColor::HexRgb)));
  }
  if (m_noteLeftRail) {
    m_noteLeftRail->setAccentColor(NoteChrome::accent());
    refreshNoteLeftRailIcons();
    m_noteLeftRail->update();
  }
  if (m_pageThumbnailSidebar) {
    m_pageThumbnailSidebar->setAccentColor(NoteChrome::accent());
    m_pageThumbnailSidebar->rebuild();
  }
  if (m_pageBookmarkRail)
    m_pageBookmarkRail->refreshTheme();
  if (m_toolPropertiesPanel) {
    m_toolPropertiesPanel->setAccentColor(NoteChrome::accent());
    m_toolPropertiesPanel->syncFromToolManager();
  }
  if (m_toolOptionsStrip)
    m_toolOptionsStrip->refreshTheme();
  if (auto *view = currentNoteView())
    view->applyNoteChrome();
  if (m_allPagesOverlay)
    m_allPagesOverlay->setAccentColor(NoteChrome::accent());
  if (m_penPresetBar)
    m_penPresetBar->setAccentColor(NoteChrome::accent());
  if (m_noteBottomChrome) {
    applyNoteChromeLayoutOrientation();
    refreshNoteChromeStyle();
    refreshNoteBottomChromeIcons();
  }
  if (m_documentTabBar)
    m_documentTabBar->setNoteChromeMode(true);
  refreshNoteTitleChrome(true);
  if (auto *tb = qobject_cast<ModernToolbar *>(m_floatingTools)) {
    tb->setAccentColor(NoteChrome::accent());
    tb->update();
  }
  refreshOpenEditorSceneBackgrounds();
  applyLibraryNoteFrame(true);
  positionNoteChrome();
  styleStrukturBackPill();
  refreshEditorThemeToggle();
#endif
  styleNoteHeaderChrome();
  refreshTopNavChrome();
  refreshPageSettingsTheme();
}

void MainWindow::styleStrukturBackPill() {
  if (!m_strukturBackPill)
    return;
  const bool dark = NoteChrome::isDark();
  const QString bg = dark ? QStringLiteral("#1F2229")
                          : NoteChrome::panelElevated().name(QColor::HexRgb);
  const QString fg = NoteChrome::textPrimary().name(QColor::HexRgb);
  const QString hover =
      dark ? QStringLiteral("#2B2F38")
           : NoteChrome::accentSoft().name(QColor::HexArgb);
  const QString pressed =
      dark ? QStringLiteral("#3A3F4B")
           : NoteChrome::borderSoft().name(QColor::HexRgb);
  const QString border = NoteChrome::borderSoft().name(QColor::HexRgb);
  m_strukturBackPill->setStyleSheet(
      QStringLiteral("QPushButton#StrukturBackPill {"
                     "  background: %1; color: %2;"
                     "  border: 1px solid %3; border-radius: 17px;"
                     "  padding: 0 16px 0 14px;"
                     "  font-size: 13px; font-weight: 600;"
                     "}"
                     "QPushButton#StrukturBackPill:hover { background: %4; }"
                     "QPushButton#StrukturBackPill:pressed { background: %5; }")
          .arg(bg, fg, border, hover, pressed));
}

void MainWindow::refreshEditorThemeToggle() {
  if (!m_btnEditorThemeToggle)
    return;
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
  const bool inEditor =
      m_rightStack && m_rightStack->currentWidget() == m_editorContainer &&
      !onDashboard;
  const bool notesMode =
      m_modeSelector && m_modeSelector->currentIndex() == 0;
  const bool hasOpen =
      m_editorTabs && m_editorTabs->count() > 0 &&
      m_documentTabBar && m_documentTabBar->noteChromeMode();
  const bool show =
      notesMode && inEditor && hasOpen && !m_authNavigationLocked;
  m_btnEditorThemeToggle->setVisible(show);
  if (!show)
    return;
  const QColor ink = NoteChrome::textSecondary();
  m_btnEditorThemeToggle->setIcon(
      createModernIcon(QStringLiteral("palette"), ink));
  m_btnEditorThemeToggle->setToolTip(
      NoteChrome::isDark() ? QStringLiteral("Hell")
                           : QStringLiteral("Dunkel"));
  m_btnEditorThemeToggle->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
}

void MainWindow::refreshTopNavChrome() {
  // Single source of truth for the title bar — never paint a second palette
  // here (that left Dashboard white/paper while Notes stayed NoteChrome-dark).
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
  const bool inEditor =
      m_rightStack && m_rightStack->currentWidget() == m_editorContainer &&
      !onDashboard;
  const bool noteChrome =
      inEditor && m_documentTabBar && m_documentTabBar->noteChromeMode();
  refreshNoteTitleChrome(noteChrome);
}

void MainWindow::applyWindowControlsChrome(const QColor &foreground,
                                           bool lightTitleBar) {
#ifndef Q_OS_ANDROID
  if (m_winControls) {
    m_winControls->setChrome(foreground, lightTitleBar);
    m_winControls->setMaximized(isMaximized());
  }
#ifdef Q_OS_WIN
  syncWindowsDwmChrome();
#endif
#endif
}

void MainWindow::styleNoteHeaderChrome() {
  if (!m_noteHeader)
    return;
  m_noteHeader->setStyleSheet(
      QStringLiteral("QWidget#NoteHeader {"
                     "  background: %1;"
                     "  border-bottom: 1px solid %2;"
                     "}")
          .arg(NoteChrome::toolbarFill().name(QColor::HexRgb),
               NoteChrome::borderSoft().name(QColor::HexRgb)));
  if (m_lblNoteHeaderTitle) {
    m_lblNoteHeaderTitle->setStyleSheet(
        QStringLiteral("color: %1; font-size: 14px; font-weight: 700;"
                       " letter-spacing: -0.2px; background: transparent;")
            .arg(NoteChrome::textPrimary().name(QColor::HexRgb)));
  }
  if (m_lblNoteHeaderMeta) {
    m_lblNoteHeaderMeta->setStyleSheet(
        QStringLiteral("color: %1; font-size: 11px; font-weight: 600;"
                       " background: %2; border: 1px solid %3;"
                       " border-radius: 10px; padding: 4px 10px;")
            .arg(NoteChrome::textPrimary().name(QColor::HexRgb),
                 NoteChrome::accentSoft().name(QColor::HexArgb),
                 NoteChrome::rgbaCss(NoteChrome::accent(), 90)));
  }
  if (m_btnNoteHeaderLayout) {
    m_btnNoteHeaderLayout->setIcon(
        createModernIcon(QStringLiteral("palette"), NoteChrome::textSecondary()));
    m_btnNoteHeaderLayout->setStyleSheet(
        QStringLiteral("QToolButton { background: %1; border: 1px solid %2;"
                       "  border-radius: 10px; }"
                       "QToolButton:hover { background: %3; border-color: %4; }")
            .arg(NoteChrome::panelBg().name(QColor::HexRgb),
                 NoteChrome::borderSoft().name(QColor::HexRgb),
                 NoteChrome::accentSoft().name(QColor::HexArgb),
                 NoteChrome::accent().name(QColor::HexRgb)));
  }
}

void MainWindow::refreshNoteBottomChromeIcons() {
#ifndef Q_OS_ANDROID
  const QColor ic = NoteChrome::textSecondary();
  const QSize sz(UiScale::dp(18), UiScale::dp(18));
  auto apply = [&](QPushButton *btn, const QString &name) {
    if (!btn)
      return;
    btn->setText(QString());
    btn->setIcon(createModernIcon(name, ic));
    btn->setIconSize(sz);
  };
  apply(m_btnNoteUndo, QStringLiteral("undo"));
  apply(m_btnNoteRedo, QStringLiteral("redo"));
  apply(m_btnNotePagePrev, QStringLiteral("chevron_left"));
  apply(m_btnNotePageNext, QStringLiteral("chevron_right"));
  apply(m_btnNoteZoomOut, QStringLiteral("zoom_out"));
  apply(m_btnNoteZoomIn, QStringLiteral("zoom_in"));
  apply(m_btnNoteFitWidth, QStringLiteral("fit_width"));
  apply(m_btnNoteFitPage, QStringLiteral("fit_page"));
  apply(m_btnNoteChromeGrip, QStringLiteral("more_vert"));

  // Zoom HUD floating chrome — vector icons, no emoji glyphs.
  const QSize hudSz(UiScale::dp(16), UiScale::dp(16));
  auto applyHud = [&](QPushButton *btn, const QString &name) {
    if (!btn)
      return;
    btn->setText(QString());
    btn->setIcon(createModernIcon(name, ic));
    btn->setIconSize(hudSz);
  };
  applyHud(m_btnZoomHudUndo, QStringLiteral("undo"));
  applyHud(m_btnZoomHudRedo, QStringLiteral("redo"));
  if (m_zoomHud) {
    if (auto *out = m_zoomHud->findChild<QPushButton *>(
            QStringLiteral("ZoomHudOut")))
      applyHud(out, QStringLiteral("zoom_out"));
    if (auto *in =
            m_zoomHud->findChild<QPushButton *>(QStringLiteral("ZoomHudIn")))
      applyHud(in, QStringLiteral("zoom_in"));
    if (auto *fit = m_zoomHud->findChild<QPushButton *>(
            QStringLiteral("ZoomHudFit")))
      applyHud(fit, QStringLiteral("fit_width"));
    if (auto *fitPage = m_zoomHud->findChild<QPushButton *>(
            QStringLiteral("ZoomHudFitPage")))
      applyHud(fitPage, QStringLiteral("fit_page"));
  }
#endif
}

void MainWindow::refreshNoteLeftRailIcons() {
#ifndef Q_OS_ANDROID
  if (!m_noteLeftRail)
    return;
  const QColor ic = NoteChrome::textSecondary();
  QColor icDim = ic;
  icDim.setAlphaF(NoteChrome::isDark() ? 0.72 : 0.55);
  const QColor icActive = NoteChrome::textPrimary();
  auto setRailIcon = [&](const QString &id, const QString &glyph,
                         bool active = false) {
    m_noteLeftRail->setIcon(id, createModernIcon(glyph, active ? icActive : icDim));
  };
  setRailIcon(QStringLiteral("pages"), QStringLiteral("pages"),
              m_noteLeftRail->pagesExpanded());
  setRailIcon(QStringLiteral("allpages"), QStringLiteral("pages"));
  setRailIcon(QStringLiteral("bookmarks"), QStringLiteral("bookmark"));
  setRailIcon(QStringLiteral("history"), QStringLiteral("history"));
  setRailIcon(QStringLiteral("search"), QStringLiteral("search"));
  setRailIcon(QStringLiteral("props"), QStringLiteral("palette"),
              m_toolPropertiesVisible);
  setRailIcon(QStringLiteral("theme"), QStringLiteral("palette"));
#endif
}

void MainWindow::refreshNoteTitleChrome(bool noteChrome) {
#ifndef Q_OS_ANDROID
  const QString hoverGray =
      QStringLiteral("background: rgba(127,127,127,0.18);");

  // Guest/login Study surface is always dark. Every other surface follows the
  // active theme so the chosen text colors (BlopTheme / NoteChrome) always
  // contrast with the actual bar background.
  const bool authChrome = m_authNavigationLocked;
  const bool notesMode =
      m_modeSelector && m_modeSelector->currentIndex() == 0 && !authChrome;
  const bool onDashboard =
      m_shellStack && m_shellStack->currentIndex() == 0;
  const bool libraryShellChrome =
      !authChrome && !noteChrome &&
      (notesMode || onDashboard || m_settingsShellActive);
  const bool darkShell = BlopTheme::instance().isDark();

  // Library / Dashboard title bar: same surface as the content pane.
  // Desktop K = Notion paper (contrasts Obsidian sidebar). Android follows theme.
#ifdef Q_OS_ANDROID
  const QColor libraryBarBg = libraryPageBackground();
  const QColor libraryInk =
      darkShell ? BlopTheme::textPrimary() : BlopStyle::paperInk();
  const QColor libraryMuted =
      darkShell ? BlopTheme::textSecondary() : BlopStyle::paperInkMuted();
  const QColor libraryChip =
      darkShell ? QColor(255, 255, 255, 18) : BlopStyle::paperChipBg();
  const QColor libraryChipHover =
      darkShell ? QColor(255, 255, 255, 28) : QColor(0xEB, 0xEA, 0xE6);
  const QString libraryBorder =
      darkShell ? QStringLiteral("rgba(255,255,255,0.10)")
                : QStringLiteral("rgba(55,53,47,0.10)");
  const QString librarySep =
      darkShell ? QStringLiteral("rgba(255,255,255,0.12)")
                : QStringLiteral("rgba(55,53,47,0.14)");
#else
  const QColor libraryBarBg = BlopStyle::libraryTitleBar();
  // Contrast follows the painted chrome bar, not BlopTheme light/dark —
  // Light Mode still uses a charcoal title bar (Drawboard-style).
  const bool libraryBarDark = libraryBarBg.lightness() < 148;
  const QColor libraryInk =
      libraryBarDark ? BlopStyle::obsidianText() : BlopStyle::paperInk();
  const QColor libraryMuted =
      libraryBarDark ? QColor(0xB8, 0xBE, 0xC9) : BlopStyle::paperInkMuted();
  const QColor libraryChip =
      libraryBarDark ? QColor(255, 255, 255, 18) : BlopStyle::paperChipBg();
  const QColor libraryChipHover =
      libraryBarDark ? QColor(255, 255, 255, 28) : BlopStyle::paperHover();
  const QString libraryBorder =
      libraryBarDark ? QStringLiteral("rgba(255,255,255,0.10)")
                     : BlopStyle::paperBorder().name(QColor::HexRgb);
  const QString librarySep =
      libraryBarDark ? QStringLiteral("rgba(255,255,255,0.12)")
                     : QStringLiteral("rgba(55,53,47,0.14)");
#endif

  const QColor titleBg =
      authChrome ? BlopStyle::obsidianNav()
#ifdef Q_OS_ANDROID
                 : (libraryShellChrome || noteChrome)
                        ? libraryBarBg
                        : BlopTheme::surfaceBackground();
#else
                 : BlopShell::frameColor();
#endif
  // Icon contrast follows the painted title-bar luminance.
  const bool iconsOnDarkBar =
      authChrome || titleBg.lightness() < 148;
  const QColor brandFg =
      authChrome ? QColor(QStringLiteral("#F3F4F6"))
                 : (libraryShellChrome || noteChrome) ? libraryInk
                                                      : BlopTheme::textPrimary();
  const QColor chromeFg =
      authChrome ? QColor(QStringLiteral("#E8E4FF"))
                 : (noteChrome || libraryShellChrome)
                       ? libraryInk
                       : (notesMode ? BlopTheme::textPrimary()
                                    : (iconsOnDarkBar
                                           ? QColor(QStringLiteral("#E8E4FF"))
                                           : BlopTheme::textPrimary()));
  const QColor chromeMuted =
      authChrome ? QColor(QStringLiteral("#C8CDDC"))
                 : (noteChrome || libraryShellChrome)
                       ? libraryMuted
                       : (notesMode ? BlopTheme::textSecondary()
                                    : (iconsOnDarkBar
                                           ? QColor(QStringLiteral("#C8CDDC"))
                                           : BlopTheme::textSecondary()));
  const QColor winFg = chromeFg;

    if (m_titleBarWidget) {
    m_titleBarWidget->setAutoFillBackground(true);
    // No bottom edge under note chrome — active document tabs morph into the
    // ToolOptionsStrip; a hairline would cut through that join.
    m_titleBarWidget->setStyleSheet(
        QStringLiteral("QWidget#TitleBar { background: %1; border: none; }")
            .arg(titleBg.name(QColor::HexRgb)));
    QPalette pal = m_titleBarWidget->palette();
    pal.setColor(QPalette::Window, titleBg);
    pal.setColor(QPalette::Base, titleBg);
    m_titleBarWidget->setPalette(pal);
    m_titleBarWidget->update();
  }
  if (m_topNavControls) {
    m_topNavControls->setAttribute(Qt::WA_StyledBackground, true);
    m_topNavControls->setStyleSheet(
        QStringLiteral("background: transparent; border: none;"));
  }

  if (btnEditorMenu) {
    if (authChrome) {
      btnEditorMenu->hide();
    } else if (noteChrome) {
      // Same sidebar_panel glyph in light and dark — never a chevron.
      refreshSidebarToggleButton();
    } else if (!m_isSidebarOpen) {
      refreshSidebarToggleButton();
    } else {
      btnEditorMenu->setIcon(
          createModernIcon(QStringLiteral("menu"), chromeFg));
      btnEditorMenu->setStyleSheet(
          BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
    }
  }

  if (m_lblBrand) {
    m_lblBrand->setStyleSheet(
        QStringLiteral(
            "color: %1; font-size: 17px; font-weight: 800;"
            "letter-spacing: 0.4px; background: transparent; border: none;")
            .arg(brandFg.name(QColor::HexRgb)));
  }
  applyBrandMark();

  if (auto *editorBack =
          findChild<QPushButton *>(QStringLiteral("TitleBarEditorBack"))) {
    const bool showBack = noteChrome && !authChrome;
    editorBack->setVisible(showBack);
    editorBack->setStyleSheet(QStringLiteral(
        "QPushButton#TitleBarEditorBack {"
        "  color: %1; background: transparent; border: none;"
        "  border-radius: 6px; padding: 0 10px;"
        "  font-size: 13px; font-weight: 600;"
        "}"
        "QPushButton#TitleBarEditorBack:hover {"
        "  background: rgba(255,255,255,0.08);"
        "}")
                                   .arg(chromeFg.name(QColor::HexRgb)));
  }

  if (authChrome) {
    // Login gate: quiet brand left + drag stretch + window controls only.
    if (btnEditorMenu)
      btnEditorMenu->hide();
    if (m_titleBrandMark)
      m_titleBrandMark->show();
    if (m_lblBrand)
      m_lblBrand->show();
    if (m_titleBarSep)
      m_titleBarSep->hide();
    if (m_btnMode)
      m_btnMode->hide();
    if (m_btnAddWebBookmark)
      m_btnAddWebBookmark->hide();
    if (m_btnNewTab)
      m_btnNewTab->hide();
    if (m_titleSearchBar)
      m_titleSearchBar->hide();
    if (m_documentTabBar)
      m_documentTabBar->hide();
    if (m_btnEditorNoteOverflow)
      m_btnEditorNoteOverflow->hide();
#ifndef Q_OS_ANDROID
    if (m_btnTitleBarBell)
      m_btnTitleBarBell->hide();
    if (m_btnTitleBarPageManager)
      m_btnTitleBarPageManager->hide();
#endif
  }

  if (m_titleBarSep) {
    if (!authChrome)
      m_titleBarSep->setVisible(!noteChrome && !onDashboard &&
                                !libraryShellChrome);
    m_titleBarSep->setStyleSheet(
        noteChrome
            ? QStringLiteral("background: %1; border: none;")
                  .arg(NoteChrome::borderSoft().name(QColor::HexRgb))
            : QStringLiteral("background: %1; border: none;")
                  .arg(libraryShellChrome
                           ? librarySep
                           : BlopTheme::borderSubtle().name(QColor::HexArgb)));
  }

  if (m_btnMode) {
    if (noteChrome) {
      m_btnMode->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: %1; border: 1px solid %2; border-radius: 10px;"
          "  color: %3; font-size: 12px; font-weight: 650; padding: 0 14px;"
          "}"
          "QPushButton:hover { %4 border-color: %5; color: %6; }")
                                   .arg(NoteChrome::panelBg().name(QColor::HexRgb),
                                        NoteChrome::borderSoft().name(QColor::HexRgb),
                                        NoteChrome::textSecondary().name(QColor::HexRgb),
                                        hoverGray,
                                        NoteChrome::accent().name(QColor::HexRgb),
                                        NoteChrome::textPrimary().name(QColor::HexRgb)));
    } else if (libraryShellChrome) {
      m_btnMode->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: %1; border: 1px solid %2;"
          "  border-radius: 10px; color: %3; font-size: 12px; font-weight: 600;"
          "  padding: 0 12px;"
          "}"
          "QPushButton:hover { background: %4; border-color: rgba(91,157,255,0.35);"
          "  color: %5; }")
                                   .arg(libraryChip.name(QColor::HexArgb),
                                        libraryBorder,
                                        libraryInk.name(QColor::HexRgb),
                                        libraryChipHover.name(QColor::HexArgb),
                                        BlopTheme::accentPrimary().name(
                                            QColor::HexRgb)));
    } else {
      m_btnMode->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: %1;"
          "  border: 1px solid %2;"
          "  border-radius: 11px;"
          "  color: %3;"
          "  font-size: 12px; font-weight: 650;"
          "  padding: 0 14px;"
          "}"
          "QPushButton:hover {"
          "  background: %4;"
          "  border-color: %5;"
          "  color: %6;"
          "}")
                                   .arg(BlopTheme::surfaceMuted().name(QColor::HexRgb),
                                        BlopTheme::borderDefault().name(QColor::HexRgb),
                                        BlopTheme::textSecondary().name(QColor::HexRgb),
                                        BlopTheme::surfaceElevated().name(QColor::HexRgb),
                                        BlopTheme::accentPrimary().name(QColor::HexRgb),
                                        BlopTheme::textPrimary().name(QColor::HexRgb)));
    }
  }

  if (m_btnAddWebBookmark) {
    const QColor plusFg =
        authChrome ? QColor(QStringLiteral("#C8CDDC"))
                   : (noteChrome ? NoteChrome::textSecondary()
                                 : chromeFg);
    if (noteChrome) {
      m_btnAddWebBookmark->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: %1; border: none; border-radius: 8px;"
          "  color: %2; font-size: 18px; font-weight: 600;"
          "}"
          "QPushButton:hover { %3 }")
                                             .arg(NoteChrome::panelBg().name(
                                                      QColor::HexRgb),
                                                  plusFg.name(QColor::HexRgb),
                                                  hoverGray));
    } else {
      m_btnAddWebBookmark->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: %1;"
          "  border: 1px solid %2;"
          "  border-radius: 8px;"
          "  color: %3;"
          "  font-size: 18px; font-weight: 600;"
          "}"
          "QPushButton:hover { background: %4; border-color: %5; }")
                                             .arg(BlopTheme::surfaceMuted().name(
                                                      QColor::HexRgb),
                                                  BlopTheme::borderSubtle().name(
                                                      QColor::HexArgb),
                                                  plusFg.name(QColor::HexRgb),
                                                  BlopTheme::surfaceElevated().name(
                                                      QColor::HexRgb),
                                                  BlopTheme::accentPrimary().name(
                                                      QColor::HexRgb)));
    }
  }

  if (m_btnNewTab) {
    if (noteChrome) {
      const bool darkBar = darkShell;
      m_btnNewTab->setFixedSize(UiScale::dp(28), UiScale::dp(28));
      m_btnNewTab->setIcon(createModernIcon(
          QStringLiteral("add"),
          darkBar ? QColor(0xC8, 0xCC, 0xD4) : NoteChrome::textSecondary()));
      m_btnNewTab->setIconSize(QSize(UiScale::dp(16), UiScale::dp(16)));
      m_btnNewTab->setStyleSheet(
          darkBar
              ? QStringLiteral(
                    "QPushButton {"
                    "  background: rgba(255,255,255,0.06);"
                    "  border: none; border-radius: 16px;"
                    "}"
                    "QPushButton:hover {"
                    "  background: rgba(255,255,255,0.12);"
                    "}")
              : QStringLiteral(
                    "QPushButton {"
                    "  background: transparent; border: none; border-radius: 8px;"
                    "}"
                    "QPushButton:hover { %1 }")
                    .arg(hoverGray));
    } else {
      m_btnNewTab->setIcon(
          createModernIcon(QStringLiteral("add"), chromeFg));
      m_btnNewTab->setIconSize(QSize(18, 18));
      m_btnNewTab->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: transparent; border: none; border-radius: 8px;"
          "}"
          "QPushButton:hover { background: %1; }")
                                     .arg(iconsOnDarkBar
                                              ? QStringLiteral(
                                                    "rgba(255,255,255,0.10)")
                                              : BlopTheme::surfaceMuted().name(
                                                    QColor::HexArgb)));
    }
  }

  if (m_titleSearchBar) {
    if (noteChrome) {
      if (darkShell) {
        m_titleSearchBar->setStyleSheet(QStringLiteral(
            "QLineEdit {"
            "  background: rgba(255,255,255,0.06);"
            "  border: 1px solid rgba(255,255,255,0.08);"
            "  border-radius: 10px;"
            "  color: #E8EAEE; font-size: 12px;"
            "  padding: 0 14px;"
            "}"
            "QLineEdit:focus {"
            "  background: rgba(255,255,255,0.10);"
            "  border: 1px solid rgba(91,157,255,0.45);"
            "}"
            "QLineEdit::placeholder { color: rgba(255,255,255,0.38); }"));
      } else {
        m_titleSearchBar->setStyleSheet(QStringLiteral(
            "QLineEdit {"
            "  background: %1;"
            "  border: 1px solid %2;"
            "  border-radius: 10px;"
            "  color: %3; font-size: 12px;"
            "  padding: 0 14px;"
            "}"
            "QLineEdit:focus {"
            "  background: %1;"
            "  border: 1px solid %4;"
            "}"
            "QLineEdit::placeholder { color: %5; }")
                                            .arg(NoteChrome::panelBg().name(
                                                     QColor::HexRgb),
                                                 NoteChrome::borderSoft().name(
                                                     QColor::HexRgb),
                                                 NoteChrome::textPrimary().name(
                                                     QColor::HexRgb),
                                                 NoteChrome::accent().name(
                                                     QColor::HexRgb),
                                                 NoteChrome::textSecondary().name(
                                                     QColor::HexRgb)));
      }
    } else if (libraryShellChrome) {
      m_titleSearchBar->setStyleSheet(QStringLiteral(
          "QLineEdit {"
          "  background: %1;"
          "  border: 1px solid %2;"
          "  border-radius: 11px;"
          "  color: %3; font-size: 12px;"
          "  padding: 0 14px;"
          "}"
          "QLineEdit:focus {"
          "  background: %1;"
          "  border: 1px solid %4;"
          "}"
          "QLineEdit::placeholder { color: %5; }")
                                          .arg(libraryChip.name(QColor::HexArgb),
                                               libraryBorder,
                                               libraryInk.name(QColor::HexRgb),
                                               BlopTheme::accentPrimary().name(
                                                   QColor::HexRgb),
                                               libraryMuted.name(
                                                   QColor::HexRgb)));
    } else {
      m_titleSearchBar->setStyleSheet(QStringLiteral(
          "QLineEdit {"
          "  background: %1;"
          "  border: 1px solid %2;"
          "  border-radius: 11px;"
          "  color: %3; font-size: 12px;"
          "  padding: 0 14px;"
          "}"
          "QLineEdit:focus {"
          "  background: %1;"
          "  border: 1px solid %4;"
          "}"
          "QLineEdit::placeholder { color: %5; }")
                                          .arg(BlopTheme::surfaceMuted().name(
                                                   QColor::HexRgb),
                                               BlopTheme::borderDefault().name(
                                                   QColor::HexArgb),
                                               BlopTheme::textPrimary().name(
                                                   QColor::HexRgb),
                                               BlopTheme::accentPrimary().name(
                                                   QColor::HexRgb),
                                               BlopTheme::textTertiary().name(
                                                   QColor::HexRgb)));
    }
  }

  if (m_btnEditorNoteOverflow) {
    const QColor ic = noteChrome ? NoteChrome::textSecondary()
                                 : chromeMuted;
    m_btnEditorNoteOverflow->setIcon(
        createModernIcon(QStringLiteral("more_pill"), ic));
    m_btnEditorNoteOverflow->setStyleSheet(
      BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  }

#ifndef Q_OS_ANDROID
  if (m_btnTitleBarBell) {
    const QColor ic = notesMode ? chromeMuted
                                : (noteChrome ? NoteChrome::textSecondary()
                                              : chromeMuted);
    m_btnTitleBarBell->setIcon(createModernIcon(QStringLiteral("bell"), ic));
    m_btnTitleBarBell->setStyleSheet(
        BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  }
#endif

  if (m_btnTitleBarPageManager) {
    const QColor ic = noteChrome ? NoteChrome::textSecondary()
                                 : chromeMuted;
    m_btnTitleBarPageManager->setIcon(
        createModernIcon(QStringLiteral("pages_pill"), ic));
    m_btnTitleBarPageManager->setStyleSheet(
        BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
  }

  applyWindowControlsChrome(winFg, !iconsOnDarkBar);
  if (m_documentTabBar)
    m_documentTabBar->refreshTheme();
#endif
}

void MainWindow::showNoteBookmarksMenu() {
  auto *view = currentNoteView();
  if (!view || !view->note())
    return;
  QList<BlopInWindowMenu::Item> items;
  const QList<int> bms = view->note()->bookmarkedPageIndices();
  if (bms.isEmpty()) {
    items.push_back(
        {QStringLiteral("Keine Lesezeichen"), QIcon(), nullptr, false, false});
  } else {
    for (int idx : bms) {
      const QString title = view->pageTitle(idx);
      const bool here = (idx == view->currentPageIndex());
      BlopInWindowMenu::Item it;
      it.label = QStringLiteral("%1 — %2")
                     .arg(idx + 1)
                     .arg(title.isEmpty() ? QStringLiteral("Seite") : title);
      it.glyph = QStringLiteral("bookmark");
      it.checkable = true;
      it.checked = here;
      it.handler = [this, idx]() {
        if (auto *v = currentNoteView()) {
          v->scrollToPage(idx, true);
          updateNoteBottomChrome();
        }
      };
      items.push_back(it);
    }
    BlopInWindowMenu::Item sepBm;
    sepBm.separator = true;
    items.push_back(sepBm);
    items.push_back(
        {QStringLiteral("Nächstes Lesezeichen"), QIcon(),
         [this, bms]() {
           auto *v = currentNoteView();
           if (!v || bms.isEmpty())
             return;
           const int cur = v->currentPageIndex();
           int next = -1;
           for (int idx : bms) {
             if (idx > cur) {
               next = idx;
               break;
             }
           }
           if (next < 0)
             next = bms.first(); // wrap
           v->scrollToPage(next, true);
           updateNoteBottomChrome();
         },
         false, false, false, QStringLiteral("bookmarks")});
  }
  BlopInWindowMenu::Item sep;
  sep.separator = true;
  items.push_back(sep);
  const int cur = view->currentPageIndex();
  BlopInWindowMenu::Item bmHere;
  bmHere.label = view->isPageBookmarked(cur)
                     ? QStringLiteral("Lesezeichen hier entfernen")
                     : QStringLiteral("Aktuelle Seite markieren");
  bmHere.glyph = QStringLiteral("bookmark");
  bmHere.checkable = true;
  bmHere.checked = view->isPageBookmarked(cur);
  bmHere.handler = [this, cur]() {
    if (auto *v = currentNoteView()) {
      v->togglePageBookmark(cur);
      if (m_pageThumbnailSidebar)
        m_pageThumbnailSidebar->rebuild();
      updateNoteBottomChrome();
    }
  };
  items.push_back(bmHere);
  // Rename current page for clearer bookmark labels.
  items.push_back(
      {QStringLiteral("Seite umbenennen…"), QIcon(),
       [this, cur]() {
         auto *v = currentNoteView();
         if (!v || !v->note())
           return;
         const QString oldTitle = v->pageTitle(cur);
         const QString title = BlopDialogs::promptText(
             this, QStringLiteral("Seite umbenennen"),
             QStringLiteral("Titel für Seite %1:").arg(cur + 1),
             oldTitle.isEmpty() ? QStringLiteral("Seite %1").arg(cur + 1) : oldTitle);
         if (title.isNull())
           return;
         if (cur >= 0 && cur < v->note()->pages.size()) {
           v->note()->pages[cur].title = title.trimmed();
           if (m_pageThumbnailSidebar)
             m_pageThumbnailSidebar->rebuild();
           updateNoteBottomChrome();
         }
       },
       false, false, false, QStringLiteral("pencil")});
  QPoint anchor(UiScale::dp(60), UiScale::dp(80));
  if (m_noteLeftRail)
    anchor = m_noteLeftRail->mapToGlobal(
        QPoint(m_noteLeftRail->width(), UiScale::dp(80)));
  BlopInWindowMenu::show(this, anchor, items, BlopOverlay::Context::Editor);
}

void MainWindow::showNoteHistoryMenu() {
  auto *view = currentNoteView();
  if (!view)
    return;
  QList<BlopInWindowMenu::Item> items;
  items.push_back(
      {QStringLiteral("Rückgängig (%1)").arg(view->undoDepth()),
       QIcon(),
       [this]() {
         if (auto *v = currentNoteView())
           v->undo();
         updateNoteBottomChrome();
       },
       false, false, false, QStringLiteral("undo")});
  items.push_back(
      {QStringLiteral("Wiederholen (%1)").arg(view->redoDepth()),
       QIcon(),
       [this]() {
         if (auto *v = currentNoteView())
           v->redo();
         updateNoteBottomChrome();
       },
       false, false, false, QStringLiteral("redo")});
  BlopInWindowMenu::Item sep;
  sep.separator = true;
  items.push_back(sep);
  for (int i = 0; i < view->pageCount(); ++i) {
    const int strokes = view->strokeCountOnPage(i);
    items.push_back(
        {QStringLiteral("Zur Seite %1 · %2 Striche")
             .arg(i + 1)
             .arg(strokes),
         QIcon(),
         [this, i]() {
           if (auto *v = currentNoteView()) {
             v->scrollToPage(i, true);
             updateNoteBottomChrome();
           }
         },
         false, false, false, QStringLiteral("pages")});
  }
  QPoint anchor(UiScale::dp(60), UiScale::dp(120));
  if (m_noteLeftRail)
    anchor = m_noteLeftRail->mapToGlobal(
        QPoint(m_noteLeftRail->width(), UiScale::dp(120)));
  BlopInWindowMenu::show(this, anchor, items, BlopOverlay::Context::Editor);
}

void MainWindow::showNoteExportMenu(QWidget *anchor) {
  QPoint globalPos;
  if (anchor) {
    globalPos =
        anchor->mapToGlobal(QPoint(anchor->width(), UiScale::dp(40)));
  } else {
    globalPos = QCursor::pos();
  }

  if (auto *editor = m_editorTabs
                         ? qobject_cast<NoteEditor *>(m_editorTabs->currentWidget())
                         : nullptr) {
    editor->showOverflowMenuFromAnchor(anchor ? anchor
                                              : m_btnEditorNoteOverflow);
    return;
  }

  CanvasView *cv = getCurrentCanvas();
  if (!cv)
    return;

  QList<BlopInWindowMenu::Item> items;
  items.append({QStringLiteral("Als PDF exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString path = QFileDialog::getSaveFileName(
                      this, QStringLiteral("Als PDF exportieren"),
                      QStandardPaths::writableLocation(
                          QStandardPaths::DocumentsLocation) +
                          QStringLiteral("/Blop.pdf"),
                      QStringLiteral("PDF Dokument (*.pdf)"));
                  if (path.isEmpty())
                    return;
                  const bool ok = cv->exportToPDF(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("PDF gespeichert:\n%1").arg(path)
                         : QStringLiteral("PDF-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("file_output")});
  items.append({QStringLiteral("Als Bild exportieren"), QIcon(),
                [this, cv]() {
                  if (!cv)
                    return;
                  const QString path = QFileDialog::getSaveFileName(
                      this, QStringLiteral("Als Bild exportieren"),
                      QStandardPaths::writableLocation(
                          QStandardPaths::PicturesLocation) +
                          QStringLiteral("/Blop.png"),
                      QStringLiteral("PNG Bild (*.png)"));
                  if (path.isEmpty())
                    return;
                  const bool ok = cv->exportToImage(path);
                  BlopDialogs::notify(
                      this,
                      ok ? QStringLiteral("Exportiert")
                         : QStringLiteral("Fehler"),
                      ok ? QStringLiteral("Bild gespeichert:\n%1").arg(path)
                         : QStringLiteral("Bild-Export fehlgeschlagen."));
                },
                false, false, false, QStringLiteral("image")});
  BlopInWindowMenu::show(this, globalPos, items,
                         BlopOverlay::Context::Editor);
}

void MainWindow::switchToSelectTool() { onToolSelect(); }
void MainWindow::onToolSelect() { setActiveTool(CanvasView::ToolType::Select); }
void MainWindow::onToolPen() {
  if (m_activeToolType == CanvasView::ToolType::Pen) {
  } else {
    setActiveTool(CanvasView::ToolType::Pen);
  }
}
void MainWindow::onToolEraser() { setActiveTool(CanvasView::ToolType::Eraser); }
void MainWindow::onToolLasso() { setActiveTool(CanvasView::ToolType::Lasso); }
void MainWindow::onUndo() {
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->undo();
    syncNoteToolbarUndoState();
    return;
  }
  QWidget *cur = m_editorTabs ? m_editorTabs->currentWidget() : nullptr;
  if (auto *ed = qobject_cast<NoteEditor *>(cur)) {
    if (MultiPageNoteView *v = ed->view())
      v->undo();
  }
  syncNoteToolbarUndoState();
}
void MainWindow::onRedo() {
  if (CanvasView *cv = getCurrentCanvas()) {
    cv->redo();
    syncNoteToolbarUndoState();
    return;
  }
  QWidget *cur = m_editorTabs ? m_editorTabs->currentWidget() : nullptr;
  if (auto *ed = qobject_cast<NoteEditor *>(cur)) {
    if (MultiPageNoteView *v = ed->view())
      v->redo();
  }
  syncNoteToolbarUndoState();
}

bool MainWindow::noteToolbarsActive() const {
  return m_noteToolbars && m_noteToolbars->isVisible();
}

void MainWindow::syncNoteToolbarUndoState() {
  bool canUndo = false;
  bool canRedo = false;
  if (CanvasView *cv = getCurrentCanvas()) {
    canUndo = cv->canUndo();
    canRedo = cv->canRedo();
  } else if (MultiPageNoteView *v = currentNoteView()) {
    canUndo = v->canUndo();
    canRedo = v->canRedo();
  }
  if (m_noteToolbars)
    m_noteToolbars->setUndoRedoAvailable(canUndo, canRedo);
#ifndef Q_OS_ANDROID
  if (m_btnZoomHudUndo)
    m_btnZoomHudUndo->setEnabled(canUndo);
  if (m_btnZoomHudRedo)
    m_btnZoomHudRedo->setEnabled(canRedo);
#endif
}

void MainWindow::positionNoteToolbars() {
  if (!m_noteToolbars || !m_editorCenterWidget)
    return;
  const int top = noteHeaderHeight();
  m_noteToolbars->relayout(top);
  if (m_strukturBackPill && m_strukturBackPill->isVisible()) {
    const int m = UiScale::dp(12);
    m_strukturBackPill->adjustSize();
    int x = m + noteChromeClearanceLeft();
    int y = top + m;
    const QRect tb = m_noteToolbars->isVisible() ? m_noteToolbars->activeRect()
                                                 : QRect();
    if (tb.isValid() &&
        tb.intersects(QRect(x, y, m_strukturBackPill->width(),
                            m_strukturBackPill->height())))
      y = tb.bottom() + m;
    m_strukturBackPill->move(x, y);
    m_strukturBackPill->raise();
  }
  positionPageBookmarkRail();
}

void MainWindow::positionPageBookmarkRail() {
  // Studio Canvas: vertical bookmark rail retired — page pill + drawer only.
  if (m_pageBookmarkRail)
    m_pageBookmarkRail->hide();
}

void MainWindow::setPageBookmarkRailPref(bool on) {
  // Pref now means "page drawer available"; the old register rail stays off.
  m_pageBookmarkRailPref = on;
  QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
      .setValue(QStringLiteral("ui/pageBookmarkRail"), on);
  if (m_pageBookmarkRail)
    m_pageBookmarkRail->hide();
  if (!on && m_pageThumbnailSidebar) {
    m_pageThumbnailSidebar->setCollapsed(true);
    m_pageThumbnailSidebar->hide();
  }
  positionNoteChrome();
}

void MainWindow::showStrukturBackPill(StrukturNoteEditor *source,
                                      const QString &notePath) {
  if (!m_strukturBackPill || !source)
    return;
  m_strukturReturnEditor = source;
  m_strukturReturnNote.clear();
  m_strukturReturnPath = QFileInfo(notePath).absoluteFilePath();
  m_strukturBackPill->setText(QStringLiteral("←  Zurück zu ") +
                              source->displayTitle());
  syncStrukturBackPill();
}

void MainWindow::syncStrukturBackPill() {
  if (!m_strukturBackPill)
    return;
  if (!m_strukturReturnEditor) {
    m_strukturReturnNote.clear();
    m_strukturReturnPath.clear();
    m_strukturBackPill->hide();
    return;
  }
  QWidget *cur = m_editorTabs ? m_editorTabs->currentWidget() : nullptr;
  // Resolve the freshly opened A4 tab by path (async load).
  if (!m_strukturReturnNote && !m_strukturReturnPath.isEmpty() && cur &&
      qobject_cast<NoteEditor *>(cur)) {
    const QString tabPath =
        QFileInfo(cur->property("filePath").toString()).absoluteFilePath();
    if (sameNotePath(tabPath, m_strukturReturnPath))
      m_strukturReturnNote = cur;
  }
  const bool editorShown =
      m_rightStack && m_rightStack->currentWidget() == m_editorContainer;
  const bool show = editorShown && cur && m_strukturReturnNote &&
                    cur == m_strukturReturnNote.data();
  if (!show) {
    m_strukturBackPill->hide();
    return;
  }
  styleStrukturBackPill();
  m_strukturBackPill->show();
  positionNoteToolbars();
}

void MainWindow::returnToStruktur() {
  StrukturNoteEditor *editor = m_strukturReturnEditor.data();
  m_strukturReturnNote.clear();
  m_strukturReturnPath.clear();
  if (m_strukturBackPill)
    m_strukturBackPill->hide();
  if (!editor || !m_editorTabs || m_editorTabs->indexOf(editor) < 0) {
    m_strukturReturnEditor.clear();
    return;
  }
  m_editorTabs->setCurrentWidget(editor);
  if (m_documentTabBar)
    m_documentTabBar->setCurrentIndex(m_editorTabs->indexOf(editor));
  editor->refreshAllEmbeds();
  editor->revealLastOpenedEmbed();
}

bool MainWindow::moveLibraryPaths(const QStringList &sources,
                                  const QString &destDir) {
  if (sources.isEmpty() || destDir.isEmpty())
    return false;
  QFileInfo destInfo(destDir);
  if (!destInfo.exists() || !destInfo.isDir())
    return false;

  const QString destCanon = destInfo.canonicalFilePath().isEmpty()
                                ? destInfo.absoluteFilePath()
                                : destInfo.canonicalFilePath();
  bool any = false;
  for (const QString &sourcePath : sources) {
    if (sourcePath.isEmpty())
      continue;
    QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists())
      continue;
    const QString srcCanon = sourceInfo.canonicalFilePath().isEmpty()
                                 ? sourceInfo.absoluteFilePath()
                                 : sourceInfo.canonicalFilePath();
    if (srcCanon == destCanon)
      continue;
    if (sourceInfo.isDir() &&
        (destCanon == srcCanon ||
         destCanon.startsWith(srcCanon + QLatin1Char('/')) ||
         destCanon.startsWith(srcCanon + QLatin1Char('\\'))))
      continue;
    if (QFileInfo(sourceInfo.absolutePath()).canonicalFilePath() == destCanon ||
        QFileInfo(sourceInfo.absolutePath()).absoluteFilePath() ==
            destInfo.absoluteFilePath())
      continue;

    const QString newPath =
        QDir(destInfo.absoluteFilePath()).filePath(sourceInfo.fileName());
    if (QFile::exists(newPath)) {
      BlopDialogs::notify(
          this, QStringLiteral("Verschieben fehlgeschlagen"),
          QStringLiteral(
              "„%1“ existiert bereits im Zielordner.")
              .arg(sourceInfo.fileName()));
      continue;
    }
    bool ok = false;
    if (sourceInfo.isDir())
      ok = QDir().rename(sourcePath, newPath);
    else
      ok = QFile::rename(sourcePath, newPath);
    if (!ok) {
      BlopDialogs::notify(
          this, QStringLiteral("Verschieben fehlgeschlagen"),
          QStringLiteral("Konnte „%1“ nicht verschieben.")
              .arg(sourceInfo.fileName()));
      continue;
    }
    LibraryTagStore::remapPath(sourcePath, newPath);
    LibraryOrgStore::remapPath(sourcePath, newPath);
    any = true;
  }
  if (any) {
    applyLibraryFilters();
    updateSidebarBadges();
    if (m_libraryExplorer && !m_rootPath.isEmpty())
      m_libraryExplorer->setRootPath(m_rootPath);
    if (m_libraryTagsPanel)
      m_libraryTagsPanel->reload();
  }
  return any;
}

void MainWindow::onItemDropped(const QModelIndex &sourceIndex,
                               const QModelIndex &targetIndex) {
  if (!sourceIndex.isValid() || !targetIndex.isValid() || !m_fileModel)
    return;

  QModelIndex src = sourceIndex;
  QModelIndex dst = targetIndex;
  if (m_libraryProxy) {
    if (sourceIndex.model() == m_libraryProxy)
      src = m_libraryProxy->mapToSource(sourceIndex);
    if (targetIndex.model() == m_libraryProxy)
      dst = m_libraryProxy->mapToSource(targetIndex);
  }
  if (!src.isValid() || !dst.isValid())
    return;

  QString targetPath = m_fileModel->filePath(dst);
  QFileInfo targetInfo(targetPath);
  if (!targetInfo.isDir())
    targetPath = targetInfo.absolutePath();

  moveLibraryPaths({m_fileModel->filePath(src)}, targetPath);
}

void MainWindow::onTabChanged(int index) {
  // Persist view state of the note we're leaving.
  if (auto *prev = currentNoteView())
    prev->persistViewState(prev->property("viewStateKey").toString());

  if (m_documentTabBar) {
    if (index < 0)
      m_documentTabBar->setHomeActive(true);
    else
      m_documentTabBar->setCurrentIndex(index);
  }

  QWidget *current = m_editorTabs->currentWidget();
  NoteEditor *editor = qobject_cast<NoteEditor *>(current);
  if (editorTabIsWorkspace(current)) {
    switchToWorkspaceChrome();
  } else if (auto *struktur = qobject_cast<StrukturNoteEditor *>(current)) {
    switchToStrukturChrome();
    struktur->refreshAllEmbeds();
  } else if (index >= 0 && current && m_rightStack &&
             m_rightStack->currentWidget() == m_editorContainer) {
    switchToEditorChrome();
  }
  syncStrukturBackPill();
  if (m_pageBookmarkRail) {
    m_pageBookmarkRail->setNoteView(editor ? editor->view() : nullptr);
    m_pageBookmarkRail->setVisible(editor && editor->view() &&
                                   m_pageBookmarkRailPref);
    positionPageBookmarkRail();
  }
  if (m_noteSelChromeConn)
    disconnect(m_noteSelChromeConn);
  if (editor && editor->view()) {
    m_noteSelChromeConn = connect(
        editor->view(), &MultiPageNoteView::canvasSelectionPresenceChanged, this,
        [this](bool) { positionNoteChrome(); });
  }
  if (m_pageThumbnailSidebar) {
    if (editor && editor->view()) {
      m_pageThumbnailSidebar->setNoteView(editor->view());
      m_pageThumbnailSidebar->onCurrentPageChanged(
          editor->view()->currentPageIndex());
    } else {
      m_pageThumbnailSidebar->setNoteView(nullptr);
    }
  }


  // WICHTIG: ToolManager auf neuen View aktualisieren
  CanvasView *cv = getCurrentCanvas();
  if (cv && m_toolManager) {
    cv->setToolManager(m_toolManager);
  }

  setActiveTool(m_activeToolType);

  // --- Aktive Notiz in die rechte Sidebar + Header schreiben ---
  QString noteTitle;
  if (index >= 0)
    noteTitle = m_editorTabs->tabText(index);

  if (m_lblActiveNote)
    m_lblActiveNote->setText(QFileInfo(noteTitle).completeBaseName());

  rebuildPageSettingsTags();

  if (m_noteHeader) {
#ifdef Q_OS_ANDROID
    // Phone: document tabs already show the note title; page index lives in
    // the thumbnail strip. Drop the duplicate header band that stacked with
    // the phone toolbar clutter.
    if (UiScale::isAndroidPhoneUi(this)) {
      m_noteHeader->hide();
    } else if (index >= 0 && editor && editor->view()) {
      m_noteHeader->show();
      m_lblNoteHeaderTitle->setText(noteTitle);
      const int pageCount = editor->view()->pageCount();
      const int currentPage = qMax(0, editor->view()->currentPageIndex() + 1);
      m_lblNoteHeaderMeta->setText(
          QStringLiteral("Seite %1 / %2").arg(currentPage).arg(pageCount));
    } else {
      m_noteHeader->hide();
    }
#else
    m_noteHeader->hide();
#endif
  }
  updateNoteBottomChrome();
#ifndef Q_OS_ANDROID
  positionNoteChrome();
#endif
  if (m_editorCenterWidget)
    QCoreApplication::postEvent(
        m_editorCenterWidget,
        new QResizeEvent(m_editorCenterWidget->size(), m_editorCenterWidget->size()));

  // Metadaten aus der Datei lesen (Erstellt / Geändert) — Canvas + A4 NoteEditor.
  {
    QString filePath = currentEditorNotePath();
    if (filePath.isEmpty() && cv)
      filePath = cv->property("filePath").toString();
    if (!filePath.isEmpty()) {
      QFileInfo fi(filePath);
      if (fi.exists()) {
        if (m_lblMetaCreated)
          m_lblMetaCreated->setText(fi.birthTime().toString("dd.MM.yyyy"));
        if (m_lblMetaModified) {
          qint64 secsAgo = fi.lastModified().secsTo(QDateTime::currentDateTime());
          QString relTime;
          if (secsAgo < 60)
            relTime = "Gerade eben";
          else if (secsAgo < 3600)
            relTime = QString("Vor %1 Min.").arg(secsAgo / 60);
          else if (secsAgo < 86400)
            relTime = QString("Vor %1 Std.").arg(secsAgo / 3600);
          else
            relTime = fi.lastModified().toString("dd.MM.yyyy");
          m_lblMetaModified->setText(relTime);
        }
      }
    } else {
      if (m_lblMetaCreated)
        m_lblMetaCreated->setText(QStringLiteral("—"));
      if (m_lblMetaModified)
        m_lblMetaModified->setText(QStringLiteral("—"));
    }
  }

  // Seiten-Overlay schließen, wenn keine Notiz geöffnet ist
  if (index < 0 && m_pageSettingsOverlay && m_pageSettingsOverlay->isVisible())
    setPageSettingsOverlayVisible(false);

#ifdef Q_OS_ANDROID
  if (m_pageSettingsOverlay && m_pageSettingsOverlay->isVisible())
    setPageSettingsOverlayVisible(false);
#endif

  if (editor == nullptr && m_pageManager && m_pageManager->isVisible()) {
    m_pageManager->hide();
  }
  updateSidebarState();
}


void MainWindow::restoreWindowState() {
  QSettings settings("Blop", "BlopApp");

#ifdef Q_OS_ANDROID
  // Android must always use fullscreen metrics from the current device.
  // Restoring desktop-like window geometry/state can shift the whole UI and
  // produce clipped top/bottom areas after updates or device changes.
  showFullScreen();
  return;
#endif

  QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
  if (!screen)
    screen = QGuiApplication::primaryScreen();
  const QRect avail =
      screen ? screen->availableGeometry() : QRect(0, 0, 1280, 800);

  if (settings.contains("geometry") && settings.contains("windowState")) {
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
    show();
    // A frameless window often restores as a small default rect. Snap it
    // back to the screen it belongs on when that happens.
    if (width() < avail.width() * 6 / 10 || height() < avail.height() * 6 / 10)
      setGeometry(avail);
  } else {
    // Frameless windows ignore showMaximized() on Windows and stay at the
    // size hint (a half-size shell). Place the first run on the full screen.
#ifdef Q_OS_ANDROID
    showFullScreen();
#else
    setGeometry(avail);
    show();
    // Windows applies the frameless size hint after show(). Put the real
    // screen rect back once that has happened.
    QTimer::singleShot(0, this, [this, avail]() {
      if (!isVisible())
        return;
      if (geometry() != avail)
        setGeometry(avail);
    });
#endif
  }
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Back) {
    if (m_phoneLibraryNav && m_phoneLibraryNav->isMenuOpen()) {
      m_phoneLibraryNav->closeMenu();
      event->accept();
      return;
    }
  }
#ifdef Q_OS_ANDROID
  if (event->key() == Qt::Key_Back) {
    if (handleAndroidBack()) {
      event->accept();
      return;
    }
  }
#endif
  QMainWindow::keyPressEvent(event);
}

bool MainWindow::event(QEvent *event) {
#ifdef Q_OS_ANDROID
  if (event->type() == QEvent::KeyPress ||
      event->type() == QEvent::ShortcutOverride) {
    auto *ke = static_cast<QKeyEvent *>(event);
    if (ke->key() == Qt::Key_Back) {
      if (handleAndroidBack()) {
        event->accept();
        return true;
      }
    }
  }
#endif
  return QMainWindow::event(event);
}

void MainWindow::closeEvent(QCloseEvent *event) {
#ifdef Q_OS_ANDROID
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  if (now - m_lastBackHandledMs < 400) {
    event->ignore();
    return;
  }
  if (handleAndroidBack()) {
    event->ignore();
    return;
  }
#endif
  // Make sure no pending note changes are lost when the user closes the
  // window directly from the editor. Flush every open tab (Struktur debounce,
  // infinite canvas, A4 stickies) plus the A4 debounce buffer synchronously —
  // an async save could still be in flight when the process exits.
  flushAllOpenEditors();
  performAutoSave();
  // Do not drop mirrors still waiting for the debounce; folder mirrors are a
  // plain file copy so they are safe to finish synchronously (HTTP ones are
  // not worth blocking shutdown for).
  if (!m_mirrorBusy && !CloudLinkHub::instance().primaryUsesApi()) {
    m_mirrorBusy = true;
    while (!m_mirrorQueue.isEmpty()) {
      const QString p = *m_mirrorQueue.constBegin();
      m_mirrorQueue.remove(p);
      mirrorNoteNow(p);
    }
    m_mirrorBusy = false;
  }

#ifndef Q_OS_ANDROID
  QSettings settings("Blop", "BlopApp");
  settings.setValue("geometry", saveGeometry());
  settings.setValue("windowState", saveState());
#endif
  QMainWindow::closeEvent(event);
}

bool MainWindow::showAuthOverlay(const QUrl &url) {
#ifdef Q_OS_ANDROID
  // Google blocks OAuth inside embedded WebViews (disallowed_useragent). For
  // the Android PKCE flow we open the auth URL in a Chrome Custom Tab, which
  // runs in the same task and redirects back via
  // com.googleusercontent.apps.<client>:/oauth2redirect
  // (BlopActivity -> BlopOAuthBridge -> GoogleAuthManager).
  dismissAndroidOAuthOverlay();
  qInfo() << "showAuthOverlay: opening auth URL via Chrome Custom Tab";
  bool opened = false;
  QJniEnvironment env;
  if (env.isValid()) {
    QJniObject urlObj = QJniObject::fromString(url.toString());
    QJniObject::callStaticMethod<void>(
        "com/benschwank/blop/BlopOAuthBridge", "openAuthUrl",
        "(Ljava/lang/String;)V", urlObj.object<jstring>());
    opened = true;
  } else {
    qWarning() << "showAuthOverlay: JNI environment not available, falling back to QDesktopServices";
    opened = QDesktopServices::openUrl(url);
  }
  if (!opened) {
    qCritical() << "showAuthOverlay: failed to open auth URL"
                << url
                << "— no browser installed OR Android 11+ <queries> blocks it.";
    // v3.18.6: release the PKCE in-progress lock immediately so the user
    // can retry without having to wait 60 s for the stale-timeout.
    GoogleAuthManager::instance().cancelPendingLogin();
    // v3.18.6: surface the failure to the user instead of silently doing
    // nothing. Use BlopModal::execBlocking so we never spawn a top-level
    // QWindow that would trip the EGL deadlock path (see settings crash
    // fix in v3.18.5).
    QDialog dlg(this);
    dlg.setWindowTitle(tr("Anmeldung fehlgeschlagen"));
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                         UiScale::dp(BlopStyle::edgeInsetDp()),
                         UiScale::dp(BlopStyle::edgeInsetDp()),
                         UiScale::dp(BlopStyle::edgeInsetDp()));
    lay->setSpacing(UiScale::dp(BlopStyle::sectionGapDp()));
    auto *lbl = new QLabel(
        tr("Es konnte kein Browser geöffnet werden. Stelle sicher, dass"
           " Chrome oder ein anderer Browser installiert ist und versuche"
           " es erneut."),
        &dlg);
    lbl->setWordWrap(true);
    lbl->setStyleSheet(BlopTheme::themed(QStringLiteral(
        "color: %1; background: transparent;")
        .arg(BlopTheme::textPrimary().name())));
    lay->addWidget(lbl);
    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch(1);
    auto *ok = new QPushButton(tr("OK"), &dlg);
    ok->setStyleSheet(BlopTheme::primaryButtonQss());
    ok->setDefault(true);
    btnRow->addWidget(ok);
    lay->addLayout(btnRow);
    QObject::connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    BlopModal::execBlocking(this, &dlg);
  }
  return opened;
#else
  // Desktop: system browser opens the GIS bridge on blop-study.com.
  // After GIS, the page posts the credential and opens blop://oauth/done?state=…
  // (poll on /api/auth/google/desktop/claim still succeeds if the scheme is blocked).
  return QDesktopServices::openUrl(url);
#endif
}

#ifdef Q_OS_ANDROID
void MainWindow::resetOAuthTimer() {
    // Kept for ABI/call-site compatibility. Deep-link success no longer clears
    // in-flight here — MainWindow waits for idToken / authenticationFailed so
    // a mid-exchange unlock cannot leave the UI inconsistent.
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        MainWindow *mainWin = qobject_cast<MainWindow*>(widget);
        if (mainWin) {
            qInfo() << "MainWindow: resetOAuthTimer (no-op while verifying)";
            return;
        }
    }
    qWarning() << "MainWindow: resetOAuthTimer called but no MainWindow instance found";
}
#endif

// ============================================================================
// BLOP_UI_OVERLAYS — dev gallery: oeffnet jedes Overlay/Dialog/Menue der
// Desktop-App einmal, speichert <dir>\dark|light\NN_<name>.png + index.log.
// ============================================================================
void MainWindow::runOverlayGallery(const QString &root) {
#ifdef Q_OS_ANDROID
  Q_UNUSED(root);
#else
  // Hard-Watchdog: ein nativer modaler Dialog wuerde den Event-Loop
  // einfrieren; nach dem Gesamtbudget hart beenden, damit kein Fenster
  // stehen bleibt. Laueft unabhaengig vom Qt-Loop.
  std::thread([] {
    std::this_thread::sleep_for(std::chrono::minutes(8));
    std::_Exit(0);
  }).detach();

  QDir().mkpath(root + QStringLiteral("/dark"));
  QDir().mkpath(root + QStringLiteral("/light"));
  // Split-Phase (s.u.): eigene Logdatei je Lauf, sonst ueberschreibt
  // der zweite Prozess das Log des ersten.
  const QString phaseOnly =
      qEnvironmentVariable("BLOP_UI_OVERLAYS_PHASE").toLower();
  QFile lf(QDir(root).filePath(
      phaseOnly.isEmpty()
          ? QStringLiteral("index.log")
          : QStringLiteral("index_%1.log").arg(phaseOnly)));
  if (!lf.open(QIODevice::WriteOnly | QIODevice::Text)) {
    qWarning("BLOP_UI_OVERLAYS: cannot write %s",
             qUtf8Printable(lf.fileName()));
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
    return;
  }
  QTextStream ts(&lf);
  ts.setEncoding(QStringConverter::Utf8);
  auto lg = [&ts](const QString &m) { ts << m << QLatin1Char('\n'); ts.flush(); };

  auto wait = [](int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
  };
  auto defer = [this](std::function<void()> fn) {
    QTimer::singleShot(0, this, std::move(fn));
  };

  int counter = 0;
  QString phase;
  auto savePng = [&](const QPixmap &pm, const QString &name) {
    pm.save(QDir(root).filePath(
        QStringLiteral("%1/%2_%3.png")
            .arg(phase)
            .arg(counter, 2, 10, QLatin1Char('0'))
            .arg(name)));
  };
  // Fenster + sichtbare Popup-Top-Level in ein Bild; modale Top-Level-
  // Dialoge (Onboarding) greifen wir direkt.
  auto shot = [&](const QString &name) {
    wait(160);
    if (QWidget *m = qApp->activeModalWidget()) {
      if (m->isWindow() && m->isVisible()) {
        savePng(m->grab(), name);
        return;
      }
    }
    QPixmap pm = grab();
    QPainter p(&pm);
    for (QWidget *w : QApplication::topLevelWidgets()) {
      if (w == this || !w->isVisible())
        continue;
      const Qt::WindowFlags f = w->windowFlags();
      if (!(f & Qt::Popup) && !(f & Qt::Tool) && !(f & Qt::ToolTip))
        continue;
      p.drawPixmap(mapFromGlobal(w->mapToGlobal(QPoint(0, 0))), w->grab());
    }
    p.end();
    savePng(pm, name);
  };
  // Frisst DeferredDelete-Events: geschlossene Overlays duerfen in den
  // verschachtelten Eventloops der Galerie NICHT abgerissen werden.
  // Ihr Abriss (~BlopModal -> Kind-Destruktoren) crasht dort in
  // Qt-intern kaputter Reihenfolge (z. B. ~QAbstractItemView vs. ein
  // bereits geloeschtes Model/SelModel, repoduzierbar an
  // dash_cal_max / dlg_prompt_choice). Sie bleiben stattdessen
  // versteckt bestehen — der Hook-Prozess endet ohnehin.
  struct DeferredDeleteBlocker final : QObject {
    bool eventFilter(QObject *o, QEvent *e) override {
      if (e->type() == QEvent::DeferredDelete)
        return true;
      return QObject::eventFilter(o, e);
    }
  };
  auto *delBlocker = new DeferredDeleteBlocker;
  delBlocker->setParent(this);
  auto blockDeletes = [this, delBlocker]() {
    for (QWidget *w : findChildren<QWidget *>())
      w->installEventFilter(delBlocker);
    for (QWidget *w : QApplication::topLevelWidgets())
      w->installEventFilter(delBlocker);
  };
  auto closePopups = [&]() {
    blockDeletes();
    if (QDialog *d = qobject_cast<QDialog *>(qApp->activeModalWidget()))
      d->reject();
    for (QWidget *w : QApplication::topLevelWidgets()) {
      if (w == this || !w->isVisible())
        continue;
      const Qt::WindowFlags f = w->windowFlags();
      if ((f & Qt::Popup) || (f & Qt::Tool) || (f & Qt::ToolTip) ||
          w->inherits("QDialog"))
        w->hide();
    }
    // In-window Menues (BlopInWindowMenu = QFrame-Kind des Fensters).
    for (QWidget *b :
         findChildren<QWidget *>(QStringLiteral("BlopInWindowMenuBackdrop")))
      b->close();
    // Lasso-/Transform-/Crop-Session auf der Test-Notiz beenden, sonst
    // zeigt NoteSelectionMenu/TransformOverlay sich nach dem hide() wieder.
    if (MultiPageNoteView *v = currentNoteView()) {
      v->cancelCrop();
      v->applyTransform();
      if (v->scene())
        v->scene()->clearSelection();
    }
    // Klassenweise in-window Popups, die ohne Popup-Flag leben.
    for (QWidget *w : findChildren<QWidget *>()) {
      const QLatin1String cn(w->metaObject()->className());
      if (w->isVisible() &&
          (cn == QLatin1String("NoteSelectionMenu") ||
           cn == QLatin1String("GraphQuickActionPopup") ||
           cn == QLatin1String("DoneTodosOverlay") ||
           cn == QLatin1String("ToolPickerOverlay") ||
           cn == QLatin1String("AllPagesOverlay") ||
           cn == QLatin1String("BloomMenu") ||
           cn == QLatin1String("PenStudioPopover") ||
           cn == QLatin1String("NoteSettingsPopup") ||
           cn == QLatin1String("NoteToolMenuPopup") ||
           cn == QLatin1String("ToolPropertiesPanel") ||
           cn == QLatin1String("CropMenu")))
        w->hide();
    }
    for (BlopModal *m : findChildren<BlopModal *>())
      m->dismiss();
    // dismiss() ist animiert (~140ms Fade) und emittted() treibt
    // execBlocking — erst abwarten, dann nur echte Reste verstecken.
    wait(320);
    for (BlopModal *m : findChildren<BlopModal *>())
      if (m->isVisible())
        m->hide();
    wait(60);
  };
  auto findBtn = [](QWidget *host, const QString &text) -> QPushButton * {
    for (QPushButton *b : host->findChildren<QPushButton *>())
      if (b->text() == text)
        return b;
    return nullptr;
  };
  auto postCtx = [](QWidget *w, const QPoint &pos) {
    auto *ev = new QContextMenuEvent(QContextMenuEvent::Mouse, pos,
                                     w->mapToGlobal(pos));
    QCoreApplication::postEvent(w, ev);
  };
  auto centerGlobal = [this]() {
    return mapToGlobal(rect().center());
  };
  auto sendToView = [](MultiPageNoteView *v, QEvent::Type t,
                       const QPoint &pos) {
    const bool rel = t == QEvent::MouseButtonRelease;
    QMouseEvent e(t, QPointF(pos),
                  QPointF(v->viewport()->mapToGlobal(pos)),
                  t == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                  rel ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    if (t == QEvent::MouseButtonPress)
      v->mousePressEvent(&e);
    else if (t == QEvent::MouseMove)
      v->mouseMoveEvent(&e);
    else
      v->mouseReleaseEvent(&e);
  };
  auto drawStroke = [&](MultiPageNoteView *v) {
    noteActivateTool(ToolMode::Pen);
    const QPointF c = v->mapToScene(v->viewport()->rect().center());
    QVector<QPointF> pts;
    for (int i = 0; i <= 10; ++i)
      pts.append(c + QPointF(-80.0 + i * 16.0, 16.0 * std::sin(i * 0.9)));
    sendToView(v, QEvent::MouseButtonPress, v->mapFromScene(pts.first()));
    for (int i = 1; i < pts.size(); ++i)
      sendToView(v, QEvent::MouseMove, v->mapFromScene(pts[i]));
    sendToView(v, QEvent::MouseButtonRelease, v->mapFromScene(pts.last()));
    wait(80);
    return c;
  };
  auto lassoSelect = [&](MultiPageNoteView *v, const QPointF &c) {
    // Echtes Werkzeug ueber den ToolManager aktivieren — setToolMode()
    // setzt nur den Cursor-Modus, die Events laufen ueber
    // ToolEngine::activeTool(). Default-lassoMode ist Rectangle, daher
    // eine schlichte Diagonale statt eines Freihand-Loops.
    noteActivateTool(ToolMode::Lasso);
    QVector<QPointF> pts;
    pts << c + QPointF(-140, -90) << c + QPointF(-60, -30)
        << c + QPointF(60, 30) << c + QPointF(140, 90);
    sendToView(v, QEvent::MouseButtonPress, v->mapFromScene(pts.first()));
    for (int i = 1; i < pts.size(); ++i)
      sendToView(v, QEvent::MouseMove, v->mapFromScene(pts[i]));
    wait(120);
    sendToView(v, QEvent::MouseButtonRelease, v->mapFromScene(pts.last()));
    wait(200);
    noteActivateTool(ToolMode::Pen);
  };

  struct Entry {
    QString name, cls, how;
    std::function<bool(QString *)> open;
    std::function<void()> close;
    QString nr;
    /// Steuert Shot/Close/Log komplett selbst ueber interne Timer
    /// (mehrseitige exec-Dialoge). `waitMs` deckelt die Wartezeit.
    bool selfManaged = false;
    int waitMs = 1100;
  };

  // WICHTIG: Shot/Close laufen ueber Timer — ein QMenu::exec/execBlocking
  // innerhalb des Openers startet einen tieferen Nested-Loop, aus dem ein
  // wartendes QEventLoop nicht aufwacht. Timer feuern trotzdem im exec-Loop.
  auto runEntries = [&](const QVector<Entry> &list) {
    for (const Entry &e : list) {
      ++counter;
      const int num = counter;
      QString err;
      bool ok = false;
      if (e.open)
        ok = e.open(&err);
      else
        err = e.nr;
      lg(QStringLiteral("%1 %2 %3 — begin").arg(phase).arg(num).arg(e.name));
      if (ok && e.selfManaged) {
        blockDeletes();
        wait(e.waitMs);
        blockDeletes();
        wait(60);
      } else if (ok) {
        // Widgets koennen beim Oeffnen schon deleteLater()s auf interne
        // Teile queued haben (z. B. baut QCalendarWidget Views neu) —
        // lieber sofort flushen, solange der Baum komplett ist.
        QCoreApplication::sendPostedEvents(nullptr,
                                           QEvent::DeferredDelete);
        QTimer::singleShot(500, this, [&, num, e]() {
          shot(e.name);
          lg(QStringLiteral("%1 %2 %3 [%4] via %5 — OK")
                 .arg(phase)
                 .arg(num, 2, 10, QLatin1Char('0'))
                 .arg(e.name, e.cls, e.how));
        });
        QTimer::singleShot(750, this, [&, e]() {
          blockDeletes();
          if (e.close)
            e.close();
          else
            closePopups();
        });
        wait(1250);
        // Reste melden — ein nicht geschlossenes Overlay darf nicht in
        // den naechsten Shot laufen.
        QStringList rest;
        for (QWidget *w : findChildren<QWidget *>()) {
          const QLatin1String cn(w->metaObject()->className());
          if (w->isVisible() &&
              (cn.endsWith(QLatin1String("Overlay")) ||
               cn.endsWith(QLatin1String("Popup")) ||
               cn.endsWith(QLatin1String("Popover")) ||
               cn.endsWith(QLatin1String("Menu")) ||
               cn == QLatin1String("BlopModal")))
            rest.append(QString::fromLatin1(cn));
        }
        for (QWidget *w : QApplication::topLevelWidgets()) {
          if (w != this && w->isVisible() &&
              (w->windowFlags() & Qt::Popup))
            rest.append(QString::fromLatin1(
                w->metaObject()->className()) + QStringLiteral("(top)"));
        }
        if (!rest.isEmpty()) {
          lg(QStringLiteral("%1 %2 %3 — leftover visible: %4")
                 .arg(phase)
                 .arg(num)
                 .arg(e.name, rest.join(QLatin1String(", "))));
          // Zweiter Sweep: manche Overlays zeigen sich versetzt wieder
          // (gebatches selectionChanged) — Reste duerfen nicht in den
          // naechsten Shot laufen.
          closePopups();
        }
      } else {
        const bool skipped = err.startsWith(QLatin1String("SKIPPED"));
        lg(QStringLiteral("%1 %2 %3 [%4] via %5 — %6")
               .arg(phase)
               .arg(num, 2, 10, QLatin1Char('0'))
               .arg(e.name, e.cls, e.how)
               .arg(skipped ? err
                            : QStringLiteral("NOT REACHABLE (%1)").arg(err)));
        wait(60);
      }
    }
  };

  // ------------------------------------------------------------------
  // Dashboard / Shell
  // ------------------------------------------------------------------
  QVector<Entry> shellEntries;
  shellEntries.append(
      {"dash_overflow", "BlopInWindowMenu", "DashboardPage::showOverflowMenu",
       [this](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         m_dashboardPage->debugShowOverflowMenu();
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_blocks", "BlopInWindowMenu", "DashboardPage::showBlocksMenu",
       [this](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         m_dashboardPage->debugShowBlocksMenu();
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_hero_library", "BlopInWindowMenu", "DashDeskHero::showLibraryMenu",
       [this](QString *err) {
         auto *h = m_dashboardPage
                       ? m_dashboardPage->findChild<DashDeskHero *>()
                       : nullptr;
         if (!h) {
           *err = QStringLiteral("no DashDeskHero");
           return false;
         }
         h->debugShowLibraryMenu();
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_hero_secondary", "BlopInWindowMenu",
       "DashDeskHero::showSecondaryMenu",
       [this](QString *err) {
         auto *h = m_dashboardPage
                       ? m_dashboardPage->findChild<DashDeskHero *>()
                       : nullptr;
         if (!h) {
           *err = QStringLiteral("no DashDeskHero");
           return false;
         }
         h->debugShowSecondaryMenu();
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_rail_menu", "BlopInWindowMenu", "DashRightRail::showRailMenu",
       [this](QString *err) {
         auto *r = m_dashboardPage
                       ? m_dashboardPage->findChild<DashRightRail *>()
                       : nullptr;
         if (!r || !r->isVisible()) {
           *err = QStringLiteral("right rail is phone-only (hidden on desktop)");
           return false;
         }
         if (auto *b = r->findChild<QPushButton *>()) {
           b->click();
           return true;
         }
         *err = QStringLiteral("no rail button");
         return false;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_style_menu", "BlopInWindowMenu", "DashWidget::showStyleMenu",
       [this](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         for (DashWidget *w : m_dashboardPage->findChildren<DashWidget *>()) {
           if (w->isVisible()) {
             w->debugShowStyleMenu();
             return true;
           }
         }
         *err = QStringLiteral("no visible dash card");
         return false;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_calview_menu", "QMenu", "DashWidget m_calViewBtn click",
       [this, defer](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         for (DashWidget *w : m_dashboardPage->findChildren<DashWidget *>()) {
           if (auto *b = w->findChild<QPushButton *>(
                   QStringLiteral("CalView"))) {
             if (b->isVisible()) {
               defer([b]() { b->click(); });
               return true;
             }
           }
         }
         *err = QStringLiteral("no calendar card / CalView button");
         return false;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_preset_menu", "QMenu", "DashFocusPreset button click",
       [this, defer](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         for (DashWidget *w : m_dashboardPage->findChildren<DashWidget *>()) {
           if (auto *b = w->findChild<QPushButton *>(
                   QStringLiteral("DashFocusPreset"))) {
             defer([b]() { b->click(); });
             return true;
           }
         }
         *err = QStringLiteral("no focus preset link");
         return false;
       },
       nullptr, {}});
  shellEntries.append(
      {"dash_greeting_menu", "BlopInWindowMenu",
       "intro edit button (edit mode)",
       [this, findBtn](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         m_dashboardPage->setEditMode(true);
         for (QPushButton *b :
              m_dashboardPage->findChildren<QPushButton *>()) {
           if (b->isVisible() &&
               (b->text().contains(QLatin1String("anpassen")) ||
                b->text().contains(QLatin1String("Edit text")))) {
             b->click();
             return true;
           }
         }
         *err = QStringLiteral("no greeting edit button");
         return false;
       },
       [this, &closePopups]() {
         closePopups();
         if (m_dashboardPage)
           m_dashboardPage->setEditMode(false);
       },
       {}});
  shellEntries.append(
      {"cal_mode_menu", "BlopInWindowMenu", "CalendarDayView::showModeMenu",
       [this](QString *err) {
         auto *dv = m_dashboardPage
                        ? m_dashboardPage->findChild<CalendarDayView *>()
                        : nullptr;
         if (!dv) {
           *err = QStringLiteral("no CalendarDayView on dashboard");
           return false;
         }
         dv->debugShowModeMenu();
         return true;
       },
       nullptr, {}});
  shellEntries.append({"cal_event_menu", "BlopInWindowMenu",
                       "CalendarDayView::showEventMenu", nullptr, nullptr,
                       QStringLiteral("needs a calendar event on the shown "
                                      "day — no user events must be touched")});
  shellEntries.append(
      {"dash_cal_max", "BlopModal", "DashboardPage::showCalendarMaximized",
       [this](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         m_dashboardPage->showCalendarMaximized();
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"done_todos", "DoneTodosOverlay", "DoneTodosOverlay::open(anchor)",
       [this](QString *err) {
         if (!m_dashboardPage) {
           *err = QStringLiteral("no dashboard page");
           return false;
         }
         QWidget *anchor = m_dashboardPage->findChild<QWidget *>(
             QStringLiteral("DashDoneLink"));
         if (!anchor) {
           for (QWidget *w : m_dashboardPage->findChildren<QLabel *>())
             if (w->objectName().contains(QLatin1String("Done"))) {
               anchor = w;
               break;
             }
         }
         if (!anchor) {
           *err = QStringLiteral("no DashDoneLink anchor");
           return false;
         }
         DoneTodosOverlay::open(anchor);
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"mode_menu", "QMenu", "MainWindow::openModeMenuAtButton",
       [this, defer](QString *) {
         defer([this]() { openModeMenuAtButton(); });
         return true;
       },
       nullptr, {}});
  shellEntries.append(
      {"bookmark_overflow", "QMenu",
       "MainWindow::openWebBookmarkOverflowMenuFromWidget",
       [this, defer](QString *err) {
         QWidget *anchor = m_libraryIconRail ? static_cast<QWidget *>(m_libraryIconRail)
                                             : static_cast<QWidget *>(this);
         defer([this, anchor]() {
           openWebBookmarkOverflowMenuFromWidget(anchor);
         });
         (void)err;
         return true;
       },
       nullptr, {}});

  // ------------------------------------------------------------------
  // Bibliothek
  // ------------------------------------------------------------------
  QVector<Entry> libraryEntries;
  libraryEntries.append(
      {"lib_sort_menu", "BlopInWindowMenu", "LibraryOrgBar sort button",
       [this, defer](QString *err) {
         if (!m_libraryOrgBar) {
           *err = QStringLiteral("no org bar");
           return false;
         }
         auto *b = m_libraryOrgBar->findChild<QPushButton *>(
             QStringLiteral("libraryOrgSort"));
         if (!b) {
           *err = QStringLiteral("no sort button");
           return false;
         }
         defer([b]() { b->click(); });
         return true;
       },
       nullptr, {}});
  libraryEntries.append(
      {"lib_card_ctx", "BlopInWindowMenu",
       "context event on library card",
       [this, postCtx](QString *err) {
         if (!m_fileListView) {
           *err = QStringLiteral("no file list view");
           return false;
         }
         const QModelIndex idx =
             m_fileListView->indexAt(QPoint(80, 80));
         QPoint pos(80, 80);
         if (idx.isValid())
           pos = m_fileListView->visualRect(idx).center();
         postCtx(m_fileListView->viewport(), pos);
         return true;
       },
       nullptr, {}});
  libraryEntries.append(
      {"lib_size_menu", "BlopInWindowMenu", "MainWindow::showLibrarySizeMenu",
       [this](QString *err) {
         if (!m_fileListView) {
           *err = QStringLiteral("no file list view");
           return false;
         }
         showLibrarySizeMenu(m_fileListView->viewport()->mapToGlobal(
             QPoint(m_fileListView->viewport()->width() / 2, 60)));
         return true;
       },
       nullptr, {}});
  libraryEntries.append(
      {"lib_detail_panel", "LibraryDetailPanel",
       "setPath + setCollapsed(false)",
       [this](QString *err) {
         if (!m_libraryDetail) {
           *err = QStringLiteral("no detail panel");
           return false;
         }
         const QStringList recent = LibraryOrgStore::recentPaths(1);
         if (!recent.isEmpty())
           m_libraryDetail->setPath(recent.first());
         else
           m_libraryDetail->setPath(QStringLiteral("preview.note"));
         m_libraryDetail->setCollapsed(false);
         return true;
       },
       [this]() {
         if (m_libraryDetail)
           m_libraryDetail->setCollapsed(true);
       },
       {}});
  libraryEntries.append(
      {"lib_tags_ctx", "BlopInWindowMenu",
       "context event on a tag item",
       [this, postCtx](QString *err) {
         if (!m_libraryTagsPanel) {
           *err = QStringLiteral("no tags panel");
           return false;
         }
         // Suche ein Tag-Item-Widget im Panel.
         for (QWidget *w : m_libraryTagsPanel->findChildren<QWidget *>()) {
           if (w->isVisible() && w->height() < 60 && w->width() > 40 &&
               w->parentWidget() != m_libraryTagsPanel) {
             postCtx(w, w->rect().center());
             return true;
           }
         }
         *err = QStringLiteral("no tag items (no user tags)");
         return false;
       },
       nullptr, {}});

  // ------------------------------------------------------------------
  // Settings-Seiten (eingebetteter Shell-Dialog, jede Sektion)
  // ------------------------------------------------------------------
  QVector<Entry> settingsEntries;
  {
    openSettingsShell();
    wait(500);
    const QStringList titles =
        m_settingsShellDlg ? m_settingsShellDlg->sectionTitles()
                           : QStringList();
    for (int i = 0; i < titles.size(); ++i) {
      const QString slug =
          QStringLiteral("settings_%1_%2")
              .arg(i, 2, 10, QLatin1Char('0'))
              .arg(QString(titles[i])
                       .replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9]+")),
                                QStringLiteral("_"))
                       .toLower());
      // Konto-/Anmelde-Sektion: User-Request — kein Auth-Pfad in der Gallery.
      if (titles[i].contains(QLatin1String("konto"), Qt::CaseInsensitive) ||
          titles[i].contains(QLatin1String("account"),
                             Qt::CaseInsensitive) ||
          titles[i].contains(QLatin1String("anmeld"), Qt::CaseInsensitive)) {
        settingsEntries.append(
            {slug, "SettingsDialog", "openSettingsShell + setSectionIndex",
             nullptr, nullptr,
             QStringLiteral("SKIPPED (user request: intro/login)")});
        continue;
      }
      settingsEntries.append(
          {slug, "SettingsDialog", "openSettingsShell + setSectionIndex",
           [this, i](QString *) {
             openSettingsShell();
             if (m_settingsShellDlg)
               m_settingsShellDlg->setSectionIndex(i);
             return true;
           },
           nullptr, {}});
    }
    settingsEntries.append(
        {"settings_profile_ctx", "BlopInWindowMenu",
         "context event on profile list",
         [this, postCtx](QString *err) {
           openSettingsShell();
           if (m_settingsShellDlg) {
             const QStringList t = m_settingsShellDlg->sectionTitles();
             for (int i = 0; i < t.size(); ++i) {
               if (t[i].contains(QLatin1String("rofil"))) {
                 m_settingsShellDlg->setSectionIndex(i);
                 break;
               }
             }
           }
           if (m_settingsShellDlg) {
             for (QListWidget *lw :
                  m_settingsShellDlg->findChildren<QListWidget *>()) {
               if (lw->isVisible() && lw->count() > 0) {
                 postCtx(lw->viewport(), QPoint(40, 20));
                 return true;
               }
             }
           }
           *err = QStringLiteral("no profile list widget");
           return false;
         },
         nullptr, {}});
  }

  // ------------------------------------------------------------------
  // Dialoge (modal, via execBlocking/exec — deferred aufrufen, waehrend
  // des Nested-Loop greifen, ueber BlopModal/reject schliessen)
  // ------------------------------------------------------------------
  QVector<Entry> dialogEntries;
  dialogEntries.append(
      {"dlg_newnote", "NewNoteDialog",
       "NewNoteDialog + BlopModal::execBlocking (Float, 520dp)",
       [this, defer](QString *) {
         defer([this]() {
           NewNoteDialog dlg(this);
           BlopModal::execBlocking(this, &dlg, BlopModal::Mode::Float,
                                   UiScale::dp(520));
         });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_help", "HelpDialog", "MainWindow::showHelp (execBlocking Card)",
       [this, defer](QString *) {
         defer([this]() { showHelp(); });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_profile_editor", "ProfileEditorDialog",
       "ProfileEditorDialog + execBlocking",
       [this, defer](QString *) {
         defer([this]() {
           UiProfile p;
           ProfileEditorDialog editor(p, this);
           BlopModal::execBlocking(this, &editor, BlopModal::Mode::Auto,
                                   qMin(UiScale::dp(600), 699));
         });
         return true;
       },
       nullptr, {}});
  // User-Request 2026-12-16: Intro/Login komplett ueberspringen —
  // OnboardingWizard + jegliche Auth-/Account-Schritte werden nicht geoeffnet
  // (kein Wizard, kein Sign-in, kein ui/onboardingDone-Write).
  dialogEntries.append({"dlg_onboarding", "OnboardingWizard",
                        "showOnboardingWizard", nullptr, nullptr,
                        QStringLiteral("SKIPPED (user request: "
                                       "intro/login)")});
  dialogEntries.append(
      {"dlg_confirm", "BlopDialogs", "BlopDialogs::confirm",
       [this, defer](QString *) {
         defer([this]() {
           BlopDialogs::confirm(this, QStringLiteral("Eintrag löschen"),
                                QStringLiteral("Soll der Eintrag wirklich "
                                               "gelöscht werden?"),
                                QStringLiteral("Löschen"),
                                QStringLiteral("Abbrechen"));
         });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_prompt_text", "BlopDialogs", "BlopDialogs::promptText",
       [this, defer](QString *) {
         defer([this]() {
           BlopDialogs::promptText(this, QStringLiteral("Umbenennen"),
                                   QStringLiteral("Neuer Name:"),
                                   QStringLiteral("Beispiel"));
         });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_prompt_choice", "BlopDialogs", "BlopDialogs::promptChoice",
       [this, defer](QString *) {
         defer([this]() {
           BlopDialogs::promptChoice(this, QStringLiteral("Layout wählen"),
                                     QStringLiteral("Ansicht:"),
                                     {QStringLiteral("Kacheln"),
                                      QStringLiteral("Liste"),
                                      QStringLiteral("Kompakt")},
                                     0);
         });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_prompt_int", "BlopDialogs", "BlopDialogs::promptInt",
       [this, defer](QString *) {
         defer([this]() {
           BlopDialogs::promptInt(this, QStringLiteral("Anzahl"),
                                  QStringLiteral("Wert:"), 4, 1, 12, nullptr);
         });
         return true;
       },
       nullptr, {}});
  dialogEntries.append(
      {"dlg_notify", "BlopDialogs", "BlopDialogs::notify",
       [this, defer](QString *) {
         defer([this]() {
           BlopDialogs::notify(this, QStringLiteral("Exportiert"),
                               QStringLiteral("Die Datei wurde gespeichert."));
         });
         return true;
       },
       nullptr, {}});
  {
    auto sess = std::make_shared<BlopDialogs::ProgressSession>();
    dialogEntries.append(
        {"dlg_progress", "BlopDialogs", "BlopDialogs::presentProgress",
         [this, sess](QString *) {
           *sess = BlopDialogs::presentProgress(
               this, QStringLiteral("Importiere PDF"),
               QStringLiteral("Seiten werden übernommen …"));
           if (sess->isOpen() && sess->bar)
             sess->setValue(40);
           return sess->isOpen();
         },
         [sess]() { sess->close(); },
         {}});
  }
  dialogEntries.append(
      {"dlg_event_editor", "CalendarEventEditor",
       "CalendarEventEditor::promptNew",
       [this, defer](QString *) {
         defer([this]() {
           CalendarEvent draft;
           CalendarEventEditor::promptNew(
               this, QDateTime::currentDateTime(), &draft);
         });
         return true;
       },
       nullptr, {}});

  // ------------------------------------------------------------------
  // Note-Editor — Eintraege laufen nach Oeffnen der Wegwerf-Notiz.
  // ------------------------------------------------------------------
  QVector<Entry> noteEntries;
  auto needView = [this](QString *err) -> MultiPageNoteView * {
    MultiPageNoteView *v = currentNoteView();
    if (!v)
      *err = QStringLiteral("no note view");
    return v;
  };
  noteEntries.append(
      {"overlay_options", "Seite & Notiz", "showPageSettingsTab(0)",
       [this](QString *) {
         showPageSettingsTab(0);
         return true;
       },
       [this]() { setPageSettingsOverlayVisible(false); }, {}});
  noteEntries.append(
      {"overlay_tools", "Seite & Notiz", "showPageSettingsTab(1)",
       [this](QString *) {
         showPageSettingsTab(1);
         return true;
       },
       [this]() { setPageSettingsOverlayVisible(false); }, {}});
  noteEntries.append(
      {"overlay_tags", "Seite & Notiz", "showPageSettingsTab(2)",
       [this](QString *) {
         showPageSettingsTab(2);
         return true;
       },
       [this]() { setPageSettingsOverlayVisible(false); }, {}});
  noteEntries.append(
      {"pen_studio", "PenStudioPopover",
       "NoteToolbarHost::penStudioRequested (realer Pfad, lazy-erzeugt)",
       [this, &wait](QString *err) {
         if (!m_noteToolbars) {
           *err = QStringLiteral("no note toolbars");
           return false;
         }
         // Der popover wird erst im penStudioRequested-Handler angelegt;
         // ueber das Signal gehen wir den produktiven Weg (Anker unten).
         emit m_noteToolbars->penStudioRequested();
         wait(250);
         if (!m_penStudio || !m_penStudio->isVisible()) {
           *err = QStringLiteral("pen studio did not open");
           return false;
         }
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"shapes_catalog", "ShapesCatalogPopover",
       "NoteFloatToolbar::showShapesPopover",
       [this, centerGlobal](QString *err) {
         auto *ft = m_editorCenterWidget
                        ? m_editorCenterWidget->findChild<NoteFloatToolbar *>()
                        : nullptr;
         if (!ft) {
           *err = QStringLiteral("no float toolbar");
           return false;
         }
         ft->debugShowShapesPopover(centerGlobal());
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"measure_popover", "QFrame popup",
       "NoteFloatToolbar::showMeasurePopover",
       [this, centerGlobal](QString *err) {
         auto *ft = m_editorCenterWidget
                        ? m_editorCenterWidget->findChild<NoteFloatToolbar *>()
                        : nullptr;
         if (!ft) {
           *err = QStringLiteral("no float toolbar");
           return false;
         }
         ft->debugShowMeasurePopover(centerGlobal());
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"note_settings_pen", "NoteSettingsPopup",
       "NoteSettingsPopup::openFor(Pen)",
       [this, centerGlobal](QString *err) {
         auto *pop = m_noteToolbars
                         ? qobject_cast<NoteSettingsPopup *>(
                               m_noteToolbars->settingsPopup())
                         : nullptr;
         if (!pop) {
           *err = QStringLiteral("no settings popup");
           return false;
         }
         pop->openFor(ToolMode::Pen, centerGlobal());
         return true;
       },
       [this]() {
         if (auto *pop = qobject_cast<NoteSettingsPopup *>(
                 m_noteToolbars->settingsPopup()))
           pop->closePopup();
       },
       {}});
  noteEntries.append(
      {"note_settings_eraser", "NoteSettingsPopup",
       "NoteSettingsPopup::openFor(Eraser)",
       [this, centerGlobal](QString *err) {
         auto *pop = m_noteToolbars
                         ? qobject_cast<NoteSettingsPopup *>(
                               m_noteToolbars->settingsPopup())
                         : nullptr;
         if (!pop) {
           *err = QStringLiteral("no settings popup");
           return false;
         }
         pop->openFor(ToolMode::Eraser, centerGlobal());
         return true;
       },
       [this]() {
         if (auto *pop = qobject_cast<NoteSettingsPopup *>(
                 m_noteToolbars->settingsPopup()))
           pop->closePopup();
       },
       {}});
  noteEntries.append(
      {"tool_menu_popup", "NoteToolMenuPopup",
       "NoteToolMenuPopup::openFor",
       [this, centerGlobal](QString *err) {
         auto *pop = m_noteToolbars
                         ? qobject_cast<NoteToolMenuPopup *>(
                               m_noteToolbars->toolMenuPopup())
                         : nullptr;
         if (!pop) {
           *err = QStringLiteral("no tool menu popup");
           return false;
         }
         pop->openFor(centerGlobal());
         return true;
       },
       [this]() {
         if (auto *pop = qobject_cast<NoteToolMenuPopup *>(
                 m_noteToolbars->toolMenuPopup()))
           pop->closePopup();
       },
       {}});
  noteEntries.append(
      {"tool_properties", "ToolPropertiesPanel",
       "stroke+lasso selection, dann setToolPropertiesVisible(true)",
       [this, drawStroke, lassoSelect](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         if (!m_toolPropertiesPanel) {
           *err = QStringLiteral("no properties panel");
           return false;
         }
         // positionNoteChrome() versteckt das Panel ohne Szene-Selektion
         // sofort wieder — erst einen Strich selektieren.
         if (v->scene()->selectedItems().isEmpty()) {
           const QPointF c = drawStroke(v);
           lassoSelect(v, c);
         }
         if (v->scene()->selectedItems().isEmpty()) {
           *err = QStringLiteral("no selection for properties panel");
           return false;
         }
         // Das Lasso-Aktionsmenue soll nicht in den Shot ragen.
        for (QWidget *w : v->findChildren<QWidget *>())
          if (QLatin1String(w->metaObject()->className()) ==
              QLatin1String("NoteSelectionMenu"))
            w->hide();
        setToolPropertiesVisible(true);
         m_toolPropertiesPanel->setVisibleForTool(ToolMode::Pen);
         return true;
       },
       [this]() { setToolPropertiesVisible(false); }, {}});
  noteEntries.append(
      {"all_pages", "AllPagesOverlay", "AllPagesOverlay::present",
       [this, needView](QString *err) {
         if (!m_allPagesOverlay) {
           *err = QStringLiteral("no overlay");
           return false;
         }
         if (!needView(err))
           return false;
         m_allPagesOverlay->setNoteView(currentNoteView());
         m_allPagesOverlay->present();
         return true;
       },
       [this]() {
         if (m_allPagesOverlay)
           m_allPagesOverlay->dismiss(); // schliesst auch den BlopModal
       },
       {}});
  noteEntries.append(
      {"lasso_menu", "NoteSelectionMenu",
       "pen stroke + lasso loop on disposable note",
       [this, drawStroke, lassoSelect](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         const QPointF c = drawStroke(v);
         lassoSelect(v, c);
         for (QWidget *w : QApplication::topLevelWidgets())
           if (w->isVisible() && (w->windowFlags() & Qt::Popup))
             return true;
         *err = QStringLiteral("no selection menu after lasso");
         return false;
       },
       nullptr, {}});
  noteEntries.append(
      {"transform_overlay", "TransformOverlay",
       "MultiPageNoteView::startTransformSession",
       [this, drawStroke, lassoSelect](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         if (v->scene()->selectedItems().isEmpty()) {
           const QPointF c = drawStroke(v);
           lassoSelect(v, c);
         }
         if (v->scene()->selectedItems().isEmpty()) {
           *err = QStringLiteral("no selection for transform");
           return false;
         }
         v->startTransformSession();
         return true;
       },
       [this, &closePopups]() {
         if (auto *v = currentNoteView()) {
           v->applyTransform();
         }
         closePopups();
       },
       {}});
  noteEntries.append(
      {"crop_menu", "CropMenu",
       "stroke+lasso selection, dann MultiPageNoteView::startCropSession",
       [this, drawStroke, lassoSelect](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         // startCropSession() return early ohne selektierte Strokes.
         if (v->scene()->selectedItems().isEmpty()) {
           const QPointF c = drawStroke(v);
           lassoSelect(v, c);
         }
         if (v->scene()->selectedItems().isEmpty()) {
           *err = QStringLiteral("no selection for crop");
           return false;
         }
         v->startCropSession();
         return true;
       },
       [this]() {
         if (auto *v = currentNoteView())
           v->cancelCrop();
       },
       {}});
  {
    auto gi = std::make_shared<GraphCanvasItem *>(nullptr);
    noteEntries.append(
        {"graph_quick", "GraphQuickActionPopup",
         "debugAddGraphForOverlays (Graph + Funktion)",
         [this, gi](QString *err) {
           auto *v = currentNoteView();
           if (!v) {
             *err = QStringLiteral("no note view");
             return false;
           }
           *gi = v->debugAddGraphForOverlays();
           if (!*gi) {
             *err = QStringLiteral("graph creation failed");
             return false;
           }
           return true;
         },
         [this, &closePopups]() {
           if (auto *v = currentNoteView()) {
             if (auto *pop = v->findChild<GraphQuickActionPopup *>())
               pop->hide();
             v->scene()->clearSelection();
           }
           closePopups();
         },
         {}});
    noteEntries.append(
        {"graph_axis_settings", "GraphAxisSettingsDialog",
         "GraphAxisSettingsDialog + execBlocking",
         [this, defer, gi](QString *err) {
           GraphCanvasItem *item = *gi;
           if (!item || item->scene() == nullptr) {
             *err = QStringLiteral("no graph item (needs graph_quick first)");
             return false;
           }
           defer([this, item]() {
             GraphAxisSettingsDialog dlg(item, this);
             BlopModal::execBlocking(this, &dlg);
           });
           return true;
         },
         nullptr, {}});
  }
  noteEntries.append(
      {"bloom_menu", "BloomMenu", "BloomMenu::popup",
       [this](QString *) {
         QVector<BloomItem> items;
         for (const auto &spec : std::initializer_list<
                                  std::pair<const char *, ToolMode>>{
                  {"pen", ToolMode::Pen},
                  {"highlighter", ToolMode::Highlighter},
                  {"eraser", ToolMode::Eraser},
                  {"lasso", ToolMode::Lasso},
                  {"text", ToolMode::Text},
                  {"sticky-note", ToolMode::StickyNote}}) {
           BloomItem it;
           it.icon = QString::fromLatin1(spec.first);
           it.mode = spec.second;
           items.append(it);
         }
         BloomMenu::popup(this, rect().center(), items, ToolMode::Pen,
                          NoteChrome::accent());
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"tool_picker", "ToolPickerOverlay", "ToolPickerOverlay::present",
       [this](QString *err) {
         QWidget *host =
             m_editorCenterWidget ? static_cast<QWidget *>(m_editorCenterWidget)
                                  : static_cast<QWidget *>(this);
         ToolPickerOverlay::present(host, NoteChrome::accent(),
                                    QSet<ToolMode>(),
                                    [](ToolMode) {});
         (void)err;
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"radial_fab", "RadialToolbarFab", "setExpanded(true)",
       [this](QString *err) {
         if (!m_radialFab || !m_radialFab->isVisible()) {
           *err = QStringLiteral("fab not visible in this chrome mode");
           return false;
         }
         m_radialFab->setExpanded(true);
         return true;
       },
       [this]() {
         if (m_radialFab)
           m_radialFab->setExpanded(false);
       },
       {}});
  {
    auto savedStyle = std::make_shared<NoteToolbarStyle>(NoteToolbarStyle::Bar);
    auto ringTile = std::make_shared<int>(-1);
    noteEntries.append(
        {"radial_rings", "NoteRadiantToolbar rings",
         "temporaer ui/note_toolbar=radiant + Klick aufs Width/Center-Tile "
         "(Style wird danach wiederhergestellt)",
         [this, savedStyle, ringTile, &wait](QString *err) {
           if (!m_noteToolbars) {
             *err = QStringLiteral("no note toolbars");
             return false;
           }
           *savedStyle = noteToolbarStyle();
           if (*savedStyle != NoteToolbarStyle::Radiant) {
             setNoteToolbarStyle(NoteToolbarStyle::Radiant);
             m_noteToolbars->applyStyle();
             positionNoteToolbars();
             syncNoteToolbarUndoState();
             wait(350);
           }
           auto *rt = qobject_cast<NoteRadiantToolbar *>(
               m_noteToolbars->activeToolbar());
           if (!rt || !rt->isVisible()) {
             *err = QStringLiteral("radiant skin not active");
             return false;
           }
           // Width- oder Center-Tile togglet die Einstellungsringe.
           for (int i = 0; i < rt->debugTileCount(); ++i) {
             const QString info = rt->debugTileInfo(i);
             if (info.startsWith(QLatin1String("Width")) ||
                 info.startsWith(QLatin1String("Center"))) {
               *ringTile = i;
               break;
             }
           }
           if (*ringTile < 0) {
             *err = QStringLiteral("no Width/Center tile");
             return false;
           }
           rt->debugClickTile(*ringTile);
           wait(450); // Ring-Aufklapp-Animation
           if (!rt->debugSettingsOpen()) {
             *err = QStringLiteral("rings did not open");
             return false;
           }
           return true;
         },
         [this, savedStyle, ringTile]() {
           if (!m_noteToolbars)
             return;
           if (auto *rt = qobject_cast<NoteRadiantToolbar *>(
                   m_noteToolbars->activeToolbar())) {
             if (*ringTile >= 0 && rt->debugSettingsOpen())
               rt->debugClickTile(*ringTile); // Ringe wieder einklappen
           }
           setNoteToolbarStyle(*savedStyle);
           m_noteToolbars->applyStyle();
           positionNoteToolbars();
           syncNoteToolbarUndoState();
         },
         {}});
  }
  noteEntries.append(
      {"editor_overflow", "BlopInWindowMenu",
       "MainWindow::onEditorNoteOverflowMenu", nullptr, nullptr,
       QStringLiteral("overflow menu is NoteEditor/CanvasView-only; the "
                      "snapshot note uses MultiPageNoteView")});
  noteEntries.append(
      {"note_chrome_edge", "QMenu", "MainWindow::showNoteChromeEdgeMenu",
       [this, defer](QString *err) {
         if (!m_btnEditorNoteOverflow) {
           *err = QStringLiteral("no overflow button");
           return false;
         }
         defer([this]() {
           showNoteChromeEdgeMenu(mapToGlobal(
               QPoint(width() / 2, UiScale::dp(60))));
         });
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"note_bookmarks_menu", "BlopInWindowMenu",
       "MainWindow::showNoteBookmarksMenu",
       [this, needView](QString *err) {
         if (!needView(err))
           return false;
         showNoteBookmarksMenu();
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"note_history_menu", "BlopInWindowMenu",
       "MainWindow::showNoteHistoryMenu",
       [this, needView](QString *err) {
         if (!needView(err))
           return false;
         showNoteHistoryMenu();
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"note_export_menu", "QMenu",
       "MainWindow::showNoteExportMenu",
       [this, needView, defer](QString *err) {
         if (!needView(err))
           return false;
         // showOverflowMenuFromAnchor endet in menu->exec() — darf nicht
         // direkt im Opener laufen, sonst haengt der Loop; defer + die
         // Shot/Close-Timer feuern im exec-Loop.
         defer([this]() { showNoteExportMenu(m_btnEditorNoteOverflow); });
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"thumb_ctx", "BlopInWindowMenu",
       "context event on page thumbnail item",
       [this, postCtx](QString *err) {
         if (!m_pageThumbnailSidebar) {
           *err = QStringLiteral("no thumbnail sidebar");
           return false;
         }
         for (QAbstractItemView *lv :
              m_pageThumbnailSidebar->findChildren<QAbstractItemView *>()) {
           if (lv->model() && lv->model()->rowCount() > 0) {
             const QModelIndex idx = lv->model()->index(0, 0);
             postCtx(lv->viewport(), lv->visualRect(idx).center());
             return true;
           }
         }
         *err = QStringLiteral("no populated thumbnail list");
         return false;
       },
       nullptr, {}});
  noteEntries.append(
      {"bm_rail_ctx", "BlopInWindowMenu",
       "context event on PageBookmarkRail",
       [this, postCtx](QString *err) {
         if (!m_pageBookmarkRail) {
           *err = QStringLiteral("no bookmark rail");
           return false;
         }
         postCtx(m_pageBookmarkRail,
                 m_pageBookmarkRail->rect().center());
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"bottom_more_menu", "BlopInWindowMenu",
       "MultiPageNoteView::showBottomMoreMenu",
       [this, findBtn](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         auto *b = findBtn(v, QStringLiteral("Mehr"));
         if (!b) {
           *err = QStringLiteral("no Mehr button (pages bar)");
           return false;
         }
         v->debugShowBottomMoreMenu();
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"import_menu", "BlopInWindowMenu",
       "pages bar Importieren button",
       [this, findBtn](QString *err) {
         auto *v = currentNoteView();
         if (!v) {
           *err = QStringLiteral("no note view");
           return false;
         }
         auto *b = findBtn(v, QStringLiteral("Importieren"));
         if (!b) {
           *err = QStringLiteral("no Importieren button");
           return false;
         }
         b->click();
         return true;
       },
       nullptr, {}});

  // ---------- ModernToolbar (Top-Rail) ----------
  auto topTb = [this]() -> ModernToolbar * {
    return m_editorCenterWidget
               ? m_editorCenterWidget->findChild<ModernToolbar *>()
               : nullptr;
  };
  noteEntries.append(
      {"tb_btn_ctx", "BlopInWindowMenu",
       "context event on a toolbar button",
       [this, topTb, postCtx](QString *err) {
         ModernToolbar *tb = topTb();
         if (!tb || !tb->isVisible()) {
           *err = QStringLiteral("no ModernToolbar");
           return false;
         }
         const auto btns = tb->findChildren<ToolbarBtn *>();
         if (btns.isEmpty()) {
           *err = QStringLiteral("no toolbar buttons");
           return false;
         }
         postCtx(btns.first(), btns.first()->rect().center());
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"tb_rail_dock", "QMenu",
       "ModernToolbar::showRailDockEdgeMenu",
       [this, topTb, defer](QString *err) {
         ModernToolbar *tb = topTb();
         if (!tb || !tb->isVisible()) {
           *err = QStringLiteral("no ModernToolbar");
           return false;
         }
         defer([tb]() { tb->debugShowRailDockMenu(); });
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"tb_tool_flyout", "QMenu",
       "ModernToolbar::showToolFlyout",
       [this, topTb, defer](QString *err) {
         ModernToolbar *tb = topTb();
         if (!tb || !tb->isVisible()) {
           *err = QStringLiteral("no ModernToolbar");
           return false;
         }
         defer([tb]() { tb->debugShowFlyoutFor(ToolMode::Highlighter); });
         return true;
       },
       nullptr, {}});
  noteEntries.append(
      {"tb_markup_library", "Markup library popup",
       "ModernToolbar::showMarkupLibrary",
       [this, topTb, defer](QString *err) {
         ModernToolbar *tb = topTb();
         if (!tb) {
           *err = QStringLiteral("no ModernToolbar");
           return false;
         }
         defer([tb]() { tb->showMarkupLibrary(); });
         return true;
       },
       nullptr, {}});
  noteEntries.append({"tb_markup_item_ctx", "QMenu",
                      "context event on markup item", nullptr, nullptr,
                      QStringLiteral("needs saved markup items (user data)")});
  noteEntries.append(
      {"page_manager", "PageManager", "MainWindow::onTogglePageManager",
       nullptr, nullptr,
       QStringLiteral("desktop uses PageBookmarkRail; PageManager toggle "
                      "branches away before show()")});
  noteEntries.append({"noteeditor_ctx", "BlopInWindowMenu",
                      "NoteEditor context menu", nullptr, nullptr,
                      QStringLiteral("snapshot note is MultiPageNoteView; "
                                     "NoteEditor not instantiated")});
  noteEntries.append({"struktur_insert", "BlopInWindowMenu",
                      "StrukturNoteEditor::showInsertMenuAt", nullptr, nullptr,
                      QStringLiteral("needs a Struktur note; creation path "
                                     "would touch note storage")});
  noteEntries.append({"struktur_block_ctx", "BlopInWindowMenu",
                      "StrukturNoteEditor block context menu", nullptr, nullptr,
                      QStringLiteral("needs a Struktur note; creation path "
                                     "would touch note storage")});
  noteEntries.append({"wordframe_ctx", "QMenu",
                      "text frame context menu on canvas", nullptr, nullptr,
                      QStringLiteral("needs a text frame item on the canvas")});
  noteEntries.append({"pinned_link_ctx", "QMenu",
                      "pinned web bookmark link context menu", nullptr, nullptr,
                      QStringLiteral("no pinned web bookmarks (user data)")});
  noteEntries.append({"cloud_ctx", "BlopInWindowMenu",
                      "MainWindow::showCloudContextMenu", nullptr, nullptr,
                      QStringLiteral("SKIPPED (user request: intro/login) — "
                                     "cloud notes mode requires login")});

  // ------------------------------------------------------------------
  // Ablauf: Dark → Light, gleiche Reihenfolge.
  // ------------------------------------------------------------------
  // Persistierte Originalwerte merken — am Ende werden sie ohne
  // setMode() direkt zurueckgeschrieben (siehe Restore-Kommentar).
  const QString savedModeKey =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("ui/theme_mode"),
                 QStringLiteral("dark"))
          .toString();
  const bool savedFollow =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("ui/theme_follow_system"), false)
          .toBool();
  // radial_rings schaltet ui/note_toolbar temporaer auf radiant — Original
  // hier sichern und am Ende mit dem Theme zurueckschreiben.
  const QString savedToolbarStyle =
      QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
          .value(QStringLiteral("ui/note_toolbar"), QStringLiteral("bar"))
          .toString();
  lg(QStringLiteral("BLOP_UI_OVERLAYS run start"));

  auto runPhase = [&](const QString &ph) {
    phase = ph;
    counter = 0;
    switchToApp(false);
    if (m_libraryIconRail)
      m_libraryIconRail->setActiveId(QStringLiteral("home"));
    wait(600);
    runEntries(shellEntries);

    switchToApp(true);
    if (m_libraryOrgBar)
      m_libraryOrgBar->setSmartView(LibraryOrgBar::SmartView::All);
    setLibraryFavoritesMode(false);
    navigateLibraryToPath(m_rootPath);
    onBackToOverview();
    if (m_libraryIconRail)
      m_libraryIconRail->setActiveId(QStringLiteral("library"));
    wait(600);
    runEntries(libraryEntries);

    switchToApp(false);
    wait(400);
    runEntries(settingsEntries);
    if (m_settingsShellActive)
      closeSettingsShell();
    wait(300);
    runEntries(dialogEntries);

    // Wegwerf-Notiz oeffnen (nie Nutzerdaten).
    Note snapNote;
    snapNote.ensurePage(1);
    openLoadedA4Note(QDir(root).filePath(QStringLiteral("_overlay_test.note")),
                     QStringLiteral("OverlayTest"), std::move(snapNote));
    MultiPageNoteView *v = nullptr;
    for (int i = 0; i < 60 && !v; ++i) {
      wait(250);
      v = currentNoteView();
    }
    wait(1000);
    if (!v)
      lg(QStringLiteral("%1 !! note view did not open — %2 note entries fail")
             .arg(phase)
             .arg(noteEntries.size()));
    runEntries(noteEntries);
    lg(QStringLiteral("%1 — note entries done, closing note").arg(phase));
    onBackToOverview();
    wait(900);
    lg(QStringLiteral("%1 — phase end").arg(phase));
  };

  // Der Theme-Wechsel mitten im Lauf poliert alle inkl. der bewusst
  // geleakten Overlay-Widgets neu (stale Effekte/Animationen → Crash).
  // Deshalb: Phase per Env aufteilen — zwei saubere Prozess-Starts.
  // BLOP_UI_OVERLAYS_PHASE=dark|light (unset = beide nacheinander).
  const QString only = phaseOnly;
  const bool doDark = only.isEmpty() || only == QLatin1String("dark");
  const bool doLight = only.isEmpty() || only == QLatin1String("light");

  if (doDark) {
    BlopTheme::instance().setMode(BlopTheme::Mode::Dark);
    wait(500);
    lg(QStringLiteral("phase dark begin"));
    runPhase(QStringLiteral("dark"));
  }
  if (doLight) {
    lg(QStringLiteral("switching theme to light"));
    BlopTheme::instance().setMode(BlopTheme::Mode::Light);
    wait(900);
    lg(QStringLiteral("phase light begin"));
    runPhase(QStringLiteral("light"));
  }

  // Theme exakt zurueck — NUR persistent. Ein setMode() wuerde hier
  // alle geleakten Overlay-Widgets neu polieren (stale Effekte /
  // laufende Animationen -> Crash, siehe gdb-trace3). Die gespeicherten
  // Originalwerte direkt schreiben; der Prozess endet ohnehin sofort.
  {
    QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    s.setValue(QStringLiteral("ui/theme_mode"), savedModeKey);
    s.setValue(QStringLiteral("ui/theme_follow_system"), savedFollow);
    s.setValue(QStringLiteral("ui/note_toolbar"), savedToolbarStyle);
    s.sync();
  }
  lg(QStringLiteral("BLOP_UI_OVERLAYS run done"));
  // Kein normaler quit(): der Abriss der geleakten Widget-Baeume beim
  // App-Exit kann in Qt-interner Reihenfolge crashen — PNGs + index.log
  // sind eh schon synchron auf Platte, hart aber sauber beenden.
  QTimer::singleShot(200, qApp, []() { std::_Exit(0); });
#endif
}

