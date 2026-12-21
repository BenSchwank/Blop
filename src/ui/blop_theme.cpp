#include "blop_theme.h"

#include "UIStyles.h"
#include "blopstyle.h"
#include "uiscale.h"

#include <QApplication>
#include <QPalette>
#include <QRegularExpression>
#include <QSettings>
#include <QStyleHints>
#include <QTimer>

namespace {
constexpr const char *kSettingsOrg = "Blop";
constexpr const char *kSettingsApp = "BlopApp";
constexpr const char *kKeyMode = "ui/theme_mode";
constexpr const char *kKeyAccent = "ui/accent";
constexpr const char *kKeyFollowSystem = "ui/theme_follow_system";

// Accent palettes. Each tuple is (primary, hover, pressed). The accent
// border / subtle tints are derived at call-time via setAlpha to avoid
// repeating per-accent rows.
struct AccentPalette {
  QColor primary;
  QColor hover;
  QColor pressed;
};

AccentPalette paletteFor(BlopTheme::Accent a) {
  switch (a) {
  case BlopTheme::Accent::Blue:
    return {QColor(0x25, 0x63, 0xEB), QColor(0x3B, 0x82, 0xF6),
            QColor(0x1D, 0x4E, 0xD8)};
  case BlopTheme::Accent::Green:
    return {QColor(0x10, 0xB9, 0x81), QColor(0x34, 0xD3, 0x99),
            QColor(0x05, 0x96, 0x69)};
  case BlopTheme::Accent::Pink: // Rose
    return {QColor(0xF4, 0x3F, 0x5E), QColor(0xFB, 0x71, 0x85),
            QColor(0xE1, 0x1D, 0x48)};
  case BlopTheme::Accent::Orange:
    return {QColor(0xF5, 0x9E, 0x0B), QColor(0xFB, 0xBF, 0x24),
            QColor(0xD9, 0x77, 0x06)};
  case BlopTheme::Accent::Slate:
    return {QColor(0x47, 0x55, 0x69), QColor(0x64, 0x74, 0x8B),
            QColor(0x33, 0x41, 0x55)};
  case BlopTheme::Accent::Purple: // Violet
  default:
    return {QColor(0x7C, 0x3A, 0xED), QColor(0x8B, 0x5C, 0xF6),
            QColor(0x6D, 0x28, 0xD9)};
  }
}

QString rgba(const QColor &c) {
  return QStringLiteral("rgba(%1,%2,%3,%4)")
      .arg(c.red())
      .arg(c.green())
      .arg(c.blue())
      .arg(QString::number(c.alphaF(), 'f', 3));
}

QString hex(const QColor &c) { return c.name(QColor::HexRgb); }
} // namespace

BlopTheme &BlopTheme::instance() {
  static BlopTheme theme;
  return theme;
}

BlopTheme::BlopTheme() = default;

void applyTooltipStyle() {
  if (!qApp)
    return;
  const bool dark = BlopTheme::instance().isDark();
  // Colors come from the application palette so a theme switch never has
  // to rebuild the global style sheet -- a full qApp->setStyleSheet() can
  // crash inside Qt's scrollbar style animations on Windows.
  const QString tip = QStringLiteral(
      "QToolTip { border: 1px solid palette(mid); border-radius: 6px;"
      " padding: 4px 8px; font-size: 12px; }");
  const QString css = qApp->styleSheet();
  const QRegularExpression re(QStringLiteral("QToolTip\\s*\\{[^}]*\\}"));
  QString next = css;
  if (re.match(css).hasMatch())
    next.replace(re, tip);
  else if (css.isEmpty())
    next = tip;
  else
    next += QLatin1Char('\n') + tip;
  if (next != css)
    qApp->setStyleSheet(next);
  QPalette pal = qApp->palette();
  pal.setColor(QPalette::ToolTipBase,
               dark ? QColor(0x29, 0x29, 0x29) : QColor(0xFF, 0xFF, 0xFF));
  pal.setColor(QPalette::ToolTipText,
               dark ? QColor(0xF8, 0xFA, 0xFC) : QColor(0x11, 0x18, 0x27));
  qApp->setPalette(pal);
}

void BlopTheme::install() {
  if (m_installed)
    return;
  m_installed = true;
  QSettings s(kSettingsOrg, kSettingsApp);
  // First launch defaults to Dark + Purple. These are defaults only — an
  // explicit user choice under the keys below must always win. Do not call
  // setMode() at startup; that would overwrite the saved choice.
  m_followSystem = s.value(kKeyFollowSystem, false).toBool();
  m_mode = modeFromKey(s.value(kKeyMode, QStringLiteral("dark")).toString());
  m_accent =
      accentFromKey(s.value(kKeyAccent, QStringLiteral("purple")).toString());
  if (m_followSystem)
    applySystemModeIfFollowing();
  // Push the initial palette into UIStyles so existing callers (~42 sites)
  // see the right colors before any widget construction. Re-pushed on every
  // themeChanged signal below.
  UIStyles::refresh();
  applyTooltipStyle();
  QObject::connect(this, &BlopTheme::themeChanged, this, []() {
    UIStyles::refresh();
    // Deferred: a synchronous qApp->setStyleSheet() here can crash inside
    // Qt's scrollbar style animation while scrollbars are mid-animation
    // (seen as SIGSEGV in QScrollbarStyleAnimation::qt_metacall).
    QTimer::singleShot(0, qApp, []() { applyTooltipStyle(); });
  });
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  if (qApp && qApp->styleHints()) {
    QObject::connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged, this,
                     [this](Qt::ColorScheme) { applySystemModeIfFollowing(); });
  }
#endif
}

void BlopTheme::setMode(Mode m) {
  if (m_followSystem) {
    m_followSystem = false;
    QSettings(kSettingsOrg, kSettingsApp).setValue(kKeyFollowSystem, false);
  }
  if (m == m_mode)
    return;
  m_mode = m;
  clearThemedCache();
  QSettings(kSettingsOrg, kSettingsApp).setValue(kKeyMode, modeKey(m));
  emit themeChanged();
}

void BlopTheme::setFollowSystem(bool on) {
  if (m_followSystem == on) {
    if (on)
      applySystemModeIfFollowing();
    return;
  }
  m_followSystem = on;
  QSettings(kSettingsOrg, kSettingsApp).setValue(kKeyFollowSystem, on);
  if (on)
    applySystemModeIfFollowing();
  else
    emit themeChanged();
}

void BlopTheme::applySystemModeIfFollowing() {
  if (!m_followSystem || !qApp || !qApp->styleHints())
    return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  const Qt::ColorScheme scheme = qApp->styleHints()->colorScheme();
  const Mode next =
      (scheme == Qt::ColorScheme::Light) ? Mode::Light : Mode::Dark;
#else
  // Qt < 6.5: no ColorScheme API — keep current mode.
  const Mode next = m_mode;
#endif
  if (next == m_mode)
    return;
  m_mode = next;
  clearThemedCache();
  // Persist resolved mode for cold start before follow flag is applied.
  QSettings(kSettingsOrg, kSettingsApp).setValue(kKeyMode, modeKey(m_mode));
  emit themeChanged();
}

void BlopTheme::setAccent(Accent a) {
  if (a == m_accent)
    return;
  m_accent = a;
  clearThemedCache();
  QSettings(kSettingsOrg, kSettingsApp).setValue(kKeyAccent, accentKey(a));
  emit accentChanged();
  emit themeChanged();
}

QString BlopTheme::modeKey(Mode m) {
  return m == Mode::Light ? QStringLiteral("light") : QStringLiteral("dark");
}

BlopTheme::Mode BlopTheme::modeFromKey(const QString &k) {
  return k.compare(QStringLiteral("light"), Qt::CaseInsensitive) == 0
             ? Mode::Light
             : Mode::Dark;
}

QString BlopTheme::accentKey(Accent a) {
  switch (a) {
  case Accent::Blue:
    return QStringLiteral("blue");
  case Accent::Green:
    return QStringLiteral("green");
  case Accent::Pink:
    return QStringLiteral("pink");
  case Accent::Orange:
    return QStringLiteral("orange");
  case Accent::Slate:
    return QStringLiteral("slate");
  case Accent::Purple:
  default:
    return QStringLiteral("purple");
  }
}

BlopTheme::Accent BlopTheme::accentFromKey(const QString &k) {
  if (k.compare(QStringLiteral("blue"), Qt::CaseInsensitive) == 0)
    return Accent::Blue;
  if (k.compare(QStringLiteral("green"), Qt::CaseInsensitive) == 0)
    return Accent::Green;
  if (k.compare(QStringLiteral("pink"), Qt::CaseInsensitive) == 0 ||
      k.compare(QStringLiteral("rose"), Qt::CaseInsensitive) == 0)
    return Accent::Pink;
  if (k.compare(QStringLiteral("orange"), Qt::CaseInsensitive) == 0)
    return Accent::Orange;
  if (k.compare(QStringLiteral("slate"), Qt::CaseInsensitive) == 0)
    return Accent::Slate;
  return Accent::Purple;
}

// =====================================================================
// Color tokens
// =====================================================================

QColor BlopTheme::surfaceBackground() {
  // Light: Obsidian-like #FAFAFA (no purple wash). Dark: never pure black.
  return instance().isDark() ? QColor(0x18, 0x18, 0x18) : QColor(0xFA, 0xFA, 0xFA);
}

QColor BlopTheme::surfaceBase() {
  return instance().isDark() ? QColor(0x20, 0x20, 0x20) : QColor(0xFF, 0xFF, 0xFF);
}

QColor BlopTheme::surfaceElevated() {
  // Note cards: float above the library desk.
  return instance().isDark() ? QColor(0x2E, 0x2E, 0x2E) : QColor(0xFF, 0xFF, 0xFF);
}

QColor BlopTheme::surfaceMuted() {
  return instance().isDark() ? QColor(0x44, 0x44, 0x44) : QColor(0xEB, 0xEB, 0xEB);
}

QColor BlopTheme::surfaceInverse() {
  return instance().isDark() ? QColor(0xFA, 0xFA, 0xFA) : QColor(0x18, 0x18, 0x18);
}

QColor BlopTheme::textPrimary() {
  return instance().isDark() ? QColor(0xF4, 0xF5, 0xF7) : QColor(0x22, 0x22, 0x22);
}

QColor BlopTheme::textSecondary() {
  return instance().isDark() ? QColor(0xAB, 0xAB, 0xAB) : QColor(0x6B, 0x6B, 0x6B);
}

QColor BlopTheme::textTertiary() {
  return instance().isDark() ? QColor(0x85, 0x85, 0x85) : QColor(0x8A, 0x8A, 0x8A);
}

QColor BlopTheme::textOnAccent() { return QColor(0xFF, 0xFF, 0xFF); }

QColor BlopTheme::accentPrimary() {
  return paletteFor(instance().m_accent).primary;
}

QColor BlopTheme::accentColor(Accent a) { return paletteFor(a).primary; }

QVector<BlopTheme::AccentSwatch> BlopTheme::accentColors() {
  return {{Accent::Blue, paletteFor(Accent::Blue).primary,
           QStringLiteral("Blau")},
          {Accent::Purple, paletteFor(Accent::Purple).primary,
           QStringLiteral("Violett")},
          {Accent::Green, paletteFor(Accent::Green).primary,
           QStringLiteral("Grün")},
          {Accent::Orange, paletteFor(Accent::Orange).primary,
           QStringLiteral("Orange")},
          {Accent::Pink, paletteFor(Accent::Pink).primary,
           QStringLiteral("Rose")},
          {Accent::Slate, paletteFor(Accent::Slate).primary,
           QStringLiteral("Schiefer")}};
}

QColor BlopTheme::accentHover() {
  return paletteFor(instance().m_accent).hover;
}

QColor BlopTheme::accentPressed() {
  return paletteFor(instance().m_accent).pressed;
}

QColor BlopTheme::accentSubtle() {
  QColor c = accentPrimary();
  c.setAlpha(instance().isDark() ? 38 : 28); // ~15% dark / 11% light
  return c;
}

QColor BlopTheme::accentBorder() {
  QColor c = accentPrimary();
  c.setAlpha(instance().isDark() ? 107 : 80); // 42% / 31%
  return c;
}

QColor BlopTheme::borderDefault() {
  // Dark: neutral white ~16% — card hairline, same job as light #E4E7EE.
  return instance().isDark() ? QColor(245, 245, 245, 41)
                             : QColor(24, 24, 24, 31);
}

QColor BlopTheme::borderSubtle() {
  // Dark: neutral white ~14% — soft card hairline over desk.
  return instance().isDark() ? QColor(245, 245, 245, 36)
                             : QColor(24, 24, 24, 18);
}

QColor BlopTheme::borderStrong() {
  return instance().isDark() ? QColor(255, 255, 255, 64)
                             : QColor(24, 24, 24, 64);
}

QColor BlopTheme::shadowColor() {
  return instance().isDark() ? QColor(0, 0, 0, 180) : QColor(24, 24, 24, 64);
}

QColor BlopTheme::scrimColor() {
  // Light: --backdrop rgba(15,15,15,0.4). Dark: ~45% black veil.
  return instance().isDark() ? QColor(0, 0, 0, 115)
                             : QColor(15, 15, 15, 102);
}

// =====================================================================
// QSS bricks
// =====================================================================

QString BlopTheme::cardQss(const QString &selectorObjectName) {
  const QString sel = selectorObjectName.isEmpty()
                          ? QStringLiteral("QWidget")
                          : QStringLiteral("QWidget#%1").arg(selectorObjectName);
  return QStringLiteral(
             "%1 {"
             "  background: %2;"
             "  border: 1px solid %3;"
             "  border-radius: %4px;"
             "}")
      .arg(sel, hex(surfaceElevated()), rgba(borderDefault()),
           QString::number(r16));
}

QString BlopTheme::bottomSheetQss(const QString &selectorObjectName) {
  const QString sel = selectorObjectName.isEmpty()
                          ? QStringLiteral("QWidget")
                          : QStringLiteral("QWidget#%1").arg(selectorObjectName);
  return QStringLiteral(
             "%1 {"
             "  background: %2;"
             "  border-top: 1px solid %3;"
             "  border-left: 1px solid %3;"
             "  border-right: 1px solid %3;"
             "  border-top-left-radius: %4px;"
             "  border-top-right-radius: %4px;"
             "  border-bottom-left-radius: 0px;"
             "  border-bottom-right-radius: 0px;"
             "}")
      .arg(sel, hex(surfaceElevated()), rgba(borderDefault()),
           QString::number(r24));
}

QString BlopTheme::primaryButtonQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: %1;"
             "  color: %2;"
             "  border: none;"
             "  border-radius: %3px;"
             "  padding: 10px 18px;"
             "  font-weight: 600;"
             "  min-height: %8px;"
             "}"
             "QPushButton:hover { background: %4; }"
             "QPushButton:pressed { background: %5; }"
             "QPushButton:disabled { background: %6; color: %7; }")
      .arg(hex(accentPrimary()), hex(textOnAccent()), QString::number(r8),
           hex(accentHover()), hex(accentPressed()), rgba(surfaceMuted()),
           rgba(textTertiary()),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp())));
}

QString BlopTheme::secondaryButtonQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent;"
             "  color: %1;"
             "  border: 1px solid %2;"
             "  border-radius: %3px;"
             "  padding: 10px 18px;"
             "  font-weight: 600;"
             "  min-height: %6px;"
             "}"
             "QPushButton:hover { background: %4; }"
             "QPushButton:pressed { background: %5; }")
      .arg(hex(textPrimary()), rgba(borderDefault()), QString::number(r8),
           rgba(accentSubtle()), rgba(borderDefault()),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp())));
}

QString BlopTheme::tertiaryButtonQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent;"
             "  color: %1;"
             "  border: none;"
             "  border-radius: %2px;"
             "  padding: 10px 18px;"
             "  font-weight: 500;"
             "  min-height: %5px;"
             "}"
             "QPushButton:hover { background: %3; }"
             "QPushButton:pressed { background: %4; }")
      .arg(hex(textPrimary()), QString::number(r8), rgba(accentSubtle()),
           rgba(borderSubtle()),
           QString::number(UiScale::dp(BlopStyle::touchTargetMinDp())));
}

QString BlopTheme::menuFrameQss(const QString &selectorObjectName) {
  return QStringLiteral(
             "QFrame#%1 {"
             "  background: %2;"
             "  border: 1px solid %3;"
             "  border-radius: %4px;"
             "}")
      .arg(selectorObjectName, hex(surfaceElevated()), rgba(borderSubtle()),
           QString::number(r12));
}

QString BlopTheme::menuItemQss() {
  return QStringLiteral(
             "QPushButton {"
             "  background: transparent;"
             "  color: %1;"
             "  border: none;"
             "  text-align: left;"
             "  padding: 10px 22px;"
             "  font-size: 13px;"
             "  font-weight: 500;"
             "  border-radius: %2px;"
             "}"
             "QPushButton:hover { background: %3; }"
             "QPushButton:pressed { background: %4; }")
      .arg(hex(textPrimary()), QString::number(r8), rgba(accentSubtle()),
           rgba(borderSubtle()));
}

QString BlopTheme::menuSeparatorQss() {
  return QStringLiteral(
             "QFrame {"
             "  background: %1;"
             "  border: none;"
             "  max-height: 1px;"
             "  min-height: 1px;"
             "  margin: 6px 12px;"
             "}")
      .arg(rgba(borderDefault()));
}

QString BlopTheme::inputQss() {
  return QStringLiteral(
             "QLineEdit, QPlainTextEdit, QTextEdit {"
             "  background: %1;"
             "  color: %2;"
             "  border: 1px solid %3;"
             "  border-radius: %4px;"
             "  padding: 8px 12px;"
             "  selection-background-color: %5;"
             "  selection-color: %6;"
             "}"
             "QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus {"
             "  border: 1px solid %7;"
             "}")
      .arg(hex(surfaceMuted()), hex(textPrimary()), rgba(borderDefault()),
           QString::number(r12), hex(accentPrimary()), hex(textOnAccent()),
           hex(accentPrimary()));
}

QString BlopTheme::tabBarQss() {
  return QStringLiteral(
             "QTabBar::tab {"
             "  background: transparent;"
             "  color: %1;"
             "  padding: 8px 18px;"
             "  border-bottom: 2px solid transparent;"
             "  font-weight: 500;"
             "}"
             "QTabBar::tab:selected {"
             "  color: %2;"
             "  border-bottom: 2px solid %3;"
             "}"
             "QTabBar::tab:hover { color: %4; }"
             "QTabWidget::pane { border: none; background: transparent; }")
      .arg(hex(textSecondary()), hex(textPrimary()), hex(accentPrimary()),
           hex(textPrimary()));
}

QString BlopTheme::scrimQss(const QString &objectName) {
  return QStringLiteral(
             "QWidget#%1 { background: %2; }")
      .arg(objectName, rgba(scrimColor()));
}

// =====================================================================
// themed() -- bulk-replace dark-surface hex values in a raw QSS string
// =====================================================================
namespace {
// Source -> target-color-getter. Ordered LONGEST-FIRST so the 6-char
// forms always match before any 3-char prefix (we never use 3-char
// hex in this map but it's still safer). Case-insensitive replace.
struct SurfaceHex {
  const char *from;
  QColor (*to)();
};

// Backgrounds (page-level)
const SurfaceHex kBackgroundHex[] = {
    {"#0B0B1A", BlopTheme::surfaceBackground},
    {"#0B0912", BlopTheme::surfaceBackground}, // title bar / sidebar chrome
    {"#0D0B14", BlopTheme::surfaceBackground},
    {"#000000", BlopTheme::surfaceBackground},
    {"#0D0D12", BlopTheme::surfaceBackground},
    {"#0C0D17", BlopTheme::surfaceBackground},
    {"#0F111A", BlopTheme::surfaceBase}, // sidebar/header chrome
};

// Cards / sidebar / panel surfaces
const SurfaceHex kSurfaceBaseHex[] = {
    {"#14121F", BlopTheme::surfaceBase},
    {"#1A1A24", BlopTheme::surfaceBase},
    {"#1A1B2E", BlopTheme::surfaceBase},
    {"#1E1E1E", BlopTheme::surfaceBase},
    {"#1E1E2E", BlopTheme::surfaceBase},
    {"#161423", BlopTheme::surfaceBase},
};

// Elevated interactive surfaces (hover/list rows)
const SurfaceHex kSurfaceElevatedHex[] = {
    {"#1A1829", BlopTheme::surfaceElevated},
    {"#1C1A29", BlopTheme::surfaceElevated},
    {"#1C1A2A", BlopTheme::surfaceElevated},
};

// Inputs / muted backgrounds
const SurfaceHex kSurfaceMutedHex[] = {
    {"#121212", BlopTheme::surfaceMuted},
    {"#252526", BlopTheme::surfaceMuted},
    {"#2A2640", BlopTheme::surfaceMuted},
    {"#262237", BlopTheme::surfaceMuted},
    {"#2d2b42", BlopTheme::surfaceMuted},
    // v3.18.1: weitere Alt-Hexes aus profileeditordialog/editoroverlays
    {"#2D2D30", BlopTheme::surfaceMuted},
    {"#2A2C42", BlopTheme::surfaceMuted},
    // Hover-Stufen der obigen Flächen -> elevated
    {"#3E3E42", BlopTheme::surfaceElevated},
    {"#353756", BlopTheme::surfaceElevated},
    {"#312C45", BlopTheme::surfaceElevated},
    {"#3a3754", BlopTheme::surfaceElevated},
};

// Border default
const SurfaceHex kBorderHex[] = {
    {"#201E2E", BlopTheme::borderDefault},
    {"#2C2940", BlopTheme::borderDefault},
    {"#3A3550", BlopTheme::borderDefault},
    {"#3A3A48", BlopTheme::borderDefault},
};

// Text primary (high-contrast on dark)
const SurfaceHex kTextPrimaryHex[] = {
    {"#E0E0E0", BlopTheme::textPrimary},
    {"#E8E4FF", BlopTheme::textPrimary},
    {"#ECEEFD", BlopTheme::textPrimary},
    {"#F2F1FF", BlopTheme::textPrimary},
    {"#F4F2FF", BlopTheme::textPrimary},
    {"#F4F5FB", BlopTheme::textPrimary},
    {"#DCDCFF", BlopTheme::textPrimary},
    {"#E6E4FF", BlopTheme::textPrimary},
    {"#E8E8FF", BlopTheme::textPrimary},
    {"#E8E6F4", BlopTheme::textPrimary},
    {"#E8EAFF", BlopTheme::textPrimary},
    {"#EEF4FF", BlopTheme::textPrimary},
    {"#F0EEFF", BlopTheme::textPrimary},
    {"#E0DBFF", BlopTheme::textPrimary},
    {"#E6E4F0", BlopTheme::textPrimary},
};

// Text secondary / tertiary (muted)
const SurfaceHex kTextSecondaryHex[] = {
    {"#A09FB8", BlopTheme::textSecondary},
    {"#A0A0C8", BlopTheme::textSecondary},
    {"#A7ACBB", BlopTheme::textSecondary},
    {"#C8C4E8", BlopTheme::textSecondary},
    {"#C8CDDC", BlopTheme::textSecondary},
    {"#D6DDF4", BlopTheme::textSecondary},
    {"#D8DEF2", BlopTheme::textSecondary},
    {"#D8DBE8", BlopTheme::textSecondary},
    {"#D8D5FF", BlopTheme::textSecondary},
    {"#DDD8FF", BlopTheme::textSecondary},
    {"#D8D4F5", BlopTheme::textSecondary},
    {"#A8B0DA", BlopTheme::textSecondary},
    {"#888888", BlopTheme::textSecondary},
    {"#aaaaaa", BlopTheme::textSecondary},
};

// 3-char text/border hex (apply LAST so longer hex doesn't get truncated).
// Common QSS shorthand colors used across the codebase as text or border
// hints. #FFF/white intentionally NOT mapped -- it's frequently the text
// color on accent buttons where it should stay legible in both themes.
const SurfaceHex kTextShortHex[] = {
    {"#DDD", BlopTheme::textPrimary},
    {"#ddd", BlopTheme::textPrimary},
    {"#CCC", BlopTheme::textPrimary},
    {"#ccc", BlopTheme::textPrimary},
    {"#BBB", BlopTheme::textSecondary},
    {"#bbb", BlopTheme::textSecondary},
    {"#AAA", BlopTheme::textSecondary},
    {"#aaa", BlopTheme::textSecondary},
    {"#999", BlopTheme::textSecondary},
    {"#888", BlopTheme::textSecondary},
    {"#777", BlopTheme::textTertiary},
    {"#666", BlopTheme::textTertiary},
    {"#555", BlopTheme::borderDefault},
    {"#444", BlopTheme::borderDefault},
    {"#333", BlopTheme::borderDefault},
};
} // namespace

// =====================================================================
// Typography (M3 type scale)
// =====================================================================
namespace {
// Conservative sizes — chosen to be close to existing hardcoded values
// in the codebase so adopting tokens causes minimal layout shift. Real
// M3 spec sizes are larger; iterate later once layouts have been
// audited surface by surface.
struct TypeSpec {
  int pixelSize;
  int weight; // QFont::Weight raw value (100..900)
  qreal letterSpacingPx;
};

TypeSpec specFor(BlopTheme::TextRole r) {
  using TR = BlopTheme::TextRole;
  switch (r) {
  case TR::DisplayLarge:
    return {44, QFont::Normal, 0.0};
  case TR::DisplayMedium:
    return {36, QFont::Normal, 0.0};
  case TR::DisplaySmall:
    return {28, QFont::Normal, 0.0};
  case TR::HeadlineLarge:
    return {24, QFont::DemiBold, 0.0};
  case TR::HeadlineMedium:
    return {20, QFont::DemiBold, 0.0};
  case TR::HeadlineSmall:
    return {17, QFont::DemiBold, 0.0};
  case TR::TitleLarge:
    return {16, QFont::DemiBold, 0.0};
  case TR::TitleMedium:
    return {14, QFont::DemiBold, 0.15};
  case TR::TitleSmall:
    return {13, QFont::Medium, 0.1};
  case TR::BodyLarge:
    return {15, QFont::Normal, 0.15};
  case TR::BodyMedium:
    return {14, QFont::Normal, 0.25};
  case TR::BodySmall:
    return {12, QFont::Normal, 0.4};
  case TR::LabelLarge:
    return {13, QFont::Medium, 0.1};
  case TR::LabelMedium:
    return {12, QFont::Medium, 0.5};
  case TR::LabelSmall:
    return {11, QFont::Medium, 0.5};
  }
  return {14, QFont::Normal, 0.0};
}
} // namespace

QFont BlopTheme::font(TextRole role) {
  const TypeSpec s = specFor(role);
  QFont f = qApp ? qApp->font() : QFont();
  f.setPixelSize(s.pixelSize);
  f.setWeight(static_cast<QFont::Weight>(s.weight));
  if (s.letterSpacingPx != 0.0)
    f.setLetterSpacing(QFont::AbsoluteSpacing, s.letterSpacingPx);
  return f;
}

QString BlopTheme::typeQss(TextRole role) {
  const TypeSpec s = specFor(role);
  return QStringLiteral("font-size: %1px; font-weight: %2;")
      .arg(s.pixelSize)
      .arg(s.weight);
}

namespace {
// v3.17.5: memoization for BlopTheme::themed(). Cleared on every theme/
// accent change via clearThemedCache() invoked from setMode/setAccent.
QHash<QPair<int, QString>, QString> s_themedCache;
} // namespace

void BlopTheme::clearThemedCache() { s_themedCache.clear(); }

QString BlopTheme::themed(const QString &rawQss) {
  // Memoize per (mode, accent, rawQss). Light-mode does ~50
  // case-insensitive QString::replace + 1 regex per call -- with 16 calls
  // per Settings-Dialog open that's ~800 replaces over multi-KB strings.
  // The cache is keyed on the full raw string (safe against dynamic
  // arg()-built QSS), and invalidated whenever the user flips theme or
  // accent.
  const int key = static_cast<int>(instance().m_mode) * 10 +
                  static_cast<int>(instance().m_accent);
  const auto cacheKey = qMakePair(key, rawQss);
  if (auto it = s_themedCache.constFind(cacheKey);
      it != s_themedCache.constEnd())
    return *it;

  QString out = rawQss;

  // Phase 0: replace legacy Blop purple (#7C5CFC / #957AFF / #9B79FF and
  // rgba(124,92,252,…)) with the active accent. Runs in BOTH dark and
  // light mode so no purple survives an accent flip.
  {
    const QColor acc = accentPrimary();
    const QColor accHover = accentHover();
    out.replace(QLatin1String("#7C5CFC"), acc.name(QColor::HexRgb),
                Qt::CaseInsensitive);
    out.replace(QLatin1String("#957AFF"), accHover.name(QColor::HexRgb),
                Qt::CaseInsensitive);
    out.replace(QLatin1String("#9B79FF"), accHover.name(QColor::HexRgb),
                Qt::CaseInsensitive);
    static const QRegularExpression purpleRgbaRe(
        QStringLiteral(
            R"(rgba\(\s*124\s*,\s*92\s*,\s*252\s*,\s*([0-9.]+)\s*\))"));
    out.replace(purpleRgbaRe,
               QStringLiteral("rgba(%1,%2,%3,\\1)")
                   .arg(acc.red())
                   .arg(acc.green())
                   .arg(acc.blue()));
    static const QRegularExpression purple2RgbaRe(
        QStringLiteral(
            R"(rgba\(\s*94\s*,\s*92\s*,\s*230\s*,\s*([0-9.]+)\s*\))"));
    out.replace(purple2RgbaRe,
               QStringLiteral("rgba(%1,%2,%3,\\1)")
                   .arg(acc.red())
                   .arg(acc.green())
                   .arg(acc.blue()));
  }

  // Dark mode: the remaining hardcoded hex values ARE the dark palette;
  // shipping them unchanged keeps zero visual diff for the bulk of users.
  if (instance().isDark()) {
    s_themedCache.insert(cacheKey, out);
    return out;
  }

  // Phase 1: invert subtle white-on-dark overlays to black-on-light so
  // hover/border tints remain visible. Uses regex to capture the alpha
  // and rebuild with the same alpha but inverted color channel.
  // Matches both `rgba(255,255,255,0.06)` and `rgba(255, 255, 255, 0.06)`.
  static const QRegularExpression whiteTintRe(
      QStringLiteral(R"(rgba\(\s*255\s*,\s*255\s*,\s*255\s*,\s*([0-9.]+)\s*\))"));
  out.replace(whiteTintRe, QStringLiteral("rgba(0,0,0,\\1)"));

  // v3.18.1: recurring rgba() tints outside the hex tables. Light lavender
  // text tones map to text tokens, dark glass surfaces map to surface
  // tokens -- alpha is preserved in both cases so overlays keep their
  // translucency.
  struct TintMap {
    QRegularExpression re;
    QColor (*to)();
  };
  static const TintMap kTintMaps[] = {
      // Muted lavender/slate text on dark
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*232\s*,\s*228\s*,\s*255\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*180\s*,\s*178\s*,\s*200\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*160\s*,\s*168\s*,\s*195\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*200\s*,\s*205\s*,\s*225\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*180\s*,\s*186\s*,\s*210\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*180\s*,\s*188\s*,\s*215\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*180\s*,\s*188\s*,\s*210\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*196\s*,\s*202\s*,\s*224\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*200\s*,\s*208\s*,\s*235\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textSecondary},
      // High-contrast lavender text
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*225\s*,\s*230\s*,\s*246\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textPrimary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*235\s*,\s*237\s*,\s*245\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textPrimary},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*236\s*,\s*239\s*,\s*248\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::textPrimary},
      // Dark glass surfaces (overlay cards / inputs)
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*18\s*,\s*21\s*,\s*32\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceBase},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*22\s*,\s*24\s*,\s*36\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceMuted},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*24\s*,\s*26\s*,\s*38\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceElevated},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*30\s*,\s*34\s*,\s*50\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceMuted},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*44\s*,\s*49\s*,\s*72\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceElevated},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*55\s*,\s*58\s*,\s*78\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceMuted},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*28\s*,\s*30\s*,\s*46\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceElevated},
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*40\s*,\s*42\s*,\s*60\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::surfaceMuted},
      // Quiet hairlines used by settings cards / search / lists
      {QRegularExpression(QStringLiteral(
           R"(rgba\(\s*120\s*,\s*130\s*,\s*160\s*,\s*([0-9.]+)\s*\))")),
       BlopTheme::borderDefault},
  };
  for (const TintMap &tm : kTintMaps) {
    const QColor c = tm.to();
    out.replace(tm.re, QStringLiteral("rgba(%1,%2,%3,\\1)")
                           .arg(c.red())
                           .arg(c.green())
                           .arg(c.blue()));
  }

  // Phase 2: surface/text hex swap. Longer-first lists run before
  // shorter so 6-char forms always win over 3-char prefixes.
  auto applyMap = [&out](const SurfaceHex *map, size_t n) {
    for (size_t i = 0; i < n; ++i) {
      out.replace(QLatin1String(map[i].from),
                  map[i].to().name(QColor::HexRgb),
                  Qt::CaseInsensitive);
    }
  };
  applyMap(kBackgroundHex, sizeof(kBackgroundHex) / sizeof(SurfaceHex));
  applyMap(kSurfaceBaseHex, sizeof(kSurfaceBaseHex) / sizeof(SurfaceHex));
  applyMap(kSurfaceElevatedHex,
           sizeof(kSurfaceElevatedHex) / sizeof(SurfaceHex));
  applyMap(kSurfaceMutedHex, sizeof(kSurfaceMutedHex) / sizeof(SurfaceHex));
  applyMap(kBorderHex, sizeof(kBorderHex) / sizeof(SurfaceHex));
  applyMap(kTextPrimaryHex, sizeof(kTextPrimaryHex) / sizeof(SurfaceHex));
  applyMap(kTextSecondaryHex,
           sizeof(kTextSecondaryHex) / sizeof(SurfaceHex));
  // 3-char codes LAST so we don't truncate longer matches.
  applyMap(kTextShortHex, sizeof(kTextShortHex) / sizeof(SurfaceHex));

  s_themedCache.insert(cacheKey, out);
  return out;
}
