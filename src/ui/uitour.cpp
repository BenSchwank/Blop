#include "uitour.h"

#include "mainwindow.h"

// Dev-Hook BLOP_UI_TOUR=<outdir> — Klick-Tour durchs Redesign, waehrend die
// App ihre eigene UI filmt. Laueft komplett auf dem normalen Event-Loop
// (keine verschachtelten QEventLoops wie in runOverlayGallery), damit der
// Encoder echte 30fps-Wandzeit bekommt. Endet per _Exit(0).

#include "Note.h"
#include "blop_modal.h"
#include "blop_theme.h"
#include "libraryiconrail.h"
#include "libraryorgbar.h"
#include "libraryorgstore.h"
#include "multipagenoteview.h"
#include "notemanager.h"
#include "notesettingspopup.h"
#include "notetoolbars.h"
#include "notetoolmenu.h"
#include "penstudiopopover.h"
#include "tools/ToolManager.h"
#include "uiscale.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QGraphicsTextItem>
#include <QImage>
#include <QMediaCaptureSession>
#include <QMediaFormat>
#include <QMediaRecorder>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointer>
#include <QRegularExpression>
#include <QSettings>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoFrameFormat>
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QVideoFrameInput>
#endif
#include <QtMath>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <memory>
#include <thread>

// ============================================================================
// UiTourRecorder
// ============================================================================

UiTourRecorder::UiTourRecorder(QWidget *window, const QString &outDir,
                               QObject *parent)
    : QObject(parent), m_window(window), m_dir(outDir) {}

void UiTourRecorder::start() {
  QDir().mkpath(m_dir);
  QDir().mkpath(m_dir + QStringLiteral("/frames"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
  m_session = new QMediaCaptureSession(this);
  m_input = new QVideoFrameInput(this);
  m_session->setVideoFrameInput(m_input);
  m_recorder = new QMediaRecorder(this);
  m_session->setRecorder(m_recorder);

  QMediaFormat fmt(QMediaFormat::MPEG4);
  fmt.setVideoCodec(QMediaFormat::VideoCodec::H264);
  fmt.setAudioCodec(QMediaFormat::AudioCodec::Unspecified);
  m_recorder->setMediaFormat(fmt);
  m_recorder->setQuality(QMediaRecorder::HighQuality);
  // H.264/yuv420p braucht gerade Dimensionen.
  const QSize sz = m_window ? m_window->size() : QSize(1280, 800);
  m_recorder->setVideoResolution(qMax(2, sz.width() & ~1),
                                 qMax(2, sz.height() & ~1));
  m_recorder->setVideoFrameRate(30.0);
  m_recorder->setOutputLocation(QUrl::fromLocalFile(
      QDir(m_dir).filePath(QStringLiteral("tour.mp4"))));

  connect(m_recorder, &QMediaRecorder::errorOccurred, this,
          [this](QMediaRecorder::Error, const QString &s) {
            log(QStringLiteral("recorder error: %1").arg(s));
            m_encoderFailed = true;
          });
  connect(m_recorder, &QMediaRecorder::recorderStateChanged, this,
          [this](QMediaRecorder::RecorderState st) {
            log(QStringLiteral("recorder state=%1").arg(int(st)));
          });

  m_recorder->record();
  log(QStringLiteral("recorder start: %1")
          .arg(m_recorder->outputLocation().toLocalFile()));
#else
  // Qt < 6.8: kein QVideoFrameInput — nur PNG-Fallback.
  maybeFallback(QStringLiteral("Qt < 6.8 (no QVideoFrameInput)"));
#endif
  m_started.start();
  m_frameTimer = new QTimer(this);
  m_frameTimer->setInterval(33); // ~30fps
  connect(m_frameTimer, &QTimer::timeout, this, &UiTourRecorder::onTick);
  m_frameTimer->start();
}

void UiTourRecorder::stop(std::function<void()> onDone) {
  m_stopping = true;
  if (m_frameTimer)
    m_frameTimer->stop();
  auto finish = std::make_shared<std::function<void()>>();
  *finish = [this, finish, onDone = std::move(onDone)]() {
    log(QStringLiteral(
            "recorder done: encoded=%1 dumped=%2 skipped=%3 rawframes=%4")
            .arg(m_encoded)
            .arg(m_dumped)
            .arg(m_skipped)
            .arg(m_rawFrames));
    if (onDone)
      onDone();
  };
  if (m_recorder &&
      m_recorder->recorderState() == QMediaRecorder::RecordingState) {
    auto *poll = new QTimer(this);
    auto *guard = new QTimer(this);
    guard->setSingleShot(true);
    connect(poll, &QTimer::timeout, this, [this, poll, guard, finish]() {
      if (!m_recorder ||
          m_recorder->recorderState() == QMediaRecorder::StoppedState) {
        poll->stop();
        guard->stop();
        (*finish)();
      }
    });
    connect(guard, &QTimer::timeout, this, [poll, finish]() {
      poll->stop();
      (*finish)();
    });
    poll->start(120);
    guard->start(4000);
    m_recorder->stop();
  } else {
    QTimer::singleShot(80, this, [finish]() { (*finish)(); });
  }
}

void UiTourRecorder::glideTo(const QPointF &to, int ms) {
  m_glideFrom = m_pointer;
  m_glideTo = to;
  m_glideMs = qMax(1, ms);
  m_glideClock.start();
}

void UiTourRecorder::pulse(const QPointF &at) {
  m_pulsePos = at;
  m_pulseClock.start();
}

bool UiTourRecorder::frameIsBlack(const QImage &img) const {
  const int step = qMax(8, img.width() / 64);
  qint64 sum = 0;
  int n = 0;
  for (int y = 0; y < img.height(); y += step) {
    const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
    for (int x = 0; x < img.width(); x += step) {
      sum += qGray(line[x]);
      ++n;
    }
  }
  // Charcoal-Dark-UI ~26-30 luma; nur nahezu reines Schwarz (<=5) = defekt.
  return n > 0 && (sum / n) < 6;
}

void UiTourRecorder::drawPointer(QPainter &p, qreal s) {
  const QColor accent = BlopTheme::accentPrimary();
  p.setRenderHint(QPainter::Antialiasing, true);
  if (m_pulseClock.isValid() && m_pulseClock.elapsed() < 380) {
    const qreal t = m_pulseClock.elapsed() / 380.0;
    QColor c = accent;
    c.setAlpha(int(220 * (1.0 - t)));
    p.setPen(QPen(c, 3.0 * s));
    p.setBrush(Qt::NoBrush);
    const qreal r = (8.0 + 26.0 * t) * s;
    p.drawEllipse(m_pulsePos * s, r, r);
  }
  const QPointF c = m_pointer * s;
  QColor fill = accent;
  fill.setAlpha(235);
  p.setBrush(fill);
  p.setPen(QPen(QColor(255, 255, 255, 230), 2.0 * s));
  p.drawEllipse(c, 8.0 * s, 8.0 * s);
  p.setPen(Qt::NoPen);
  p.setBrush(QColor(255, 255, 255, 240));
  p.drawEllipse(c, 2.5 * s, 2.5 * s);
}

QImage UiTourRecorder::grabComposite() {
  if (!m_window)
    return {};
  QPixmap pm = m_window->grab();
  if (pm.isNull())
    return {};
  const qreal dpr = pm.devicePixelRatio();
  QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
  if (img.isNull())
    return {};
  QPainter p(&img);
  // Sichtbare Popup-/Dialog-Top-Level (QMenu, Popovers, Dialoge) liegen
  // nicht im Fenster-Grab — einzeln greifen und global-positioniert
  // drueber kompositieren.
  for (QWidget *w : QApplication::topLevelWidgets()) {
    if (w == m_window || !w->isVisible() || !w->isWindow())
      continue;
    const Qt::WindowType wt = w->windowType();
    if (wt != Qt::Popup && wt != Qt::Dialog && wt != Qt::Tool &&
        wt != Qt::ToolTip && wt != Qt::Window && wt != Qt::SubWindow)
      continue;
    const QPixmap pop = w->grab();
    if (pop.isNull())
      continue;
    p.drawPixmap(m_window->mapFromGlobal(w->mapToGlobal(QPoint(0, 0))) * dpr,
                 pop);
  }
  drawPointer(p, dpr);
  p.end();
  return img;
}

void UiTourRecorder::writeVideoFrame(const QImage &img) {
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
  Q_UNUSED(img);
  maybeFallback(QStringLiteral("Qt < 6.8 (no QVideoFrameInput)"));
  return;
#else
  if (!m_input || m_stopping)
    return;
  QImage use = img;
  const int w = use.width() & ~1;
  const int h = use.height() & ~1;
  if (w != use.width() || h != use.height())
    use = use.copy(0, 0, w, h);
  QVideoFrame frame(use);
  if (!frame.isValid()) {
    ++m_skipped;
    return;
  }
  if (!m_input->sendVideoFrame(frame)) {
    ++m_skipped;
    // Einzelne Drops sind ok; Dauerfehler → Fallback.
    if (m_skipped > 0 && m_skipped % 60 == 0)
      log(QStringLiteral("sendVideoFrame drops=%1").arg(m_skipped));
    return;
  }
  ++m_encoded;
#endif
}

void UiTourRecorder::dumpRawFrame(const QImage &img) {
  const QString dir = m_dir + QStringLiteral("/frames_raw");
  QDir().mkpath(dir);
  img.save(QDir(dir).filePath(
      QStringLiteral("f_%1.png").arg(m_dumped, 5, 10, QLatin1Char('0'))));
  ++m_dumped;
}

void UiTourRecorder::maybeFallback(const QString &why) {
  if (m_rawFrames)
    return;
  m_rawFrames = true;
  QDir().mkpath(m_dir + QStringLiteral("/frames_raw"));
  log(QStringLiteral(
          "rawframes: encoder not usable (%1) — dumping PNGs to frames_raw")
          .arg(why));
  if (m_recorder &&
      m_recorder->recorderState() != QMediaRecorder::StoppedState)
    m_recorder->stop();
}

void UiTourRecorder::onTick() {
  // Pointer-Glide (OutCubic ~350ms).
  if (m_glideMs > 0) {
    const qreal t =
        qBound(0.0, m_glideClock.elapsed() / qreal(m_glideMs), 1.0);
    const QEasingCurve ec(QEasingCurve::OutCubic);
    const qreal e = ec.valueForProgress(t);
    m_pointer = m_glideFrom + (m_glideTo - m_glideFrom) * e;
    if (t >= 1.0)
      m_glideMs = 0;
  }
  // Encoder-Gesundheit: nach ~1.5s nicht im RecordingState → rawframes.
  if (!m_rawFrames && !m_stopping && m_recorder &&
      (m_encoderFailed ||
       (m_started.elapsed() > 1500 &&
        m_recorder->recorderState() != QMediaRecorder::RecordingState))) {
    maybeFallback(m_encoderFailed
                      ? m_recorder->errorString()
                      : QStringLiteral("not in RecordingState"));
  }
  const QImage img = grabComposite();
  if (img.isNull() || frameIsBlack(img)) {
    ++m_skipped;
    return;
  }
  if (m_rawFrames) {
    // Fallback-Dump auf ~15fps begrenzt.
    if (++m_tickNo % 2 == 0 || m_dumped == 0)
      dumpRawFrame(img);
    return;
  }
  writeVideoFrame(img);
}

// ============================================================================
// MainWindow::runUiTour — Step-Maschine (alles QTimer-getrieben, keine
// verschachtelten Event-Loops). Struktur analog runOverlayGallery().
// ============================================================================
#ifndef Q_OS_ANDROID
namespace {

/// Frisst DeferredDelete-Events — geschlossene Overlays duerfen waehrend
/// der Tour nicht abgerissen werden (Crash-Muster s. runOverlayGallery).
struct TourDeleteBlocker final : QObject {
  bool eventFilter(QObject *o, QEvent *e) override {
    if (e->type() == QEvent::DeferredDelete)
      return true;
    return QObject::eventFilter(o, e);
  }
};

struct TourStep {
  QString name;
  /// Klick-Ziel in Fenster-Koordinaten (Pointer gleitet hin + Puls).
  std::function<QPoint()> target;
  std::function<void()> act;
  int holdMs{1200};
  /// Optionales Gate: wird bis zu ~14s alle 250ms gepollt, bevor act laeuft.
  std::function<bool()> ready;
};

} // namespace
#endif

void MainWindow::runUiTour(const QString &root) {
#ifdef Q_OS_ANDROID
  Q_UNUSED(root);
#else
  // Hard-Watchdog wie in runOverlayGallery: haengt die Tour (nativer
  // modaler Dialog, Deadlock), wird der Prozess spaetestens hier
  // beendet — Video/Log/Keyframes sind bis dahin schon auf Platte.
  std::thread([] {
    std::this_thread::sleep_for(std::chrono::minutes(8));
    std::_Exit(0);
  }).detach();

  QDir().mkpath(root);
  QDir().mkpath(root + QStringLiteral("/frames"));
  // Log-Datei + Stream leben in shared_ptr — runUiTour kehrt sofort
  // zurueck, die Step-Maschine laeuft per QTimer weiter.
  auto lf = std::make_shared<QFile>(
      QDir(root).filePath(QStringLiteral("tour.log")));
  auto ts = std::make_shared<QTextStream>();
  if (lf->open(QIODevice::WriteOnly | QIODevice::Text)) {
    ts->setDevice(lf.get());
    ts->setEncoding(QStringConverter::Utf8);
  }
  auto lg = [ts, lf](const QString &m) {
    if (ts->device()) {
      *ts << m << QLatin1Char('\n');
      ts->flush();
    }
  };
  if (!ts->device())
    qWarning("BLOP_UI_TOUR: cannot write %s",
             qUtf8Printable(lf->fileName()));
  lg(QStringLiteral("BLOP_UI_TOUR run start — %1").arg(root));
  lg(QStringLiteral("window %1x%2").arg(width()).arg(height()));

  // Persistierte Originalwerte — am Ende NUR persistent zurueckschreiben
  // (kein setMode() mehr beim Teardown, s. Gallery-Kommentar).
  QString savedModeKey, savedToolbarStyle;
  bool savedFollow = false;
  {
    QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
    savedModeKey = st.value(QStringLiteral("ui/theme_mode"),
                            QStringLiteral("dark"))
                       .toString();
    savedFollow =
        st.value(QStringLiteral("ui/theme_follow_system"), false).toBool();
    savedToolbarStyle = st.value(QStringLiteral("ui/note_toolbar"),
                                 QStringLiteral("bar"))
                            .toString();
  }

  auto *delBlocker = new TourDeleteBlocker;
  delBlocker->setParent(this);
  auto blockDeletes = [this, delBlocker]() {
    for (QWidget *w : findChildren<QWidget *>())
      w->installEventFilter(delBlocker);
    for (QWidget *w : QApplication::topLevelWidgets())
      w->installEventFilter(delBlocker);
  };

  auto *rec = new UiTourRecorder(this, root, this);
  rec->setLogger(lg);
  rec->start();

  auto after = [this](int ms, std::function<void()> fn) {
    QTimer::singleShot(ms, this, std::move(fn));
  };
  auto activeTb = [this]() -> NoteToolbarBase * {
    return m_noteToolbars ? m_noteToolbars->activeToolbar() : nullptr;
  };
  // Anchor (global) fuer die Schnell-Einstellungs-Popups.
  auto popAnchor = [this, activeTb]() -> QPoint {
    if (QWidget *w = activeTb())
      return w->mapToGlobal(QPoint(w->width() / 2, w->height()));
    return mapToGlobal(rect().center());
  };
  auto winCenter = [this](QWidget *w) -> QPoint {
    return (w && w->isVisible())
               ? mapFromGlobal(w->mapToGlobal(w->rect().center()))
               : QPoint(-9999, -9999);
  };

  // Synthetische Maus-Events auf die Notiz-View (Pattern aus der Gallery).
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

  // Animierter Stift-Strich: Pointer folgt den echten Move-Events.
  auto drawStroke = [this, rec, after, sendToView,
                     lg](int seed, int msLen) {
    MultiPageNoteView *v = currentNoteView();
    if (!v) {
      lg(QStringLiteral("draw: no note view — FAIL"));
      return;
    }
    noteActivateTool(ToolMode::Pen);
    const QPointF c = v->mapToScene(v->viewport()->rect().center());
    const qreal ph = seed * 1.7;
    QVector<QPointF> pts;
    for (int i = 0; i <= 14; ++i)
      pts.append(c + QPointF(-140.0 + i * 20.0,
                             (24.0 + 10.0 * seed) * std::sin(i * 0.7 + ph) -
                                 34.0 * seed));
    sendToView(v, QEvent::MouseButtonPress, v->mapFromScene(pts.first()));
    const int n = pts.size();
    for (int i = 1; i < n; ++i) {
      const QPoint vp = v->mapFromScene(pts[i]);
      after(msLen * i / n,
            [this, rec, v, vp, sendToView]() {
              if (!v)
                return;
              rec->setPointer(
                  mapFromGlobal(v->viewport()->mapToGlobal(vp)));
              sendToView(v, QEvent::MouseMove, vp);
            });
    }
    after(msLen + 60, [v, pts, sendToView]() {
      if (v)
        sendToView(v, QEvent::MouseButtonRelease,
                   v->mapFromScene(pts.last()));
    });
  };

  auto closePopups = [this]() {
    for (QWidget *w : QApplication::topLevelWidgets()) {
      if (w == this || !w->isVisible())
        continue;
      const Qt::WindowFlags f = w->windowFlags();
      if ((f & Qt::Popup) || (f & Qt::Tool) || (f & Qt::ToolTip))
        w->hide();
    }
    if (m_noteToolbars) {
      if (auto *pop = qobject_cast<NoteSettingsPopup *>(
              m_noteToolbars->settingsPopup()))
        pop->closePopup();
      if (auto *pop = qobject_cast<NoteToolMenuPopup *>(
              m_noteToolbars->toolMenuPopup()))
        pop->closePopup();
    }
    if (m_penStudio)
      m_penStudio->hide();
    for (BlopModal *m : findChildren<BlopModal *>())
      m->dismiss();
    setPageSettingsOverlayVisible(false);
    if (MultiPageNoteView *v = currentNoteView()) {
      v->cancelCrop();
      v->applyTransform();
      if (v->scene())
        v->scene()->clearSelection();
    }
  };

  auto ctx = std::make_shared<QVector<TourStep>>();
  auto &steps = *ctx;
  auto add = [&steps](const QString &n, std::function<QPoint()> t,
                      std::function<void()> a, int hold,
                      std::function<bool()> r = {}) {
    steps.append({n, std::move(t), std::move(a), hold, std::move(r)});
  };

  const QString notePath =
      QDir(root).filePath(QStringLiteral("Demo - Nacht.note"));

  // ------------------------------------------------------------------
  // 1) Shell: Dashboard -> Bibliothek -> Demo-Notiz
  // ------------------------------------------------------------------
  add(QStringLiteral("dash_idle"), nullptr,
      [this]() {
        // Defensiv: falls "Letzte Notiz oeffnen" durchkam, zurueck.
        if (currentNoteView())
          onBackToOverview();
        switchToApp(false);
        if (m_libraryIconRail)
          m_libraryIconRail->setActiveId(QStringLiteral("home"));
      },
      3000);
  add(QStringLiteral("nav_library"),
      [this, winCenter]() {
        return winCenter(m_libraryIconRail
                             ? m_libraryIconRail->buttonFor(
                                   QStringLiteral("library"))
                             : nullptr);
      },
      [this, lg]() {
        QToolButton *b = m_libraryIconRail
                             ? m_libraryIconRail->buttonFor(
                                   QStringLiteral("library"))
                             : nullptr;
        if (b) {
          b->click(); // geht den echten actionTriggered-Pfad
        } else {
          lg(QStringLiteral("warn: no library rail button"));
          switchToApp(true);
        }
      },
      2600);
  add(QStringLiteral("open_demo_note"), nullptr,
      [this, notePath, lg]() {
        // Frische Notiz via NoteManager — keine Nutzerdatei.
        Note demo;
        demo.title = QStringLiteral("Demo - Nacht");
        demo.ensurePage(0);
        demo.ensurePage(1);
        if (!NoteManager::saveNote(demo, notePath))
          lg(QStringLiteral("FAIL: demo note save failed %1").arg(notePath));
        openNotePath(notePath);
      },
      600);
  add(QStringLiteral("note_ready"), nullptr,
      [this, notePath, lg]() {
        MultiPageNoteView *v = currentNoteView();
        if (!v) {
          // openNotePath konnte den Model-Index nicht aufloesen —
          // direkter Load wie in der Gallery.
          lg(QStringLiteral(
              "warn: note view missing — openLoadedA4Note fallback"));
          Note re;
          if (NoteManager::loadNote(notePath, re))
            openLoadedA4Note(notePath, QStringLiteral("Demo - Nacht"),
                             std::move(re));
          return;
        }
        if (m_noteToolbars && !m_noteToolbars->isVisible())
          m_noteToolbars->setVisible(true);
        positionNoteToolbars();
        noteActivateTool(ToolMode::Pen);
        syncNoteToolbarUndoState();
      },
      2400, [this]() { return currentNoteView() != nullptr; });

  // ------------------------------------------------------------------
  // 2) Toolbar-Skins: je Skin Stift -> Swatch -> 2 Striche -> Undo
  // ------------------------------------------------------------------
  const struct {
    NoteToolbarStyle style;
    const char *key;
  } skins[] = {
      {NoteToolbarStyle::Floating, "floating"},
      {NoteToolbarStyle::Bar, "bar"},
      {NoteToolbarStyle::Science, "science"},
      {NoteToolbarStyle::Radiant, "radiant"},
  };
  for (const auto &sk : skins) {
    const QString key = QString::fromLatin1(sk.key);
    auto tbTarget = [this, winCenter]() {
      QWidget *w =
          m_noteToolbars ? static_cast<QWidget *>(
                               m_noteToolbars->activeToolbar())
                         : nullptr;
      return winCenter(w);
    };
    auto needNote = [this]() {
      return currentNoteView() != nullptr;
    };
    add(QStringLiteral("style_%1").arg(key), tbTarget,
        [this, sk, lg]() {
          if (!m_noteToolbars) {
            lg(QStringLiteral("FAIL: no note toolbars"));
            return;
          }
          if (!m_noteToolbars->isVisible())
            m_noteToolbars->setVisible(true);
          setNoteToolbarStyle(sk.style);
          m_noteToolbars->applyStyle();
          positionNoteToolbars();
          syncNoteToolbarUndoState();
        },
        1500, needNote);
    add(key + QStringLiteral("_pen"), tbTarget,
        [this, lg]() {
          NoteToolbarBase *t = m_noteToolbars
                                   ? m_noteToolbars->activeToolbar()
                                   : nullptr;
          if (!t || !t->debugClickTool(ToolMode::Pen))
            lg(QStringLiteral("FAIL: pen tile not clickable"));
        },
        500);
    add(key + QStringLiteral("_settings"), tbTarget,
        [this, lg]() {
          NoteToolbarBase *t = m_noteToolbars
                                   ? m_noteToolbars->activeToolbar()
                                   : nullptr;
          if (!t) {
            lg(QStringLiteral("FAIL: no active toolbar"));
            return;
          }
          if (qobject_cast<NoteRadiantToolbar *>(t)) {
            // Radiant: Groessen-/Center-Tile klappt die Einstellungsringe
            // auf (active tool twice waere der produktive Weg).
            int tile = -1;
            for (int i = 0; i < t->debugTileCount(); ++i) {
              const QString inf = t->debugTileInfo(i);
              if (inf.startsWith(QLatin1String("Width")) ||
                  inf.startsWith(QLatin1String("Center"))) {
                tile = i;
                break;
              }
            }
            if (tile < 0 || !t->debugClickTile(tile))
              lg(QStringLiteral("FAIL: no Width/Center tile (radiant)"));
          } else {
            // Zweiter Klick aufs aktive Werkzeug = Schnell-Einstellungen.
            t->debugClickTool(ToolMode::Pen);
          }
        },
        1400);
    add(key + QStringLiteral("_swatch"), nullptr,
        [this, lg]() {
          // Farb-Chip im Schnell-Panel bzw. Farb-Ring (Radiant) klicken.
          if (auto *pop = qobject_cast<NoteSettingsPopup *>(
                  m_noteToolbars ? m_noteToolbars->settingsPopup()
                                 : nullptr);
              pop && pop->open()) {
            int pick = -1;
            for (int c = 0; c < pop->debugChipCount(); ++c) {
              const QString inf = pop->debugChipInfo(c);
              if (inf.contains(QLatin1String("(color)")) &&
                  inf.endsWith(QLatin1String("sel=false"))) {
                pick = c;
                break;
              }
            }
            if (pick < 0)
              for (int c = 0; c < pop->debugChipCount(); ++c)
                if (pop->debugChipInfo(c).contains(
                        QLatin1String("(color)"))) {
                  pick = c;
                  break;
                }
            if (pick < 0 || !pop->debugClickChip(pick))
              lg(QStringLiteral("FAIL: no color chip"));
            return;
          }
          if (auto *rt = qobject_cast<NoteRadiantToolbar *>(
                  m_noteToolbars ? m_noteToolbars->activeToolbar()
                                 : nullptr);
              rt && rt->debugSettingsOpen()) {
            const QRegularExpression rx(
                QStringLiteral("ring=(\\d+)"));
            int tile = -1;
            for (int i = 0; i < rt->debugTileCount(); ++i) {
              const QString inf = rt->debugTileInfo(i);
              const auto m = rx.match(inf);
              if (m.hasMatch() && m.captured(1).toInt() >= 2) {
                tile = i;
                break;
              }
            }
            if (tile < 0 || !rt->debugClickTile(tile))
              lg(QStringLiteral("FAIL: no color ring tile"));
            return;
          }
          lg(QStringLiteral("warn: no quick settings open for swatch"));
        },
        800);
    add(key + QStringLiteral("_draw1"), nullptr,
        [this, closePopups, drawStroke]() {
          closePopups();
          // Radiant-Ringe einklappen, damit die Leinwand frei liegt.
          if (auto *rt = qobject_cast<NoteRadiantToolbar *>(
                  m_noteToolbars ? m_noteToolbars->activeToolbar()
                                 : nullptr);
              rt && rt->debugSettingsOpen()) {
            for (int i = 0; i < rt->debugTileCount(); ++i) {
              const QString inf = rt->debugTileInfo(i);
              if (inf.startsWith(QLatin1String("Width")) ||
                  inf.startsWith(QLatin1String("Center"))) {
                rt->debugClickTile(i);
                break;
              }
            }
          }
          drawStroke(0, 700);
        },
        1500);
    add(key + QStringLiteral("_draw2"), nullptr,
        [drawStroke]() { drawStroke(1, 600); }, 1300);
    add(key + QStringLiteral("_undo"), tbTarget,
        [this]() { onUndo(); }, 900);
  }

  // ------------------------------------------------------------------
  // 3) Schnell-Panels
  // ------------------------------------------------------------------
  add(QStringLiteral("panel_pen_studio"), nullptr,
      [this, lg, after, closePopups]() {
        closePopups();
        if (!m_noteToolbars) {
          lg(QStringLiteral("FAIL: no note toolbars"));
          return;
        }
        // Produktiver Weg: Signal wie das echte Stift-Studio-Tile.
        emit m_noteToolbars->penStudioRequested();
        after(400, [this, lg]() {
          if (!m_penStudio || !m_penStudio->isVisible())
            lg(QStringLiteral("FAIL: pen studio did not open"));
        });
      },
      2600);
  add(QStringLiteral("panel_highlighter"), nullptr,
      [this, popAnchor, lg, closePopups]() {
        closePopups();
        auto *pop = qobject_cast<NoteSettingsPopup *>(
            m_noteToolbars ? m_noteToolbars->settingsPopup() : nullptr);
        if (!pop) {
          lg(QStringLiteral("FAIL: no settings popup"));
          return;
        }
        pop->openFor(ToolMode::Highlighter, popAnchor());
      },
      1800);
  add(QStringLiteral("panel_eraser"), nullptr,
      [this, popAnchor, lg, closePopups]() {
        closePopups();
        auto *pop = qobject_cast<NoteSettingsPopup *>(
            m_noteToolbars ? m_noteToolbars->settingsPopup() : nullptr);
        if (!pop) {
          lg(QStringLiteral("FAIL: no settings popup"));
          return;
        }
        pop->openFor(ToolMode::Eraser, popAnchor());
      },
      1800);
  add(QStringLiteral("panel_lasso_overlay"), nullptr,
      [this, closePopups]() {
        closePopups();
        noteActivateTool(ToolMode::Lasso);
        // "Seite & Notiz"-Overlay, Werkzeuge-Tab (Rest-Einstellungen).
        showPageSettingsTab(1);
      },
      2400);
  add(QStringLiteral("panel_close"), nullptr,
      [this, closePopups]() {
        closePopups();
        noteActivateTool(ToolMode::Pen);
      },
      1100);
  add(QStringLiteral("tool_menu"), nullptr,
      [this, popAnchor, lg, closePopups]() {
        closePopups();
        auto *pop = qobject_cast<NoteToolMenuPopup *>(
            m_noteToolbars ? m_noteToolbars->toolMenuPopup() : nullptr);
        if (!pop) {
          lg(QStringLiteral("FAIL: no tool menu popup"));
          return;
        }
        pop->openFor(popAnchor());
      },
      2000);
  add(QStringLiteral("sticky_note"), nullptr,
      [this, closePopups, sendToView, lg]() {
        closePopups();
        MultiPageNoteView *v = currentNoteView();
        if (!v) {
          lg(QStringLiteral("FAIL: no note view"));
          return;
        }
        noteActivateTool(ToolMode::StickyNote);
        const QPoint pos = v->viewport()->rect().center() + QPoint(-160, -70);
        sendToView(v, QEvent::MouseButtonPress, pos);
        sendToView(v, QEvent::MouseButtonRelease, pos);
        // Karte mit Beispieltext fuellen (letzte angelegte Sticky).
        if (v->scene()) {
          QGraphicsItem *last = nullptr;
          for (QGraphicsItem *it : v->scene()->items())
            if (it->data(0).toString() == QLatin1String("sticky_note")) {
              last = it; // items() ist z-ordered: erste = oberste/neueste
              break;
            }
          if (last)
            for (QGraphicsItem *ch : last->childItems())
              if (auto *txt =
                      qgraphicsitem_cast<QGraphicsTextItem *>(ch))
                txt->setPlainText(QStringLiteral("Demo"));
        }
        noteActivateTool(ToolMode::Pen);
      },
      2000);
  add(QStringLiteral("text_panel"), nullptr,
      [this, popAnchor, lg, closePopups]() {
        closePopups();
        auto *pop = qobject_cast<NoteSettingsPopup *>(
            m_noteToolbars ? m_noteToolbars->settingsPopup() : nullptr);
        if (!pop) {
          lg(QStringLiteral("FAIL: no settings popup"));
          return;
        }
        pop->openFor(ToolMode::Text, popAnchor());
      },
      1700);

  // ------------------------------------------------------------------
  // 4) Theme: hell (Floating-Toolbar + Menue + Canvas) -> dunkel
  // ------------------------------------------------------------------
  add(QStringLiteral("theme_light"), nullptr,
      [this, lg, closePopups, popAnchor, after]() {
        closePopups();
        if (m_noteToolbars) {
          setNoteToolbarStyle(NoteToolbarStyle::Floating);
          m_noteToolbars->applyStyle();
          positionNoteToolbars();
        }
        BlopTheme::instance().setMode(BlopTheme::Mode::Light);
        // Nach dem Repolish ein Menue zeigen — schwebende Leiste +
        // Popup + Canvas im hellen Modus.
        after(1000, [this, popAnchor]() {
          if (auto *pop = qobject_cast<NoteToolMenuPopup *>(
                  m_noteToolbars ? m_noteToolbars->toolMenuPopup()
                                 : nullptr))
            pop->openFor(popAnchor());
        });
      },
      3000);
  add(QStringLiteral("theme_dark"), nullptr,
      [this, closePopups]() {
        closePopups();
        BlopTheme::instance().setMode(BlopTheme::Mode::Dark);
      },
      1400);

  // ------------------------------------------------------------------
  // 5) Notiz schliessen -> Dashboard
  // ------------------------------------------------------------------
  add(QStringLiteral("close_note"),
      [this, winCenter]() {
        return winCenter(m_libraryIconRail
                             ? m_libraryIconRail->buttonFor(
                                   QStringLiteral("home"))
                             : nullptr);
      },
      [this, closePopups]() {
        closePopups();
        onBackToOverview();
        switchToApp(false);
        if (m_libraryIconRail)
          m_libraryIconRail->setActiveId(QStringLiteral("home"));
      },
      2200);
  add(QStringLiteral("dash_end"), nullptr, []() {}, 1800);

  // ------------------------------------------------------------------
  // Step-Maschine: Glide(350) -> Puls(300) -> act -> hold -> Keyframe.
  // ------------------------------------------------------------------
  auto keyNo = std::make_shared<int>(0);
  auto execStep = std::make_shared<std::function<void(int)>>();
  auto finish = std::make_shared<std::function<void()>>();
  *finish = [this, rec, lg, savedModeKey, savedFollow,
             savedToolbarStyle]() {
    lg(QStringLiteral("tour done — finalizing"));
    rec->stop([this, lg, rec, savedModeKey, savedFollow,
               savedToolbarStyle]() {
      // Originalwerte persistent zurueck — der Prozess endet sofort,
      // ein setMode() wuerde die geleakten Widgets nur neu polieren.
      QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
      s.setValue(QStringLiteral("ui/theme_mode"), savedModeKey);
      s.setValue(QStringLiteral("ui/theme_follow_system"), savedFollow);
      s.setValue(QStringLiteral("ui/note_toolbar"), savedToolbarStyle);
      s.sync();
      lg(QStringLiteral("settings restored"));
      lg(QStringLiteral("BLOP_UI_TOUR run done"));
      QTimer::singleShot(250, qApp, []() { std::_Exit(0); });
    });
  };
  *execStep = [this, ctx, execStep, finish, after, rec, lg, keyNo, root,
               blockDeletes](int i) {
    if (i >= ctx->size()) {
      (*finish)();
      return;
    }
    const TourStep &s = ctx->at(i);
    blockDeletes();
    lg(QStringLiteral("step %1 %2 — begin")
           .arg(i, 2, 10, QLatin1Char('0'))
           .arg(s.name));
    auto proceed = [this, s, i, execStep, rec, after, lg, keyNo, root,
                    blockDeletes]() {
      QPoint t(-9999, -9999);
      if (s.target)
        t = s.target();
      if (t.x() > -9000)
        rec->glideTo(t, 350);
      const QPoint pulseAt = (t.x() > -9000) ? t : rec->pointer().toPoint();
      after(360, [rec, pulseAt]() { rec->pulse(pulseAt); });
      after(700, [s, blockDeletes]() {
        blockDeletes();
        if (s.act)
          s.act();
      });
      after(700 + qMax(0, s.holdMs),
            [this, s, i, execStep, rec, lg, keyNo, root]() {
              const QImage img = rec->grabComposite();
              ++*keyNo;
              const QString fn =
                  QDir(root + QStringLiteral("/frames"))
                      .filePath(QStringLiteral("%1_%2.png")
                                    .arg(*keyNo, 2, 10, QLatin1Char('0'))
                                    .arg(s.name));
              const bool saved = !img.isNull() && img.save(fn);
              lg(QStringLiteral("step %1 %2 — %3")
                     .arg(i, 2, 10, QLatin1Char('0'))
                     .arg(s.name)
                     .arg(saved ? QStringLiteral("OK")
                                : QStringLiteral("FAIL keyframe")));
              (*execStep)(i + 1);
            });
    };
    if (s.ready && !s.ready()) {
      auto tries = std::make_shared<int>(0);
      auto *poll = new QTimer(this);
      connect(poll, &QTimer::timeout, this,
              [this, s, i, poll, tries, lg, proceed]() mutable {
                const bool ok = s.ready();
                if (!ok && ++*tries <= 56)
                  return;
                poll->stop();
                poll->deleteLater();
                if (!ok)
                  lg(QStringLiteral("step %1 %2 — ready-timeout")
                         .arg(i, 2, 10, QLatin1Char('0'))
                         .arg(s.name));
                proceed();
              });
      poll->start(250);
    } else {
      proceed();
    }
  };
  (*execStep)(0);
#endif
}
