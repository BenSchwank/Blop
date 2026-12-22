#pragma once

#include "ToolMode.h"

#include <QColor>
#include <QEvent>
#include <QObject>
#include <QPainterPath>
#include <QPointer>
#include <QPoint>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

class QGraphicsOpacityEffect;
class QSlider;
class QTimer;
class QVariantAnimation;

/// Desktop note toolbar skins (A4 + infinite note). All four drive
/// ToolManager; undo/redo are forwarded to MainWindow via NoteToolbarHost.
enum class NoteToolbarStyle { Bar, Floating, Radiant, Science };

NoteToolbarStyle noteToolbarStyle();
void setNoteToolbarStyle(NoteToolbarStyle style);
QString noteToolbarStyleLabel(NoteToolbarStyle style);

bool noteMintToolsVisible();
void setNoteMintToolsVisible(bool on);

void noteActivateTool(ToolMode mode, int shapeKind = -1);
void noteApplyPenColor(const QColor &color);
void noteApplyPenWidth(int width);

struct NoteToolTile {
  enum Action {
    Tool, Undo, Redo, More, Color, Wheel, Options, Center, Swatch, Width, Gap
  };
  QString icon;
  QString label;
  ToolMode mode{ToolMode::Pen};
  int shapeKind{-1};
  Action action{Tool};
  QColor tint;   ///< forced glyph color (highlighter yellow)
  QRectF rect;   ///< hit + paint rect (rect skins)
  QPainterPath path; ///< hit + paint path (radiant)
  QPointF iconCenter;
  bool hittable{true};
  qreal iconSize{22};
  qreal radius{10};
  int ring{0};   ///< radiant settings ring (1 = width, 2 = colors)
  int value{0};  ///< ring payload (stroke width)
};

/// Custom-painted toolbar: shared hover/press/active handling.
class NoteToolbarBase : public QWidget {
  Q_OBJECT
public:
  explicit NoteToolbarBase(QWidget *parent = nullptr);
  void setUndoRedoAvailable(bool canUndo, bool canRedo);
  void refreshActive();
  /// Dev (BLOP_UI_SNAPSHOT): echter Press/Release auf dem Tile des Tools.
  bool debugClickTool(ToolMode mode);
  /// Dev harness: enumerate / click every tile (incl. radiant setting rings).
  int debugTileCount() const { return m_tiles.size(); }
  QString debugTileInfo(int index) const;
  bool debugClickTile(int index);
  /// Tile unter einem lokalen Punkt, oder nullptr.
  const NoteToolTile *tileAtPos(const QPointF &pos) const;
  bool tileActive(const NoteToolTile &t) const;

signals:
  void undoRequested();
  void redoRequested();
  void moreRequested(const QPoint &globalPos);
  void toolOptionsRequested();
  void penStudioRequested();
  /// Kontext-Einstellungen des aktiven Werkzeugs an diesem Punkt oeffnen.
  void settingsPopupRequested(const QPoint &globalPos);
  /// "Seite & Notiz"-Overlay, Werkzeuge-Tab oeffnen (Rest-Einstellungen).
  void toolSettingsOverlayRequested();

protected:
  virtual void rebuildTiles() = 0;
  virtual void paintSkin(QPainter &p) = 0;
  virtual void paintTile(QPainter &p, const NoteToolTile &t, int index);
  virtual QColor activeFill() const;
  virtual QColor activeGlyph() const;
  virtual QColor idleGlyph() const;
  virtual QColor hoverFill() const;
  int tileAt(const QPointF &pos) const;
  virtual void activate(int index);
  /// Schnell-Einstellungen des aktiven Werkzeugs: Popup wenn es Color/Size-
  /// Gruppen hat, sonst das "Seite & Notiz"-Overlay (Werkzeuge-Tab).
  void openToolSettings(const QPoint &globalPos);
  void paintGlyphAt(QPainter &p, const QString &icon, const QPointF &center,
                    qreal size, const QColor &color) const;
  void paintTileContent(QPainter &p, const NoteToolTile &t,
                        const QColor &glyphColor) const;
  QColor currentPenColor() const;

  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseDoubleClickEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

  QVector<NoteToolTile> m_tiles;
  int m_hover{-1};
  int m_pressed{-1};
  qreal m_pressScale{1.0};
  bool m_canUndo{true};
  bool m_canRedo{false};
  int m_colorStep{0};
  QVariantAnimation *m_pressAnim{nullptr};
};

/// Dark labeled bar (Hand, Stift, Radierer, Auswahl, Messen, Sticky).
class NoteBarToolbar : public NoteToolbarBase {
  Q_OBJECT
public:
  explicit NoteBarToolbar(QWidget *parent = nullptr);

protected:
  void rebuildTiles() override;
  void paintSkin(QPainter &p) override;
  QColor activeFill() const override;
  QColor activeGlyph() const override;
};

/// Compact floating pill (theme-aware plate; idle chrome dims).
class NoteFloatToolbar : public NoteToolbarBase {
  Q_OBJECT
public:
  explicit NoteFloatToolbar(QWidget *parent = nullptr);
  /// Bottom-left of the width chip (fallback: pen tile), in global coords.
  QPoint studioAnchorGlobal() const;
  void refreshTiles() {
    rebuildTiles();
    updateGeometry();
    update();
  }
  void wakeChrome();
  /// Activate a tool that lives in the More overflow (and open its studio).
  void activateOverflowTool(ToolMode mode, int shapeKind = -1);
  /// Dev-Hook (BLOP_UI_OVERLAYS): Float-Popovers direkt oeffnen.
  void debugShowShapesPopover(const QPoint &g) { showShapesPopover(g); }
  void debugShowMeasurePopover(const QPoint &g) { showMeasurePopover(g); }

protected:
  void rebuildTiles() override;
  void paintSkin(QPainter &p) override;
  void paintTile(QPainter &p, const NoteToolTile &t, int index) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void showEvent(QShowEvent *event) override;
  QColor activeFill() const override;
  QColor activeGlyph() const override;
  QColor idleGlyph() const override;
  QColor hoverFill() const override;

private:
  void showShapesPopover(const QPoint &globalAnchor);
  void showMeasurePopover(const QPoint &globalAnchor);
  void scheduleChromeIdle();

  QTimer *m_idleTimer{nullptr};
  QGraphicsOpacityEffect *m_fade{nullptr};
};

/// Quarter bloom anchored bottom-right: center disc + two segmented rings.
class NoteRadiantToolbar : public NoteToolbarBase {
  Q_OBJECT
public:
  explicit NoteRadiantToolbar(QWidget *parent = nullptr);
  /// Dev harness: sind die Einstellungsringe offen?
  bool debugSettingsOpen() const { return m_settingsOpen; }

protected:
  void rebuildTiles() override;
  void paintSkin(QPainter &p) override;
  void paintTile(QPainter &p, const NoteToolTile &t, int index) override;
  void activate(int index) override;

private:
  void setSettingsOpen(bool on);
  void applyExpandedSize(bool big);
  qreal ringProgress(int ring) const;
  /// Modus, dessen Einstellungen die Ringe/Swash-Puck gerade zeigen:
  /// das aktive Werkzeug, falls es ein Modell hat, sonst der Stift.
  ToolMode ringTargetMode() const;

  QPointF m_center;
  bool m_settingsOpen{false};
  qreal m_ringProgress{0.0};
  class QVariantAnimation *m_ringAnim{nullptr};
};

/// Two-column scientific rail with a color wheel at the bottom.
class NoteScienceToolbar : public NoteToolbarBase {
  Q_OBJECT
public:
  explicit NoteScienceToolbar(QWidget *parent = nullptr);

protected:
  void rebuildTiles() override;
  void paintSkin(QPainter &p) override;
  void paintTile(QPainter &p, const NoteToolTile &t, int index) override;
  QColor activeFill() const override;
  QColor activeGlyph() const override;
};

/// Small white chip: pen glyph + width slider (Floating skin only).
class NotePenWidthChip : public QWidget {
  Q_OBJECT
public:
  explicit NotePenWidthChip(QWidget *parent = nullptr);
  void syncFromToolManager();

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  QSlider *m_slider{nullptr};
  bool m_syncing{false};
};

/// Owns the four skins as children of the note surface and positions them.
class NoteToolbarHost : public QObject {
  Q_OBJECT
public:
  explicit NoteToolbarHost(QWidget *surface);

  void setVisible(bool on);
  bool isVisible() const { return m_visible; }
  NoteToolbarStyle style() const;
  void applyStyle();
  /// Positions the active skin inside the surface; `topInset` is the note
  /// header height in surface coordinates.
  void relayout(int topInset);
  void setUndoRedoAvailable(bool canUndo, bool canRedo);
  /// Geometry of the currently shown skin (surface coordinates).
  QRect activeRect() const;
  /// Anchor for Pen Studio: width chip on the float dock, else toolbar bottom.
  QPoint studioAnchorGlobal() const;
  /// True wenn das Kuli-Menue direkt unter dem Anker aufgehen soll (Float-Dock).
  bool studioOpensBelow() const;
  void raiseAll();
  /// Offene Werkzeug-Menues schliessen (Escape, Notizwechsel).
  void dismissOpenMenus();

  /// Dev harness: das aktuell offene Einstellungs-Panel (oder nullptr).
  QWidget *settingsPopup() const;
  /// Dev harness: das geoeffnete "Weitere Werkzeuge"-Panel (oder nullptr).
  QWidget *toolMenuPopup() const;
  /// Dev harness: das aktuell sichtbare Skin-Widget (oder nullptr).
  NoteToolbarBase *activeToolbar() const;
  /// MINT-Werkzeuge (Formel usw.) in den Leisten ein-/ausblenden.
  void setMintToolsVisible(bool on);

signals:
  void undoRequested();
  void redoRequested();
  void toolOptionsRequested();
  void penStudioRequested();
  void toolSettingsOverlayRequested();
  void styleChanged();

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  QWidget *activeWidget() const;
  void showToolMenu(const QPoint &globalPos);
  bool popupContains(QWidget *popup, const QPoint &global) const;
  bool toolbarKeepsSettings(const QPoint &global) const;
  bool toolbarKeepsMenu(const QPoint &global) const;
  void closeNotePopups(bool keepSettings, bool keepMenu);
  void replayPress(const QPoint &global, Qt::MouseButton button,
                   Qt::KeyboardModifiers mods);
  bool handleOutsidePress(QObject *receiver, const QPoint &global,
                          Qt::MouseButton button, Qt::KeyboardModifiers mods);

  QPointer<QWidget> m_surface;
  NoteBarToolbar *m_bar{nullptr};
  NoteFloatToolbar *m_float{nullptr};
  NoteRadiantToolbar *m_radiant{nullptr};
  NoteScienceToolbar *m_science{nullptr};
  NotePenWidthChip *m_chip{nullptr};
  class NoteSettingsPopup *m_settingsPopup{nullptr};
  class NoteToolMenuPopup *m_toolMenu{nullptr};
  bool m_visible{false};
  int m_topInset{0};
  bool m_dismissing{false};
  bool m_eatNextRelease{false};
};
