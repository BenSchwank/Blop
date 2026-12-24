#include "blopmotionfx.h"

#include "blop_theme.h"
#include "blopoverlaystyle.h"
#include "blopstyle.h"
#include "uiscale.h"

#include <QtMath>

#include <QAbstractButton>
#include <QApplication>
#include <QDateTime>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QEvent>
#include <QGraphicsEffect>
#include <QHash>
#include <QHoverEvent>
#include <QImage>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QVector>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVariantAnimation>

namespace {

constexpr int kHoldMs = 850;

QEasingCurve outCubic() { return QEasingCurve(BlopMotion::kEaseStandard); }
QEasingCurve outBack() { return QEasingCurve(BlopMotion::kEaseOvershoot); }

QColor mix(const QColor &a, const QColor &b, qreal t) {
  return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                          a.greenF() + (b.greenF() - a.greenF()) * t,
                          a.blueF() + (b.blueF() - a.blueF()) * t,
                          a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QVariantAnimation *makeAnim(QObject *parent, int ms, qreal from, qreal to,
                            const QEasingCurve &ease,
                            std::function<void(qreal)> onValue,
                            std::function<void()> onDone = {}) {
  auto *a = new QVariantAnimation(parent);
  a->setDuration(BlopMotion::duration(ms));
  a->setStartValue(from);
  a->setEndValue(to);
  a->setEasingCurve(ease);
  QObject::connect(a, &QVariantAnimation::valueChanged, parent,
                   [onValue](const QVariant &v) { onValue(v.toReal()); });
  if (onDone)
    QObject::connect(a, &QVariantAnimation::finished, parent,
                     [onDone]() { onDone(); });
  a->start(QAbstractAnimation::DeleteWhenStopped);
  return a;
}

} // namespace

// ---------------------------------------------------------------------------
// BlopTransformEffect
// ---------------------------------------------------------------------------

BlopTransformEffect::BlopTransformEffect(QObject *parent)
    : QGraphicsEffect(parent) {}

void BlopTransformEffect::setScale(qreal s) {
  if (m_scale == s)
    return;
  m_scale = s;
  update();
}
void BlopTransformEffect::setOpacity(qreal o) {
  if (m_opacity == o)
    return;
  m_opacity = o;
  update();
}
void BlopTransformEffect::setRotation(qreal r) {
  if (m_rotation == r)
    return;
  m_rotation = r;
  update();
}
void BlopTransformEffect::setTranslate(const QPointF &t) {
  if (m_translate == t)
    return;
  m_translate = t;
  update();
}

QRectF BlopTransformEffect::boundingRectFor(const QRectF &r) const {
  const qreal pad =
      qMax<qreal>(4.0, qAbs(m_translate.x()) + qAbs(m_translate.y())) +
      (qAbs(m_rotation) > 0.01 ? qMax(r.width(), r.height()) * 0.25 : 0);
  return r.translated(m_translate).adjusted(-pad, -pad, pad, pad);
}

void BlopTransformEffect::draw(QPainter *painter) {
  QPoint off;
  QPixmap pm =
      sourcePixmap(Qt::LogicalCoordinates, &off,
                   QGraphicsEffect::PadToEffectiveBoundingRect);
  if (pm.isNull())
    return;
  const QPointF pivot =
      m_hasPivot ? m_pivot
                 : sourceBoundingRect(Qt::LogicalCoordinates).center();
  painter->save();
  painter->setOpacity(m_opacity);
  painter->translate(m_translate);
  painter->translate(pivot);
  painter->rotate(m_rotation);
  painter->scale(m_scale, m_scale);
  painter->translate(-pivot);
  painter->drawPixmap(off, pm);
  painter->restore();
}

// ---------------------------------------------------------------------------
// 1a) BlopToggleSwitch
// ---------------------------------------------------------------------------

BlopToggleSwitch::BlopToggleSwitch(QWidget *parent) : QPushButton(parent) {
  setCheckable(true);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  setAccessibleName(isChecked() ? QStringLiteral("An")
                                : QStringLiteral("Aus"));
  m_t = isChecked() ? 1.0 : 0.0;
  setProperty("blopNoSquash", true);
  connect(this, &QPushButton::toggled, this, [this](bool on) {
    setAccessibleName(on ? QStringLiteral("An") : QStringLiteral("Aus"));
    if (m_anim)
      m_anim->stop();
    const int ms = BlopMotion::duration(260);
    if (ms <= 0) {
      m_t = on ? 1.0 : 0.0;
      update();
      return;
    }
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(ms);
    m_anim->setStartValue(m_t);
    m_anim->setEndValue(on ? 1.0 : 0.0);
    m_anim->setEasingCurve(outCubic());
    connect(m_anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_t = v.toReal();
              update();
            });
    connect(m_anim, &QVariantAnimation::finished, this,
            [this]() { m_anim = nullptr; });
    m_anim->start(QAbstractAnimation::DeleteWhenStopped);
  });
}

QSize BlopToggleSwitch::sizeHint() const {
  // Trefferhoehe folgt dem gemeinsamen 40-dp-Ziel; die Spur bleibt 40x22.
  return QSize(UiScale::dp(40), UiScale::dp(BlopStyle::touchTargetMinDp()));
}

QSize BlopToggleSwitch::minimumSizeHint() const { return sizeHint(); }

void BlopToggleSwitch::setProgressForTest(qreal t) {
  if (m_anim)
    m_anim->stop();
  m_t = qBound(0.0, t, 1.0);
  update();
}

void BlopToggleSwitch::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);

  const qreal tw = UiScale::dp(40), th = UiScale::dp(22);
  const QRectF track((width() - tw) / 2.0, (height() - th) / 2.0, tw, th);
  const qreal inset = UiScale::dp(2);
  const qreal base = th - 2 * inset; // Knob-Durchmesser 18dp

  // Im Notiz-Chrome (Seite & Notiz) gilt der Editor-Akzent, nicht Blop-Lila.
  const QColor accentC =
      property("blopEditorAccent").toBool()
          ? BlopOverlay::accent(BlopOverlay::Context::Editor)
          : BlopOverlay::accent();
  // Aus-Zustand: im Notiz-Sheet liegt der Switch auf einer Zeile in
  // inputBg — dort braucht die Spur einen eigenen, sichtbaren Grauton.
  const QColor offC = property("blopEditorAccent").toBool()
                          ? QColor(128, 134, 150, 120)
                          : BlopOverlay::inputBg();
  QColor trackC = mix(offC, accentC, m_t);
  if (underMouse() && isEnabled()) {
    trackC = trackC.lighter(BlopTheme::instance().isDark() ? 115 : 106);
  }
  p.setPen(Qt::NoPen);
  p.setBrush(trackC);
  p.drawRoundedRect(track, th / 2.0, th / 2.0);

  // Squash/Stretch: Breite +45%, Hoehe -12% an sin(pi*t).
  const qreal squash = qSin(M_PI * m_t);
  const qreal kw = base * (1.0 + 0.45 * squash);
  const qreal kh = base * (1.0 - 0.12 * squash);
  const qreal x0 = track.left() + inset + base / 2.0;
  const qreal x1 = track.right() - inset - base / 2.0;
  const qreal cx = x0 + (x1 - x0) * m_t;
  const qreal cy = track.center().y();
  const QRectF knob(cx - kw / 2.0, cy - kh / 2.0, kw, kh);

  p.setBrush(QColor(Qt::white));
  if (BlopTheme::instance().isLight()) {
    p.setPen(QPen(QColor(0, 0, 0, 26), 1));
  }
  p.drawEllipse(knob);
  p.setPen(Qt::NoPen);

  if (hasFocus()) {
    QPen ring(BlopOverlay::accent());
    ring.setWidthF(UiScale::dp(2));
    p.setPen(ring);
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(track.adjusted(-UiScale::dp(2), -UiScale::dp(2),
                                     UiScale::dp(2), UiScale::dp(2)),
                      (th + 4) / 2.0, (th + 4) / 2.0);
  }
}

// ---------------------------------------------------------------------------
// 2) BlopHoldButton
// ---------------------------------------------------------------------------


BlopHoldButton::BlopHoldButton(const QString &text, QWidget *parent)
    : QPushButton(text, parent) {
  m_origText = text;
}

void BlopHoldButton::setProgressForTest(qreal t) {
  m_progress = qBound(0.0, t, 1.0);
  update();
}

void BlopHoldButton::confirmNow() {
  m_done = true;
  cancelHold(false);
  emit confirmed();
}

void BlopHoldButton::startHold() {
  if (m_done || !isEnabled())
    return;
  m_holding = true;
  m_hintText = false;
  if (!m_elapsed) {
    m_elapsed = new QElapsedTimer();
    m_tick = new QTimer(this);
    m_tick->setInterval(30);
    connect(m_tick, &QTimer::timeout, this, [this]() {
      if (!m_holding || !m_elapsed) {
        if (m_tick)
          m_tick->stop();
        return;
      }
      m_progress = qMin<qreal>(1.0, m_elapsed->elapsed() / qreal(kHoldMs));
      if (m_progress >= 1.0) {
        completeHold();
      } else {
        update();
      }
    });
  }
  m_elapsed->start();
  m_tick->start();
}

void BlopHoldButton::cancelHold(bool animate) {
  if (m_tick)
    m_tick->stop();
  const bool wasHolding = m_holding;
  m_holding = false;
  if (!wasHolding)
    return;
  if (animate && m_progress > 0.0 && !m_done) {
    // Fill springt zurueck + kurzer Shake + Hinweis-Text.
    const qreal p0 = m_progress;
    if (m_releaseAnim)
      m_releaseAnim->stop();
    m_releaseAnim = makeAnim(
        this, 200, 0.0, 1.0, QEasingCurve(QEasingCurve::InOutSine),
        [this, p0](qreal t) {
          m_progress = p0 * (1.0 - t);
          // 3 Zyklen, 4dp Amplitude, abklingend.
          m_shakeX = UiScale::dp(4) * qSin(t * 3.0 * 2.0 * M_PI) * (1.0 - t);
          update();
        },
        [this]() {
          m_progress = 0.0;
          m_shakeX = 0.0;
          m_releaseAnim = nullptr;
          update();
        });
    // Kurz "Gedrückt halten" anzeigen.
    m_hintText = true;
    update();
    QTimer::singleShot(1200, this, [this]() {
      m_hintText = false;
      update();
    });
  } else {
    m_progress = 0.0;
    m_shakeX = 0.0;
    update();
  }
}

void BlopHoldButton::completeHold() {
  m_done = true;
  m_holding = false;
  if (m_tick)
    m_tick->stop();
  m_progress = 0.0;
  m_shakeX = 0.0;
  update();
  emit confirmed();
}

void BlopHoldButton::paintEvent(QPaintEvent *event) {
  QPushButton::paintEvent(event);
  const bool showFill = m_progress > 0.0;
  const bool showHint = m_hintText;
  if (!showFill && !showHint && m_shakeX == 0.0)
    return;
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal rad = UiScale::dp(BlopOverlay::kButtonRadiusDp);
  if (showFill) {
    QPainterPath clip;
    clip.addRoundedRect(rect().adjusted(1, 1, -1, -1), rad, rad);
    p.setClipPath(clip);
    QColor fill = BlopOverlay::destructive().darker(135);
    p.fillRect(QRectF(rect().left(), rect().top(),
                      rect().width() * m_progress, rect().height()),
               fill);
    p.setClipping(false);
  }
  // Shake: Text-Offset nur gemalt (keine Geometrie).
  if (showFill || showHint || m_shakeX != 0.0) {
    const QString label =
        showHint ? QStringLiteral("Gedrückt halten") : m_origText;
    p.setPen(QColor(Qt::white));
    p.drawText(rect().translated(int(m_shakeX), 0),
               Qt::AlignCenter, label);
  }
}

void BlopHoldButton::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && !m_done) {
    startHold();
  }
  QPushButton::mousePressEvent(event);
}

void BlopHoldButton::mouseReleaseEvent(QMouseEvent *event) {
  QPushButton::mouseReleaseEvent(event);
  if (event->button() == Qt::LeftButton)
    cancelHold(true);
}

void BlopHoldButton::keyPressEvent(QKeyEvent *event) {
  if (!event->isAutoRepeat() &&
      (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return ||
       event->key() == Qt::Key_Enter)) {
    startHold();
  }
  QPushButton::keyPressEvent(event);
}

void BlopHoldButton::keyReleaseEvent(QKeyEvent *event) {
  if (!event->isAutoRepeat() &&
      (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return ||
       event->key() == Qt::Key_Enter)) {
    cancelHold(true);
  }
  QPushButton::keyReleaseEvent(event);
}

void BlopHoldButton::hideEvent(QHideEvent *event) {
  cancelHold(false);
  QPushButton::hideEvent(event);
}

// ---------------------------------------------------------------------------
// 4) BlopSegmentGlide
// ---------------------------------------------------------------------------

namespace {
class GlideIndicator : public QWidget {
public:
  GlideIndicator(QWidget *parent, std::function<QColor()> fill, int radiusPx)
      : QWidget(parent), m_fill(std::move(fill)), m_radius(radiusPx) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(m_fill ? m_fill() : QColor(128, 128, 128, 40));
    p.drawRoundedRect(rect(), m_radius, m_radius);
  }
  std::function<QColor()> m_fill;
  int m_radius;
};
} // namespace

BlopSegmentGlide::BlopSegmentGlide(QWidget *track,
                                   std::function<QColor()> fill, int radiusPx)
    : QObject(track),
      m_track(track),
      m_fill(std::move(fill)),
      m_radiusPx(radiusPx) {
  m_indicator = new GlideIndicator(track, m_fill, m_radiusPx);
  m_indicator->lower();
  m_indicator->hide();
  track->installEventFilter(this);
  discover();
  // Fill folgt dem Theme (Callback wird pro Paint neu gelesen; Repolish der
  // Buttons macht der globale Theme-Refresh).
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, m_indicator,
          [this]() {
            if (m_indicator)
              m_indicator->update();
          });
}

void BlopSegmentGlide::attach(QWidget *track, std::function<QColor()> fill,
                              int radiusPx) {
  if (!track)
    return;
  new BlopSegmentGlide(track, std::move(fill), radiusPx);
}

bool BlopSegmentGlide::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_track) {
    switch (event->type()) {
    case QEvent::ChildAdded:
    case QEvent::LayoutRequest:
      discover();
      break;
    case QEvent::Resize:
    case QEvent::Show:
      // Ohne Animation snappen — Track hat neue Geometrie.
      for (QAbstractButton *b : m_track->findChildren<QAbstractButton *>(
               QString(), Qt::FindDirectChildrenOnly)) {
        if (b->isCheckable() && b->isChecked()) {
          snapTo(b->geometry());
          break;
        }
      }
      break;
    default:
      break;
    }
  }
  return QObject::eventFilter(watched, event);
}

void BlopSegmentGlide::discover() {
  for (QAbstractButton *b : m_track->findChildren<QAbstractButton *>(
           QString(), Qt::FindDirectChildrenOnly)) {
    if (!b->isCheckable())
      continue;
    if (b->property("blopGlideBound").toBool())
      continue;
    b->setProperty("blopGlideBound", true);
    b->setProperty("blopGlide", true);
    b->style()->unpolish(b);
    b->style()->polish(b);
    connect(b, &QAbstractButton::toggled, this, [this, b](bool on) {
      if (on && b->parentWidget() == m_track)
        animateTo(b->geometry());
    });
    if (b->isChecked())
      snapTo(b->geometry());
  }
}

void BlopSegmentGlide::snapTo(const QRect &target) {
  if (m_anim)
    m_anim->stop();
  m_anim = nullptr;
  m_from = m_to = target;
  m_indicator->setGeometry(target);
  m_indicator->setVisible(target.isValid());
}

void BlopSegmentGlide::animateTo(const QRect &target) {
  if (target == m_to && m_indicator->isVisible())
    return;
  if (BlopMotion::reduceMotion() || !m_indicator->isVisible() ||
      !m_to.isValid()) {
    snapTo(target);
    return;
  }
  m_from = m_to;
  m_to = target;
  if (m_anim)
    m_anim->stop();
  m_anim = nullptr;
  // Leading edge 200ms OutCubic, trailing 280ms -> Pill streckt sich
  // in Bewegungsrichtung und setzt sich dann.
  const bool movingRight = target.x() >= m_from.x();
  m_anim = makeAnim(
      this, 280, 0.0, 1.0, QEasingCurve(QEasingCurve::Linear),
      [this, movingRight](qreal t) {
        const qreal lead =
            outCubic().valueForProgress(qMin<qreal>(1.0, t / (200.0 / 280.0)));
        const qreal trail = outCubic().valueForProgress(t);
        QRectF r = m_to;
        QRectF f = m_from;
        qreal left, right;
        if (movingRight) {
          right = f.right() + (r.right() - f.right()) * lead;
          left = f.left() + (r.left() - f.left()) * trail;
        } else {
          left = f.left() + (r.left() - f.left()) * lead;
          right = f.right() + (r.right() - f.right()) * trail;
        }
        const qreal top = f.top() + (r.top() - f.top()) * lead;
        const qreal bottom = f.bottom() + (r.bottom() - f.bottom()) * trail;
        m_indicator->setGeometry(
            QRectF(QPointF(left, top), QPointF(right, bottom))
                .normalized()
                .toRect());
      },
      [this]() {
        m_indicator->setGeometry(m_to);
        m_anim = nullptr;
      });
  m_indicator->show();
  m_indicator->lower();
  m_indicator->update();
}

void BlopSegmentGlide::setProgressForTest(qreal t) {
  if (!m_anim) {
    // Mid-State simulieren: Indikator zwischen from/to zeigen.
    if (!m_to.isValid())
      return;
    const QRectF f = m_from, r = m_to;
    m_indicator->setGeometry(
        QRectF(f.left() + (r.left() - f.left()) * t,
               f.top() + (r.top() - f.top()) * t,
               f.width() + (r.width() - f.width()) * t * 1.4,
               f.height() + (r.height() - f.height()) * t)
            .toRect());
    m_indicator->show();
    return;
  }
  m_anim->setCurrentTime(int(m_anim->duration() * qBound(0.0, t, 1.0)));
}

// ---------------------------------------------------------------------------
// 5) BlopSkeleton + handoff
// ---------------------------------------------------------------------------

BlopSkeleton::BlopSkeleton(QWidget *parent) : QWidget(parent) {
  setAttribute(Qt::WA_TransparentForMouseEvents, true);
  m_timer = new QTimer(this);
  m_timer->setInterval(33);
  connect(m_timer, &QTimer::timeout, this, [this]() {
    m_phase += 33.0 / 1400.0;
    if (m_phase >= 1.0)
      m_phase -= 1.0;
    update();
  });
}

QSize BlopSkeleton::sizeHint() const {
  return QSize(UiScale::dp(200), UiScale::dp(120));
}

void BlopSkeleton::showEvent(QShowEvent *e) {
  QWidget::showEvent(e);
  if (!BlopMotion::reduceMotion())
    m_timer->start();
}

void BlopSkeleton::hideEvent(QHideEvent *e) {
  QWidget::hideEvent(e);
  m_timer->stop();
}

void BlopSkeleton::fadeOut(int ms) {
  if (ms <= 0) {
    hide();
    return;
  }
  QPointer<BlopSkeleton> safe(this);
  auto *a = new QVariantAnimation(this);
  a->setDuration(ms);
  a->setStartValue(m_fadeOpacity);
  a->setEndValue(0.0);
  a->setEasingCurve(outCubic());
  connect(a, &QVariantAnimation::valueChanged, this,
          [safe](const QVariant &v) {
            if (safe)
              safe->setFadeOpacity(v.toReal());
          });
  connect(a, &QVariantAnimation::finished, this, [safe]() {
    if (safe)
      safe->hide();
  });
  a->start(QAbstractAnimation::DeleteWhenStopped);
}

void BlopSkeleton::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setOpacity(m_fadeOpacity);
  if (m_backdrop.isValid())
    p.fillRect(rect(), m_backdrop);

  // Platzhalter-Formen (Rect + Radius) je nach Kind sammeln.
  struct Shape {
    QRectF r;
    qreal rad;
  };
  QVector<Shape> shapes;
  const qreal W = width(), H = height();
  if (m_kind == Kind::Tiles) {
    // Kachelraster wie die Bibliothek: Vorschau + Titelbalken.
    const qreal tw = UiScale::dp(150), th = UiScale::dp(104);
    const qreal bar = UiScale::dp(10), gap = UiScale::dp(18);
    const qreal cellH = th + UiScale::dp(8) + bar + gap;
    const int cols = qMax(1, int((W + gap) / (tw + gap)));
    const int rows = qMax(1, int((H + gap) / cellH));
    for (int ry = 0; ry < rows; ++ry) {
      for (int cx = 0; cx < cols; ++cx) {
        const qreal x = cx * (tw + gap), y = ry * cellH;
        shapes.append({QRectF(x, y, tw, th), qreal(UiScale::dp(10))});
        shapes.append({QRectF(x, y + th + UiScale::dp(8),
                              tw * (0.55 + 0.1 * ((cx + ry) % 3)), bar),
                       bar / 2.0});
      }
    }
  } else if (m_kind == Kind::Page) {
    // Notiz: Werkzeugleisten-Pille oben, darunter das Blatt mit Zeilen.
    const qreal tbW = qMin<qreal>(UiScale::dp(520), W * 0.6);
    const qreal tbH = UiScale::dp(40);
    shapes.append({QRectF((W - tbW) / 2.0, UiScale::dp(18), tbW, tbH),
                   qreal(UiScale::dp(13))});
    const qreal top = UiScale::dp(18) + tbH + UiScale::dp(26);
    const qreal sheetH = qMax<qreal>(UiScale::dp(120), H - top);
    const qreal sheetW = qMin(W * 0.62, sheetH * 0.78);
    const QRectF sheet((W - sheetW) / 2.0, top, sheetW, sheetH);
    // Blattkontur als vier duenne Balken, damit der Shimmer Zeilen zeigt.
    const qreal lineH = UiScale::dp(10);
    const qreal lgap = UiScale::dp(18);
    const qreal inset = UiScale::dp(28);
    static const qreal lw[] = {0.5, 0.92, 0.84, 0.9, 0.62, 0.88, 0.76, 0.4};
    shapes.append({sheet, qreal(UiScale::dp(6))});
    int i = 0;
    for (qreal y = sheet.top() + inset; y + lineH < sheet.bottom() - inset;
         y += lineH + lgap, ++i) {
      shapes.append({QRectF(sheet.left() + inset, y,
                            (sheet.width() - 2 * inset) * lw[i % 8], lineH),
                     lineH / 2.0});
    }
  } else {
    const qreal rowH = UiScale::dp(12);
    const qreal gap = UiScale::dp(10);
    static const qreal widths[] = {0.92, 0.76, 0.84, 0.66, 0.80, 0.58};
    const int rows = qMin<int>(6, int((H + gap) / (rowH + gap)));
    for (int i = 0; i < rows; ++i)
      shapes.append({QRectF(0, i * (rowH + gap), W * widths[i % 6], rowH),
                     qreal(UiScale::dp(6))});
  }

  const QColor base = BlopOverlay::inputBg();
  const QColor hi = BlopOverlay::hoverFill();
  // Im Dokument-Skeleton ist das Blatt der Traeger, die Zeilen liegen
  // einen Ton heller darauf.
  const bool page = m_kind == Kind::Page;
  p.setPen(Qt::NoPen);
  for (int i = 0; i < shapes.size(); ++i) {
    const Shape &s = shapes[i];
    QColor c = base;
    if (page && i >= 2)
      c = BlopOverlay::borderColor();
    p.setBrush(c);
    p.drawRoundedRect(s.r, s.rad, s.rad);
  }
  if (!BlopMotion::reduceMotion()) {
    // Diagonaler Shimmer-Sweep ueber alle Formen.
    const qreal band = qMax<qreal>(W * 0.3, UiScale::dp(120));
    const qreal sweep = (W + 2 * band) * m_phase - band;
    QLinearGradient g(QPointF(sweep - band, 0), QPointF(sweep, band * 0.4));
    g.setColorAt(0.0, Qt::transparent);
    g.setColorAt(0.5, hi);
    g.setColorAt(1.0, Qt::transparent);
    p.setBrush(g);
    for (const Shape &s : shapes)
      p.drawRoundedRect(s.r, s.rad, s.rad);
  }
}

namespace {
/// Alter Stand als Pixmap, blendet paint-only aus (kein QGraphicsEffect).
class FadeGhost : public QWidget {
public:
  FadeGhost(QWidget *host, const QRect &rect, const QPixmap &pm)
      : QWidget(host), m_pm(pm) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setGeometry(rect);
    show();
    raise();
    auto *a = new QVariantAnimation(this);
    a->setDuration(BlopMotion::kStandard);
    a->setStartValue(1.0);
    a->setEndValue(0.0);
    a->setEasingCurve(outCubic());
    connect(a, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_opacity = v.toReal();
              update();
            });
    connect(a, &QVariantAnimation::finished, this, &QWidget::deleteLater);
    a->start(QAbstractAnimation::DeleteWhenStopped);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setOpacity(m_opacity);
    p.drawPixmap(rect(), m_pm);
  }

private:
  QPixmap m_pm;
  qreal m_opacity{1.0};
};
} // namespace

void BlopMotionFx::crossfade(QWidget *host, const QRect &rect,
                             const std::function<void()> &change) {
  if (!host || !host->isVisible() || rect.isEmpty() ||
      BlopMotion::reduceMotion()) {
    if (change)
      change();
    return;
  }
  const QPixmap snap = host->grab(rect);
  if (change)
    change();
  if (!snap.isNull())
    new FadeGhost(host, rect, snap);
}

void BlopMotionFx::popupIn(QWidget *popup) {
#ifdef Q_OS_ANDROID
  Q_UNUSED(popup);
#else
  if (!popup || !popup->isWindow() || BlopMotion::reduceMotion())
    return;
  // Laufende Einblendung desselben Popups ersetzen (erneutes present()).
  if (auto *old = popup->findChild<QVariantAnimation *>(
          QStringLiteral("blopPopupIn"), Qt::FindDirectChildrenOnly)) {
    old->stop();
    delete old;
  }
  const QPoint end = popup->pos();
  const int dy = UiScale::dp(6);
  popup->setWindowOpacity(0.0);
  popup->move(end - QPoint(0, dy));
  auto *a = new QVariantAnimation(popup);
  a->setObjectName(QStringLiteral("blopPopupIn"));
  a->setDuration(BlopMotion::kFast);
  a->setStartValue(0.0);
  a->setEndValue(1.0);
  a->setEasingCurve(outCubic());
  QObject::connect(a, &QVariantAnimation::valueChanged, popup,
                   [popup, end, dy](const QVariant &v) {
                     const qreal t = v.toReal();
                     popup->setWindowOpacity(t);
                     popup->move(end.x(), end.y() - qRound(dy * (1.0 - t)));
                   });
  QObject::connect(a, &QVariantAnimation::finished, popup, [popup, end]() {
    popup->setWindowOpacity(1.0);
    popup->move(end);
  });
  a->start(QAbstractAnimation::DeleteWhenStopped);
#endif
}
void BlopMotionFx::handoff(QWidget *skeleton, QWidget *content) {
  // Crossfade paint-only: el contenido aparece al instante y el skeleton
  // desvanece encima con su propia opacidad pintada. Sin QGraphicsEffect —
  // el rasterizador MinGW produce crashes/ghosting con efectos transitorios
  // (documentado en blop_modal.cpp; confirmado por crashes Qt6Widgets).
  if (content)
    content->show();
  if (auto *skel = qobject_cast<BlopSkeleton *>(skeleton)) {
    skel->fadeOut(BlopMotion::duration(BlopMotion::kStandard));
    return;
  }
  if (skeleton)
    skeleton->hide();
}

// ---------------------------------------------------------------------------
// 6) Button -> Progress
// ---------------------------------------------------------------------------

namespace {
class ProgressOverlay : public QWidget {
public:
  enum class Phase { Shrink, Spin, Result, Expand };
  explicit ProgressOverlay(QPushButton *btn) : QWidget(btn) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setGeometry(btn->rect());
    // Pill-Farbe aus dem pre-morph Button grabben (Mitte).
    const QPixmap pm = btn->grab();
    const QImage img = pm.toImage();
    if (!img.isNull())
      m_pillColor = QColor::fromRgba(img.pixel(img.width() / 2,
                                               img.height() / 2));
    if (!m_pillColor.isValid() || m_pillColor.alpha() < 20)
      m_pillColor = BlopOverlay::accent();
    m_pillW = width();
    m_phase = Phase::Shrink;
    makeAnim(this, 240, 0.0, 1.0, outCubic(), [this](qreal t) {
      m_pillW = width() + (height() - width()) * t;
      update();
    }, [this]() { startSpin(); });
    show();
    raise();
  }

  void startSpin() {
    m_phase = Phase::Spin;
    m_spin = new QVariantAnimation(this);
    m_spin->setDuration(800);
    m_spin->setStartValue(0.0);
    m_spin->setEndValue(360.0);
    m_spin->setLoopCount(-1);
    connect(m_spin, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_angle = v.toReal();
              update();
            });
    m_spin->start();
  }

  void finish(bool ok) {
    m_ok = ok;
    m_phase = Phase::Result;
    if (m_spin) {
      m_spin->stop();
      m_spin = nullptr;
    }
    // 700ms Ergebnis (Haken / Kreuz + Shake), dann Rueckmorph.
    QTimer::singleShot(700, this, [this]() {
      m_phase = Phase::Expand;
      makeAnim(this, 220, 0.0, 1.0, outCubic(), [this](qreal t) {
        m_pillW = height() + (width() - height()) * t;
        update();
      }, [this]() {
        if (onDone)
          onDone();
      });
      update();
    });
    if (!ok) {
      // 3-Zyklen-Shake nur als Paint-Offset.
      makeAnim(this, 300, 0.0, 1.0, QEasingCurve(QEasingCurve::Linear),
               [this](qreal t) {
                 m_shakeX = UiScale::dp(4) * qSin(t * 3.0 * 2.0 * M_PI) *
                            (1.0 - t);
                 update();
               });
    }
    update();
  }

  /// Dev-Hook: direkt in eine Phase springen.
  void setPhaseForTest(const QString &phase, qreal p) {
    if (phase == QLatin1String("spin")) {
      m_phase = Phase::Spin;
      m_pillW = height();
      m_angle = p * 360.0;
    } else if (phase == QLatin1String("result")) {
      m_phase = Phase::Result;
      m_pillW = height();
      m_ok = p > 0.5;
    } else {
      m_phase = Phase::Shrink;
      m_pillW = width() + (height() - width()) * p;
    }
    update();
  }

  // Fertig-Callback (kein Q_OBJECT in anonymem Namespace noetig).
  std::function<void()> onDone;

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal h = height();
    const qreal w = qBound(h, m_pillW, qreal(width()));
    const QRectF pill((width() - w) / 2.0 + m_shakeX, 0, w, h);
    p.setPen(Qt::NoPen);
    p.setBrush(m_pillColor);
    p.drawRoundedRect(pill, h / 2.0, h / 2.0);
    const QRectF c(pill.center().x() - h / 2.0, 0, h, h);
    if (m_phase == Phase::Spin) {
      // 270°-Bogen, kontrastierende Farbe.
      QPen pen(QColor(Qt::white), UiScale::dp(3), Qt::SolidLine,
               Qt::RoundCap);
      p.setPen(pen);
      p.setBrush(Qt::NoBrush);
      p.drawArc(c.adjusted(h * 0.22, h * 0.22, -h * 0.22, -h * 0.22),
                int(m_angle * 16), 270 * 16);
    } else if (m_phase == Phase::Result || m_phase == Phase::Expand) {
      QPen pen(QColor(Qt::white), UiScale::dp(3), Qt::SolidLine,
               Qt::RoundCap, Qt::RoundJoin);
      p.setPen(pen);
      const qreal cx = c.center().x(), cy = c.center().y();
      const qreal s = h * 0.16;
      if (m_ok) {
        p.drawLine(QPointF(cx - s, cy), QPointF(cx - s * 0.2, cy + s * 0.8));
        p.drawLine(QPointF(cx - s * 0.2, cy + s * 0.8),
                   QPointF(cx + s * 1.2, cy - s * 0.9));
      } else {
        p.drawLine(QPointF(cx - s, cy - s), QPointF(cx + s, cy + s));
        p.drawLine(QPointF(cx + s, cy - s), QPointF(cx - s, cy + s));
      }
    }
  }

  QColor m_pillColor;
  qreal m_pillW{0};
  qreal m_angle{0};
  qreal m_shakeX{0};
  bool m_ok{true};
  Phase m_phase;
  QVariantAnimation *m_spin{nullptr};
};

struct ProgressState {
  ProgressOverlay *overlay{nullptr};
  QTimer *timeout{nullptr};
};

QHash<QPushButton *, ProgressState> g_progress;

void finishProgressRestore(QPushButton *btn) {
  auto it = g_progress.find(btn);
  if (it == g_progress.end())
    return;
  ProgressState st = it.value();
  g_progress.erase(it);
  if (!btn)
    return;
  const QString text = btn->property("blopProgressText").toString();
  const QString qss = btn->property("blopProgressQss").toString();
  btn->setText(text);
  btn->setStyleSheet(qss);
  btn->setEnabled(true);
  if (st.overlay)
    st.overlay->deleteLater();
}
} // namespace

void BlopMotionFx::beginProgress(QPushButton *btn) {
  if (!btn || g_progress.contains(btn))
    return;
  ProgressState st;
  btn->setProperty("blopProgressText", btn->text());
  btn->setProperty("blopProgressQss", btn->styleSheet());
  btn->setText(QString());
  btn->setStyleSheet(btn->styleSheet() +
                   QStringLiteral("QPushButton { background: transparent;"
                                  " border-color: transparent; color: "
                                  "transparent; }"));
  btn->setEnabled(false);
  st.overlay = new ProgressOverlay(btn);
  st.timeout = new QTimer(btn);
  st.timeout->setSingleShot(true);
  st.timeout->setInterval(kProgressTimeoutMs);
  QObject::connect(st.timeout, &QTimer::timeout, btn,
                   [btn]() { endProgress(btn, false); });
  st.timeout->start();
  st.overlay->onDone = [btn]() { finishProgressRestore(btn); };
  g_progress.insert(btn, st);
}

void BlopMotionFx::endProgress(QPushButton *btn, bool ok) {
  auto it = g_progress.find(btn);
  if (it == g_progress.end() || !btn)
    return;
  ProgressState &st = it.value();
  if (st.timeout) {
    st.timeout->stop();
    st.timeout->deleteLater();
    st.timeout = nullptr;
  }
  if (st.overlay) {
    if (BlopMotion::reduceMotion()) {
      finishProgressRestore(btn);
      return;
    }
    st.overlay->finish(ok);
  }
}

// ---------------------------------------------------------------------------
// 8) SearchExpand
// ---------------------------------------------------------------------------

namespace {
class SearchExpandController : public QObject {
public:
  SearchExpandController(QWidget *frame, QLineEdit *edit, int collapsedW,
                         int expandedW)
      : QObject(frame),
        m_frame(frame),
        m_edit(edit),
        m_collapsed(collapsedW),
        m_expanded(expandedW) {
    m_frame->installEventFilter(this);
    m_edit->installEventFilter(this);
    connect(m_edit, &QLineEdit::textChanged, this, [this](const QString &t) {
      if (!t.isEmpty())
        expand();
    });
    // Start collapsed nur wenn das Feld leer ist.
    if (m_edit->text().isEmpty())
      applyCollapsed(true);
    else
      m_expandedNow = true;
  }

  void expand() {
    if (m_expandedNow)
      return;
    m_expandedNow = true;
    m_edit->show();
    animateTo(m_expanded);
  }
  void collapse() {
    if (!m_expandedNow || !m_edit->text().isEmpty())
      return;
    m_expandedNow = false;
    animateTo(m_collapsed, [this]() { m_edit->hide(); });
  }

  bool eventFilter(QObject *watched, QEvent *event) override {
    if (watched == m_frame && event->type() == QEvent::MouseButtonPress) {
      expand();
      if (!m_edit->hasFocus())
        m_edit->setFocus(Qt::MouseFocusReason);
    } else if (watched == m_edit && event->type() == QEvent::FocusIn) {
      expand();
    } else if (watched == m_edit && event->type() == QEvent::FocusOut) {
      // Erst nach dem naechsten Eventloop-Tick pruefen (Focus wandert evtl.
      // nur innerhalb des Frames).
      QTimer::singleShot(0, this, [this]() {
        if (m_edit->text().isEmpty() && !m_edit->hasFocus())
          collapse();
      });
    }
    return QObject::eventFilter(watched, event);
  }

  /// Dev-Hook: Zustand ohne Fokus setzen.
  void setExpandedForTest(bool on) {
    m_expandedNow = on;
    m_frame->setMinimumWidth(on ? m_expanded : m_collapsed);
    m_frame->setMaximumWidth(on ? m_expanded : m_collapsed);
    m_edit->setVisible(on);
  }

private:
  void applyCollapsed(bool instant) {
    m_expandedNow = false;
    if (instant) {
      m_frame->setMinimumWidth(m_collapsed);
      m_frame->setMaximumWidth(m_collapsed);
      m_edit->hide();
    }
  }
  void animateTo(int w, std::function<void()> after = {}) {
    const int dur = BlopMotion::duration(240);
    if (dur <= 0) {
      m_frame->setMinimumWidth(w);
      m_frame->setMaximumWidth(w);
      if (after)
        after();
      return;
    }
    for (const char *prop : {"minimumWidth", "maximumWidth"}) {
      auto *a = new QPropertyAnimation(m_frame, prop, this);
      a->setDuration(dur);
      a->setEndValue(w);
      a->setEasingCurve(outCubic());
      a->start(QAbstractAnimation::DeleteWhenStopped);
    }
    if (after)
      QTimer::singleShot(dur, this, [after]() { after(); });
  }

  QWidget *m_frame;
  QLineEdit *m_edit;
  int m_collapsed;
  int m_expanded;
  bool m_expandedNow{false};
};
} // namespace

void BlopMotionFx::attachSearchExpand(QWidget *frame, QLineEdit *edit,
                                      int collapsedW, int expandedW) {
  if (!frame || !edit)
    return;
  new SearchExpandController(frame, edit, collapsedW, expandedW);
}

// ---------------------------------------------------------------------------
// 1b + 3) Globaler Filter: Press-Squash + Magnetic
// ---------------------------------------------------------------------------

namespace {

BlopTransformEffect *effectOn(QWidget *w) {
  if (!w)
    return nullptr;
  return qobject_cast<BlopTransformEffect *>(w->graphicsEffect());
}

bool squashCandidate(QWidget *w) {
  auto *b = qobject_cast<QAbstractButton *>(w);
  if (!b || !b->isEnabled() || qobject_cast<BlopToggleSwitch *>(b))
    return false;
  if (w->property("blopNoSquash").toBool())
    return false;
  if (!qobject_cast<QPushButton *>(w) && !qobject_cast<QToolButton *>(w))
    return false;
  if (w->graphicsEffect())
    return false;
  return w->width() <= UiScale::dp(480) && w->height() <= UiScale::dp(160);
}

bool magneticCandidate(QWidget *w) {
  auto *b = qobject_cast<QPushButton *>(w);
  if (!b || !b->isEnabled())
    return false;
  return b->isDefault() || b->property("blopMagnetic").toBool();
}

class GlobalMotionFilter : public QObject {
public:
  explicit GlobalMotionFilter(QApplication *app) : QObject(app) {
    app->installEventFilter(this);
  }

  void pressOn(QWidget *w) {
    if (!squashCandidate(w))
      return;
    auto *eff = new BlopTransformEffect(w);
    eff->setRole("press");
    w->setGraphicsEffect(eff);
    animateScale(eff, 0.96, 90, outCubic());
  }

  void releasePress(QWidget *w) {
    BlopTransformEffect *eff = effectOn(w);
    if (!eff || eff->role() != QByteArray("press"))
      return;
    QPointer<QWidget> safe(w);
    animateScale(eff, 1.0, 180, outBack(), [safe]() {
      if (safe)
        safe->setGraphicsEffect(nullptr);
    });
  }

  void animateScale(BlopTransformEffect *eff, qreal to, int ms,
                    const QEasingCurve &ease,
                    std::function<void()> done = {}) {
    auto *a = new QPropertyAnimation(eff, "scale", eff);
    a->setDuration(BlopMotion::duration(ms));
    a->setStartValue(eff->scale());
    a->setEndValue(to);
    a->setEasingCurve(ease);
    if (done)
      QObject::connect(a, &QVariantAnimation::finished, eff,
                       [done]() { done(); });
    a->start(QAbstractAnimation::DeleteWhenStopped);
  }

  void magneticMove(QWidget *w, const QPointF &localCursor) {
    auto *b = qobject_cast<QPushButton *>(w);
    if (!b)
      return;
    BlopTransformEffect *eff = effectOn(w);
    if (!eff) {
      if (w->graphicsEffect())
        return;
      eff = new BlopTransformEffect(w);
      eff->setRole("magnetic");
      w->setGraphicsEffect(eff);
    }
    if (eff->role() != QByteArray("magnetic"))
      return;
    const QPointF c(w->width() / 2.0, w->height() / 2.0);
    const QPointF n(qBound(-1.0, (localCursor.x() - c.x()) / c.x(), 1.0),
                    qBound(-1.0, (localCursor.y() - c.y()) / c.y(), 1.0));
    const QPointF target(n.x() * UiScale::dp(3), n.y() * UiScale::dp(3));
    const QPointF cur = eff->translate();
    eff->setTranslate(cur + (target - cur) * 0.35);
  }

  void magneticLeave(QWidget *w) {
    BlopTransformEffect *eff = effectOn(w);
    if (!eff || eff->role() != QByteArray("magnetic"))
      return;
    auto *a = new QPropertyAnimation(eff, "translate", eff);
    a->setDuration(BlopMotion::duration(260));
    a->setStartValue(eff->translate());
    a->setEndValue(QPointF(0, 0));
    a->setEasingCurve(outBack());
    QPointer<QWidget> safe(w);
    QObject::connect(a, &QVariantAnimation::finished, eff, [safe]() {
      if (safe)
        safe->setGraphicsEffect(nullptr);
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
  }

  bool eventFilter(QObject *obj, QEvent *event) override {
    auto *w = qobject_cast<QWidget *>(obj);
    if (!w)
      return QObject::eventFilter(obj, event);

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
      auto *me = static_cast<QMouseEvent *>(event);
      if (me->button() == Qt::LeftButton)
        pressOn(w);
      break;
    }
    case QEvent::MouseButtonRelease:
      releasePress(w);
      break;
    case QEvent::Leave:
      releasePress(w);
      magneticLeave(w);
      break;
    case QEvent::Hide:
      releasePress(w);
      magneticLeave(w);
      // Sofort entfernen, wenn das Widget sowieso weg ist.
      if (effectOn(w))
        w->setGraphicsEffect(nullptr);
      break;
    case QEvent::HoverEnter:
    case QEvent::HoverMove: {
      if (magneticCandidate(w)) {
        auto *he = static_cast<QHoverEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        magneticMove(w, he->position());
#else
        magneticMove(w, he->pos());
#endif
      }
      break;
    }
    case QEvent::HoverLeave:
      magneticLeave(w);
      break;
    case QEvent::Show:
    case QEvent::Paint:
      // WA_Hover erst bei Bedarf setzen (Kandidaten nur).
      if (magneticCandidate(w) &&
          !w->testAttribute(Qt::WA_Hover))
        w->setAttribute(Qt::WA_Hover, true);
      break;
    default:
      break;
    }
    return QObject::eventFilter(obj, event);
  }
};
} // namespace

void BlopMotionFx::installGlobal(QApplication *app) {
  if (!app)
    return;
#ifdef Q_OS_ANDROID
  // Kein Hover auf Android, Press-Squash laut Spec ebenfalls aus.
  (void)app;
#else
  new GlobalMotionFilter(app);
#endif
}

// ---------------------------------------------------------------------------
// 9) BlopTiltGhost
// ---------------------------------------------------------------------------

BlopTiltGhost::BlopTiltGhost(QWidget *host, const QPixmap &pm,
                             const QPoint &grabOffset)
    : QWidget(host), m_pm(pm), m_grabOff(grabOffset) {
  setAttribute(Qt::WA_TransparentForMouseEvents, true);
  setAttribute(Qt::WA_NoSystemBackground, true);
  setAttribute(Qt::WA_OpaquePaintEvent, false);
  resize(host ? host->size() : pm.size());
  m_decay = new QTimer(this);
  m_decay->setInterval(16);
  connect(m_decay, &QTimer::timeout, this, [this]() {
    if (m_finishing)
      return;
    // Feder zurueck auf 0 wenn Bewegung stoppt.
    m_rotation *= 0.85;
    m_vx *= 0.8;
    if (qAbs(m_rotation) < 0.05) {
      m_rotation = 0.0;
      m_decay->stop();
    }
    update();
  });
  if (!BlopMotion::reduceMotion())
    m_decay->start();
  show();
  raise();
}

void BlopTiltGhost::moveTo(const QPoint &hostPos) {
  if (m_finishing)
    return;
  const QPointF np = hostPos - m_grabOff;
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  if (m_lastMs > 0) {
    const qreal dt = qMax<qreal>(1.0, now - m_lastMs);
    const qreal vx = (np.x() - m_lastPos.x()) / dt; // px pro ms
    m_vx = m_vx * 0.7 + vx * 0.3; // exponentiell geglaettet
    m_rotation = qBound(-7.0, m_vx * 6.0, 7.0);
  }
  m_lastPos = np;
  m_lastMs = now;
  m_pos = np;
  update();
}

void BlopTiltGhost::release(const QRect &target) {
  m_finishing = true;
  if (m_decay)
    m_decay->stop();
  const int ms = BlopMotion::duration(180);
  if (ms <= 0) {
    deleteLater();
    return;
  }
  QPointer<BlopTiltGhost> safe(this);
  const QRectF start(m_pos, m_pm.size());
  makeAnim(this, ms, 0.0, 1.0, outCubic(),
           [this, start, target](qreal t) {
             m_pos = start.topLeft() +
                     (target.topLeft() - start.topLeft()) * t;
             m_rotation *= (1.0 - t);
             update();
           },
           [safe]() {
             if (safe)
               safe->deleteLater();
           });
}

void BlopTiltGhost::cancel() {
  m_finishing = true;
  if (m_decay)
    m_decay->stop();
  QPointer<BlopTiltGhost> safe(this);
  makeAnim(this, BlopMotion::duration(160) > 0 ? 160 : 1, m_opacity, 0.0,
           QEasingCurve(QEasingCurve::InCubic),
           [this](qreal v) {
             m_opacity = v;
             update();
           },
           [safe]() {
             if (safe)
               safe->deleteLater();
           });
}

void BlopTiltGhost::paintEvent(QPaintEvent *) {
  if (m_pm.isNull())
    return;
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.setOpacity(m_opacity);
  const QPointF anchor = m_pos + m_grabOff;
  p.translate(anchor);
  p.rotate(m_rotation);
  p.translate(-anchor);
  // Weicher Schatten manuell (kein QGraphicsEffect!).
  QColor sh = BlopOverlay::scrim();
  sh.setAlphaF(qMin(1.0, sh.alphaF() + 0.15));
  p.setPen(Qt::NoPen);
  p.setBrush(sh);
  p.drawRoundedRect(QRectF(m_pos.x() + 2, m_pos.y() + UiScale::dp(6),
                         m_pm.width(), m_pm.height()),
                    UiScale::dp(10), UiScale::dp(10));
  p.drawPixmap(m_pos, m_pm);
}
