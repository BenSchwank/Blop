#include "blop_inwindow_menu.h"

#include "blop_theme.h"
#include "blopmotionfx.h"
#include "blopstyle.h"
#include "notechrome.h"
#include "uiscale.h"

#include <QApplication>
#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QWidget>

namespace BlopInWindowMenu {

namespace {

/// Der weiche Karten-Schatten — beim Enter/Exit wird er gegen den
/// transienten BlopTransformEffect getauscht und danach identisch
/// wieder installiert.
void installShadow(QWidget *frame) {
  auto *shadow = new QGraphicsDropShadowEffect(frame);
  shadow->setBlurRadius(UiScale::dp(20));
  shadow->setOffset(0, UiScale::dp(8));
  shadow->setColor(BlopTheme::instance().isDark() ? QColor(0, 0, 0, 110)
                                                  : QColor(15, 23, 42, 40));
  frame->setGraphicsEffect(shadow);
}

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
  }

  void setMenuFrame(QWidget *f) { m_frame = f; }
  void setOriginPoint(const QPoint &p) { m_origin = p; m_hasOrigin = true; }
  void setOnDismiss(std::function<void()> cb) { m_onDismiss = std::move(cb); }

  // Scale a rect about a pivot point (used to grow the frame out of the
  // anchor position).
  static QRectF scaledAbout(const QPointF &pivot, const QRectF &r, qreal k) {
    return QRectF(pivot + (r.topLeft() - pivot) * k, r.size() * k);
  }

  void setOpenedAboveAnchor(bool above) { m_openedAbove = above; }

  QPointF framePivot() const {
    const QRectF t = m_frame->geometry();
    if (m_hasOrigin) {
      return QPointF(
          qBound(t.left(), qreal(m_origin.x()), t.right()),
          m_openedAbove ? t.bottom()
                        : qBound(t.top(), qreal(m_origin.y()), t.bottom()));
    }
    return t.topLeft();
  }

  // v3.18.2: backdrop fade-in (kFast) + frame blooms out of the anchor
  // point; Motion-FX-Pass: der Frame behaelt seine Endgeometrie — der Bloom
  // laeuft als Paint-Transform (keine Reflow-/Squeeze-Artefakte).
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
      const QPointF pivot = framePivot();
      // Schatten temporaer gegen Transform-Effekt tauschen (transient —
      // wird nach dem Enter identisch wieder installiert).
      auto *eff = new BlopTransformEffect(m_frame);
      eff->setRole("menu");
      // Pivot liegt in Backdrop-Koordinaten -> in Frame-Koordinaten.
      eff->setPivot(pivot - m_frame->geometry().topLeft());
      eff->setScale(0.86);
      eff->setOpacity(0.0);
      m_frame->setGraphicsEffect(eff);
      QPointer<QWidget> safeFrame(m_frame);
      auto *grow = new QPropertyAnimation(eff, "scale", eff);
      grow->setDuration(BlopMotion::kStandard);
      grow->setStartValue(0.86);
      grow->setEndValue(1.0);
      grow->setEasingCurve(BlopMotion::kEaseStandard);
      auto *fin = new QPropertyAnimation(eff, "opacity", eff);
      fin->setDuration(BlopMotion::kStandard);
      fin->setStartValue(0.0);
      fin->setEndValue(1.0);
      fin->setEasingCurve(BlopMotion::kEaseStandard);
      connect(grow, &QVariantAnimation::finished, eff, [safeFrame]() {
        if (safeFrame)
          installShadow(safeFrame);
      });
      grow->start(QAbstractAnimation::DeleteWhenStopped);
      fin->start(QAbstractAnimation::DeleteWhenStopped);
    }
  }

  void dismissAnimated() {
    if (m_dismissing) {
      return;
    }
    m_dismissing = true;
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    if (m_frame) {
      // Exit als Paint-Transform: 1 -> 0.92 + Fade, InCubic.
      const QPointF pivot = framePivot();
      auto *eff = new BlopTransformEffect(m_frame);
      eff->setRole("menu");
      eff->setPivot(pivot - m_frame->geometry().topLeft());
      m_frame->setGraphicsEffect(eff);
      auto *shrink = new QPropertyAnimation(eff, "scale", eff);
      shrink->setDuration(BlopMotion::kFast);
      shrink->setStartValue(1.0);
      shrink->setEndValue(0.92);
      shrink->setEasingCurve(QEasingCurve::InCubic);
      shrink->start(QAbstractAnimation::DeleteWhenStopped);
      auto *fout = new QPropertyAnimation(eff, "opacity", eff);
      fout->setDuration(BlopMotion::kFast);
      fout->setStartValue(1.0);
      fout->setEndValue(0.0);
      fout->setEasingCurve(QEasingCurve::InCubic);
      fout->start(QAbstractAnimation::DeleteWhenStopped);
    }

    auto *fade = new QVariantAnimation(this);
    fade->setDuration(BlopMotion::kFast);
    fade->setStartValue(m_progress);
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InCubic);
    connect(fade, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_progress = v.toReal();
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

private:
  QPointer<QWidget> m_frame;
  std::function<void()> m_onDismiss;
  QColor m_scrim;
  QPoint m_origin;
  bool m_hasOrigin{false};
  bool m_openedAbove{false};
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
          BlopOverlay::Context ctx) {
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
  if (!qobject_cast<QGraphicsDropShadowEffect *>(frame->graphicsEffect()))
    installShadow(frame);

  auto *vlay = new QVBoxLayout(frame);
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
  const int itemH = UiScale::dp(34);
  const int glyphPx = UiScale::dp(16);
  int filledRows = 0;

  for (const Item &it : items) {
    if (it.separator) {
      auto *sep = new QFrame(frame);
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
      auto *hdr = new QLabel(it.label.toUpper(), frame);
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

    auto *btn = new QPushButton(it.label, frame);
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

  // Use the natural sizeHint -- Windows QMenu sizes itself tightly to the
  // longest item, no artificial minimum. The window-rect cap remains so the
  // menu can't bleed outside the parent on small screens.
  frame->adjustSize();
  int targetW = frame->sizeHint().width();
  const int margin = UiScale::dp(12);
  targetW = qMin(targetW, win->width() - 2 * margin);
  int targetH = qMin(totalContentHeight, win->height() - 2 * margin);

  // Anchor: open below-right of anchorGlobal, clamp to window rect.
  QPoint local = win->mapFromGlobal(anchorGlobal);
  backdrop->setOriginPoint(local);
  int x = local.x();
  int y = local.y();
  if (x + targetW > win->width() - margin) {
    x = win->width() - targetW - margin;
  }
  if (x < margin) x = margin;
  bool openedAbove = false;
  if (y + targetH > win->height() - margin) {
    // Flip above the anchor if it'd overflow the bottom.
    y = local.y() - targetH;
    openedAbove = true;
  }
  if (y < margin) y = margin;
  backdrop->setOpenedAboveAnchor(openedAbove);

  frame->setGeometry(x, y, targetW, targetH);

  backdrop->show();
  backdrop->raise();
  frame->raise();
  backdrop->startEnterAnim();
}

} // namespace BlopInWindowMenu
