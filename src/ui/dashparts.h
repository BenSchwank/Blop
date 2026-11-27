#pragma once

#include "calendarservice.h"

#include <QColor>
#include <QDate>
#include <QHash>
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
class QSoundEffect;
class QKeyEvent;
class QWheelEvent;
class QEnterEvent;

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

/// Month view: Mo–So header + 6-week grid. Today = accent circle, selected =
/// accent ring, out-of-month muted, up to 3 colored dots per day.
class MonthGrid : public QWidget {
  Q_OBJECT
public:
  explicit MonthGrid(QWidget *parent = nullptr);
  void setMonth(const QDate &anyDayInMonth);
  void setSelected(const QDate &d);
  void setEventDots(const QHash<QDate, QVector<QColor>> &dots);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

signals:
  void dayPicked(const QDate &date);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QDate m_month{QDate::currentDate()};
  QDate m_selected{QDate::currentDate()};
  QHash<QDate, QVector<QColor>> m_dots;
};

/// Week columns 07:00–22:00 with an all-day strip on top. Events are rounded
/// blocks (event color or accent at ~85%), today's header is highlighted and
/// an accent now-line is drawn on today. Fixed content height — host it in a
/// QScrollArea.
class WeekGrid : public QWidget {
  Q_OBJECT
public:
  explicit WeekGrid(QWidget *parent = nullptr);
  void setWeek(const QDate &monday);
  void setEvents(const QVector<CalendarEvent> &events);
  /// Y of the now-line (for auto-scroll); -1 when today isn't in the week.
  int nowLineY() const;

signals:
  void eventPicked(const QString &id);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  int headerH() const;
  int allDayH() const;

  QDate m_monday{QDate::currentDate()};
  QVector<CalendarEvent> m_events;
  QVector<QPair<QRect, QString>> m_hit;
  QTimer *m_timer{nullptr};
};

/// Next-7-days grouped list: day headers, then time · colored bar · title ·
/// muted location rows. Days without events are skipped.
class AgendaList : public QWidget {
  Q_OBJECT
public:
  explicit AgendaList(QWidget *parent = nullptr);
  /// Rebuilds rows for `days` starting at `start` (queries CalendarService).
  void setStart(const QDate &start, int days = 7);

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

/// Rotary knob ("Drehregler") for the focus tile: 60 tick marks (1-min thin,
/// 5-min longer), 0/15/30/45 labels outside, accent value arc from 12 o'clock
/// with a knob handle at the arc end, mm:ss + phase name centered. One full
/// turn = 60 min; clamped 1–60 with no wrap at 12 o'clock. Adjustable only
/// when idle — press the ring area and rotate, wheel ±1 (Shift ±5), arrow
/// keys ±1, PageUp/PageDown ±5.
class FocusDial : public QWidget {
  Q_OBJECT
public:
  explicit FocusDial(QWidget *parent = nullptr);
  /// valueMin = knob/arc position in minutes (duration when idle, remaining
  /// while running; >60 shows a full arc). timeText/phaseText in the center.
  void setState(double valueMin, const QString &timeText,
                const QString &phaseText,
                const QColor &arcColor = QColor());
  /// Idle only: rotating the dial emits minutesPicked (live).
  void setAdjustable(bool on);
  /// Soft detent click on each minute change (service "Ton" setting).
  void setTickEnabled(bool on) { m_tickEnabled = on; }
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

signals:
  void minutesPicked(int minutes);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;

private:
  void pickAt(const QPoint &pos);
  void emitMinutes(int minutes);
  void playTick();
  void ensureTickFile();
  qreal arcRadius() const;
  qreal labelRadius() const;

  double m_valueMin{25.0};
  QString m_time{QStringLiteral("25:00")};
  QString m_phase;
  QColor m_arc;
  bool m_adjustable{false};
  bool m_dragging{false};
  qreal m_handleScale{1.0};
  bool m_tickEnabled{true};
  QSoundEffect *m_tick{nullptr};
  qint64 m_lastTickMs{0};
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
