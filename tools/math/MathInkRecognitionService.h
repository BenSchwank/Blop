#pragma once

#include <QImage>
#include <QObject>
#include <QPainterPath>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

/// One ink stroke for recognition (page- or zone-local path).
struct MathInkStrokeInput {
  QPainterPath path;
  qreal width{2.0};
};

/// Result of the ONNX → HTTP → local cascade.
struct MathInkRecognitionResult {
  QString expression;     // best guess (may be empty)
  QStringList candidates; // optional ranked list
  QString source;         // "onnx" | "http" | "local" | empty
  bool ok() const { return !expression.trimmed().isEmpty(); }
};

/// Shared handwritten-math recognition pipeline used by GraphFormulaZone
/// and GraphFormulaEntryBar. Cascade: ONNX → HTTP/Cloud → structural heuristic
/// (heuristic only after cloud fails — never as a premature "answer").
class MathInkRecognitionService : public QObject {
  Q_OBJECT
public:
  using Callback = std::function<void(const MathInkRecognitionResult &)>;

  explicit MathInkRecognitionService(QObject *parent = nullptr);

  /// Default: production Blop Study (`www.blop-study.com`). Override via
  /// `BLOP_MATH_OCR_URL` (e.g. local `http://127.0.0.1:8000/...`).
  static QString defaultHttpEndpoint();

  /// Phase 1: offline ONNX (empty if unavailable / low confidence).
  static MathInkRecognitionResult tryOnnx(const QImage &inkImage);

  /// Phase 3: structural heuristic from stroke geometry.
  static MathInkRecognitionResult
  localHeuristic(const QVector<MathInkStrokeInput> &strokes);

  /// Full cascade. Invokes `cb` once (sync if ONNX hits, else after HTTP or
  /// immediately with heuristic when endpoint is empty / HTTP fails).
  void recognizeAsync(const QImage &inkImage,
                      const QVector<MathInkStrokeInput> &strokes, Callback cb);

  void abortPending();

private:
  /// HTTP race after a local result. If `alreadyDeliveredLocal`, failures stay
  /// silent; a successful server expression upgrades via another callback.
  void startHttp(const QImage &inkImage, const QVector<MathInkStrokeInput> &strokes,
                 Callback cb, bool alreadyDeliveredLocal = false,
                 const QString &localExpression = QString());

  QNetworkAccessManager *m_nam{nullptr};
  QNetworkReply *m_pending{nullptr};
};
