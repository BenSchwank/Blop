#include "libraryiconrail.h"

#include "blop_theme.h"
#include "blopshell.h"
#include "blopstyle.h"
#include "moderntoolbar.h"
#include "uiscale.h"

#include <QHideEvent>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QSizePolicy>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QToolButton>
#include <QVariantAnimation>
#include <QVBoxLayout>

#include <cmath>

namespace {
QString accentRgba(const QColor &c, qreal a) {
  return QStringLiteral("rgba(%1,%2,%3,%4)")
      .arg(c.red())
      .arg(c.green())
      .arg(c.blue())
      .arg(QString::number(a, 'f', 2));
}

QIcon glyph(const QString &name, const QColor &fg, int px) {
  QPixmap pm(px, px);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing);
  const qreal s = px / 64.0;
  p.scale(s, s);
  blopDrawToolbarGlyph64(&p, name, fg);
  return QIcon(pm);
}

} // namespace

LibraryIconRail::LibraryIconRail(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("LibraryIconRail"));
  setAttribute(Qt::WA_StyledBackground, true);
  setFixedWidth(preferredWidth());
  m_accent = BlopTheme::accentPrimary();

  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
  m_lay = new QVBoxLayout(this);
#ifndef Q_OS_ANDROID
  // Buttons (40) center in the 48 rail column; the logo sits in the top-44
  // band shared with the title bar / nav header (vertically centered there).
  m_lay->setContentsMargins(0, UiScale::dp(4), 0,
                            UiScale::dp(BlopStyle::controlGapDp()));
#else
  m_lay->setContentsMargins(0, UiScale::dp(BlopStyle::edgeInsetDp()), 0,
                            UiScale::dp(BlopStyle::controlGapDp()));
#endif
  m_lay->setSpacing(UiScale::dp(BlopStyle::controlGapDp()));

  m_logo = new QLabel(this);
  m_logo->setObjectName(QStringLiteral("LibraryIconRailLogo"));
  m_logo->setFixedSize(UiScale::dp(36), UiScale::dp(36));
  m_logo->setAlignment(Qt::AlignCenter);
  m_logo->setScaledContents(false);
  m_logo->setCursor(Qt::PointingHandCursor);
  m_logo->setToolTip(QStringLiteral("Seitenleiste ein-/ausklappen"));
  m_logo->setAccessibleName(QStringLiteral("Seitenleiste"));
  m_logo->installEventFilter(this);
  m_lay->addWidget(m_logo, 0, Qt::AlignHCenter);

  // Icons sit in a tight stack at the top; leftover height stays below.
  const struct {
    const char *id;
    const char *icon;
    const char *tip;
  } buttons[] = {
      {"home", "home", "Dashboard"},
      {"library", "note", "Notizen"},
      {"favorites", "star", "Favoriten"},
      {"calendar", "calendar", "Kalender"},
      {"network", "network", "Gedankenfäden — verknüpfte Notizen & Übersicht"},
      {"apps", "apps", "Apps / Study"},
      {"settings", "settings", "Einstellungen"},
      {"help", "help", "Hilfe"},
      {"account", "person", "Konto"},
  };
  for (const auto &b : buttons) {
    addBtn(QString::fromLatin1(b.id), QString::fromLatin1(b.icon),
           QString::fromUtf8(b.tip), m_lay);
  }
  m_lay->addStretch(1);
  refreshStyles();
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this] { update(); });
}

int LibraryIconRail::preferredWidth() const {
  return UiScale::dp(48);
}

QToolButton *LibraryIconRail::addBtn(const QString &id, const QString &iconKey,
                                     const QString &tip, QVBoxLayout *lay) {
  auto *btn = new QToolButton(this);
  btn->setObjectName(QStringLiteral("LibraryIconRailBtn"));
  btn->setProperty("railId", id);
  btn->setProperty("iconKey", iconKey);
  btn->setProperty("railTip", tip);
  btn->setAccessibleName(tip);
  btn->setToolTip(QString());
  btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
  btn->setCursor(Qt::PointingHandCursor);
  btn->setAutoRaise(true);
  btn->setFixedSize(UiScale::dp(40), UiScale::dp(40));
  btn->setIconSize(QSize(UiScale::dp(20), UiScale::dp(20)));
  btn->setIcon(glyph(iconKey, QColor(200, 204, 214), UiScale::dp(20)));
  btn->installEventFilter(this);
  connect(btn, &QToolButton::clicked, this, [this, id]() {
    if (id != QLatin1String("new"))
      setActiveId(id);
    emit actionTriggered(id);
  });
  m_btns.insert(id, btn);
  lay->addWidget(btn, 0, Qt::AlignHCenter);
  return btn;
}

QToolButton *LibraryIconRail::buttonFor(const QString &id) const {
  return m_btns.value(id, nullptr);
}

void LibraryIconRail::setActiveId(const QString &id) {
  if (id == m_active) {
    refreshStyles();
    return;
  }
#ifdef Q_OS_ANDROID
  m_active = id;
  refreshStyles();
#else
  // Ink blob: the drop flows from the currently shown active icon to the new
  // one. Geometry is sampled at paint time so layout shifts can't break it.
  m_fromId = m_visualActive.isEmpty() ? m_active : m_visualActive;
  m_active = id;
  const int dur = BlopMotion::duration(460);
  if (!isVisible() || !buttonFor(m_fromId) || !buttonFor(m_active) ||
      dur <= 0) {
    m_t = 1.0;
    m_visualActive = id;
    m_fromId = id;
    refreshStyles();
    update();
    return;
  }
  m_t = 0.0;
  if (!m_blobAnim) {
    m_blobAnim = new QVariantAnimation(this);
    m_blobAnim->setStartValue(0.0);
    m_blobAnim->setEndValue(1.0);
    m_blobAnim->setEasingCurve(QEasingCurve::Linear);
    connect(m_blobAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              m_t = v.toReal();
              const QString vis =
                  (m_t >= 0.55) ? m_active : m_fromId;
              if (vis != m_visualActive) {
                m_visualActive = vis;
                refreshStyles();
              }
              update();
            });
    connect(m_blobAnim, &QVariantAnimation::finished, this, [this] {
      m_t = 1.0;
      m_visualActive = m_active;
      m_fromId = m_active;
      refreshStyles();
      update();
    });
  }
  m_blobAnim->setDuration(dur);
  m_blobAnim->stop();
  m_blobAnim->start();
  refreshStyles();
  update();
#endif
}

void LibraryIconRail::setAccentColor(const QColor &color) {
  if (!color.isValid())
    return;
  if (m_accent == color)
    return;
  m_accent = color;
  refreshStyles();
  if (!m_avatar.isEmpty())
    setAvatarLetter(m_avatar);
}

void LibraryIconRail::setAvatarLetter(const QString &letter) {
  m_avatar = letter.trimmed().left(1).toUpper();
  if (QToolButton *b = m_btns.value(QStringLiteral("account"))) {
    if (m_avatar.isEmpty()) {
      refreshStyles();
      return;
    }
    QPixmap pm(UiScale::dp(28), UiScale::dp(28));
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(m_accent);
    p.setPen(Qt::NoPen);
    p.drawEllipse(0, 0, pm.width(), pm.height());
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setBold(true);
    f.setPixelSize(UiScale::dp(12));
    p.setFont(f);
    p.drawText(pm.rect(), Qt::AlignCenter, m_avatar);
    b->setIcon(QIcon(pm));
  }
}

void LibraryIconRail::setBrandPixmap(const QPixmap &pm) {
  m_brand = pm;
  applyBrand();
}

void LibraryIconRail::setLogoToolTip(const QString &tip) {
  if (m_logo)
    m_logo->setToolTip(tip);
}

void LibraryIconRail::applyBrand() {
  if (!m_logo)
    return;
  const int side = UiScale::dp(36);
  m_logo->setText(QString());
  if (m_brand.isNull()) {
    m_logo->setPixmap(QPixmap());
    m_logo->setText(QStringLiteral("B"));
    m_logo->setStyleSheet(QStringLiteral(
        "background: %1; color: #FFFFFF; border-radius: 8px;"
        "font-weight: 800; font-size: 13px;")
                              .arg(m_accent.name(QColor::HexRgb)));
    return;
  }
  QPixmap out(side, side);
  out.fill(Qt::transparent);
  const QPixmap scaled = m_brand.scaled(side, side, Qt::KeepAspectRatioByExpanding,
                                        Qt::SmoothTransformation);
  QPainter p(&out);
  p.setRenderHint(QPainter::Antialiasing);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  const qreal radius = side * 0.28;
  QPainterPath clip;
  clip.addRoundedRect(QRectF(0, 0, side, side), radius, radius);
  p.setClipPath(clip);
  p.drawPixmap((side - scaled.width()) / 2, (side - scaled.height()) / 2,
               scaled);
  m_logo->setPixmap(out);
  m_logo->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
}

void LibraryIconRail::hideEvent(QHideEvent *event) {
  hideFlyout();
  QWidget::hideEvent(event);
}

bool LibraryIconRail::event(QEvent *event) {
#ifndef Q_OS_ANDROID
  if (event->type() == QEvent::Resize ||
      event->type() == QEvent::LayoutRequest)
    update();
#endif
  return QWidget::event(event);
}

bool LibraryIconRail::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_logo && event->type() == QEvent::MouseButtonPress) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      emit logoActivated();
      return true;
    }
  }

  auto *btn = qobject_cast<QToolButton *>(watched);
  if (!btn || !m_btns.values().contains(btn))
    return QWidget::eventFilter(watched, event);
  if (event->type() == QEvent::Enter) {
    showFlyout(btn);
  } else if (event->type() == QEvent::Leave || event->type() == QEvent::Hide) {
    hideFlyout();
  }
  return QWidget::eventFilter(watched, event);
}

void LibraryIconRail::showFlyout(QToolButton *btn) {
  if (!btn)
    return;
  QWidget *host = window();
  if (!host)
    return;
  const QString tip = btn->property("railTip").toString();
  if (tip.isEmpty())
    return;
  if (!m_flyout) {
    m_flyout = new QLabel(host);
    m_flyout->setObjectName(QStringLiteral("LibraryIconRailTip"));
    m_flyout->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_flyout->setAttribute(Qt::WA_ShowWithoutActivating, true);
  } else if (m_flyout->parentWidget() != host) {
    m_flyout->setParent(host);
  }
  const bool dark = BlopTheme::instance().isDark();
  const QString tipBg =
      dark ? BlopStyle::obsidianSheet().name(QColor::HexRgb)
           : BlopStyle::paperSurface().name(QColor::HexRgb);
  const QString tipFg =
      dark ? BlopStyle::obsidianText().name(QColor::HexRgb)
           : BlopStyle::paperInk().name(QColor::HexRgb);
  const QString tipBd =
      dark ? QStringLiteral("rgba(255,255,255,0.14)")
           : BlopStyle::paperBorder().name(QColor::HexRgb);
  m_flyout->setStyleSheet(QStringLiteral(
      "QLabel#LibraryIconRailTip {"
      "  background: %1; color: %2;"
      "  border: 1px solid %3;"
      "  border-radius: %4px;"
      "  padding: %5px %6px;"
      "  font-size: 12px; font-weight: 650;"
      "}")
                              .arg(tipBg, tipFg, tipBd,
                                   QString::number(UiScale::dp(8)),
                                   QString::number(UiScale::dp(4)),
                                   QString::number(UiScale::dp(10))));
  m_flyout->setText(tip);
  m_flyout->adjustSize();
  const QPoint global = btn->mapToGlobal(
      QPoint(btn->width() + UiScale::dp(8),
             (btn->height() - m_flyout->height()) / 2));
  QPoint local = host->mapFromGlobal(global);
  const int maxX = qMax(0, host->width() - m_flyout->width() - UiScale::dp(8));
  if (local.x() > maxX)
    local.setX(maxX);
  if (local.x() < 0)
    local.setX(0);
  m_flyout->move(local);
  m_flyout->show();
  m_flyout->raise();
}

void LibraryIconRail::hideFlyout() {
  if (m_flyout)
    m_flyout->hide();
}

void LibraryIconRail::setInnerEdge(bool on) {
  if (m_innerEdge == on)
    return;
  m_innerEdge = on;
  update();
}

void LibraryIconRail::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event);
  QPainter p(this);
#ifdef Q_OS_ANDROID
  p.fillRect(rect(), BlopStyle::libraryIconRail());
  // Inner-edge hairline only in dark note chrome — in Light it reads as a
  // bright white seam along the rail bottom/right.
  if (m_innerEdge && BlopTheme::instance().isDark()) {
    const int y = UiScale::dp(44);
    p.setPen(QPen(QColor(0x4A, 0x4E, 0x58), 1));
    p.drawLine(width() - 1, y, width() - 1, height() - 1);
  }
#else
  // Desktop shell: rail is part of the seamless dark L-frame with the title
  // bar — just the frame color, no card.
  p.fillRect(rect(), BlopShell::frameColor());

  // Ink blob behind the transparent buttons: a liquid drop that stretches
  // from the previous active icon to the new one.
  QToolButton *a =
      buttonFor(m_fromId.isEmpty() ? m_active : m_fromId);
  QToolButton *b = buttonFor(m_active);
  if (a && b) {
    constexpr qreal kPi = 3.14159265358979323846;
    const auto lerp = [](qreal x, qreal y, qreal k) { return x + (y - x) * k; };
    const auto outCubic = [](qreal k) {
      const qreal u = 1.0 - k;
      return 1.0 - u * u * u;
    };
    const auto inOutCubic = [](qreal k) {
      return k < 0.5 ? 4.0 * k * k * k
                     : 1.0 - std::pow(-2.0 * k + 2.0, 3) / 2.0;
    };
    const QRectF ra = a->geometry();
    const QRectF rb = b->geometry();
    const qreal eL = outCubic(qBound(0.0, m_t / 0.70, 1.0));
    const qreal eT = inOutCubic(qBound(0.0, (m_t - 0.25) / 0.75, 1.0));
    const bool down = rb.center().y() >= ra.center().y();
    qreal top, bot;
    if (down) {
      bot = lerp(ra.bottom(), rb.bottom(), eL);
      top = lerp(ra.top(), rb.top(), eT);
    } else {
      top = lerp(ra.top(), rb.top(), eL);
      bot = lerp(ra.bottom(), rb.bottom(), eT);
    }
    if (bot < top)
      bot = top;
    const qreal span = qMax<qreal>(bot - top, 2.0);
    const qreal buttonSize = UiScale::dp(40);
    const qreal dist = qAbs(rb.center().y() - ra.center().y());
    const qreal stretch =
        dist > 0 ? qBound(0.0, (span - buttonSize) / dist, 1.0) : 0.0;
    const qreal w =
        buttonSize - UiScale::dp(8) * std::sin(kPi * qMin<qreal>(1.0, stretch));
    const qreal cx = rb.center().x();
    const qreal rad =
        qMin<qreal>(UiScale::dp(12), qMin(w / 2.0, span / 2.0));
    QColor ink = m_accent;
    ink.setAlphaF(0.18);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    QPainterPath blob;
    blob.addRoundedRect(QRectF(cx - w / 2.0, top, w, span), rad, rad);
    // Trailing droplet while the drop is in flight.
    if (m_t > 0.15 && m_t < 0.85) {
      const qreal dr = UiScale::dp(5) * std::sin(kPi * m_t);
      const qreal gap = UiScale::dp(6);
      const qreal cy = down ? top - gap - dr : bot + gap + dr;
      if (dr > 0.5)
        blob.addEllipse(QPointF(cx, cy), dr, dr);
    }
    p.drawPath(blob);
  }
#endif
}

void LibraryIconRail::refreshStyles() {
#ifdef Q_OS_ANDROID
  const QString nav = BlopStyle::libraryIconRail().name(QColor::HexRgb);
#else
  // Card is painted in paintEvent; the widget background must stay clear.
  const QString nav = QStringLiteral("transparent");
#endif
  const bool darkRail = BlopStyle::libraryIconRail().lightness() <= 140;
  const QString hover = darkRail ? QStringLiteral("rgba(255,255,255,0.10)")
                                 : QStringLiteral("rgba(0,0,0,0.08)");
  const QString press = darkRail ? QStringLiteral("rgba(255,255,255,0.16)")
                                 : QStringLiteral("rgba(0,0,0,0.12)");
#ifdef Q_OS_ANDROID
  const QString onBg = accentRgba(m_accent, 0.18);
  const QString onHover = accentRgba(m_accent, 0.28);
#endif
  const int rad = BlopStyle::radiusMdDp();
  setStyleSheet(QStringLiteral(
      "QWidget#LibraryIconRail { background: %1; border: none; }"
      "QToolButton#LibraryIconRailBtn {"
      "  background: transparent; border: none; border-radius: %4px;"
      "}"
      "QToolButton#LibraryIconRailBtn:hover {"
      "  background: %2;"
      "}"
      "QToolButton#LibraryIconRailBtn:pressed {"
      "  background: %3;"
      "}")
                    .arg(nav, hover, press, QString::number(rad)));
  applyBrand();
  for (auto it = m_btns.begin(); it != m_btns.end(); ++it) {
    QToolButton *btn = it.value();
    if (!btn)
      continue;
    const bool isNew = it.key() == QLatin1String("new");
#ifdef Q_OS_ANDROID
    const bool on = !isNew && it.key() == m_active;
#else
    // Desktop: the painted blob carries the highlight; the icon tint flips
    // when the drop "arrives" (m_visualActive tracks the flight).
    const bool on = !isNew && it.key() == m_visualActive;
#endif
    const QString iconKey = btn->property("iconKey").toString();
    const bool lightRail = BlopStyle::libraryIconRail().lightness() > 140;
    const QColor idleIcon =
        lightRail ? BlopStyle::paperInkMuted() : QColor(0xB8, 0xBE, 0xC9);
    if (it.key() == QLatin1String("account") && !m_avatar.isEmpty()) {
      // Avatar icon set separately.
    } else {
      btn->setIcon(glyph(iconKey, (on || isNew) ? m_accent : idleIcon,
                         UiScale::dp(20)));
    }
    if (on) {
#ifdef Q_OS_ANDROID
      btn->setStyleSheet(QStringLiteral(
          "QToolButton#LibraryIconRailBtn {"
          "  background: %1; border: none; border-radius: %3px;"
          "}"
          "QToolButton#LibraryIconRailBtn:hover {"
          "  background: %2;"
          "}")
                             .arg(onBg, onHover, QString::number(rad)));
#else
      // Blob paints the pill; hovering keeps only the icon accent.
      btn->setStyleSheet(QString());
#endif
    } else {
      btn->setStyleSheet(QString());
    }
  }
}
