#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

class QSoundEffect;

/// App-wide focus/pomodoro timer (Work / ShortBreak / LongBreak cycles with
/// presets). Remaining time is computed from an end timestamp — never from
/// tick counting. Work minutes are credited to DashParts::addFocusMinutes on
/// pause/reset/skip/finish (whole minutes only).
class FocusTimerService : public QObject {
  Q_OBJECT
public:
  enum class Phase { Work, ShortBreak, LongBreak };

  struct Preset {
    QString name;
    int work{25};
    int shortB{5};
    int longB{15};
    int rounds{4};
  };

  static FocusTimerService &instance();

  Phase phase() const { return m_phase; }
  bool running() const { return m_running; }
  /// Paused or auto-start-waiting mid-phase (started but not ticking).
  bool paused() const { return m_started && !m_running; }
  bool started() const { return m_started; }
  int remainingSecs() const;
  int durationSecs() const;
  double fraction() const; // elapsed 0..1
  int round() const { return m_round; }
  int roundsTotal() const { return m_rounds; }
  QString phaseLabel() const;

  int workMin() const { return m_workMin; }
  int shortMin() const { return m_shortMin; }
  int longMin() const { return m_longMin; }
  int rounds() const { return m_rounds; }
  bool autoStart() const { return m_autoStart; }
  bool sound() const { return m_sound; }

  void start();
  void pause();
  void toggle() { m_running ? pause() : start(); }
  /// Back to idle Work at full duration (credits elapsed minutes).
  void reset();
  /// Finish current phase now (credits minutes on Work).
  void skip();

  void setWorkMin(int min);
  void setShortMin(int min);
  void setLongMin(int min);
  void setRounds(int n);
  void setAutoStart(bool on);
  void setSound(bool on);
  /// Set the current phase's duration in minutes (idle or mid-phase).
  void setCurrentPhaseMin(int min);

  QStringList presetNames() const;
  QString activePreset() const { return m_activePreset; }
  void applyPreset(const QString &name);
  void savePreset(const QString &name);
  void deletePreset(const QString &name);
  /// True when current durations no longer match the active preset.
  bool isCustomized() const;
  void markCustom();

  /// Tile hides its settings and the title-bar chip stays away while the
  /// dashboard is on screen.
  void setDashboardVisible(bool on) { m_dashboardVisible = on; }
  bool dashboardVisible() const { return m_dashboardVisible; }

  static QVector<Preset> builtinPresets();
  QVector<Preset> userPresets() const;

signals:
  void changed();
  void phaseFinished(FocusTimerService::Phase phase);

private:
  explicit FocusTimerService(QObject *parent = nullptr);

  int phaseMin(Phase p) const;
  void advancePhase();
  void onTimeout();
  void creditWorkMinutes();
  void playChime();
  void ensureChimeFile();
  void load();
  void save();
  void saveUserPresets();

  QTimer m_tick;
  QDateTime m_endAt;
  int m_remainingSecs{25 * 60};
  bool m_running{false};
  bool m_started{false};
  Phase m_phase{Phase::Work};
  int m_round{1};
  int m_accountedSecs{0};
  bool m_dashboardVisible{false};

  int m_workMin{25};
  int m_shortMin{5};
  int m_longMin{15};
  int m_rounds{4};
  bool m_autoStart{true};
  bool m_sound{true};
  QString m_activePreset{QStringLiteral("Klassisch")};
  QVector<Preset> m_userPresets;
  QSoundEffect *m_chime{nullptr};
};
