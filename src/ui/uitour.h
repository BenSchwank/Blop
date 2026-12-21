#pragma once

// Dev-Hook BLOP_UI_TOUR=<outdir>: Blop filmt seine eigene UI, waehrend eine
// automatisierte Klick-Tour durchs neue Redesign laeuft. Ausgabe:
//   <outdir>\tour.mp4         H.264-Video (Qt Multimedia, FFmpeg-Backend)
//   <outdir>\tour.log         Schritt-/Encoder-Log ("rawframes" bei Fallback)
//   <outdir>\frames\NN_*.png  ein Keyframe pro Tour-Schritt (Review)
//   <outdir>\frames_raw\*.png Fallback: komplette Frame-Dumps, falls der
//                           Encoder unter MinGW keine Frames annimmt.
// Der Hook ist nur ueber die Env-Variable aktiv (wie BLOP_UI_SNAPSHOT /
// BLOP_UI_OVERLAYS) und beendet den Prozess hart per _Exit(0).

#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QtGlobal>

#include <functional>

class QMediaCaptureSession;
class QMediaRecorder;
class QPainter;
class QTimer;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
class QVideoFrameInput;
#endif
class QWidget;

/// Frame-Compositor + Encoder fuer die UI-Tour. Kennt nur das
/// Hauptfenster (als QWidget) — keine MainWindow-Internals.
/// Grabbt per Timer (~30fps) das Fenster, zeichnet sichtbare
/// Popup-/Dialog-Top-Level darueber, dann einen synthetischen
/// Pointer mit Klick-Puls, und fuehrt das Bild entweder dem
/// QMediaRecorder (H.264 mp4) zu oder — Fallback — schreibt PNGs.
class UiTourRecorder : public QObject {
  Q_OBJECT
public:
  UiTourRecorder(QWidget *window, const QString &outDir,
                 QObject *parent = nullptr);

  void setLogger(std::function<void(const QString &)> fn) {
    m_log = std::move(fn);
  }

  /// Startet Encoder + Frame-Timer. Fällt der Recorder aus (Fehler oder
  /// nach ~1.5s nicht im RecordingState), wird automatisch auf
  /// rawframes (PNG-Dump) umgeschaltet.
  void start();
  /// Finalisiert die mp4 (recorder->stop()) und ruft onDone, sobald der
  /// Recorder gestoppt ist (max. ~4s Timeout).
  void stop(std::function<void()> onDone);

  /// Komponiert einen Frame: Fenster-Grab + Popup-Top-Level +
  /// Pointer/Puls. Leeres Bild = Frame ueberspringen (schwarz/leer).
  QImage grabComposite();

  bool rawFramesMode() const { return m_rawFrames; }
  int framesEncoded() const { return m_encoded; }
  int framesDumped() const { return m_dumped; }
  int framesSkipped() const { return m_skipped; }

  // Synthetischer Pointer (wird nur ins Video/Keyframes gemalt).
  void setPointer(const QPointF &p) { m_pointer = p; }
  QPointF pointer() const { return m_pointer; }
  /// Geglätteter Pointer-Move (~350ms, OutCubic).
  void glideTo(const QPointF &to, int ms = 350);
  /// Klick-Puls an `at` (~350ms Akzent-Ring).
  void pulse(const QPointF &at);

private:
  void onTick();
  void maybeFallback(const QString &why);
  bool frameIsBlack(const QImage &img) const;
  void drawPointer(QPainter &p, qreal scale);
  void writeVideoFrame(const QImage &img);
  void dumpRawFrame(const QImage &img);

  QWidget *m_window{nullptr};
  QString m_dir;
  std::function<void(const QString &)> m_log;
  void log(const QString &msg) {
    if (m_log)
      m_log(msg);
  }

  QMediaCaptureSession *m_session{nullptr};
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
  QVideoFrameInput *m_input{nullptr};
#endif
  QMediaRecorder *m_recorder{nullptr};
  QTimer *m_frameTimer{nullptr};
  QElapsedTimer m_started;
  bool m_encoderFailed{false};
  bool m_rawFrames{false};
  bool m_stopping{false};
  int m_encoded{0};
  int m_dumped{0};
  int m_skipped{0};
  int m_tickNo{0};

  // Pointer-State
  QPointF m_pointer{40, 40};
  QPointF m_glideFrom;
  QPointF m_glideTo;
  QElapsedTimer m_glideClock;
  int m_glideMs{0};
  QPointF m_pulsePos;
  QElapsedTimer m_pulseClock;
};
