#include "focustimer.h"

#include "blop_dialogs.h"
#include "dashparts.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QUrl>
#include <QtMath>

namespace {

QString chimePath() {
  const QString dir = QStandardPaths::writableLocation(
                          QStandardPaths::CacheLocation) +
                      QStringLiteral("/blop");
  QDir().mkpath(dir);
  return dir + QStringLiteral("/focus-chime.wav");
}

/// Writes a small 16-bit PCM mono WAV: 880 Hz then 1320 Hz sine, fade-out.
void writeChimeWav(const QString &path) {
  const int rate = 44100;
  const double total = 0.6;
  const int frames = int(rate * total);
  QByteArray pcm;
  pcm.resize(frames * 2);
  auto *s = reinterpret_cast<qint16 *>(pcm.data());
  for (int i = 0; i < frames; ++i) {
    const double t = i / double(rate);
    // First tone 0–0.26 s, second from 0.30 s, both with smooth envelopes.
    double v = 0.0;
    if (t < 0.28) {
      const double env = qMin(1.0, t / 0.02) * qMin(1.0, (0.28 - t) / 0.10);
      v += qSin(2.0 * M_PI * 880.0 * t) * env * 0.5;
    }
    if (t >= 0.30) {
      const double td = t - 0.30;
      const double env =
          qMin(1.0, td / 0.02) * qMin(1.0, (total - t) / 0.18);
      v += qSin(2.0 * M_PI * 1320.0 * td) * env * 0.5;
    }
    s[i] = qint16(qBound(-1.0, v, 1.0) * 30000);
  }

  QFile f(path);
  if (!f.open(QIODevice::WriteOnly))
    return;
  const qint32 dataSize = pcm.size();
  const qint32 byteRate = rate * 2;
  auto put = [&](const char *tag, qint32 v) {
    f.write(tag, 4);
    f.write(reinterpret_cast<const char *>(&v), 4);
  };
  f.write("RIFF", 4);
  const qint32 riffSize = 36 + dataSize;
  f.write(reinterpret_cast<const char *>(&riffSize), 4);
  f.write("WAVE", 4);
  f.write("fmt ", 4);
  const qint32 fmtSize = 16;
  f.write(reinterpret_cast<const char *>(&fmtSize), 4);
  const qint16 audioFmt = 1, channels = 1;
  const qint32 sampleRate = rate;
  const qint16 blockAlign = 2, bits = 16;
  f.write(reinterpret_cast<const char *>(&audioFmt), 2);
  f.write(reinterpret_cast<const char *>(&channels), 2);
  f.write(reinterpret_cast<const char *>(&sampleRate), 4);
  f.write(reinterpret_cast<const char *>(&byteRate), 4);
  f.write(reinterpret_cast<const char *>(&blockAlign), 2);
  f.write(reinterpret_cast<const char *>(&bits), 2);
  f.write("data", 4);
  f.write(reinterpret_cast<const char *>(&dataSize), 4);
  f.write(pcm);
}

} // namespace

FocusTimerService &FocusTimerService::instance() {
  static FocusTimerService inst;
  return inst;
}

FocusTimerService::FocusTimerService(QObject *parent) : QObject(parent) {
  m_tick.setInterval(1000);
  connect(&m_tick, &QTimer::timeout, this, &FocusTimerService::onTimeout);
  load();
  m_remainingSecs = durationSecs();
}

// ------------------------------------------------------------- persistence

QVector<FocusTimerService::Preset> FocusTimerService::builtinPresets() {
  return {{QStringLiteral("Klassisch"), 25, 5, 15, 4},
          {QStringLiteral("Tiefenarbeit"), 50, 10, 20, 2},
          {QStringLiteral("Kurz"), 15, 3, 10, 4}};
}

void FocusTimerService::load() {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  st.beginGroup(QStringLiteral("focus"));
  const bool hasCfg = st.contains(QStringLiteral("workMin"));
  m_workMin = st.value(QStringLiteral("workMin"), 25).toInt();
  m_shortMin = st.value(QStringLiteral("shortMin"), 5).toInt();
  m_longMin = st.value(QStringLiteral("longMin"), 15).toInt();
  m_rounds = st.value(QStringLiteral("rounds"), 4).toInt();
  m_autoStart = st.value(QStringLiteral("autoStart"), true).toBool();
  m_sound = st.value(QStringLiteral("sound"), true).toBool();
  m_activePreset =
      st.value(QStringLiteral("activePreset"), QStringLiteral("Klassisch"))
          .toString();
  if (m_activePreset == QLatin1String("Deep Work"))
    m_activePreset = QStringLiteral("Tiefenarbeit");
  if (m_activePreset == QLatin1String("Pomodoro"))
    m_activePreset = QStringLiteral("Klassisch");
  const QJsonDocument doc = QJsonDocument::fromJson(
      st.value(QStringLiteral("presets")).toByteArray());
  m_userPresets.clear();
  if (doc.isArray()) {
    for (const auto &v : doc.array()) {
      const QJsonObject o = v.toObject();
      Preset p;
      p.name = o.value(QStringLiteral("name")).toString();
      p.work = o.value(QStringLiteral("work")).toInt(25);
      p.shortB = o.value(QStringLiteral("short")).toInt(5);
      p.longB = o.value(QStringLiteral("long")).toInt(15);
      p.rounds = o.value(QStringLiteral("rounds")).toInt(4);
      if (!p.name.isEmpty())
        m_userPresets.append(p);
    }
  }
  st.endGroup();
  // First run: adopt the active preset's durations.
  if (!hasCfg)
    applyPreset(m_activePreset);
}

void FocusTimerService::save() {
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  st.beginGroup(QStringLiteral("focus"));
  st.setValue(QStringLiteral("workMin"), m_workMin);
  st.setValue(QStringLiteral("shortMin"), m_shortMin);
  st.setValue(QStringLiteral("longMin"), m_longMin);
  st.setValue(QStringLiteral("rounds"), m_rounds);
  st.setValue(QStringLiteral("autoStart"), m_autoStart);
  st.setValue(QStringLiteral("sound"), m_sound);
  st.setValue(QStringLiteral("activePreset"), m_activePreset);
  st.endGroup();
}

void FocusTimerService::saveUserPresets() {
  QJsonArray arr;
  for (const Preset &p : m_userPresets) {
    QJsonObject o;
    o.insert(QStringLiteral("name"), p.name);
    o.insert(QStringLiteral("work"), p.work);
    o.insert(QStringLiteral("short"), p.shortB);
    o.insert(QStringLiteral("long"), p.longB);
    o.insert(QStringLiteral("rounds"), p.rounds);
    arr.append(o);
  }
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  st.beginGroup(QStringLiteral("focus"));
  st.setValue(QStringLiteral("presets"),
              QJsonDocument(arr).toJson(QJsonDocument::Compact));
  st.endGroup();
}

QVector<FocusTimerService::Preset> FocusTimerService::userPresets() const {
  return m_userPresets;
}

QStringList FocusTimerService::presetNames() const {
  QStringList out;
  for (const Preset &p : builtinPresets())
    out << p.name;
  for (const Preset &p : m_userPresets)
    out << p.name;
  return out;
}

void FocusTimerService::applyPreset(const QString &name) {
  auto all = builtinPresets();
  all.append(m_userPresets);
  for (const Preset &p : all) {
    if (p.name == name) {
      m_workMin = p.work;
      m_shortMin = p.shortB;
      m_longMin = p.longB;
      m_rounds = p.rounds;
      m_activePreset = name;
      if (!m_started) {
        m_round = 1;
        m_remainingSecs = durationSecs();
      }
      save();
      emit changed();
      return;
    }
  }
}

void FocusTimerService::savePreset(const QString &name) {
  if (name.isEmpty())
    return;
  for (auto it = m_userPresets.begin(); it != m_userPresets.end(); ++it) {
    if (it->name == name) {
      *it = {name, m_workMin, m_shortMin, m_longMin, m_rounds};
      m_activePreset = name;
      saveUserPresets();
      save();
      emit changed();
      return;
    }
  }
  m_userPresets.append({name, m_workMin, m_shortMin, m_longMin, m_rounds});
  m_activePreset = name;
  saveUserPresets();
  save();
  emit changed();
}

void FocusTimerService::deletePreset(const QString &name) {
  for (int i = 0; i < m_userPresets.size(); ++i) {
    if (m_userPresets[i].name == name) {
      m_userPresets.removeAt(i);
      if (m_activePreset == name)
        markCustom();
      saveUserPresets();
      save();
      emit changed();
      return;
    }
  }
}

bool FocusTimerService::isCustomized() const {
  return m_activePreset == QLatin1String("Eigene");
}

void FocusTimerService::markCustom() {
  if (m_activePreset != QLatin1String("Eigene")) {
    m_activePreset = QStringLiteral("Eigene");
    save();
  }
}

// ------------------------------------------------------------------- state

int FocusTimerService::phaseMin(Phase p) const {
  switch (p) {
  case Phase::Work:
    return m_workMin;
  case Phase::ShortBreak:
    return m_shortMin;
  case Phase::LongBreak:
    return m_longMin;
  }
  return m_workMin;
}

int FocusTimerService::durationSecs() const { return phaseMin(m_phase) * 60; }

int FocusTimerService::remainingSecs() const {
  if (m_running)
    return qMax(0, int(QDateTime::currentDateTime().secsTo(m_endAt)));
  return m_remainingSecs;
}

double FocusTimerService::fraction() const {
  const int total = durationSecs();
  if (total <= 0)
    return 0.0;
  return qBound(0.0, 1.0 - double(remainingSecs()) / total, 1.0);
}

QString FocusTimerService::phaseLabel() const {
  switch (m_phase) {
  case Phase::Work:
    return QStringLiteral("Fokus");
  case Phase::ShortBreak:
    return QStringLiteral("Kurze Pause");
  case Phase::LongBreak:
    return QStringLiteral("Lange Pause");
  }
  return QString();
}

void FocusTimerService::start() {
  if (!m_started) {
    m_started = true;
    m_accountedSecs = 0;
    if (m_remainingSecs <= 0 || m_remainingSecs > durationSecs())
      m_remainingSecs = durationSecs();
  }
  m_endAt = QDateTime::currentDateTime().addSecs(m_remainingSecs);
  m_running = true;
  m_tick.start();
  emit changed();
}

void FocusTimerService::pause() {
  if (!m_running)
    return;
  m_remainingSecs = remainingSecs();
  m_running = false;
  m_tick.stop();
  creditWorkMinutes();
  emit changed();
}

void FocusTimerService::reset() {
  m_tick.stop();
  creditWorkMinutes();
  m_running = false;
  m_started = false;
  m_phase = Phase::Work;
  m_round = 1;
  m_accountedSecs = 0;
  m_remainingSecs = durationSecs();
  emit changed();
}

void FocusTimerService::skip() {
  const Phase done = m_phase;
  creditWorkMinutes();
  advancePhase();
  emit phaseFinished(done);
}

void FocusTimerService::advancePhase() {
  Phase next = Phase::Work;
  if (m_phase == Phase::Work) {
    next = (m_round >= m_rounds) ? Phase::LongBreak : Phase::ShortBreak;
  } else if (m_phase == Phase::ShortBreak) {
    ++m_round;
  } else if (m_phase == Phase::LongBreak) {
    m_round = 1;
  }
  m_phase = next;
  m_accountedSecs = 0;
  m_remainingSecs = durationSecs();
  if (m_autoStart) {
    m_endAt = QDateTime::currentDateTime().addSecs(m_remainingSecs);
    m_running = true;
    m_started = true;
    m_tick.start();
  } else {
    m_running = false;
    m_started = true; // waits paused at full duration
    m_tick.stop();
  }
  emit changed();
}

void FocusTimerService::onTimeout() {
  if (remainingSecs() > 0) {
    emit changed();
    return;
  }
  const Phase done = m_phase;
  creditWorkMinutes();
  playChime();
  if (QWidget *w = QApplication::activeWindow())
    QApplication::alert(w, 3000);
  if (QWidget *w = QApplication::activeWindow()) {
    BlopDialogs::notify(
        w, QStringLiteral("Fokus"),
        done == Phase::Work ? QStringLiteral("Pause!")
                            : QStringLiteral("Weiter geht's"));
  }
  advancePhase();
  emit phaseFinished(done);
}

void FocusTimerService::creditWorkMinutes() {
  if (m_phase != Phase::Work || !m_started)
    return;
  const int elapsed = durationSecs() - remainingSecs() - m_accountedSecs;
  const int whole = elapsed / 60;
  if (whole <= 0)
    return;
  m_accountedSecs += whole * 60;
  DashParts::addFocusMinutes(whole);
}

// ---------------------------------------------------------------- setters

void FocusTimerService::setWorkMin(int min) {
  m_workMin = qBound(1, min, 180);
  if (!m_started && m_phase == Phase::Work)
    m_remainingSecs = durationSecs();
  save();
  emit changed();
}
void FocusTimerService::setShortMin(int min) {
  m_shortMin = qBound(1, min, 60);
  if (!m_started && m_phase == Phase::ShortBreak)
    m_remainingSecs = durationSecs();
  save();
  emit changed();
}
void FocusTimerService::setLongMin(int min) {
  m_longMin = qBound(1, min, 90);
  if (!m_started && m_phase == Phase::LongBreak)
    m_remainingSecs = durationSecs();
  save();
  emit changed();
}
void FocusTimerService::setRounds(int n) {
  m_rounds = qBound(1, n, 12);
  save();
  emit changed();
}
void FocusTimerService::setAutoStart(bool on) {
  m_autoStart = on;
  save();
  emit changed();
}
void FocusTimerService::setSound(bool on) {
  m_sound = on;
  save();
  emit changed();
}

void FocusTimerService::setCurrentPhaseMin(int min) {
  min = qBound(1, min, 180);
  switch (m_phase) {
  case Phase::Work:
    m_workMin = min;
    break;
  case Phase::ShortBreak:
    m_shortMin = min;
    break;
  case Phase::LongBreak:
    m_longMin = min;
    break;
  }
  markCustom();
  if (!m_running)
    m_remainingSecs = durationSecs();
  save();
  emit changed();
}

// ------------------------------------------------------------------- sound

void FocusTimerService::ensureChimeFile() {
  const QString path = chimePath();
  if (!QFile::exists(path))
    writeChimeWav(path);
  if (!m_chime) {
    m_chime = new QSoundEffect(this);
    m_chime->setSource(QUrl::fromLocalFile(path));
    m_chime->setVolume(0.5f);
  }
}

void FocusTimerService::playChime() {
  if (!m_sound)
    return;
  ensureChimeFile();
  if (m_chime && m_chime->status() != QSoundEffect::Error)
    m_chime->play();
}
