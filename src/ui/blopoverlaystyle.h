#pragma once

#include <QColor>
#include <QString>

class QIcon;
class QPainter;
class QRect;
class QRectF;

/// Einheitliches Design-Token-Set fuer alle Overlays der Desktop-App:
/// Menus, Popovers, Dialoge, Modals. Farben kommen aus den bestehenden
/// BlopTheme-/NoteChrome-Tokens — zwei Kontexte:
///   Shell  → Akzent = BlopTheme (Standard: Lila)   — Library, Dashboard…
///   Editor → Akzent = NoteChrome #5B9DFF           — alles aus dem Editor
namespace BlopOverlay {

enum class Context { Shell, Editor };

// ---------------------------------------------------------------- Farben
QColor cardColor();    // floating 14dp card surface (dark #2E2E2E / white)
QColor borderColor();  // hairline (dark ~w/8 %, light ~b/8 %)
QColor textPrimary();
QColor textSecondary();
QColor textMuted();
QColor accent(Context ctx = Context::Shell);
QColor accentText();                              // Text auf Akzent-Fuellung
QColor accentSoft(Context ctx = Context::Shell);   // ~15 % Fuellung
QColor accentBorder(Context ctx = Context::Shell); // ~42 % Rand
QColor hoverFill();    // dark white 6 % / light black 5 %
QColor pressFill();
QColor scrim();        // dark black 45 % / light black 25 %
QColor destructive();  // #EF4444
QColor inputBg();      // muted input surface
QColor trackColor();   // Fortschritts-/Slider-Track (hairline)

// ------------------------------------------------------------- Geometrie
constexpr int kMenuRadiusDp = 12;
constexpr int kPopoverRadiusDp = 14;
constexpr int kDialogRadiusDp = 16;
constexpr int kButtonHeightDp = 36;
constexpr int kButtonRadiusDp = 10;
constexpr int kButtonMinWidthDp = 96;
constexpr int kButtonPadXDP = 16;
constexpr int kInputHeightDp = 36;
constexpr int kInputRadiusDp = 10;

// -------------------------------------------------------------- Painting
/// Karte mit weichem Schatten + 1px Hairline.
void paintCard(QPainter &p, const QRectF &rect, qreal radius);
/// Thematischer Backdrop (scrim) mit Fade-Fortschritt.
void paintScrim(QPainter &p, const QRect &rect, qreal progress = 1.0);
/// Lucide-Glyph als QIcon rendern (leer bei unbekanntem Namen).
QIcon glyphIcon(const QString &name, const QColor &ink, int px);

// ------------------------------------------------------------- QSS-Bricks
/// QColor als CSS-Farbe (Hex oder rgba()).
QString css(const QColor &c);
/// Karten-QSS fuer einen Selector, z. B. "#MeinDialog {…}".
QString cardQss(const QString &selector, int radiusDp = kDialogRadiusDp);
QString buttonPrimaryQss(Context ctx = Context::Shell);
QString buttonSecondaryQss();
/// Rot gefuellter Primaer-Button (Loesch-Bestaetigung).
QString buttonDestructiveQss();
QString inputQss(Context ctx = Context::Shell);
/// QTabWidget/QTabBar — Akzent-Unterstrich beim aktiven Tab.
QString tabQss(Context ctx = Context::Shell);
/// Segmented-Button-Zeile (checked = Akzent).
QString segmentQss(Context ctx = Context::Shell);
/// Komplettes Stylesheet fuer QMenu — gleiches Aussehen wie
/// BlopInWindowMenu.
QString menuQss();
/// 10px bold uppercase muted — Abschnittstitel.
QString sectionLabelQss();
/// 15px semibold — Dialog-Titel.
QString titleQss();
/// Basis-Label-Typografie (13px body / 12px secondary via class).
QString labelQss();
/// Standard-Buttonzeile rechtsbuendig (Layout-Margins).
struct ButtonRowMetrics {
  int spacing;
  int marginTop;
};
ButtonRowMetrics buttonRowMetrics();

/// App-weites QMenu-Styling installieren (wird bei themeChanged
/// erneuert). Einmal nach QApplication/Theme-Install aufrufen.
void installMenuStyle();

} // namespace BlopOverlay
