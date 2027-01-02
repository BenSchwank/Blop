#include "blop_modal.h"

#include "blop_theme.h"
#include "blopoverlaystyle.h"
#include "blopstyle.h"
#include "notechrome.h"
#include "uiscale.h"

#include <QApplication>
#include <QAbstractAnimation>
#include <QColor>
#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QEventLoop>
#include <QFrame>
#include <QGraphicsBlurEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSizePolicy>
#include <QLayout>
#include <QShowEvent>
#include <QTimer>
#include <QTouchEvent>
#include <QVBoxLayout>

#include <functional>

namespace {
// v3.18.2: aligned to BlopMotion tokens.
constexpr int kBackdropFadeMs = BlopMotion::kFast;
constexpr int kCardEnterMs = BlopMotion::kStandard;
constexpr int kBackdropFadeOutMs = BlopMotion::kFast;
constexpr int kCardExitMs = BlopMotion::kFast;
constexpr int kDragDismissThresholdDp = 80;
constexpr int kDragHandleHeightDp = 28;

QColor ownedSheetFill(QWidget *content) {
  const bool dark = BlopTheme::instance().isDark();
  // Erzwungenes Papier gilt nur im Light-Modus (vgl. useSettingsPaper());
  // im Dark-Mode faellt alles auf die Token-Kartenflaeche zurueck.
  if (content && content->property("blopForcePaper").toBool())
    return dark ? BlopOverlay::cardColor() : BlopStyle::paperSurface();
  if (content && content->property("blopAllPagesSheet").toBool())
    return dark ? BlopOverlay::cardColor() : QColor(0xFF, 0xFF, 0xFF);
  if (content && content->property("blopCalendarSheet").toBool())
    return dark ? BlopOverlay::cardColor() : QColor(0xFF, 0xFF, 0xFF);
  // Editor overlays (Alle Seiten, …): NoteChrome elevated panel, not Study purple.
  if (content && content->property("blopNoteChrome").toBool())
    return NoteChrome::panelElevated();
  return dark ? BlopOverlay::cardColor() : BlopStyle::paperSurface();
}

QColor ownedSheetBorder(QWidget *content) {
  const bool dark = BlopTheme::instance().isDark();
  if (content && content->property("blopForcePaper").toBool())
    return dark ? BlopOverlay::borderColor() : BlopStyle::paperBorder();
  if (content && content->property("blopAllPagesSheet").toBool())
    return dark ? BlopOverlay::borderColor() : QColor(0xE5, 0xE7, 0xEB);
  if (content && content->property("blopCalendarSheet").toBool())
    return dark ? BlopOverlay::borderColor() : QColor(0xE5, 0xE7, 0xEB);
  if (content && content->property("blopNoteChrome").toBool())
    return NoteChrome::border();
  return dark ? BlopOverlay::borderColor() : BlopStyle::paperBorder();
}
} // namespace

BlopModal *BlopModal::present(QWidget *parent, QWidget *content, Mode mode,
                              const QString &accessibleTitle,
                              int preferredCardWidth,
                              qreal preferredHeightFrac) {
  if (!parent || !content)
    return nullptr;
  auto *win = parent->window();
  auto *modal = new BlopModal(win ? win : parent, content, mode, accessibleTitle);
  if (preferredCardWidth > 0)
    modal->setPreferredCardWidth(preferredCardWidth);
  if (preferredHeightFrac > 0.0)
    modal->setPreferredCardHeightFrac(preferredHeightFrac);
  // Grab the host *before* show so the soft-blur stage sees the real UI.
  if (modal->m_mode == Mode::Stage)
    modal->installBlurBackdrop();
  modal->show();
  modal->raise();
  // The desktop icon rail lives inside the sidebar container, a sibling of
  // this full-window backdrop. Raising only the rail leaves that container
  // under the overlay, so a rail click dismisses the note graph instead of
  // opening the calendar. Raise the host-level ancestor so the rail stays
  // clickable, matching the calendar overlay.
  if (QWidget *host = modal->parentWidget()) {
    if (QWidget *rail =
            host->findChild<QWidget *>(QStringLiteral("LibraryIconRail"))) {
      QWidget *layer = rail;
      while (layer->parentWidget() && layer->parentWidget() != host)
        layer = layer->parentWidget();
      layer->raise();
    }
  }
  modal->setFocus(Qt::OtherFocusReason);
  modal->startOpenAnim();
  return modal;
}

int BlopModal::execBlocking(QWidget *parent, QDialog *dlg, Mode mode,
                            int preferredCardWidth) {
  if (!parent || !dlg)
    return QDialog::Rejected;

  // Strip the top-level QDialog window flags so reparenting into our card
  // doesn't try to spawn a separate QWindow. On Android, top-level
  // QWindow creation is the path that triggered the v3.16.x
  // QtAndroidAccessibility EGL deadlock; embedding the dialog as a
  // plain child widget keeps us off that path.
  dlg->setWindowFlags(Qt::Widget);
  dlg->setAttribute(Qt::WA_TranslucentBackground, false);
  dlg->setAttribute(Qt::WA_DeleteOnClose, false);
  // Callers often mark the QDialog modal for QDialog::exec(). After we
  // reparent it into this child overlay, application modality blocks clicks
  // on the card itself, so the graph dialog stayed open and ignored input.
  dlg->setWindowModality(Qt::NonModal);
  dlg->setModal(false);

  auto *modal = present(parent, dlg, mode, QString(), preferredCardWidth);
  if (!modal)
    return QDialog::Rejected;
  modal->setFocus(Qt::OtherFocusReason);
  if (mode == Mode::Float ||
      (mode == Mode::Auto && modal)) {
    // Neue Notiz pick default; dialog may grow after format choice.
    if (preferredCardWidth > 0 && preferredCardWidth <= 600)
      modal->setPreferredCardHeightFrac(0.58);
  }

  int result = QDialog::Rejected;
  QEventLoop loop;
  bool dialogFinished = false;
  bool modalDismissed = false;
  QPointer<QDialog> dlgGuard(dlg);

  // BlopModal owns its content and is WA_DeleteOnClose. dismissed() is
  // emitted from startDismissAnim()'s finish(), immediately before close().
  // Detach the stack QDialog in that same call, before close() posts
  // deleteLater; otherwise the modal destructor frees the stack object and
  // the window dies with SIGSEGV (calendar + note graph).
  auto detachDialog = [&]() {
    if (!dlgGuard)
      return;
    dlgGuard->hide();
    dlgGuard->setParent(nullptr);
  };

  QObject::connect(dlg, &QDialog::finished, &loop, [&](int code) {
    result = code;
    dialogFinished = true;
    loop.quit();
  });
  // User dismissed via backdrop / drag / ESC before clicking a dialog
  // button -> treat as Rejected, matches QDialog::exec() Esc behaviour.
  QObject::connect(modal, &BlopModal::dismissed, &loop, [&]() {
    modalDismissed = true;
    if (!dialogFinished)
      result = QDialog::Rejected;
    detachDialog();
    loop.quit();
  });

  // QDialog hides itself by default; force visible since we don't go
  // through exec() and the caller expects the dialog to render.
  dlg->show();
  loop.exec();

  QPointer<BlopModal> guard(modal);
  if (dialogFinished && guard && !guard->isHidden() && !modalDismissed) {
    QEventLoop dismissLoop;
    QObject::connect(guard, &BlopModal::dismissed, &dismissLoop, [&]() {
      detachDialog();
      dismissLoop.quit();
    });
    guard->dismiss();
    QTimer::singleShot(600, &dismissLoop, &QEventLoop::quit);
    dismissLoop.exec();
  }
  if (guard && !guard->isHidden())
    guard->hide();

  // Fallback if the dismiss animation never emitted dismissed().
  detachDialog();

  return result;
}

BlopModal::~BlopModal() {
  if (m_parentFilterTarget)
    m_parentFilterTarget->removeEventFilter(this);
  // Animations emit finished while their destructor runs. Those slots must
  // not deleteLater anything once this object is already going away.
  const std::function<void(QObject *)> silence = [&](QObject *obj) {
    if (!obj)
      return;
    const QObjectList kids = obj->children();
    for (QObject *child : kids)
      silence(child);
    obj->blockSignals(true);
    obj->disconnect();
  };
  silence(this);
  m_cardAnim = nullptr;
  m_backdropAnim = nullptr;
}

BlopModal::BlopModal(QWidget *parent, QWidget *content, Mode mode,
                     const QString &accessibleTitle)
    : QWidget(parent), m_content(content), m_mode(resolveMode(mode)) {
  setObjectName(QStringLiteral("BlopModalBackdrop"));
  setAttribute(Qt::WA_DeleteOnClose);
  setAttribute(Qt::WA_StyledBackground, true);
  setAttribute(Qt::WA_AcceptTouchEvents, true);
  setFocusPolicy(Qt::StrongFocus);
  if (!accessibleTitle.isEmpty())
    setAccessibleName(accessibleTitle);

  // Cover the parent window completely.
  if (parent)
    setGeometry(parent->rect());

  // Card frame.
  m_card = new QFrame(this);
  QString cardObjName;
  switch (m_mode) {
  case Mode::BottomSheet:
    cardObjName = QStringLiteral("BlopModalSheet");
    break;
  case Mode::SideSheet:
    cardObjName = QStringLiteral("BlopModalSideSheet");
    break;
  case Mode::Stage:
    cardObjName = QStringLiteral("BlopModalStage");
    break;
  case Mode::Float:
    cardObjName = QStringLiteral("BlopModalFloat");
    break;
  case Mode::Card:
  case Mode::Auto:
  default:
    cardObjName = QStringLiteral("BlopModalCard");
    break;
  }
  m_card->setObjectName(cardObjName);
  m_card->setAttribute(Qt::WA_StyledBackground, true);

  auto *cardLay = new QVBoxLayout(m_card);
  cardLay->setContentsMargins(0, 0, 0, 0);
  cardLay->setSpacing(0);

  if (m_mode == Mode::BottomSheet) {
    m_dragHandle = new QWidget(m_card);
    m_dragHandle->setObjectName(QStringLiteral("BlopModalDragHandle"));
    m_dragHandle->setFixedHeight(UiScale::dp(kDragHandleHeightDp));
    m_dragHandle->setCursor(Qt::SizeVerCursor);
    auto *handleLay = new QHBoxLayout(m_dragHandle);
    handleLay->setContentsMargins(0, UiScale::dp(10), 0, UiScale::dp(6));
    handleLay->addStretch(1);
    auto *grip = new QFrame(m_dragHandle);
    grip->setObjectName(QStringLiteral("BlopModalDragHandleGrip"));
    grip->setFixedSize(UiScale::dp(40), UiScale::dp(4));
    handleLay->addWidget(grip);
    handleLay->addStretch(1);
    cardLay->addWidget(m_dragHandle, 0);
  }

  content->setParent(m_card);
  // Stage / sheets / float fill the host; compact cards stay content-sized.
  const int contentStretch =
      (m_mode == Mode::Stage || m_mode == Mode::BottomSheet ||
       m_mode == Mode::SideSheet || m_mode == Mode::Float)
          ? 1
          : 0;
  cardLay->addWidget(content, contentStretch);

  applyTheme();
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          &BlopModal::applyTheme);

  // Watch the parent for resize so we can keep the modal full-bleed.
  if (parent) {
    parent->installEventFilter(this);
    m_parentFilterTarget = parent;
  }

  // Make the card opaque to clicks (otherwise clicks would fall through to
  // the backdrop and dismiss).
  m_card->setMouseTracking(true);

  layoutContent();
}

BlopModal::Mode BlopModal::resolveMode(Mode requested) const {
  if (requested != Mode::Auto)
    return requested;
#ifdef Q_OS_ANDROID
  return UiScale::isAndroidTablet(parentWidget()) ? Mode::Card
                                                  : Mode::BottomSheet;
#else
  return Mode::Card;
#endif
}

void BlopModal::setPreferredCardWidth(int px) {
  m_preferredCardWidth = px;
  layoutContent();
}

void BlopModal::setPreferredCardHeightFrac(qreal frac) {
  m_preferredCardHeightFrac = qBound(0.22, frac, 0.95);
  layoutContent();
}

void BlopModal::preparePreferredSize(int widthPx, qreal heightFrac) {
  if (widthPx > 0)
    m_preferredCardWidth = widthPx;
  m_preferredCardHeightFrac = qBound(0.22, heightFrac, 0.95);
}

BlopModal *BlopModal::hostOf(QWidget *content) {
  for (QWidget *w = content; w; w = w->parentWidget()) {
    if (auto *m = qobject_cast<BlopModal *>(w))
      return m;
  }
  return nullptr;
}

namespace {
// qBound is undefined when the floor is larger than the ceiling. A short
// host (half window, or a note overlay taller than the screen) used to
// produce a negative card and take the app down.
int fitSpan(int preferred, int floorPx, int ceilingPx) {
  const int hi = qMax(1, ceilingPx);
  const int lo = qMin(qMax(1, floorPx), hi);
  return qBound(lo, preferred, hi);
}
} // namespace

QRect BlopModal::preferredCardRect() const {
  if (!parentWidget() || !m_card)
    return {};
  const int W = width();
  const int H = height();
  if (m_mode == Mode::Float) {
    const int gap = UiScale::dp(24);
    const int maxW = qMax(1, W - 2 * gap);
    const int maxH = qMax(1, H - 2 * gap);
    int cardW = m_preferredCardWidth > 0 ? m_preferredCardWidth : int(W * 0.58);
    const qreal frac =
        m_preferredCardHeightFrac > 0.0 ? m_preferredCardHeightFrac : 0.72;
    const bool compact = frac < 0.45;
    cardW = fitSpan(cardW, UiScale::dp(compact ? 280 : 420), maxW);
    int cardH = int(H * frac);
    cardH = fitSpan(cardH, UiScale::dp(compact ? 220 : 360), maxH);
    return QRect((W - cardW) / 2, (H - cardH) / 2, cardW, cardH);
  }
  // Fallback: current geometry after a layout pass would be needed; return
  // existing card rect for non-Float modes.
  return m_card->geometry();
}

void BlopModal::animateCardToPreferred(int durationMs) {
  if (!m_card || m_dismissing)
    return;
  const QRect target = preferredCardRect();
  if (!target.isValid()) {
    layoutContent();
    return;
  }
  if (m_cardAnim) {
    QPropertyAnimation *old = m_cardAnim;
    m_cardAnim = nullptr;
    old->disconnect();
    old->stop();
    old->setParent(nullptr);
    delete old;
  }
  // Keep preferred values in sync so resizeEvent / layoutContent match.
  // Width/height already stored via setters; just animate geometry.
  const QRect start = m_card->geometry();
  if ((start.topLeft() - target.topLeft()).manhattanLength() < 2 &&
      qAbs(start.width() - target.width()) < 2 &&
      qAbs(start.height() - target.height()) < 2) {
    m_card->setGeometry(target);
    return;
  }
  m_cardAnim = new QPropertyAnimation(m_card, "geometry", this);
  m_cardAnim->setDuration(qMax(80, durationMs));
  m_cardAnim->setStartValue(start);
  m_cardAnim->setEndValue(target);
  m_cardAnim->setEasingCurve(QEasingCurve::OutCubic);
  connect(m_cardAnim, &QPropertyAnimation::valueChanged, this,
          [this](const QVariant &) {
            syncCardMask();
            update();
          });
  connect(m_cardAnim, &QPropertyAnimation::finished, this, [this]() {
    auto *anim = qobject_cast<QPropertyAnimation *>(sender());
    if (anim && m_cardAnim == anim)
      m_cardAnim = nullptr;
    QTimer::singleShot(0, this, [this]() {
      if (!m_cardAnim)
        layoutContent();
    });
  });
  m_cardAnim->start();
}

void BlopModal::applyTheme() {
  if (m_mode == Mode::Stage) {
    // Soft-blur stage: backdrop is the blurred snapshot + dim layer, not
    // the solid theme scrim (avoids double-darkening).
    setStyleSheet(QStringLiteral(
        "QWidget#BlopModalBackdrop { background: transparent; border: none; }"));
  } else if (m_content && m_content->property("blopCalendarSheet").toBool()) {
    setStyleSheet(QStringLiteral(
        "QWidget#BlopModalBackdrop { background: %1; border: none; }")
                      .arg(BlopOverlay::css(BlopOverlay::scrim())));
  } else {
    setStyleSheet(BlopTheme::scrimQss(QStringLiteral("BlopModalBackdrop")));
  }

  if (m_content) {
    if (m_mode == Mode::Card || m_mode == Mode::Auto || m_mode == Mode::Stage ||
        m_mode == Mode::SideSheet || m_mode == Mode::Float) {
      m_content->setAutoFillBackground(false);
      // Dialogs that paint their own surface must keep their stylesheet.
      if (!m_content->property("blopOwnsBackground").toBool()) {
        if (m_mode == Mode::SideSheet) {
          m_content->setStyleSheet(
              QStringLiteral("background-color: %1;")
                  .arg(BlopTheme::surfaceElevated().name(QColor::HexRgb)));
        } else {
          m_content->setStyleSheet(QStringLiteral("background: transparent;"));
        }
      }
    } else {
      m_content->setStyleSheet(
          QStringLiteral("background-color: %1;")
              .arg(BlopTheme::surfaceElevated().name(QColor::HexRgb)));
    }
  }

  if (m_mode == Mode::BottomSheet) {
    QString qss = BlopTheme::bottomSheetQss(QStringLiteral("BlopModalSheet"));
    m_card->setAutoFillBackground(true);
    qss += QStringLiteral(
               "QFrame#BlopModalDragHandleGrip {"
               "  background: %1;"
               "  border-radius: %2px;"
               "  border: none;"
               "}")
               .arg(BlopTheme::borderStrong().name(QColor::HexArgb),
                    QString::number(UiScale::dp(2)));
    m_card->setStyleSheet(qss);
  } else if (m_mode == Mode::SideSheet) {
    // Side sheet: rounded left corners only, full-height right pane.
    // ownsBg + blopForcePaper → Notion paper; else follow app theme.
    const bool ownsBg =
        m_content && m_content->property("blopOwnsBackground").toBool();
    const QColor fill =
        ownsBg ? ownedSheetFill(m_content) : BlopTheme::surfaceElevated();
    const QColor border =
        ownsBg ? ownedSheetBorder(m_content) : BlopTheme::borderDefault();
    QString qss = QStringLiteral(
                      "QFrame#BlopModalSideSheet {"
                      "  background: %1;"
                      "  border: 1px solid %2;"
                      "  border-top-left-radius: %3px;"
                      "  border-bottom-left-radius: %3px;"
                      "  border-top-right-radius: 0px;"
                      "  border-bottom-right-radius: 0px;"
                      "}")
                      .arg(fill.name(QColor::HexRgb),
                           border.name(QColor::HexRgb),
                           QString::number(BlopTheme::r24));
    m_card->setStyleSheet(qss);
    m_card->setGraphicsEffect(nullptr);
  } else if (m_mode == Mode::Float) {
    m_card->setObjectName(QStringLiteral("BlopModalFloat"));
    m_card->setGraphicsEffect(nullptr);
    const bool forcePaper =
        m_content && m_content->property("blopForcePaper").toBool();
    if (forcePaper) {
      // Settings / paper dialogs: opaque floating sheet (same host as Deck).
      m_card->setAutoFillBackground(true);
      const bool softShadow =
          m_content && m_content->property("blopSoftCardShadow").toBool();
      const int rad = softShadow ? UiScale::dp(12)
                                 : UiScale::dp(BlopStyle::radiusLgDp() + 4);
      QColor fill = ownedSheetFill(m_content);
      if (softShadow && !BlopTheme::instance().isDark())
        fill = QColor(0xFF, 0xFF, 0xFF);
      const QString edge = softShadow
                               ? QStringLiteral("none")
                               : QStringLiteral("1px solid %1")
                                     .arg(ownedSheetBorder(m_content).name(
                                         QColor::HexRgb));
      m_card->setStyleSheet(
          QStringLiteral("QFrame#BlopModalFloat {"
                         "  background: %1;"
                         "  border: %2;"
                         "  border-radius: %3px;"
                         "}")
              .arg(fill.name(QColor::HexRgb), edge, QString::number(rad)));
    } else {
      // Format-Deck: transparent chrome — cards paint themselves.
      m_card->setAutoFillBackground(false);
      m_card->setStyleSheet(QStringLiteral(
          "QFrame#BlopModalFloat { background: transparent; border: none; }"));
    }
  } else {
    // Centered card / stage + scrim.
    const QString obj = (m_mode == Mode::Stage)
                            ? QStringLiteral("BlopModalStage")
                            : QStringLiteral("BlopModalCard");
    m_card->setObjectName(obj);
    m_card->setAutoFillBackground(true);
    const bool ownsBg =
        m_content && m_content->property("blopOwnsBackground").toBool();
    const bool allPages =
        m_content && m_content->property("blopAllPagesSheet").toBool();
    const bool calendar =
        m_content && m_content->property("blopCalendarSheet").toBool();
    const int rad = UiScale::dp((allPages || calendar) ? 12
                                         : (m_mode == Mode::Stage
                                                ? BlopStyle::radiusLgDp() + 2
                                                : BlopStyle::radiusLgDp()));
    if (ownsBg) {
      const QString borderCss =
          ownedSheetBorder(m_content).name(QColor::HexArgb);
      m_card->setStyleSheet(
          QStringLiteral("QFrame#%1 {"
                         "  background: %2;"
                         "  border: 1px solid %3;"
                         "  border-radius: %4px;"
                         "}")
              .arg(obj, ownedSheetFill(m_content).name(QColor::HexRgb),
                   borderCss, QString::number(rad)));
    } else {
      m_card->setStyleSheet(BlopStyle::surfaceStyle(obj));
    }
    // Never use QGraphicsDropShadowEffect here. On Windows/MinGW it races
    // the software rasterizer (QWidgetEffectSourcePrivate::pixmap /
    // "Painter not active") and leaves dialogs visually ghosted + dead to
    // clicks (Neue Notiz / Einstellungen). Border + scrim is enough depth.
    m_card->setGraphicsEffect(nullptr);
  }
}

void BlopModal::installBlurBackdrop() {
  if (m_mode != Mode::Stage || !parentWidget())
    return;

  QPixmap snap = parentWidget()->grab();
  if (snap.isNull())
    return;

  if (!m_blurLayer) {
    m_blurLayer = new QLabel(this);
    m_blurLayer->setObjectName(QStringLiteral("BlopModalBlurLayer"));
    m_blurLayer->setScaledContents(true);
    m_blurLayer->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  }
  m_blurLayer->setPixmap(snap);

  auto *blur = qobject_cast<QGraphicsBlurEffect *>(m_blurLayer->graphicsEffect());
  if (!blur) {
    blur = new QGraphicsBlurEffect(m_blurLayer);
    m_blurLayer->setGraphicsEffect(blur);
  }
  blur->setBlurRadius(10);
  blur->setBlurHints(QGraphicsBlurEffect::PerformanceHint);

  if (!m_dimLayer) {
    m_dimLayer = new QWidget(this);
    m_dimLayer->setObjectName(QStringLiteral("BlopModalDimLayer"));
    m_dimLayer->setAttribute(Qt::WA_StyledBackground, true);
    m_dimLayer->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  }
  const QColor scrim = BlopTheme::scrimColor();
  m_dimLayer->setStyleSheet(
      QStringLiteral("QWidget#BlopModalDimLayer {"
                     "  background: rgba(%1,%2,%3,0.38);"
                     "  border: none;"
                     "}")
          .arg(scrim.red())
          .arg(scrim.green())
          .arg(scrim.blue()));

  layoutBlurLayers();
}

void BlopModal::layoutBlurLayers() {
  if (m_blurLayer)
    m_blurLayer->setGeometry(rect());
  if (m_dimLayer)
    m_dimLayer->setGeometry(rect());
  if (m_blurLayer)
    m_blurLayer->lower();
  if (m_dimLayer && m_blurLayer)
    m_dimLayer->stackUnder(m_card);
  else if (m_dimLayer)
    m_dimLayer->lower();
  if (m_card)
    m_card->raise();
}

void BlopModal::layoutContent() {
  if (!parentWidget() || !m_card)
    return;
  const int W = width();
  const int H = height();
  const int pad = UiScale::dp(16);

  if (m_mode == Mode::BottomSheet) {
    const int lift = UiScale::safeBottomPx(parentWidget());
    const int sheetMaxH = H - qMax(UiScale::safeTopPx(parentWidget()),
                                   UiScale::dp(24));
    const int sheetH = qMin(sheetMaxH, qMax(UiScale::dp(280),
                                            int(H * 0.96)));
    const int sheetW = W;
    m_card->setGeometry(0, H - sheetH - lift, sheetW, sheetH);
    if (m_content) {
      m_content->setMinimumSize(0, 0);
      m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
      if (auto *lay = m_content->layout()) {
        lay->setSizeConstraint(QLayout::SetNoConstraint);
        lay->activate();
      }
    }
    if (auto *cardLay = qobject_cast<QVBoxLayout *>(m_card->layout())) {
      const int idx = cardLay->indexOf(m_content);
      if (idx >= 0)
        cardLay->setStretch(idx, 1);
    }
  } else if (m_mode == Mode::SideSheet) {
    // Desktop/tablet preference panel: width follows preferredCardWidth but
    // may grow with the window. Never cap at a phone-like 760dp — that made
    // Settings look like a skinny centered handset card on large monitors.
    int preferred =
        m_preferredCardWidth > 0 ? m_preferredCardWidth : int(W * 0.58);
    if (preferred < UiScale::dp(420))
      preferred = UiScale::dp(420);
    const int peek = UiScale::dp(48); // strip of underlying UI stays visible
    const int maxW = qMax(UiScale::dp(360), W - peek);
    const int sheetW = qBound(UiScale::dp(360), preferred, maxW);
    m_card->setGeometry(W - sheetW, 0, sheetW, H);
    if (m_content) {
      m_content->setMinimumSize(0, 0);
      m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
      if (auto *lay = m_content->layout()) {
        lay->setSizeConstraint(QLayout::SetNoConstraint);
        lay->activate();
      }
    }
  } else if (m_mode == Mode::Stage) {
    // Variante A: centered ~60% stage. Floors keep readability on large
    // monitors; caps keep breathing room on small laptop windows.
    const int maxW = qMax(UiScale::dp(320), int(W * 0.88));
    const int maxH = qMax(UiScale::dp(280), int(H * 0.88));
    int cardW = int(W * 0.60);
    int cardH = int(H * 0.60);
    cardW = qBound(qMin(UiScale::dp(720), maxW), cardW, maxW);
    cardH = qBound(qMin(UiScale::dp(520), maxH), cardH, maxH);
    m_card->setGeometry((W - cardW) / 2, (H - cardH) / 2, cardW, cardH);
    if (m_content) {
      m_content->setMinimumSize(0, 0);
      m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
      if (auto *lay = m_content->layout()) {
        lay->setSizeConstraint(QLayout::SetNoConstraint);
        lay->activate();
      }
    }
    if (auto *cardLay = qobject_cast<QVBoxLayout *>(m_card->layout())) {
      const int idx = cardLay->indexOf(m_content);
      if (idx >= 0)
        cardLay->setStretch(idx, 1);
    }
    layoutBlurLayers();
  } else if (m_mode == Mode::Float) {
    if (m_cardAnim && m_cardAnim->state() == QAbstractAnimation::Running)
      return;
    const QRect r = preferredCardRect();
    m_card->setGeometry(r);
    if (m_content) {
      m_content->setMinimumSize(0, 0);
      m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
      if (auto *lay = m_content->layout()) {
        lay->setSizeConstraint(QLayout::SetNoConstraint);
        lay->activate();
      }
    }
    if (auto *cardLay = qobject_cast<QVBoxLayout *>(m_card->layout())) {
      const int idx = cardLay->indexOf(m_content);
      if (idx >= 0)
        cardLay->setStretch(idx, 1);
    }
  } else {
    const int preferred =
        m_preferredCardWidth > 0 ? m_preferredCardWidth : UiScale::dp(420);
    // Wider overlays stay a centered card sized to the preferred width +
    // content height — never a near-fullscreen sheet.
    const bool sizedCard = preferred >= 700;
    if (sizedCard) {
      const int gap = UiScale::dp(16);
      const int maxW = qMin(int(W * 0.92), qMax(UiScale::dp(320), W - 2 * gap));
      const int minW = qMin(UiScale::dp(640), maxW);
      const int cardW = fitSpan(preferred, minW, maxW);
      const int maxH = qMax(1, qMin(int(H * 0.94), H - 2 * gap));
      const int wantH = m_preferredCardHeightFrac > 0.0
                            ? int(H * m_preferredCardHeightFrac)
                            : maxH;
      const int cardH = fitSpan(wantH, UiScale::dp(320), maxH);
      m_card->setGeometry((W - cardW) / 2, (H - cardH) / 2, cardW, cardH);
      if (m_content) {
        m_content->setMinimumSize(0, 0);
        m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        if (auto *lay = m_content->layout()) {
          lay->setSizeConstraint(QLayout::SetNoConstraint);
          lay->activate();
        }
      }
      if (auto *cardLay = qobject_cast<QVBoxLayout *>(m_card->layout())) {
        const int idx = cardLay->indexOf(m_content);
        if (idx >= 0)
          cardLay->setStretch(idx, 1);
      }
      return;
    }
    // Compact centered card. Measure height *after* giving content a real
    // width — word-wrapped QLabels otherwise report a skyscraper sizeHint
    // (one glyph per line) and overlays look "extrem lang gestreckt".
    const int cardW = fitSpan(preferred, UiScale::dp(320), qMax(1, W - 2 * pad));
    int contentH = UiScale::dp(140);
    if (m_content) {
      m_content->setMaximumWidth(cardW);
      m_content->setMinimumWidth(qMin(cardW, UiScale::dp(280)));
      if (auto *lay = m_content->layout())
        lay->activate();
      m_content->adjustSize();
      const QSize hint = m_content->sizeHint().isValid()
                             ? m_content->sizeHint()
                             : m_content->minimumSizeHint();
      // Prefer layout's heightForWidth when available (dialogs with wrap).
      int measured = hint.height();
      if (m_content->hasHeightForWidth())
        measured = qMax(measured, m_content->heightForWidth(cardW));
      contentH = qMax(UiScale::dp(120), measured + UiScale::dp(8));
    }
    const qreal heightFrac =
        m_preferredCardHeightFrac > 0.0
            ? m_preferredCardHeightFrac
            : (preferred >= UiScale::dp(560) ? 0.92 : 0.72);
    const int maxH = qMax(1, qMin(int(H * heightFrac), H - 2 * pad));
    const int cardH = fitSpan(contentH, UiScale::dp(120), maxH);
    const int x = (W - cardW) / 2;
    const int y = (H - cardH) / 2;
    m_card->setGeometry(x, y, cardW, cardH);
  }
}

void BlopModal::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  layoutContent();
  syncCardMask();
}

void BlopModal::syncCardMask() {
  if (!m_card)
    return;
  const bool soft =
      m_content && m_content->property("blopSoftCardShadow").toBool();
  if (!soft) {
    m_card->clearMask();
    return;
  }
  const int rad = UiScale::dp(12);
  QPainterPath path;
  path.addRoundedRect(QRectF(m_card->rect()), rad, rad);
  m_card->setMask(QRegion(path.toFillPolygon().toPolygon()));
}

void BlopModal::paintEvent(QPaintEvent *event) {
  QWidget::paintEvent(event);
  if (!m_card || !m_content ||
      !m_content->property("blopSoftCardShadow").toBool())
    return;
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(Qt::NoPen);
  const QRect card = m_card->geometry();
  const int rad = UiScale::dp(12);
  // Approximate box-shadow: 0 20px 25px -5px rgba(0,0,0,0.15)
  for (int i = 5; i >= 1; --i) {
    const int spread = i * 5;
    QColor c(0, 0, 0, 6 + (5 - i));
    p.setBrush(c);
    const QRectF blob = QRectF(card).adjusted(-spread + 4, 10, spread - 4, 18);
    p.drawRoundedRect(blob, rad + 4, rad + 4);
  }
}

void BlopModal::startOpenAnim() {
#ifdef Q_OS_ANDROID
  // Child-widget windowOpacity + off-screen BottomSheet slides are unreliable
  // on Android and left only the black scrim visible ("glass pane"). Land on
  // the final on-screen layout immediately.
  setWindowOpacity(1.0);
  layoutContent();
  if (m_card) {
    m_card->show();
    m_card->raise();
  }
  QTimer::singleShot(0, this, [this]() {
    if (m_dismissing || !m_card)
      return;
    layoutContent();
    m_card->raise();
  });
  return;
#else
  setWindowOpacity(0.0);
  m_backdropAnim = new QPropertyAnimation(this, "windowOpacity", this);
  m_backdropAnim->setDuration(kBackdropFadeMs);
  m_backdropAnim->setStartValue(0.0);
  m_backdropAnim->setEndValue(1.0);
  m_backdropAnim->setEasingCurve(BlopMotion::kEaseStandard);
  m_backdropAnim->start();

  if (m_card) {
    const QRect endGeom = m_card->geometry();
    QRect startGeom = endGeom;
    if (m_mode == Mode::BottomSheet) {
      startGeom.translate(0, endGeom.height());
    } else if (m_mode == Mode::SideSheet) {
      startGeom.translate(endGeom.width(), 0);
    } else {
      startGeom.translate(0, UiScale::dp(12));
    }
    m_card->setGeometry(startGeom);
    m_cardAnim = new QPropertyAnimation(m_card, "geometry", this);
    m_cardAnim->setDuration(kCardEnterMs);
    m_cardAnim->setStartValue(startGeom);
    m_cardAnim->setEndValue(endGeom);
    m_cardAnim->setEasingCurve(BlopMotion::kEaseStandard);
    connect(m_cardAnim, &QPropertyAnimation::valueChanged, this,
            [this](const QVariant &) {
              syncCardMask();
              update();
            });
    connect(m_cardAnim, &QPropertyAnimation::finished, this, [this]() {
      auto *anim = qobject_cast<QPropertyAnimation *>(sender());
      if (anim && m_cardAnim == anim)
        m_cardAnim = nullptr;
    });
    m_cardAnim->start();
  }
#endif
}

void BlopModal::dismiss() {
  if (m_dismissing)
    return;
  m_dismissing = true;
  emit aboutToDismiss();
  startDismissAnim();
}

void BlopModal::startDismissAnim() {
#ifdef Q_OS_ANDROID
  emit dismissed();
  close();
  return;
#else
  // windowOpacity only works for top-level windows; BlopModal is a child
  // widget, so we use a QGraphicsOpacityEffect to actually fade the backdrop.
  auto *opacity = new QGraphicsOpacityEffect(this);
  opacity->setOpacity(1.0);
  setGraphicsEffect(opacity);
  auto *fadeOut = new QPropertyAnimation(opacity, "opacity", opacity);
  fadeOut->setDuration(kBackdropFadeOutMs);
  fadeOut->setStartValue(1.0);
  fadeOut->setEndValue(0.0);
  fadeOut->setEasingCurve(QEasingCurve::InCubic);

  if (m_card) {
    if (m_cardAnim) {
      m_cardAnim->disconnect();
      m_cardAnim->stop();
      m_cardAnim = nullptr;
    }
    const QRect startGeom = m_card->geometry();
    QRect endGeom = startGeom;
    if (m_mode == Mode::BottomSheet) {
      endGeom.translate(0, startGeom.height());
    } else if (m_mode == Mode::SideSheet) {
      endGeom.translate(startGeom.width(), 0);
    } else {
      endGeom.translate(0, UiScale::dp(10));
    }
    auto *cardAnim = new QPropertyAnimation(m_card, "geometry", m_card);
    cardAnim->setDuration(kCardExitMs);
    cardAnim->setStartValue(startGeom);
    cardAnim->setEndValue(endGeom);
    cardAnim->setEasingCurve(QEasingCurve::InCubic);
    cardAnim->start();
  }

  QPointer<BlopModal> self(this);
  auto finish = [self]() {
    if (!self || self->isHidden())
      return;
    emit self->dismissed();
    self->close();
  };
  connect(fadeOut, &QPropertyAnimation::finished, this, finish);
  QTimer::singleShot(kBackdropFadeOutMs + 120, this, finish);
  fadeOut->start();
#endif
}

bool BlopModal::eventFilter(QObject *watched, QEvent *event) {
  if (m_parentFilterTarget == watched && event->type() == QEvent::Resize) {
    if (parentWidget())
      setGeometry(parentWidget()->rect());
    layoutContent();
  }
  // Window shortcuts can swallow Escape before this overlay sees it.
  // Catch the key on the host window so the calendar card still closes.
  if (m_parentFilterTarget == watched && event->type() == QEvent::KeyPress) {
    auto *ke = static_cast<QKeyEvent *>(event);
    if ((ke->key() == Qt::Key_Escape || ke->key() == Qt::Key_Back) &&
        isVisible() && !m_dismissing) {
      BlopModal *top = nullptr;
      if (QWidget *host = parentWidget()) {
        const QObjectList kids = host->children();
        for (int i = kids.size() - 1; i >= 0; --i) {
          auto *modal = qobject_cast<BlopModal *>(kids.at(i));
          if (modal && modal->isVisible()) {
            top = modal;
            break;
          }
        }
      }
      if (top != this)
        return false;
      if (!dismissLocked())
        dismiss();
      return true;
    }
  }
  return QWidget::eventFilter(watched, event);
}

bool BlopModal::dismissLocked() const {
  return m_content && m_content->property("blopPreventDismiss").toBool();
}

void BlopModal::dismissFromOutsideTap(const QPoint &pos) {
  if (dismissLocked() || !m_card || m_dismissing)
    return;
  if (!m_card->geometry().contains(pos))
    dismiss();
}

bool BlopModal::event(QEvent *event) {
  if (event->type() == QEvent::TouchBegin && m_card) {
    auto *te = static_cast<QTouchEvent *>(event);
    if (!te->points().isEmpty()) {
      // Unaccepted touches bubble up from the content widgets, so compare in
      // global coordinates — local ones belong to the original target.
      const QPoint global = te->points().first().globalPosition().toPoint();
      const QRect cardGlobal(m_card->mapToGlobal(QPoint(0, 0)), m_card->size());
      if (!cardGlobal.contains(global)) {
        if (!dismissLocked())
          dismiss();
        event->accept();
        return true;
      }
    }
  }
  return QWidget::event(event);
}

void BlopModal::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Back) {
    if (!dismissLocked())
      dismiss();
    return;
  }
  QWidget::keyPressEvent(event);
}

void BlopModal::mousePressEvent(QMouseEvent *event) {
  if (!m_card) {
    QWidget::mousePressEvent(event);
    return;
  }
  const QPoint p = event->pos();
  if (!m_card->geometry().contains(p)) {
    dismissFromOutsideTap(p);
    event->accept();
    return;
  }
  // Drag handle press in BottomSheet mode begins drag-to-dismiss.
  if (!dismissLocked() && m_mode == Mode::BottomSheet && m_dragHandle) {
    const QPoint handlePos = m_dragHandle->mapFrom(this, p);
    if (m_dragHandle->rect().contains(handlePos)) {
      m_dragging = true;
      m_dragStart = p;
      m_dragOffset = 0;
      event->accept();
      return;
    }
  }
  QWidget::mousePressEvent(event);
}

void BlopModal::mouseMoveEvent(QMouseEvent *event) {
  if (m_dragging && m_card) {
    const int dy = event->pos().y() - m_dragStart.y();
    m_dragOffset = qMax(0, dy);
    QRect g = m_card->geometry();
    // Reset to base then translate (avoid drift on repeated moves).
    layoutContent();
    g = m_card->geometry();
    g.translate(0, m_dragOffset);
    m_card->setGeometry(g);
    // Fade backdrop proportional to drag distance.
    const qreal frac = qBound(0.0, m_dragOffset / qreal(m_card->height()), 1.0);
    setWindowOpacity(1.0 - frac * 0.6);
    event->accept();
    return;
  }
  QWidget::mouseMoveEvent(event);
}

void BlopModal::mouseReleaseEvent(QMouseEvent *event) {
  if (m_dragging) {
    m_dragging = false;
    if (!dismissLocked() &&
        m_dragOffset > UiScale::dp(kDragDismissThresholdDp)) {
      dismiss();
    } else {
      // Snap back.
      layoutContent();
      setWindowOpacity(1.0);
    }
    m_dragOffset = 0;
    event->accept();
    return;
  }
  QWidget::mouseReleaseEvent(event);
}

void BlopModal::onParentResized() {
  if (parentWidget())
    setGeometry(parentWidget()->rect());
  layoutContent();
}
