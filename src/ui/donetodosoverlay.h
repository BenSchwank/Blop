#pragma once

#include <QPointer>
#include <QRect>
#include <QWidget>

class QGraphicsOpacityEffect;
class QLabel;
class QVariantAnimation;
class QVBoxLayout;

/// "N erledigt" overlay (desktop): morphs open from the Today tile's
/// done-count link, lists completed todos with reopen/delete actions.
/// Lives as a full-size child of the DashboardPage — never a top-level
/// window. Scrim click or Esc closes (reverse morph), then self-deletes.
class DoneTodosOverlay : public QWidget {
  Q_OBJECT
public:
  /// anchor = the link widget inside a DashWidget. Parents itself to the
  /// DashboardPage ancestor of anchor; returns nullptr when none is found.
  static DoneTodosOverlay *open(QWidget *anchor);

signals:
  /// Emitted once after the overlay fully closed — the host tile should
  /// refresh its counts here (a live refresh would rebuild the tile that
  /// owns the morph anchor mid-animation).
  void finished();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  DoneTodosOverlay(QWidget *page, QWidget *anchor, const QRect &startRect,
                   const QRect &tileRect);
  void applyProgress(qreal t);
  void rebuildList();
  void syncCount();
  void collapseRow(QWidget *row, const QString &id, bool reopen);
  void startClose();

  QWidget *m_card{nullptr};
  QWidget *m_shadow{nullptr}; // sibling beneath the card — owns the
                            // drop-shadow effect (nested effects offset
                            // child rendering by the blur radius)
  QWidget *m_content{nullptr};
  QVBoxLayout *m_listLay{nullptr};
  QLabel *m_countLabel{nullptr};
  QWidget *m_empty{nullptr};
  QGraphicsOpacityEffect *m_opacity{nullptr};
  QVariantAnimation *m_anim{nullptr};
  QPointer<QWidget> m_anchor;
  QRect m_start;  // link rect in page coords
  QRect m_end;    // close-morph destination (recomputed on close)
  QRect m_target; // final card rect
  qreal m_t{0.0};
  bool m_closing{false};
  bool m_dirty{false};
};
