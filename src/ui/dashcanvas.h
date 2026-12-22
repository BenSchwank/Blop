#pragma once

#include "dashboardlayoutstore.h"

#include <QHash>
#include <QPoint>
#include <QVector>
#include <QWidget>

class DashWidget;
class QScrollArea;
class DashSnapGhost;
class BlopTiltGhost;

/// Discrete 12-col board host. Move + size-class resize with collision reflow.
class DashCanvas : public QWidget {
  Q_OBJECT
public:
  explicit DashCanvas(QWidget *parent = nullptr);

  void setPhoneMode(bool phone);
  /// Tighten right board inset when a right rail sits beside the canvas.
  void setBesideRail(bool on);
  /// Extra right margin while the Kacheln panel overlays the board.
  void setPanelInset(int px);
  void setEditMode(bool on);
  bool editMode() const { return m_editMode; }

  void setSpecs(const QVector<DashboardWidgetSpec> &specs);
  QVector<DashboardWidgetSpec> specs() const { return m_specs; }
  /// Replace layout and rebuild widgets/geometry (used by undo).
  void restoreSpecs(const QVector<DashboardWidgetSpec> &specs);

  void syncWidgets();
  void applyPositions();
  /// Staggered fade/slide-in of all tiles (desktop, no-op in edit/reduced).
  void playEntrance();
  void refreshAll();
  /// Refresh only widgets that depend on todos / “today” (not calendar/recent).
  void refreshTodoDependent();
  /// Toggle visibility; newly shown blocks are placed below content and reflowed.
  void setBlockVisible(const QString &id, bool visible);
  void addBanner();
  void removeBanner(const QString &id);

  DashWidget *widgetFor(const QString &id) const;
  /// Change size class and push neighbors so nothing overlaps / leaves the grid.
  void resizeBlock(const QString &id, DashSizeClass sizeClass);

signals:
  void specsChanged(const QVector<DashboardWidgetSpec> &specs);
  void openNotePath(const QString &path);
  void newNoteRequested();
  void snapToNotesRequested();
  void studyRequested();
  void searchLibrary(const QString &text);
  void maximizeCalendarRequested();
  void editModeRequested();
  void overflowMenuRequested();
  void boardContentChanged();
  /// Emitted immediately before a committed layout mutation (for undo snapshots).
  void layoutAboutToChange();
  /// Edit-mode: a block asked for the Kacheln side panel.
  void blocksPanelRequested();

protected:
  void resizeEvent(QResizeEvent *event) override;
  void paintEvent(QPaintEvent *event) override;
  bool eventFilter(QObject *watched, QEvent *event) override;
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

private:
  enum class Gesture { None, Move, Resize };

  int rowUnit() const;
  int hGap() const;
  int vGap() const;
  QMargins boardMargins() const;
  QRect cellRect(int row, int col, int rowSpan, int colSpan) const;
  void layoutPhoneStack();
  void layoutDesktopGrid();
  int contentBottom() const;
  int contentBottomOf(const QVector<DashboardWidgetSpec> &specs) const;
  int effRowUnit() const;

  bool overlaps(const DashboardWidgetSpec &a,
                const DashboardWidgetSpec &b) const;
  bool canPlace(const DashboardWidgetSpec &candidate,
                const QString &ignoreId) const;
  DashboardWidgetSpec *findSpec(const QString &id);
  DashboardWidgetSpec *findSpecIn(QVector<DashboardWidgetSpec> &specs,
                                  const QString &id);
  void clampSpec(DashboardWidgetSpec &s) const;
  /// South-only push-down (Struktur-style). floatUp closes vertical gaps.
  void reflowPushDown(QVector<DashboardWidgetSpec> &specs,
                      const QString &anchorId, bool floatUp);
  void reflowKeeping(const QString &anchorId);
  DashSizeClass nearestSizeClass(int colSpan, int rowSpan) const;

  void beginMove(DashWidget *w, const QPoint &globalPos);
  void beginResize(DashWidget *w, const QPoint &globalPos);
  void updateGesture(const QPoint &globalPos);
  void endGesture(bool commit);
  void cancelGesture();
  void clearGhost();
  void setScrollLocked(bool locked);
  void startDragWatch();
  void stopDragWatch();
  void pinScrollNow();
  QScrollArea *scrollArea() const;
  void wireWidget(DashWidget *w);

  /// Live gesture: push neighbors from preview specs (anchor stays ghost-only).
  void syncGesturePreview(bool animate);
  void applySpecGeometries(const QVector<DashboardWidgetSpec> &specs,
                           bool animate, const QString &skipId);
  void stopNeighborAnims();
  static bool specsLayoutEqual(const QVector<DashboardWidgetSpec> &a,
                               const QVector<DashboardWidgetSpec> &b);

  QVector<DashboardWidgetSpec> m_specs;
  QVector<DashboardWidgetSpec> m_previewSpecs;
  QHash<QString, DashWidget *> m_widgets;
  bool m_phone{false};
  bool m_besideRail{false};
  int m_panelInset{0};
  bool m_editMode{false};

  Gesture m_gesture{Gesture::None};
  DashWidget *m_dragWidget{nullptr};
  QString m_dragId;
  QPoint m_pressGlobal;
  QPoint m_originTopLeft;
  QSize m_originSize;
  DashSizeClass m_startSize{DashSizeClass::M};
  int m_startRow{0};
  int m_startCol{0};
  int m_previewRow{0};
  int m_previewCol{0};
  DashSizeClass m_previewSize{DashSizeClass::M};
  bool m_dragging{false};
  DashSnapGhost *m_ghost{nullptr};
  // Motion FX #9: Tilt-Ghost der gezogenen Karte (folgt dem Cursor).
  BlopTiltGhost *m_tiltGhost{nullptr};
  int m_frozenScrollY{0};
  Qt::ScrollBarPolicy m_savedVScrollPolicy{Qt::ScrollBarAsNeeded};
  QMetaObject::Connection m_scrollFreezeConn;
  QMetaObject::Connection m_scrollRangeConn;
  bool m_viewportFilterInstalled{false};
  QTimer *m_dragWatch{nullptr};
};
