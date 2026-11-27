#pragma once

#include "calendarservice.h"

#include <QColor>
#include <QDate>
#include <QFrame>
#include <QImage>
#include <QLabel>
#include <QSet>
#include <QString>
#include <QWidget>

#include <functional>

class QMouseEvent;
class QPushButton;
class QShowEvent;
class QHideEvent;
class QTimer;

/// Shared neutral card tokens + small painted widgets for the desktop
/// dashboard (plain system look — no gradients, no accent washes).
namespace DashParts {

QColor cardFill();
QString cardFillCss();
QString cardBorderCss();
QString cardBorderHoverCss();
QColor ink();
QString inkCss();
QColor muted();
QString mutedCss();
QColor accent();
QString accentCss();
QColor trackFill();

/// `QFrame#<objectName>` card stylesheet (radius in px, hover = stronger border).
QString cardQss(const QString &objectName, int radiusPx);
/// Renders one toolbar glyph to a square pixmap, tinted.
QPixmap glyphPixmap(const QString &name, int px, const QColor &color);

/// Per-block accent color for the tile header badge (invalid → no badge).
QColor blockColor(const QString &id);
/// Toolbar-glyph name for the tile header badge (empty → no badge).
QString blockGlyph(const QString &id);
/// Rounded-square badge (block color fill at low alpha + glyph), `px` square.
QPixmap blockBadgePixmap(const QString &id, int px);

/// Aggregated real-data snapshot for KPI tiles / profile / progress.
struct BoardStats {
  int openTodos{0};
  int overdueTodos{0};
  int doneTodos{0};
  int totalTodos{0};
  int eventsToday{0};
  int eventsPassedToday{0};
  int notes{0};
  int notesThisWeek{0};
  int favorites{0};
  QTime nextEvent;
  bool hasNextEvent{false};
};
BoardStats boardStats();

/// Minutes persisted by the rail pomodoro under
/// `dashboard/focusMinutes/yyyy-MM-dd` for `date` (default: today).
int focusMinutes(const QDate &date = QDate::currentDate());
void addFocusMinutes(int minutes, const QDate &date = QDate::currentDate());

} // namespace DashParts

/// KPI tile: big number + small labels + muted glyph top-right. Whole tile
/// is clickable.
class KpiTile : public QFrame {
  Q_OBJECT
public:
  explicit KpiTile(QWidget *parent = nullptr);
  void setData(const QString &label, const QString &value,
               const QString &sub, const QString &glyphName);

signals:
  void activated();

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;
  void changeEvent(QEvent *event) override;

private:
  void refreshGlyph();

  QString m_glyphName;
  QLabel *m_glyph{nullptr};
  QLabel *m_value{nullptr};
  QLabel *m_label{nullptr};
  QLabel *m_sub{nullptr};
};

/// Rounded paper thumbnail for one note file.
class NoteThumb : public QWidget {
  Q_OBJECT
public:
  explicit NoteThumb(const QString &path, QWidget *parent = nullptr);

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  QString m_path;
};

/// "Weiter arbeiten" card: preview left, title/meta/"Öffnen" right.
class RecentCard : public QFrame {
  Q_OBJECT
public:
  explicit RecentCard(const QString &path, QWidget *parent = nullptr);

signals:
  void openRequested(const QString &path);

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QString m_path;
};

/// Fills its rect with the note's real first-page preview (12dp rounded
/// clip); falls back to the generic hero art while loading / on failure.
class NoteHero : public QWidget {
  Q_OBJECT
public:
  explicit NoteHero(const QString &path, QWidget *parent = nullptr);

  /// Called by the deferred thumbnail pump when the real preview is ready.
  void applyThumb(const QImage &img);

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  void requestThumb();
  QString m_path;
  QImage m_img;
  bool m_requested{false};
};

/// Big "Zuletzt geöffnet" tile: preview fills the top, title + relative date
/// below. Whole card is clickable.
class NoteCard : public QFrame {
  Q_OBJECT
public:
  explicit NoteCard(const QString &path, QWidget *parent = nullptr);

signals:
  void openRequested(const QString &path);

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QString m_path;
};

/// Mon–Sun strip for the week containing the selected day. Today and the
/// selected day get an accent circle; up to 3 muted dots mark days with events.
class WeekStrip : public QWidget {
  Q_OBJECT
public:
  explicit WeekStrip(QWidget *parent = nullptr);
  void setSelected(const QDate &date);
  QDate selected() const { return m_selected; }
  void setEventDays(const QSet<QDate> &days);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

signals:
  void dayPicked(const QDate &date);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QDate monday() const;
  QDate m_selected{QDate::currentDate()};
  QSet<QDate> m_eventDays;
};

/// Agenda rows for one day: all-day entries first ("Ganztägig"), then
/// HH:mm rows with a colored 3dp bar.
class TimelineList : public QWidget {
  Q_OBJECT
public:
  explicit TimelineList(QWidget *parent = nullptr);
  void setEvents(const QVector<CalendarEvent> &events);

signals:
  void eventPicked(const QString &id);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;
};

/// Donut progress ring with centered percentage ("–" for < 0).
class ProgressRing : public QWidget {
  Q_OBJECT
public:
  explicit ProgressRing(QWidget *parent = nullptr);
  void setFraction(double fraction);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  double m_fraction{-1.0};
};

/// QLabel whose text counts its embedded number(s) up from 0 on first show
/// (500 ms OutCubic; instant with BlopMotion::reduceMotion()).
class CountUpLabel : public QLabel {
  Q_OBJECT
public:
  CountUpLabel(std::function<QString(double)> fmt, QWidget *parent = nullptr);

protected:
  void showEvent(QShowEvent *event) override;

private:
  std::function<QString(double)> m_fmt;
  bool m_done{false};
};

/// 07:00–22:00 day bar: neutral rounded track, accent event blocks, a
/// "Jetzt" marker repainted once per minute while visible.
class DayTimelineBar : public QWidget {
  Q_OBJECT
public:
  explicit DayTimelineBar(QWidget *parent = nullptr);
  void setEvents(const QVector<CalendarEvent> &events);

protected:
  void paintEvent(QPaintEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  QVector<CalendarEvent> m_events;
  QTimer *m_timer{nullptr};
};

/// Pomodoro countdown ring: 6dp track + accent arc (elapsed fraction) with
/// the MM:SS text centered.
class PomodoroRing : public QWidget {
  Q_OBJECT
public:
  explicit PomodoroRing(QWidget *parent = nullptr);
  void setState(double fraction, const QString &text);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  double m_fraction{0.0};
  QString m_text{QStringLiteral("25:00")};
};

/// Label + right-aligned value + thin progress bar, accent fill.
class ProgressBarRow : public QWidget {
  Q_OBJECT
public:
  explicit ProgressBarRow(QWidget *parent = nullptr);
  void setData(const QString &label, const QString &valueText,
               double fraction);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;
  void changeEvent(QEvent *event) override;

private:
  QString m_label;
  QString m_value;
  double m_fraction{-1.0};
  QFont m_labelFont;
  QFont m_valueFont;
};
