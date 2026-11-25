#include "blopinkfield.h"

#include "blop_theme.h"

#include <QEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QTimer>
#include <QWidget>

#include <cmath>

BlopInkField::BlopInkField(QWidget *host) : QObject(host), m_host(host) {
  // Static frame under reduceMotion — the timer never starts.
  if (!BlopMotion::reduceMotion()) {
    m_timer = new QTimer(this);
    m_timer->setInterval(125); // ~8 fps
    connect(m_timer, &QTimer::timeout, this, [this]() {
      if (m_host)
        m_host->update();
    });
    m_elapsed.start();
    if (m_host && m_host->isVisible())
      m_timer->start();
  }
  if (m_host)
    m_host->installEventFilter(this);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() {
            m_cache = QImage();
            if (m_host)
              m_host->update();
          });
}

bool BlopInkField::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_host && m_timer) {
    if (event->type() == QEvent::Show)
      m_timer->start();
    else if (event->type() == QEvent::Hide)
      m_timer->stop();
  }
  return QObject::eventFilter(watched, event);
}

void BlopInkField::paint(QPainter &p, const QRectF &area) {
  if (area.isEmpty())
    return;
  // 1/5-resolution cache; re-allocated only when the area size changes.
  const QSize small(qMax(1, int(area.width() / 5.0)),
                    qMax(1, int(area.height() / 5.0)));
  if (m_cache.size() != small) {
    m_cache = QImage(small, QImage::Format_ARGB32_Premultiplied);
  }
  m_cache.fill(Qt::transparent);

  constexpr double kTwoPi = 6.28318530717958647692;
  const double t = m_elapsed.isValid() ? m_elapsed.elapsed() / 1000.0 : 0.0;
  const bool dark = BlopTheme::instance().isDark();
  const QColor acc = BlopTheme::accentPrimary();
  const int baseHue = acc.hue() < 0 ? 0 : acc.hue();

  struct Blob {
    double bx, by;    // base center as fraction of the area
    double rf;        // radius as fraction of max(area w,h)
    int hueShift;     // degrees on the accent hue
    qreal alpha;      // center alpha
    double period;    // breathing / lissajous-x period in seconds
  };
  const Blob blobs[3] = {
      {0.22, 0.30, 0.48, 0, dark ? 0.26 : 0.16, 47.0},
      {0.80, 0.22, 0.40, 40, dark ? 0.20 : 0.12, 61.0},
      {0.62, 0.85, 0.34, -55, dark ? 0.16 : 0.10, 73.0},
  };

  QPainter ip(&m_cache);
  const double m = qMax(small.width(), small.height());
  for (const Blob &b : blobs) {
    int hue = baseHue + b.hueShift;
    while (hue < 0)
      hue += 360;
    hue %= 360;
    QColor c = QColor::fromHsv(hue, acc.saturation(), acc.value());
    c.setAlphaF(b.alpha);
    const double breath =
        1.0 + 0.08 * std::sin(kTwoPi * t / b.period);
    const double r = b.rf * m * breath;
    // Lissajous: x and y run on incommensurate periods so it never loops.
    const double cx =
        (b.bx + 0.12 * std::sin(kTwoPi * t / b.period)) * small.width();
    const double cy =
        (b.by + 0.10 * std::sin(kTwoPi * t / (b.period * 1.37))) *
        small.height();
    QRadialGradient g(QPointF(cx, cy), r);
    g.setColorAt(0.0, c);
    QColor mid = c;
    mid.setAlphaF(b.alpha * 0.55);
    g.setColorAt(0.45, mid);
    g.setColorAt(1.0, QColor(c.red(), c.green(), c.blue(), 0));
    ip.fillRect(m_cache.rect(), g);
  }
  ip.end();

  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.drawImage(area, m_cache);
}
