#include "blop_inwindow_menu.h"

#include "blop_theme.h"
#include "blopstyle.h"
#include "notechrome.h"
#include "uiscale.h"

#include <QApplication>
#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSizePolicy>
#include <QResizeEvent>
#include <QScrollArea>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QWidget>

namespace BlopInWindowMenu {

namespace {

class Backdrop : public QWidget {
public:
  explicit Backdrop(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName(QStringLiteral("BlopInWindowMenuBackdrop"));
    // v3.17.0: theme-aware scrim, ~25% feel. v3.18.2: painted manually so
    // the enter/exit fade can animate the alpha without stylesheet churn.
    QColor scrim = BlopTheme::scrimColor();
    scrim.setAlpha(qMin(scrim.alpha(), 64)); // ~25%
    m_scrim = scrim;
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
  }

  void setMenuFrame(QWidget *f) { m_frame = f; }
  void setOriginPoint(const QPoint &p) { m_origin = p; m_hasOrigin = true; }
  void setOnDismiss(std::function<void()> cb) { m_onDismiss = std::move(cb); }

  // Scale a rect about a pivot point (used to grow the frame out of the
  // anchor position).
  static QRectF scaledAbout(const QPointF &pivot, const QRectF &r, qreal k) {
    return QRectF(pivot + (r.topLeft() - pivot) * k, r.size() * k);
  }

  QPointF framePivot() const {
    const QRectF t = m_frame->geometry();
    if (m_hasOrigin) {
      return QPointF(qBound(t.left(), qreal(m_origin.x()), t.right()),
                     qBound(t.top(), qreal(m_origin.y()), t.bottom()));
    }
    return t.topLeft();
  }

  // v3.18.2: backdrop fade-in (kFast) + frame blooms out of the anchor point
  // (kStandard), exit mirrored -- same vocabulary as BlopModal.
  void startEnterAnim() {
    auto *fade = new QVariantAnimation(this);
    fade->setDuration(BlopMotion::kFast);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(BlopMotion::kEaseStandard);
    connect(fade, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_progress = v.toReal();
              update();
            });
    fade->start(QAbstractAnimation::DeleteWhenStopped);

    if (m_frame) {
      const QRectF target = m_frame->geometry();
      const QPointF pivot = framePivot();
      const QRectF start = scaledAbout(pivot, target, 0.62);
      m_frame->setGeometry(start.toRect());
      auto *grow = new QPropertyAnimation(m_frame, "geometry", this);
      grow->setDuration(BlopMotion::kStandard);
      grow->setStartValue(start);
      grow->setEndValue(target);
      grow->setEasingCurve(BlopMotion::kEaseStandard);
      grow->start(QAbstractAnimation::DeleteWhenStopped);
    }
  }

  void dismissAnimated() {
    if (m_dismissing) {
      return;
    }
    m_dismissing = true;
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    if (m_frame) {
      const QRectF target = scaledAbout(framePivot(), m_frame->geometry(), 0.8);
      auto *shrink = new QPropertyAnimation(m_frame, "geometry", this);
      shrink->setDuration(BlopMotion::kFast);
      shrink->setStartValue(m_frame->geometry());
      shrink->setEndValue(target);
      shrink->setEasingCurve(QEasingCurve::InCubic);
      shrink->start(QAbstractAnimation::DeleteWhenStopped);
    }

    auto *fade = new QVariantAnimation(this);
    fade->setDuration(BlopMotion::kFast);
    fade->setStartValue(m_progress);
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InCubic);
    connect(fade, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_progress = v.toReal();
              if (m_frame) {
                // Frame is an opaque child; hide it near the end of the
                // fade so the exit reads as one motion.
                m_frame->setVisible(m_progress > 0.25);
              }
              update();
            });
    connect(fade, &QVariantAnimation::finished, this, [this]() { close(); });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    QColor c = m_scrim;
    c.setAlphaF(c.alphaF() * m_progress);
    p.fillRect(rect(), c);
  }

  void mousePressEvent(QMouseEvent *event) override {
    if (m_frame && m_frame->geometry().contains(event->pos())) {
      // Click inside the frame: let the frame's child widgets handle it.
      event->ignore();
      return;
    }
    if (m_onDismiss) {
      auto cb = m_onDismiss;
      m_onDismiss = {};
      cb();
    }
    dismissAnimated();
  }

  void keyPressEvent(QKeyEvent *event) override {
    if (event->key() == Qt::Key_Escape) {
      dismissAnimated();
      event->accept();
      return;
    }
    QWidget::keyPressEvent(event);
  }

private:
  QPointer<QWidget> m_frame;
  std::function<void()> m_onDismiss;
  QColor m_scrim;
  QPoint m_origin;
  bool m_hasOrigin{false};
  qreal m_progress{0.0};
  bool m_dismissing{false};
};

QString itemStyle(bool destructive, BlopOverlay::Context ctx) {
  // Items: transparent, 13px, abgerundeter 8dp-Hover — destruktiv rot.
  const QString fg = destructive ? BlopOverlay::css(BlopOverlay::destructive())
                                 : BlopOverlay::css(BlopOverlay::textPrimary());
  const QColor hover =
      destructive ? QColor(BlopOverlay::destructive().red(),
                           BlopOverlay::destructive().green(),
                           BlopOverlay::destructive().blue(), 30)
                  : BlopOverlay::hoverFill();
  const QColor press =
      destructive ? QColor(BlopOverlay::destructive().red(),
                           BlopOverlay::destructive().green(),
                           BlopOverlay::destructive().blue(), 60)
                  : BlopOverlay::pressFill();
  Q_UNUSED(ctx);
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent; color: %1; border: none;"
             "  text-align: left; padding: 0 %2px;"
             "  font-size: 13px; font-weight: 500; border-radius: %3px;"
             "}"
             "QPushButton:hover { background: %4; }"
             "QPushButton:pressed { background: %5; }"
             "QPushButton:focus { outline: none; }")
      .arg(fg, QString::number(UiScale::dp(12)),
           QString::number(UiScale::dp(8)), BlopOverlay::css(hover),
           BlopOverlay::css(press));
}

} // namespace

void show(QWidget *anchor, const QPoint &anchorGlobal, const QList<Item> &items,
          BlopOverlay::Context ctx, const QRect &avoidGlobal) {
  if (!anchor || items.isEmpty()) {
    return;
  }
  QWidget *win = anchor->window();
  if (!win) {
    return;
  }

  auto *backdrop = new Backdrop(win);
  backdrop->setGeometry(win->rect());

  auto *frame = new QFrame(backdrop);
  frame->setObjectName(QStringLiteral("BlopInWindowMenuFrame"));
  frame->setAttribute(Qt::WA_StyledBackground, true);
  frame->setStyleSheet(BlopOverlay::cardQss(
      QStringLiteral("#BlopInWindowMenuFrame"),
      BlopOverlay::kMenuRadiusDp));
  if (!qobject_cast<QGraphicsDropShadowEffect *>(frame->graphicsEffect())) {
    auto *shadow = new QGraphicsDropShadowEffect(frame);
    shadow->setBlurRadius(UiScale::dp(20));
    shadow->setOffset(0, UiScale::dp(8));
    shadow->setColor(BlopTheme::instance().isDark() ? QColor(0, 0, 0, 110)
                                                    : QColor(15, 23, 42, 40));
    frame->setGraphicsEffect(shadow);
  }

  auto *frameLay = new QVBoxLayout(frame);
  frameLay->setContentsMargins(0, 0, 0, 0);
  frameLay->setSpacing(0);

  auto *body = new QWidget(frame);
  body->setObjectName(QStringLiteral("BlopInWindowMenuBody"));
  auto *vlay = new QVBoxLayout(body);
  vlay->setContentsMargins(UiScale::dp(6), UiScale::dp(6), UiScale::dp(6),
                           UiScale::dp(6));
  vlay->setSpacing(UiScale::dp(2));

  QPointer<Backdrop> safeBackdrop(backdrop);

  auto closeBackdrop = [safeBackdrop]() {
    if (safeBackdrop) {
      safeBackdrop->dismissAnimated();
    }
  };
  backdrop->setMenuFrame(frame);
  backdrop->setOnDismiss(closeBackdrop);

  int totalContentHeight = vlay->contentsMargins().top() +
                           vlay->contentsMargins().bottom();
  const int separatorH = UiScale::dp(1) + UiScale::dp(12); // 1px + 6px oben/unten
  const int itemH = UiScale::dp(BlopStyle::touchTargetMinDp());
  const int glyphPx = UiScale::dp(16);
  int filledRows = 0;

  for (const Item &it : items) {
    if (it.separator) {
      auto *sep = new QFrame(body);
      sep->setFrameShape(QFrame::HLine);
      sep->setStyleSheet(
          QStringLiteral("QFrame { background: %1; border: none;"
                         "  max-height: 1px; margin: %2px %3px; }")
              .arg(BlopOverlay::css(BlopOverlay::borderColor()),
                   QString::number(UiScale::dp(6)),
                   QString::number(UiScale::dp(10))));
      vlay->addWidget(sep);
      totalContentHeight += separatorH;
      continue;
    }

    if (it.header) {
      auto *hdr = new QLabel(it.label.toUpper(), body);
      hdr->setAttribute(Qt::WA_TransparentForMouseEvents, true);
      hdr->setStyleSheet(BlopOverlay::sectionLabelQss() +
                         QStringLiteral("QLabel { padding: %1px %2px %3px; }")
                             .arg(QString::number(UiScale::dp(6)),
                                  QString::number(UiScale::dp(12)),
                                  QString::number(UiScale::dp(4))));
      vlay->addWidget(hdr);
      totalContentHeight += UiScale::dp(22) + vlay->spacing();
      ++filledRows;
      continue;
    }

    auto *btn = new QPushButton(it.label, body);
    // Glyph (Lucide, 16dp) vor QIcon-Field — beides funktioniert.
    QIcon ic;
    if (!it.glyph.isEmpty()) {
      ic = BlopOverlay::glyphIcon(
          it.glyph,
          it.destructive ? BlopOverlay::destructive()
                         : BlopOverlay::textSecondary(),
          glyphPx);
    }
    if (ic.isNull() && !it.icon.isNull())
      ic = it.icon;
    if (!ic.isNull()) {
      btn->setIcon(ic);
      btn->setIconSize(QSize(glyphPx, glyphPx));
    }
    // Rechter Indikator: Akzent-Check bei checked, sonst muted
    // chevron-right bei submenu-Eintraegen (oeffnet Folgemenue).
    QIcon rightIc;
    if (it.checkable && it.checked)
      rightIc = BlopOverlay::glyphIcon(
          QStringLiteral("check"), BlopOverlay::accent(ctx), glyphPx);
    else if (it.submenu)
      rightIc = BlopOverlay::glyphIcon(
          QStringLiteral("chevron_right"), BlopOverlay::textMuted(), glyphPx);
    if (!rightIc.isNull()) {
      auto *mark = new QLabel(btn);
      mark->setPixmap(rightIc.pixmap(QSize(glyphPx, glyphPx)));
      mark->setFixedSize(glyphPx, glyphPx);
      mark->setAttribute(Qt::WA_TransparentForMouseEvents, true);
      auto *l = new QHBoxLayout(btn);
      l->setContentsMargins(0, 0, UiScale::dp(10), 0);
      l->addStretch();
      l->addWidget(mark);
    }
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(itemH);
    btn->setMaximumHeight(itemH);
    btn->setStyleSheet(itemStyle(it.destructive, ctx));
    btn->ensurePolished();
    const int iconRoom = ic.isNull() ? 0 : glyphPx + UiScale::dp(8);
    const int markRoom = rightIc.isNull() ? 0 : glyphPx + UiScale::dp(8);
    btn->setMinimumWidth(btn->fontMetrics().horizontalAdvance(it.label) +
                         iconRoom + markRoom + UiScale::dp(28));
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    btn->setFocusPolicy(Qt::NoFocus);

    auto handler = it.handler;
    QObject::connect(btn, &QPushButton::clicked, frame,
                     [safeBackdrop, handler]() {
                       // Close menu first so the handler runs without the
                       // backdrop covering anything it might open.
                       if (safeBackdrop) {
                         safeBackdrop->dismissAnimated();
                       }
                       if (handler) {
                         // Defer so we return to the event loop before doing
                         // any heavy work that may itself want to show UI.
                         QTimer::singleShot(0, [handler]() { handler(); });
                       }
                     });
    vlay->addWidget(btn);
    totalContentHeight += itemH + vlay->spacing();
    ++filledRows;
  }

  if (filledRows == 0) {
    backdrop->close();
    return;
  }

  // Keep long command lists (slash menu) from covering the sheet. Items stay
  // 40dp; anything past about eight rows scrolls inside the card.
  body->setMinimumWidth(0);
  body->adjustSize();
  const int margin = UiScale::dp(12);
  // Short command lists stay fully visible. The cap only protects very long
  // menus from running past the sheet.
  const int menuCap = qMin(win->height() - 2 * margin, UiScale::dp(520));
  int targetW = qMax(body->sizeHint().width(), body->minimumSizeHint().width());
  for (QPushButton *btn : body->findChildren<QPushButton *>())
    targetW = qMax(targetW, btn->minimumWidth() + UiScale::dp(12));
  targetW = qMin(targetW, win->width() - 2 * margin);
  body->setMinimumWidth(targetW);
  int targetH = totalContentHeight;
  if (totalContentHeight > menuCap) {
    auto *scroll = new QScrollArea(frame);
    scroll->setObjectName(QStringLiteral("BlopInWindowMenuScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setStyleSheet(QStringLiteral(
        "QScrollArea#BlopInWindowMenuScroll { background: transparent; border: none; }"
        "QScrollArea#BlopInWindowMenuScroll > QWidget > QWidget { background: transparent; }"
        "QScrollBar:vertical {"
        "  background: transparent; width: 8px; margin: 6px 2px 6px 0; border: none;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: rgba(255,255,255,0.28); border-radius: 4px; min-height: 28px;"
        "}"
        "QScrollBar::handle:vertical:hover { background: rgba(255,255,255,0.42); }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "  height: 0; border: none; background: none;"
        "}"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
        "  background: transparent;"
        "}"));
    body->setParent(scroll);
    scroll->setWidget(body);
    frameLay->addWidget(scroll);
    targetW += UiScale::dp(10);
    targetH = menuCap;
  } else {
    frameLay->addWidget(body);
  }

  // Anchor: open below-right of anchorGlobal, clamp to window rect.
  QPoint local = win->mapFromGlobal(anchorGlobal);
  backdrop->setOriginPoint(local);
  int x = local.x();
  int y = local.y();
  if (x + targetW > win->width() - margin) {
    x = win->width() - targetW - margin;
  }
  if (x < margin) x = margin;
  const QRect avoidLocal =
      avoidGlobal.isValid()
          ? QRect(win->mapFromGlobal(avoidGlobal.topLeft()), avoidGlobal.size())
          : QRect();
  auto overlapsAvoid = [&](int top) {
    if (!avoidLocal.isValid())
      return false;
    return QRect(x, top, targetW, targetH).intersects(avoidLocal.adjusted(-2, -2, 2, 2));
  };
  const int gap = UiScale::dp(8);
  if (avoidLocal.isValid() && y < avoidLocal.bottom() + gap)
    y = avoidLocal.bottom() + gap;
  if (y + targetH > win->height() - margin || overlapsAvoid(y)) {
    // Keep the line being edited visible: sit fully above it when the
    // menu would cover that line or run off the bottom.
    const int above = avoidLocal.isValid() ? avoidLocal.top() - targetH - gap
                                           : local.y() - targetH;
    y = above;
  }
  if (y < margin) y = margin;
  if (overlapsAvoid(y) && avoidLocal.isValid()) {
    const int below = avoidLocal.bottom() + gap;
    if (below + targetH <= win->height() - margin)
      y = below;
    else
      y = qMax(margin, win->height() - margin - targetH);
  }

  frame->setGeometry(x, y, targetW, targetH);

  backdrop->show();
  backdrop->raise();
  frame->raise();
  backdrop->setFocus(Qt::OtherFocusReason);
  backdrop->startEnterAnim();
}

} // namespace BlopInWindowMenu
