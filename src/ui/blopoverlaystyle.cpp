#include "blopoverlaystyle.h"

#include "blop_theme.h"
#include "lucideicons.h"
#include "notechrome.h"
#include "uiscale.h"

#include <QApplication>
#include <QEvent>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QTimer>

namespace BlopOverlay {

namespace {

bool dark() { return BlopTheme::instance().isDark(); }
int dp(int v) { return UiScale::dp(v); }

} // namespace

// ---------------------------------------------------------------- Farben

QColor cardColor() { return BlopTheme::surfaceElevated(); }

QColor borderColor() {
  // Hairline: dunkel weiss 8 %, hell schwarz 8 %.
  return dark() ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 20);
}

QColor textPrimary() { return BlopTheme::textPrimary(); }
QColor textSecondary() { return BlopTheme::textSecondary(); }
QColor textMuted() { return BlopTheme::textTertiary(); }

QColor accent(Context ctx) {
  if (ctx == Context::Editor)
    return NoteChrome::accent();
  return BlopTheme::accentPrimary();
}

QColor accentText() { return QColor(0xFF, 0xFF, 0xFF); }

QColor accentSoft(Context ctx) {
  QColor c = accent(ctx);
  c.setAlpha(38);
  return c;
}

QColor accentBorder(Context ctx) {
  QColor c = accent(ctx);
  c.setAlpha(107);
  return c;
}

QColor hoverFill() {
  return dark() ? QColor(255, 255, 255, 15) : QColor(0, 0, 0, 13);
}

QColor pressFill() {
  return dark() ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 20);
}

QColor scrim() {
  return dark() ? QColor(0, 0, 0, 115) : QColor(0, 0, 0, 64);
}

QColor destructive() { return QColor(0xEF, 0x44, 0x44); }

QColor inputBg() { return BlopTheme::surfaceMuted(); }

QColor trackColor() { return borderColor(); }

// -------------------------------------------------------------- Painting

void paintCard(QPainter &p, const QRectF &rect, qreal radius) {
  p.setRenderHint(QPainter::Antialiasing, true);
  // Weicher Schatten: drei versetzte Passes unter der Karte.
  const int a0 = dark() ? 60 : 24;
  for (int i = 0; i < 3; ++i) {
    const qreal k = i + 1;
    QRectF sr = rect.adjusted(-k, -k * 0.5, k, k * 1.5);
    sr.translate(0, k * 1.2);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, a0 / (i + 1) / 2));
    p.drawRoundedRect(sr, radius + k, radius + k);
  }
  p.setPen(QPen(borderColor(), 1));
  p.setBrush(cardColor());
  p.drawRoundedRect(rect, radius, radius);
}

void paintScrim(QPainter &p, const QRect &rect, qreal progress) {
  QColor c = scrim();
  c.setAlphaF(c.alphaF() * progress);
  p.fillRect(rect, c);
}

QIcon glyphIcon(const QString &name, const QColor &ink, int px) {
  if (name.isEmpty() || px <= 0)
    return QIcon();
  const qreal dpr =
      qApp && qApp->primaryScreen() ? qApp->primaryScreen()->devicePixelRatio()
                                    : 1.0;
  QPixmap pm(QSizeF(px * dpr, px * dpr).toSize());
  pm.setDevicePixelRatio(dpr);
  pm.fill(Qt::transparent);
  {
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(px / 64.0, px / 64.0);
    if (!blopDrawLucideGlyph64(&p, name, ink))
      return QIcon();
  }
  return QIcon(pm);
}

// ------------------------------------------------------------- QSS-Bricks

QString css(const QColor &c) {
  if (c.alpha() == 255)
    return c.name(QColor::HexRgb);
  return QStringLiteral("rgba(%1,%2,%3,%4)")
      .arg(c.red())
      .arg(c.green())
      .arg(c.blue())
      .arg(QString::number(c.alphaF(), 'f', 3));
}

QString cardQss(const QString &selector, int radiusDp) {
  return QStringLiteral("%1 {"
                        "  background-color: %2;"
                        "  border: 1px solid %3;"
                        "  border-radius: %4px;"
                        "}")
      .arg(selector, css(cardColor()), css(borderColor()),
           QString::number(dp(radiusDp)));
}

QString buttonPrimaryQss(Context ctx) {
  const QString acc = css(accent(ctx));
  QColor hov = accent(ctx);
  hov = hov.darker(112);
  const QString dis = css(dark() ? QColor(255, 255, 255, 60)
                                 : QColor(0, 0, 0, 60));
  return QStringLiteral(
             "QPushButton {"
             "  background: %1; color: %2; border: none;"
             "  border-radius: %3px; padding: 0 %4px;"
             "  min-height: %5px; max-height: %5px; min-width: %6px;"
             "  font-size: 13px; font-weight: 600;"
             "}"
             "QPushButton:hover { background: %7; }"
             "QPushButton:pressed { background: %7; }"
             "QPushButton:disabled { background: %8; color: %9; }")
      .arg(acc, css(BlopTheme::textOnAccent()),
           QString::number(dp(kButtonRadiusDp)),
           QString::number(dp(kButtonPadXDP)),
           QString::number(dp(kButtonHeightDp)),
           QString::number(dp(kButtonMinWidthDp)),
           css(hov),
           css(dark() ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 22)),
           dis);
}

QString buttonSecondaryQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent; color: %1;"
             "  border: 1px solid %2;"
             "  border-radius: %3px; padding: 0 %4px;"
             "  min-height: %5px; max-height: %5px; min-width: %6px;"
             "  font-size: 13px; font-weight: 600;"
             "}"
             "QPushButton:hover { background: %7; }"
             "QPushButton:pressed { background: %8; }")
      .arg(css(textPrimary()), css(borderColor()),
           QString::number(dp(kButtonRadiusDp)),
           QString::number(dp(kButtonPadXDP)),
           QString::number(dp(kButtonHeightDp)),
           QString::number(dp(kButtonMinWidthDp)),
           css(hoverFill()), css(pressFill()));
}

QString buttonDestructiveQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: %1; color: #FFFFFF; border: none;"
             "  border-radius: %2px; padding: 0 %3px;"
             "  min-height: %4px; max-height: %4px; min-width: %5px;"
             "  font-size: 13px; font-weight: 600;"
             "}"
             "QPushButton:hover { background: #DC2626; }"
             "QPushButton:pressed { background: #B91C1C; }")
      .arg(css(destructive()), QString::number(dp(kButtonRadiusDp)),
           QString::number(dp(kButtonPadXDP)),
           QString::number(dp(kButtonHeightDp)),
           QString::number(dp(kButtonMinWidthDp)));
}

QString inputQss(Context ctx) {
  return QStringLiteral(
             "QLineEdit, QPlainTextEdit, QTextEdit, QComboBox, QSpinBox,"
             " QDoubleSpinBox {"
             "  background: %1; color: %2;"
             "  border: 1px solid %3; border-radius: %4px;"
             "  min-height: %5px; padding: 0 %6px; font-size: 13px;"
             "  selection-background-color: %7;"
             "}"
             "QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,"
             " QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {"
             "  border: 1px solid %8;"
             "}"
             "QComboBox::drop-down { border: none; width: %11px; }"
             "QComboBox::down-arrow {"
             "  image: url(:/assets/%13); width: 9px; height: 9px;"
             "}"
             "QComboBox QAbstractItemView {"
             "  background: %9; color: %2; border: 1px solid %3;"
             "  selection-background-color: %10;"
             "}"
             // Native Windows-Spinbuttons wirken wie Fremdkoerper: schmale
             // Buttons am rechten Rand mit Chevron-Glyphen statt Blockpfeilen.
             "QSpinBox::up-button, QDoubleSpinBox::up-button {"
             "  subcontrol-origin: border; subcontrol-position: top right;"
             "  width: %11px; border-left: 1px solid %3; background: transparent;"
             "  border-top-right-radius: %4px;"
             "}"
             "QSpinBox::down-button, QDoubleSpinBox::down-button {"
             "  subcontrol-origin: border; subcontrol-position: bottom right;"
             "  width: %11px; border-left: 1px solid %3; background: transparent;"
             "  border-bottom-right-radius: %4px;"
             "}"
             "QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,"
             " QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {"
             "  background: %10;"
             "}"
             "QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {"
             "  image: url(:/assets/%12); width: 8px; height: 8px;"
             "}"
             "QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {"
             "  image: url(:/assets/%13); width: 8px; height: 8px;"
             "}")
      .arg(css(inputBg()), css(textPrimary()), css(borderColor()),
           QString::number(dp(kInputRadiusDp)),
           QString::number(dp(kInputHeightDp)),
           QString::number(dp(10)),
           css(accentSoft(ctx)), css(accent(ctx)), css(cardColor()),
           css(hoverFill()), QString::number(dp(18)),
           BlopTheme::instance().isDark()
               ? QStringLiteral("chevron_up_dark.png")
               : QStringLiteral("chevron_up_light.png"),
           BlopTheme::instance().isDark()
               ? QStringLiteral("chevron_down_dark.png")
               : QStringLiteral("chevron_down_light.png"));
}

QString tabQss(Context ctx) {
  return QStringLiteral(
             "QTabWidget::pane { border: none; background: transparent; }"
             "QTabBar::tab {"
             "  background: transparent; color: %1; border: none;"
             "  border-bottom: 2px solid transparent;"
             "  padding: 8px 14px; font-size: 13px; font-weight: 600;"
             "}"
             "QTabBar::tab:hover { color: %2; }"
             "QTabBar::tab:selected {"
             "  color: %2; border-bottom: 2px solid %3;"
             "}")
      .arg(css(textSecondary()), css(textPrimary()), css(accent(ctx)));
}

QString segmentQss(Context ctx) {
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent; color: %1; border: 1px solid %2;"
             "  border-radius: %3px; padding: 6px 12px;"
             "  font-size: 13px; font-weight: 600;"
             "}"
             "QPushButton:hover { background: %4; color: %5; }"
             "QPushButton:checked {"
             "  background: %6; color: %7; border: 1px solid %8;"
             "}")
      .arg(css(textSecondary()), css(borderColor()),
           QString::number(dp(9)), css(hoverFill()), css(textPrimary()),
           css(accentSoft(ctx)), css(accent(ctx)), css(accentBorder(ctx)));
}

QString menuQss() {
  return QStringLiteral(
             "QMenu {"
             "  background-color: %1; border: 1px solid %2;"
             "  border-radius: %3px; padding: %4px;"
             "}"
             "QMenu::item {"
             "  background: transparent; color: %5;"
             "  padding: %6px %7px %6px %8px;"
             "  border-radius: %9px; font-size: 13px;"
             "  margin: 1px 0;"
             "}"
             "QMenu::item:selected { background: %10; }"
             "QMenu::item:disabled { color: %11; }"
             "QMenu::separator {"
             "  height: 1px; background: %2; margin: %12px %13px;"
             "}"
             "QMenu::icon { left: %14px; }"
             "QMenu::indicator {"
             "  width: 16px; height: 16px; left: %15px;"
             "}"
             "QMenu::right-arrow {"
             "  image: url(:/assets/%15); width: 14px; height: 14px;"
             "}")
      .arg(css(cardColor()), css(borderColor()),
           QString::number(dp(kMenuRadiusDp)), QString::number(dp(6)),
           css(textPrimary()), QString::number(dp(7)),
           QString::number(dp(10)), QString::number(dp(30)),
           QString::number(dp(8)), css(hoverFill()), css(textMuted()),
           QString::number(dp(6)), QString::number(dp(10)),
           QString::number(dp(8)), QString::number(dp(6)),
           BlopTheme::instance().isDark()
               ? QStringLiteral("chevron_right_dark.png")
               : QStringLiteral("chevron_right_light.png"));
}

QString sectionLabelQss() {
  return QStringLiteral(
             "QLabel {"
             "  color: %1; font-size: 10px; font-weight: 700;"
             "  letter-spacing: 0.5px; background: transparent; border: none;"
             "}")
      .arg(css(textMuted()));
}

QString titleQss() {
  return QStringLiteral(
             "QLabel { color: %1; font-size: 15px; font-weight: 600;"
             " background: transparent; border: none; }")
      .arg(css(textPrimary()));
}

QString labelQss() {
  return QStringLiteral(
             "QLabel { color: %1; font-size: 13px; background: transparent;"
             " border: none; }"
             "QLabel[class=\"secondary\"] { color: %2; font-size: 12px; }")
      .arg(css(textPrimary()), css(textSecondary()));
}

ButtonRowMetrics buttonRowMetrics() { return {dp(8), dp(14)}; }

namespace {

// Setzt das einheitliche Menue-QSS direkt auf jedes QMenu. Ein per-Widget-
// Stylesheet ist robust gegen spaetere qApp->setStyleSheet-Aufrufe (ein
// ans App-Stylesheet angehaengter Block wird von applyChromeTheme wieder
// ueberschrieben) und wird bei jedem Show mit den aktuellen Tokens neu
// gebacken — ein Theme-Wechsel zwischen zwei Oeffnungen ist damit immer
// korrekt. Menus mit eigenem Stylesheet (z. B. Android-Phone-QSS) bleiben
// unangetastet.
class MenuStyleFilter : public QObject {
 public:
  using QObject::QObject;
  bool eventFilter(QObject *obj, QEvent *ev) override {
    if (ev->type() == QEvent::Show) {
      if (auto *menu = qobject_cast<QMenu *>(obj)) {
        static const QString mark = QStringLiteral("/*BLOP_MENU_QSS*/");
        const QString cur = menu->styleSheet();
        if (cur.isEmpty() || cur.startsWith(mark))
          menu->setStyleSheet(mark + BlopOverlay::menuQss());
      }
    }
    return QObject::eventFilter(obj, ev);
  }
};

} // namespace

void installMenuStyle() {
  if (!qApp)
    return;
  static QObject *filter = nullptr;
  if (filter)
    return;
  filter = new MenuStyleFilter(qApp);
  qApp->installEventFilter(filter);
}

} // namespace BlopOverlay
