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
#include <QVBoxLayout>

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
  // Card column: 8 left / 4 right so the 40 buttons + 36 logo center inside
  // the painted 48 card. Logo is vertically centered in the top-44 band.
  m_lay->setContentsMargins(UiScale::dp(8), UiScale::dp(4), UiScale::dp(4),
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
#ifdef Q_OS_ANDROID
  return UiScale::dp(48);
#else
  return UiScale::dp(60);
#endif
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
  m_active = id;
  refreshStyles();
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
  // Desktop shell: rail is a floating card on the dark frame. The card starts
  // under the 44 chrome band and stops 8 above the bottom, like the content
  // sheet and the nav card.
  p.fillRect(rect(), BlopShell::frameColor());
  p.setRenderHint(QPainter::Antialiasing, true);
  const int top = UiScale::dp(44);
  const int x = UiScale::dp(8);
  const int w = UiScale::dp(48);
  const int r = UiScale::dp(BlopShell::sheetRadiusDp());
  p.setPen(Qt::NoPen);
  p.setBrush(BlopShell::railCardColor());
  p.drawRoundedRect(QRectF(x, top, w, height() - top - UiScale::dp(8)), r, r);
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
  const QString onBg = accentRgba(m_accent, 0.18);
  const QString onHover = accentRgba(m_accent, 0.28);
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
    const bool on = !isNew && it.key() == m_active;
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
      btn->setStyleSheet(QStringLiteral(
          "QToolButton#LibraryIconRailBtn {"
          "  background: %1; border: none; border-radius: %3px;"
          "}"
          "QToolButton#LibraryIconRailBtn:hover {"
          "  background: %2;"
          "}")
                             .arg(onBg, onHover, QString::number(rad)));
    } else {
      btn->setStyleSheet(QString());
    }
  }
}
