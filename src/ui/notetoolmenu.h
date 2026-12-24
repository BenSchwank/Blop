#pragma once

#include "ToolMode.h"

#include <QPoint>
#include <QRectF>
#include <QVector>
#include <QWidget>

class QVariantAnimation;

/// "Weitere Werkzeuge" — das ⋯-Panel aller Desktop-Skins: 3-spaltiges
/// Kachel-Raster der Overflow-Werkzeuge plus eine Fusszeile, die den
/// Werkzeuge-Tab des "Seite & Notiz"-Overlays oeffnet. Gleiches Material
/// und dieselbe Oeffnen/Schliessen-Animation wie NoteSettingsPopup.
class NoteToolMenuPopup : public QWidget {
  Q_OBJECT
public:
  explicit NoteToolMenuPopup(QWidget *parent = nullptr);

  void openFor(const QPoint &globalAnchor);
  void closePopup();
  bool open() const { return m_open; }

  /// Dev harness: Kacheln zaehlen/lesen/klicken.
  int debugTileCount() const;
  QString debugTileInfo(int index) const;
  bool debugClickTile(int index);

signals:
  /// Kachel geklickt: Modus + optionaler ShapeToolKind-Index.
  void toolActivated(ToolMode mode, int shapeKind);
  void settingsOverlayRequested();
  void pdfExportRequested();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  struct Tile {
    QRectF rect;
    QString icon;
    QString label;
    ToolMode mode{ToolMode::Pen};
    int shapeKind{-1};
    bool footer{false};
    bool pdfExport{false};
  };
  void rebuild();
  int tileAt(const QPointF &pos) const;

  QVector<Tile> m_tiles;
  bool m_open{false};
  int m_hover{-1};
  int m_pressed{-1};
  qreal m_progress{1.0};
  QVariantAnimation *m_anim{nullptr};
};
