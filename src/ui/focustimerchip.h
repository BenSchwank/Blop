#pragma once

#include <QWidget>

class QToolButton;

/// Title-bar mini timer: phase dot + mm:ss + play/pause. Visible only while a
/// focus phase is running or paused AND the dashboard page is not on screen.
class FocusTimerChip : public QWidget {
  Q_OBJECT
public:
  explicit FocusTimerChip(QWidget *parent = nullptr);

signals:
  void openDashboardRequested();

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  void refresh();

  QToolButton *m_toggle{nullptr};
  QWidget *m_label{nullptr};
};
