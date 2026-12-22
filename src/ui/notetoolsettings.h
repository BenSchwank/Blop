#pragma once

#include "ToolMode.h"
#include "ToolSettings.h"

#include <QColor>
#include <QString>
#include <QVector>

/// Semantische Schnell-Einstellungen pro Werkzeug. Jede Toolbar (Radial-Ringe,
/// Leisten-Popup, Science) baut ihre Einstellungs-UI aus diesem Modell, damit
/// ein Radierer nur Radierer-Optionen zeigt, Text nur Text-Optionen usw.
namespace NoteToolSettings {

enum class Kind {
  Color,   ///< Farbpunkte
  Size,    ///< Punktgroessen als Staerke
  Choice,  ///< Segment-Chips (eine Wahl aus n)
  Toggle,  ///< Schalter; jede Option traegt ihren eigenen Config-Key
  Slider   ///< Stufenloser Wert (minV..maxV), z.B. Deckkraft
};

struct Opt {
  QString label;    ///< "5 pt", "Pixel", "Gelb"
  QString key;      ///< Toggle: eigener Config-Key (sonst Gruppen-Key)
  QColor swatch;    ///< gueltig bei Kind::Color
  double num{0.0};  ///< Groesse in pt (Size) bzw. Index der Enum-Wahl (Choice)
};

struct Group {
  QString key;    ///< "color" | "size" | "eraserMode" | "opacity" | ...
  QString title;  ///< "Farbe", "Staerke", "Modus", ...
  Kind kind{Kind::Choice};
  QVector<Opt> opts;
  // Slider
  double minV{0.0};
  double maxV{100.0};
  double step{1.0};
  QString suffix;   ///< "%", "ms", "pt"
  /// Nur im "Seite & Notiz"-Overlay zeigen, nie in Schnell-Panels/Ringen
  /// (z.B. Formen-Fuellung — das Formen-Popover hat Vorrang).
  bool overlayOnly{false};
};

struct Model {
  bool empty{true};
  QString title;  ///< "Stift", "Radierer", ...
  QVector<Group> groups;
};

/// Modell fuer einen ToolMode. Werkzeuge ohne sinnvolle Schnell-Einstellungen
/// (Hand, Bild, Laser) liefern empty=true; Formen/Lineal behalten ihre eigenen
/// Popover.
Model modelFor(ToolMode mode);

/// Schnell-Modell: nur Farbe/Staerke. Alles andere lebt im "Seite & Notiz"-
/// Overlay (Werkzeuge-Tab). empty=true bei Werkzeugen ohne Color/Size-Gruppe.
Model quickModelFor(ToolMode mode);

/// Floating-Panel der Notizseite: Farbe, Staerke und die eine Modus-Wahl
/// (Radierer Pixel/Objekt, Lasso-Form, Stiftstil).
Model panelModelFor(ToolMode mode);

/// Rest des Panels hinter "Weitere Einstellungen": Deckkraft, Glaettung,
/// Druck und Halten-zu-Form. Gleiche ruhige Chip-Flaeche, kein Slider-Studio.
Model panelMoreModelFor(ToolMode mode);

/// Gruppen, die nicht im Schnell-Modell stehen (Choice-Optionen wie
/// Radierer-Modus, Spitze, Auswahl-Form) — Inhalt des Overlay-Tabs.
QVector<Group> overlayGroupsFor(ToolMode mode);

/// Index der aktuell gewaehlten Option in der Gruppe (-1 = keine passt exakt).
/// Nur fuer Color/Size/Choice sinnvoll.
int selectedIndex(const Group &g, const ToolConfig &cfg);

/// Zustand einer Option: bei Toggle 0/1 (aus/an), sonst 1 wenn sie die
/// gewaehlte Option der Gruppe ist.
int optState(const Group &g, int opt, const ToolConfig &cfg);

/// Aktueller Slider-Wert der Gruppe aus der Config.
double valueOf(const Group &g, const ToolConfig &cfg);

/// Schreibt die Option in den Config-Bucket des Modus und auf das aktive
/// Werkzeug (falls es gerade aktiv ist) und feuert configChanged.
void apply(ToolMode mode, const Group &g, int optIndex);

/// Slider: stufenlosen Wert schreiben (wird auf [minV,maxV]/step gerundet).
void applyValue(ToolMode mode, const Group &g, double value);

/// Toggle: schaltet die Option um (an->aus, aus->an).
void toggleOpt(ToolMode mode, const Group &g, int optIndex);

/// Aktuelle Groesse (pt) bzw. Farbe des Werkzeugs fuer Chips/Puck.
double currentSize(ToolMode mode);
QColor currentColor(ToolMode mode);

/// True wenn das Werkzeug zusaetzlich einen vollstaendigen Editor hat
/// (Pen Studio fuer Stift/Bleistift/Marker).
bool hasFullEditor(ToolMode mode);

} // namespace NoteToolSettings
