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

enum class Kind { Color, Size, Choice };

struct Opt {
  QString label;    ///< "5 pt", "Pixel", "Gelb"
  QColor swatch;    ///< gueltig bei Kind::Color
  double num{0.0};  ///< Groesse in pt (Size) bzw. Index der Enum-Wahl (Choice)
};

struct Group {
  QString key;    ///< "color" | "size" | "eraserMode" | "eraserTarget" |
                  ///< "lassoMode" | "aspectLock" | "tip"
  QString title;  ///< "Farbe", "Staerke", "Modus", ...
  Kind kind{Kind::Choice};
  QVector<Opt> opts;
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

/// Gruppen, die nicht im Schnell-Modell stehen (Choice-Optionen wie
/// Radierer-Modus, Spitze, Auswahl-Form) — Inhalt des Overlay-Tabs.
QVector<Group> overlayGroupsFor(ToolMode mode);

/// Index der aktuell gewaehlten Option in der Gruppe (-1 = keine passt exakt).
int selectedIndex(const Group &g, const ToolConfig &cfg);

/// Schreibt die Option in den Config-Bucket des Modus und auf das aktive
/// Werkzeug (falls es gerade aktiv ist) und feuert configChanged.
void apply(ToolMode mode, const Group &g, int optIndex);

/// Aktuelle Groesse (pt) bzw. Farbe des Werkzeugs fuer Chips/Puck.
double currentSize(ToolMode mode);
QColor currentColor(ToolMode mode);

/// True wenn das Werkzeug zusaetzlich einen vollstaendigen Editor hat
/// (Pen Studio fuer Stift/Bleistift/Marker).
bool hasFullEditor(ToolMode mode);

} // namespace NoteToolSettings
