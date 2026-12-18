#include "MathInkRecognitionService.h"

#include "LatexToBlopConverter.h"
#include "MathExpressionParser.h"
#include "MathInkRecognizer.h"

#include <QBuffer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QtGlobal>
#include <algorithm>
#include <cmath>

namespace {

// Cloud (Gemini via StudyFlow) needs more than a quick race — 1.8s felt
// like "broken recognition" because the local heuristic won every time.
constexpr int kHttpTimeoutMs = 8000;

qreal strokeCurvature(const QPainterPath &p)
{
  qreal sum = 0.0;
  int cnt = 0;
  const int n = p.elementCount();
  for (int i = 1; i < n - 1; ++i) {
    const QPointF a(p.elementAt(i - 1).x, p.elementAt(i - 1).y);
    const QPointF b(p.elementAt(i).x, p.elementAt(i).y);
    const QPointF c(p.elementAt(i + 1).x, p.elementAt(i + 1).y);
    const QLineF ab(a, b), bc(b, c);
    if (ab.length() < 0.5 || bc.length() < 0.5)
      continue;
    qreal ang = std::abs(ab.angleTo(bc));
    if (ang > 180.0)
      ang = 360.0 - ang;
    sum += ang;
    ++cnt;
  }
  return cnt > 0 ? sum / cnt : 0.0;
}

bool isHorizontalStroke(const QPainterPath &p, qreal maxAR = 0.35)
{
  const QRectF r = p.boundingRect();
  if (r.width() < 3.0)
    return false;
  return (r.height() / r.width()) < maxAR && strokeCurvature(p) < 4.0;
}

bool isVerticalStroke(const QPainterPath &p, qreal maxAR = 0.35)
{
  const QRectF r = p.boundingRect();
  if (r.height() < 3.0)
    return false;
  return (r.width() / r.height()) < maxAR && strokeCurvature(p) < 5.0;
}

qreal pathLength(const QPainterPath &p)
{
  qreal len = 0.0;
  const int n = p.elementCount();
  for (int i = 1; i < n; ++i) {
    const QPointF a(p.elementAt(i - 1).x, p.elementAt(i - 1).y);
    const QPointF b(p.elementAt(i).x, p.elementAt(i).y);
    len += QLineF(a, b).length();
  }
  return len;
}

} // namespace

MathInkRecognitionService::MathInkRecognitionService(QObject *parent)
    : QObject(parent)
{
  m_nam = new QNetworkAccessManager(this);
}

QString MathInkRecognitionService::defaultHttpEndpoint()
{
  // Production Blop Study / StudyFlow on Render (same host as auth/cloud).
  // Override with BLOP_MATH_OCR_URL for local StudyFlow (e.g. http://127.0.0.1:8000/...).
  return QStringLiteral(
      "https://www.blop-study.com/api/ai/math-ink/recognize");
}

/// Resolve OCR URL: unset → platform default; set-but-blank → heuristic (no HTTP).
/// Note: qputenv(name, {}) unsets; tests use a whitespace value which trims to empty.
static QString resolveHttpEndpoint()
{
  if (!qEnvironmentVariableIsSet("BLOP_MATH_OCR_URL"))
    return MathInkRecognitionService::defaultHttpEndpoint();
  return qEnvironmentVariable("BLOP_MATH_OCR_URL").trimmed();
}

MathInkRecognitionResult MathInkRecognitionService::tryOnnx(const QImage &inkImage)
{
  MathInkRecognitionResult out;
  if (inkImage.isNull())
    return out;
#ifdef BLOP_HAS_ONNX_OCR
  if (!MathInkRecognizer::instance().isAvailable())
    return out;
  const QString raw = MathInkRecognizer::instance().recognize(inkImage);
  const QString expr = LatexToBlopConverter::stripFunctionPrefix(raw);
  if (expr.isEmpty())
    return out;
  out.expression = expr;
  out.candidates = QStringList{expr};
  out.source = QStringLiteral("onnx");
#else
  Q_UNUSED(inkImage);
#endif
  return out;
}

MathInkRecognitionResult
MathInkRecognitionService::localHeuristic(const QVector<MathInkStrokeInput> &strokes)
{
  MathInkRecognitionResult out;
  if (strokes.isEmpty())
    return out;

  QRectF bb;
  for (const auto &s : strokes)
    bb = bb.united(s.path.boundingRect());
  if (bb.isEmpty())
    return out;

  const qreal fullH = bb.height();
  const qreal fullW = bb.width();

  qreal equalsRightEdge = -1e9;
  for (int i = 0; i < strokes.size(); ++i) {
    const QRectF r1 = strokes[i].path.boundingRect();
    if (!isHorizontalStroke(strokes[i].path))
      continue;
    if (r1.width() > fullW * 0.35)
      continue;

    for (int j = i + 1; j < strokes.size(); ++j) {
      const QRectF r2 = strokes[j].path.boundingRect();
      if (!isHorizontalStroke(strokes[j].path))
        continue;
      if (r2.width() > fullW * 0.35)
        continue;

      const qreal overlap =
          qMin(r1.right(), r2.right()) - qMax(r1.left(), r2.left());
      if (overlap < qMin(r1.width(), r2.width()) * 0.4)
        continue;

      const qreal vGap = std::abs(r1.center().y() - r2.center().y());
      if (vGap < 3.0 || vGap > fullH * 0.45)
        continue;

      const qreal wRatio =
          qMin(r1.width(), r2.width()) / qMax(r1.width(), r2.width());
      if (wRatio < 0.4)
        continue;

      equalsRightEdge = qMax(r1.right(), r2.right());
      break;
    }
    if (equalsRightEdge > -1e8)
      break;
  }

  QVector<const MathInkStrokeInput *> expr;
  QRectF eBB;
  if (equalsRightEdge > -1e8) {
    const qreal threshold = equalsRightEdge + 4.0;
    for (const auto &s : strokes) {
      if (s.path.boundingRect().center().x() > threshold) {
        expr.append(&s);
        eBB = eBB.united(s.path.boundingRect());
      }
    }
  }
  if (expr.isEmpty()) {
    for (const auto &s : strokes)
      expr.append(&s);
    eBB = bb;
  }
  if (expr.isEmpty()) {
    out.expression = QStringLiteral("x");
    out.candidates = QStringList{out.expression};
    out.source = QStringLiteral("local");
    return out;
  }

  const qreal eH = qMax(1.0, eBB.height());
  const qreal eW = qMax(1.0, eBB.width());
  const qreal aspect = eW / eH;

  int superscriptCount = 0;
  int baseCount = 0;
  int verticalCount = 0;
  int wavyCount = 0;
  const qreal supThreshold = eBB.top() + eH * 0.40;
  for (const auto *s : expr) {
    const QRectF sb = s->path.boundingRect();
    const bool isSmall =
        sb.height() < eH * 0.50 && sb.width() < eW * 0.40;
    if (isSmall && sb.center().y() < supThreshold)
      ++superscriptCount;
    else
      ++baseCount;
    if (isVerticalStroke(s->path))
      ++verticalCount;
    const qreal curv = strokeCurvature(s->path);
    const qreal plen = pathLength(s->path);
    const qreal span = qMax(1.0, QLineF(sb.topLeft(), sb.bottomRight()).length());
    if (curv > 7.0 && plen > span * 1.35)
      ++wavyCount;
  }

  bool hasPlus = false;
  for (int i = 0; i < expr.size() && !hasPlus; ++i) {
    const QRectF ri = expr[i]->path.boundingRect();
    if (ri.width() < 3.0 && ri.height() < 3.0)
      continue;
    for (int j = i + 1; j < expr.size(); ++j) {
      const QRectF rj = expr[j]->path.boundingRect();
      if (!ri.intersects(rj.adjusted(-2, -2, 2, 2)))
        continue;
      const bool iH = ri.width() > ri.height();
      const bool jH = rj.width() > rj.height();
      if (iH == jH)
        continue;
      if (ri.width() > eW * 0.35 || rj.width() > eW * 0.35)
        continue;
      if (ri.height() > eH * 0.55 || rj.height() > eH * 0.55)
        continue;
      hasPlus = true;
      break;
    }
  }

  bool hasMinus = false;
  for (const auto *s : expr) {
    if (!isHorizontalStroke(s->path, 0.30))
      continue;
    const QRectF sb = s->path.boundingRect();
    if (sb.width() > eW * 0.35)
      continue;
    const qreal cy = sb.center().y();
    if (cy > eBB.top() + eH * 0.25 && cy < eBB.top() + eH * 0.75) {
      hasMinus = true;
      break;
    }
  }

  bool hasFraction = false;
  int aboveBar = 0;
  int belowBar = 0;
  for (const auto *s : expr) {
    if (!isHorizontalStroke(s->path, 0.22))
      continue;
    const QRectF bar = s->path.boundingRect();
    if (bar.width() <= eW * 0.45)
      continue;
    hasFraction = true;
    for (const auto *o : expr) {
      if (o == s)
        continue;
      const qreal cy = o->path.boundingRect().center().y();
      if (cy < bar.center().y() - 2.0)
        ++aboveBar;
      else if (cy > bar.center().y() + 2.0)
        ++belowBar;
    }
    break;
  }

  // |x| style: two tall verticals near left/right of the expression.
  bool hasAbs = false;
  if (verticalCount >= 2) {
    qreal leftV = 1e9;
    qreal rightV = -1e9;
    for (const auto *s : expr) {
      if (!isVerticalStroke(s->path))
        continue;
      const QRectF sb = s->path.boundingRect();
      if (sb.height() < eH * 0.55)
        continue;
      leftV = qMin(leftV, sb.center().x());
      rightV = qMax(rightV, sb.center().x());
    }
    hasAbs = (rightV - leftV) > eW * 0.45;
  }

  qreal totalCurv = 0.0;
  int curvN = 0;
  for (const auto *s : expr) {
    const qreal c = strokeCurvature(s->path);
    if (c > 0.0) {
      totalCurv += c;
      ++curvN;
    }
  }
  const qreal avgCurv = curvN > 0 ? totalCurv / curvN : 0.0;
  const int strokeN = expr.size();

  // Soft scoring: several families can score; top ranks become chips.
  struct Ranked {
    QString expr;
    int score{0};
  };
  QVector<Ranked> ranked;
  auto bump = [&](const QString &e, int s) {
    if (e.isEmpty() || s <= 0)
      return;
    for (Ranked &r : ranked) {
      if (r.expr == e) {
        r.score = qMax(r.score, s);
        return;
      }
    }
    ranked.push_back({e, s});
  };

  if (hasAbs) {
    bump(QStringLiteral("abs(x)"), 92);
    bump(QStringLiteral("sqrt(x)"), 40);
    bump(QStringLiteral("x"), 25);
  }
  if (hasFraction && aboveBar > 0 && belowBar > 0) {
    bump(QStringLiteral("1/x"), 90);
    bump(QStringLiteral("(x+1)/x"), 55);
    bump(QStringLiteral("x/(x+1)"), 50);
  } else if (hasFraction) {
    bump(QStringLiteral("1/x"), 78);
    bump(QStringLiteral("2/x"), 48);
    bump(QStringLiteral("x/2"), 42);
  }

  if (superscriptCount >= 2 || (superscriptCount >= 1 && baseCount >= 3 && avgCurv < 6.0)) {
    bump(hasPlus ? QStringLiteral("x^3+1")
                 : (hasMinus ? QStringLiteral("x^3-1") : QStringLiteral("x^3")),
         88);
    bump(QStringLiteral("x^2"), 60);
    bump(QStringLiteral("x^2+1"), 45);
  } else if (superscriptCount >= 1) {
    bump(hasPlus ? QStringLiteral("x^2+1")
                 : (hasMinus ? QStringLiteral("x^2-1") : QStringLiteral("x^2")),
         86 + (hasPlus || hasMinus ? 4 : 0));
    bump(QStringLiteral("x^3"), 50);
    bump(QStringLiteral("2*x"), 30);
  }

  const bool trigShape =
      (wavyCount >= 1 && aspect > 1.25 && avgCurv > 6.0) ||
      (avgCurv > 7.5 && aspect > 1.4 && strokeN <= 4);
  if (trigShape) {
    const int sinScore =
        (verticalCount == 0 ? 84 : 70) + qBound(0, int(avgCurv), 12);
    const int cosScore =
        (verticalCount >= 1 ? 82 : 62) + qBound(0, int(avgCurv * 0.5), 8);
    bump(QStringLiteral("sin(x)"), sinScore);
    bump(QStringLiteral("cos(x)"), cosScore);
    bump(QStringLiteral("tan(x)"), 40);
  }

  if (avgCurv > 5.0 && superscriptCount == 0 && !hasFraction && !trigShape)
    bump(QStringLiteral("x^2"), 58 + int(qMin(20.0, avgCurv)));

  if (hasPlus && superscriptCount == 0) {
    bump(QStringLiteral("x+1"), 80);
    bump(QStringLiteral("2*x+1"), 55);
    bump(QStringLiteral("x^2+1"), 40);
  }
  if (hasMinus && superscriptCount == 0 && !hasFraction) {
    bump(QStringLiteral("x-1"), 78);
    bump(QStringLiteral("2*x-1"), 52);
    bump(QStringLiteral("x^2-1"), 38);
  }

  if (baseCount <= 2 && avgCurv < 3.5 && verticalCount == 0 && strokeN <= 2)
    bump(QStringLiteral("x"), 85);
  if (verticalCount >= 1 && baseCount <= 3 && avgCurv < 4.5 && superscriptCount == 0)
    bump(QStringLiteral("2*x"), 76);
  if (strokeN >= 3 && avgCurv < 4.0 && !hasPlus && !hasMinus && superscriptCount == 0)
    bump(QStringLiteral("3*x"), 45);

  // Always offer a small palette so the user can recover quickly.
  bump(QStringLiteral("x"), 12);
  bump(QStringLiteral("x^2"), 12);
  bump(QStringLiteral("2*x"), 12);
  bump(QStringLiteral("sin(x)"), 10);
  bump(QStringLiteral("cos(x)"), 8);

  std::sort(ranked.begin(), ranked.end(),
            [](const Ranked &a, const Ranked &b) { return a.score > b.score; });

  QStringList keep;
  for (const Ranked &r : ranked) {
    const ParsedExpression pe =
        MathExpressionParser::parseFunctionExpression(r.expr);
    if (!pe.ok)
      continue;
    const QString norm =
        pe.normalizedInput.isEmpty() ? r.expr : pe.normalizedInput;
    if (!keep.contains(norm))
      keep.append(norm);
    if (keep.size() >= 6)
      break;
  }
  if (keep.isEmpty())
    keep.append(QStringLiteral("x"));

  out.expression = keep.first();
  out.candidates = keep;
  out.source = QStringLiteral("local");
  return out;
}

void MathInkRecognitionService::abortPending()
{
  if (!m_pending)
    return;
  QNetworkReply *rep = m_pending;
  m_pending = nullptr;
  // Detach finished handler so a late ConnectionRefused doesn't overwrite
  // a fresher local result after abort.
  rep->disconnect(this);
  rep->abort();
  rep->deleteLater();
}

void MathInkRecognitionService::recognizeAsync(
    const QImage &inkImage, const QVector<MathInkStrokeInput> &strokes,
    Callback cb)
{
  if (!cb)
    return;

  const auto onnx = tryOnnx(inkImage);
  if (onnx.ok()) {
    cb(onnx);
    return;
  }

  // Cloud-first: wait for StudyFlow/Gemini. Local heuristic is only the
  // fallback after timeout/error — showing it first made recognition feel
  // random (wrong x/sin chips while the real answer was still in flight).
  const QString endpoint = resolveHttpEndpoint();
  if (endpoint.isEmpty()) {
    cb(localHeuristic(strokes));
    return;
  }

  startHttp(inkImage, strokes, std::move(cb), /*alreadyDeliveredLocal=*/false,
            /*localExpression=*/QString());
}

void MathInkRecognitionService::startHttp(
    const QImage &inkImage, const QVector<MathInkStrokeInput> &strokes,
    Callback cb, bool alreadyDeliveredLocal, const QString &localExpression)
{
  const QString endpoint = resolveHttpEndpoint();
  if (endpoint.isEmpty()) {
    if (!alreadyDeliveredLocal && cb)
      cb(localHeuristic(strokes));
    return;
  }
  abortPending();

  QByteArray pngBytes;
  {
    QBuffer buf(&pngBytes);
    buf.open(QIODevice::WriteOnly);
    inkImage.save(&buf, "PNG");
  }

  QJsonObject payload;
  payload.insert(QStringLiteral("ink_png_base64"),
                 QString::fromLatin1(pngBytes.toBase64()));

  QJsonArray strokesArr;
  for (const auto &s : strokes) {
    QJsonArray pts;
    for (int i = 0; i < s.path.elementCount(); ++i) {
      const auto e = s.path.elementAt(i);
      pts.append(QJsonArray{e.x, e.y});
    }
    strokesArr.append(pts);
  }
  payload.insert(QStringLiteral("strokes"), strokesArr);

  QRectF bb;
  for (const auto &s : strokes)
    bb = bb.united(s.path.boundingRect());
  if (!bb.isEmpty()) {
    const qreal scaleX = 1000.0 / qMax(1.0, bb.width());
    const qreal scaleY = 1000.0 / qMax(1.0, bb.height());
    const qreal scale = qMin(scaleX, scaleY);
    QJsonArray normArr;
    for (const auto &s : strokes) {
      QJsonArray pts;
      for (int i = 0; i < s.path.elementCount(); ++i) {
        const auto e = s.path.elementAt(i);
        pts.append(QJsonArray{(e.x - bb.left()) * scale,
                              (e.y - bb.top()) * scale});
      }
      normArr.append(pts);
    }
    payload.insert(QStringLiteral("strokes_normalized"), normArr);
  }
  if (!localExpression.isEmpty())
    payload.insert(QStringLiteral("current_expression"), localExpression);

  QNetworkRequest req{QUrl(endpoint)};
  req.setHeader(QNetworkRequest::ContentTypeHeader,
                QStringLiteral("application/json"));
  // Dead localhost used to sit ~15s; keep a short race window.
  req.setTransferTimeout(kHttpTimeoutMs);

  const QVector<MathInkStrokeInput> strokesCopy = strokes;

  m_pending =
      m_nam->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
  connect(m_pending, &QNetworkReply::finished, this,
          [this, cb = std::move(cb), strokesCopy, alreadyDeliveredLocal,
           localExpression]() {
            QNetworkReply *rep = m_pending;
            m_pending = nullptr;
            auto finishLocal = [&]() {
              if (alreadyDeliveredLocal)
                return;
              cb(localHeuristic(strokesCopy));
            };
            if (!rep) {
              finishLocal();
              return;
            }
            const auto err = rep->error();
            const QByteArray body = rep->readAll();
            rep->deleteLater();
            if (err != QNetworkReply::NoError) {
              finishLocal();
              return;
            }
            const QJsonObject obj = QJsonDocument::fromJson(body).object();
            QString expr = LatexToBlopConverter::stripFunctionPrefix(
                obj.value(QStringLiteral("expression")).toString().trimmed());
            if (expr.isEmpty()) {
              finishLocal();
              return;
            }
            MathInkRecognitionResult out;
            out.expression = expr;
            QStringList cands{expr};
            const QJsonArray arr = obj.value(QStringLiteral("candidates")).toArray();
            for (const QJsonValue &v : arr) {
              const QString c =
                  LatexToBlopConverter::stripFunctionPrefix(v.toString().trimmed());
              if (!c.isEmpty() && !cands.contains(c))
                cands.append(c);
            }
            out.candidates = cands;
            out.source = QStringLiteral("http");
            // Upgrade even when identical so the UI can show "server".
            cb(out);
          });
}
