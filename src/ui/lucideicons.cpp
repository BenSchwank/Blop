// Lucide icons (ISC license) — sources pinned to lucide-icons/lucide tag
// 1.89.0 (third_party/lucide/LICENSE). Only the SVG element subset the
// icons use is embedded here: path d / circle / ellipse / rect(+rx/ry) /
// line / polyline / polygon, rendered as ONE stroked QPainterPath
// (2-unit pen, round caps/joins) so overlaps never double-darken.

#include "lucideicons.h"

#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <QtMath>
#include <cmath>

namespace {

struct LucideIcon {
  const char *name;
  const char *const *elements; // SVG element strings, 24×24 grid
};

// clang-format off
const char *const kArrowUpRight[] = {
    "<path d=\"M7 7h10v10\" />", "<path d=\"M7 17 17 7\" />", nullptr};
const char *const kChartSpline[] = {
    "<path d=\"M3 3v16a2 2 0 0 0 2 2h16\" />",
    "<path d=\"M7 16c.5-2 1.5-7 4-7 2 0 2 3 4 3 2.5 0 4.5-5 5-7\" />",
    nullptr};
const char *const kCircle[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"10\" />", nullptr};
const char *const kEllipsisVertical[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"1\" />",
    "<circle cx=\"12\" cy=\"5\" r=\"1\" />",
    "<circle cx=\"12\" cy=\"19\" r=\"1\" />", nullptr};
const char *const kEraser[] = {
    "<path d=\"M21 21H8a2 2 0 0 1-1.42-.587l-3.994-3.999a2 2 0 0 1 0-2.828l10-10a2 2 0 0 1 2.829 0l5.999 6a2 2 0 0 1 0 2.828L12.834 21\" />",
    "<path d=\"m5.082 11.09 8.828 8.828\" />", nullptr};
const char *const kFile[] = {
    "<path d=\"M6 22a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h8a2.4 2.4 0 0 1 1.704.706l3.588 3.588A2.4 2.4 0 0 1 20 8v12a2 2 0 0 1-2 2z\" />",
    "<path d=\"M14 2v5a1 1 0 0 0 1 1h5\" />", nullptr};
const char *const kHand[] = {
    "<path d=\"M18 11V6a2 2 0 0 0-2-2 2 2 0 0 0-2 2\" />",
    "<path d=\"M14 10V4a2 2 0 0 0-2-2 2 2 0 0 0-2 2v2\" />",
    "<path d=\"M10 10.5V6a2 2 0 0 0-2-2 2 2 0 0 0-2 2v8\" />",
    "<path d=\"M18 8a2 2 0 1 1 4 0v6a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-5.99-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15\" />",
    nullptr};
const char *const kHighlighter[] = {
    "<path d=\"m9 11-6 6v3h9l3-3\" />",
    "<path d=\"m22 12-4.6 4.6a2 2 0 0 1-2.8 0l-5.2-5.2a2 2 0 0 1 0-2.8L14 4\" />",
    nullptr};
const char *const kImage[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" ry=\"2\" />",
    "<circle cx=\"9\" cy=\"9\" r=\"2\" />",
    "<path d=\"m21 15-3.086-3.086a2 2 0 0 0-2.828 0L6 21\" />", nullptr};
const char *const kLasso[] = {
    "<path d=\"M3.704 14.467a10 8 0 1 1 3.115 2.375\" />",
    "<path d=\"M7 22a5 5 0 0 1-2-3.994\" />",
    "<circle cx=\"5\" cy=\"16\" r=\"2\" />", nullptr};
const char *const kMoveHorizontal[] = {
    "<path d=\"m18 8 4 4-4 4\" />", "<path d=\"M2 12h20\" />",
    "<path d=\"m6 8-4 4 4 4\" />", nullptr};
const char *const kPen[] = {
    "<path d=\"M21.174 6.812a1 1 0 0 0-3.986-3.987L3.842 16.174a2 2 0 0 0-.5.83l-1.321 4.352a.5.5 0 0 0 .623.622l4.353-1.32a2 2 0 0 0 .83-.497z\" />",
    nullptr};
const char *const kPencil[] = {
    "<path d=\"M21.174 6.812a1 1 0 0 0-3.986-3.987L3.842 16.174a2 2 0 0 0-.5.83l-1.321 4.352a.5.5 0 0 0 .623.622l4.353-1.32a2 2 0 0 0 .83-.497z\" />",
    "<path d=\"m15 5 4 4\" />", nullptr};
const char *const kPi[] = {
    "<line x1=\"9\" x2=\"9\" y1=\"4\" y2=\"20\" />",
    "<path d=\"M4 7c0-1.7 1.3-3 3-3h13\" />",
    "<path d=\"M18 20c-1.7 0-3-1.3-3-3V4\" />", nullptr};
const char *const kPlus[] = {
    "<path d=\"M5 12h14\" />", "<path d=\"M12 5v14\" />", nullptr};
const char *const kRedo2[] = {
    "<path d=\"m15 14 5-5-5-5\" />",
    "<path d=\"M20 9H9.5A5.5 5.5 0 0 0 4 14.5 5.5 5.5 0 0 0 9.5 20H13\" />",
    nullptr};
const char *const kRuler[] = {
    "<path d=\"M21.3 15.3a2.4 2.4 0 0 1 0 3.4l-2.6 2.6a2.4 2.4 0 0 1-3.4 0L2.7 8.7a2.41 2.41 0 0 1 0-3.4l2.6-2.6a2.41 2.41 0 0 1 3.4 0Z\" />",
    "<path d=\"m14.5 12.5 2-2\" />", "<path d=\"m11.5 9.5 2-2\" />",
    "<path d=\"m8.5 6.5 2-2\" />", "<path d=\"m17.5 15.5 2-2\" />", nullptr};
const char *const kShapes[] = {
    "<path d=\"M8.3 10a.7.7 0 0 1-.626-1.079L11.4 3a.7.7 0 0 1 1.198-.043L16.3 8.9a.7.7 0 0 1-.572 1.1Z\" />",
    "<rect x=\"3\" y=\"14\" width=\"7\" height=\"7\" rx=\"1\" />",
    "<circle cx=\"17.5\" cy=\"17.5\" r=\"3.5\" />", nullptr};
const char *const kSigma[] = {
    "<path d=\"M18 7V5a1 1 0 0 0-1-1H6.5a.5.5 0 0 0-.4.8l4.5 6a2 2 0 0 1 0 2.4l-4.5 6a.5.5 0 0 0 .4.8H17a1 1 0 0 0 1-1v-2\" />",
    nullptr};
const char *const kSlidersHorizontal[] = {
    "<path d=\"M10 5H3\" />", "<path d=\"M12 19H3\" />",
    "<path d=\"M14 3v4\" />", "<path d=\"M16 17v4\" />",
    "<path d=\"M21 12h-9\" />", "<path d=\"M21 19h-5\" />",
    "<path d=\"M21 5h-7\" />", "<path d=\"M8 10v4\" />",
    "<path d=\"M8 12H3\" />", nullptr};
const char *const kSquareDashed[] = {
    "<path d=\"M5 3a2 2 0 0 0-2 2\" />", "<path d=\"M19 3a2 2 0 0 1 2 2\" />",
    "<path d=\"M21 19a2 2 0 0 1-2 2\" />", "<path d=\"M5 21a2 2 0 0 1-2-2\" />",
    "<path d=\"M9 3h1\" />", "<path d=\"M9 21h1\" />",
    "<path d=\"M14 3h1\" />", "<path d=\"M14 21h1\" />",
    "<path d=\"M3 9v1\" />", "<path d=\"M21 9v1\" />",
    "<path d=\"M3 14v1\" />", "<path d=\"M21 14v1\" />", nullptr};
const char *const kSquare[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />", nullptr};
const char *const kStickyNote[] = {
    "<path d=\"M21 9a2.4 2.4 0 0 0-.706-1.706l-3.588-3.588A2.4 2.4 0 0 0 15 3H5a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2z\" />",
    "<path d=\"M15 3v5a1 1 0 0 0 1 1h5\" />", nullptr};
const char *const kTriangleRight[] = {
    "<path d=\"M22 18a2 2 0 0 1-2 2H3c-1.1 0-1.3-.6-.4-1.3L20.4 4.3c.9-.7 1.6-.4 1.6.7Z\" />",
    nullptr};
const char *const kType[] = {
    "<path d=\"M12 4v16\" />", "<path d=\"M4 7V5a1 1 0 0 1 1-1h14a1 1 0 0 1 1 1v2\" />",
    "<path d=\"M9 20h6\" />", nullptr};
const char *const kUndo2[] = {
    "<path d=\"M9 14 4 9l5-5\" />",
    "<path d=\"M4 9h10.5a5.5 5.5 0 0 1 5.5 5.5 5.5 5.5 0 0 1-5.5 5.5H11\" />",
    nullptr};
const char *const kWandSparkles[] = {
    "<path d=\"m21.64 3.64-1.28-1.28a1.21 1.21 0 0 0-1.72 0L2.36 18.64a1.21 1.21 0 0 0 0 1.72l1.28 1.28a1.2 1.2 0 0 0 1.72 0L21.64 5.36a1.2 1.2 0 0 0 0-1.72\" />",
    "<path d=\"m14 7 3 3\" />", "<path d=\"M5 6v4\" />",
    "<path d=\"M19 14v4\" />", "<path d=\"M10 2v2\" />",
    "<path d=\"M7 8H3\" />", "<path d=\"M21 16h-4\" />",
    "<path d=\"M11 3H9\" />", nullptr};
const char *const kZoomIn[] = {
    "<circle cx=\"11\" cy=\"11\" r=\"8\" />",
    "<line x1=\"21\" x2=\"16.65\" y1=\"21\" y2=\"16.65\" />",
    "<line x1=\"11\" x2=\"11\" y1=\"8\" y2=\"14\" />",
    "<line x1=\"8\" x2=\"14\" y1=\"11\" y2=\"11\" />", nullptr};
const char *const kZoomOut[] = {
    "<circle cx=\"11\" cy=\"11\" r=\"8\" />",
    "<line x1=\"21\" x2=\"16.65\" y1=\"21\" y2=\"16.65\" />",
    "<line x1=\"8\" x2=\"14\" y1=\"11\" y2=\"11\" />", nullptr};

// Custom icons authored in Lucide style (24 grid, 2-unit stroke).
const char *const kLine[] = {
    "<line x1=\"7\" y1=\"17\" x2=\"17\" y2=\"7\" />",
    "<circle cx=\"5\" cy=\"19\" r=\"2\" />",
    "<circle cx=\"19\" cy=\"5\" r=\"2\" />", nullptr};
const char *const kAxes[] = {
    "<path d=\"M5 3v16h16\" />",
    "<path d=\"m2 6 3-3 3 3\" />", "<path d=\"m18 16 3 3-3 3\" />", nullptr};
const char *const kSine[] = {
    "<path d=\"M2 12c2.5-7 7.5-7 10 0s7.5 7 10 0\" />", nullptr};
// clang-format on

const LucideIcon kIcons[] = {
    {"arrow-up-right", kArrowUpRight},
    {"chart-spline", kChartSpline},
    {"circle", kCircle},
    {"ellipsis-vertical", kEllipsisVertical},
    {"eraser", kEraser},
    {"file", kFile},
    {"hand", kHand},
    {"highlighter", kHighlighter},
    {"image", kImage},
    {"lasso", kLasso},
    {"move-horizontal", kMoveHorizontal},
    {"pen", kPen},
    {"pencil", kPencil},
    {"pi", kPi},
    {"plus", kPlus},
    {"redo-2", kRedo2},
    {"ruler", kRuler},
    {"shapes", kShapes},
    {"sigma", kSigma},
    {"sliders-horizontal", kSlidersHorizontal},
    {"square-dashed", kSquareDashed},
    {"square", kSquare},
    {"sticky-note", kStickyNote},
    {"triangle-right", kTriangleRight},
    {"type", kType},
    {"undo-2", kUndo2},
    {"wand-sparkles", kWandSparkles},
    {"zoom-in", kZoomIn},
    {"zoom-out", kZoomOut},
    // custom
    {"line", kLine},
    {"axes", kAxes},
    {"sine", kSine},
};

// ------------------------------------------------------------- parsing ---

QString attr(const QString &el, const QString &name) {
  const QString key = name + QLatin1String("=\"");
  int i = 0;
  for (;;) {
    i = el.indexOf(key, i);
    if (i < 0)
      return QString();
    // Require a word boundary before the key: "x" must not match "rx".
    if (i == 0 || el[i - 1].isSpace())
      break;
    ++i;
  }
  const int j = el.indexOf(QLatin1Char('"'), i + key.size());
  return j < 0 ? QString() : el.mid(i + key.size(), j - i - key.size());
}

qreal num(const QString &el, const QString &name, qreal def = 0.0) {
  const QString v = attr(el, name);
  return v.isEmpty() ? def : v.toDouble();
}

// Split a path `d` string into commands + numbers.
struct PathParser {
  QString s;
  int pos = 0;

  QChar peekCmd() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    if (pos < s.size() && s[pos].isLetter())
      return s[pos];
    return QChar();
  }
  QChar takeCmd() {
    const QChar c = peekCmd();
    if (!c.isNull())
      ++pos;
    return c;
  }
  bool hasNumber() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    if (pos >= s.size())
      return false;
    const QChar c = s[pos];
    return c.isDigit() || c == QLatin1Char('-') || c == QLatin1Char('+') ||
           c == QLatin1Char('.');
  }
  qreal number() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    const int start = pos;
    if (pos < s.size() && (s[pos] == QLatin1Char('-') || s[pos] == QLatin1Char('+')))
      ++pos;
    while (pos < s.size() && s[pos].isDigit())
      ++pos;
    if (pos < s.size() && s[pos] == QLatin1Char('.')) { // at most one '.'
      ++pos;
      while (pos < s.size() && s[pos].isDigit())
        ++pos;
    }
    if (pos < s.size() && (s[pos] == QLatin1Char('e') || s[pos] == QLatin1Char('E'))) {
      ++pos;
      if (pos < s.size() && (s[pos] == QLatin1Char('-') || s[pos] == QLatin1Char('+')))
        ++pos;
      while (pos < s.size() && s[pos].isDigit())
        ++pos;
    }
    return s.mid(start, pos - start).toDouble();
  }
};

// Endpoint-parametrized arc → cubic segments appended to `path`.
void arcTo(QPainterPath &path, qreal rx, qreal ry, qreal xRot, bool large,
           bool sweep, QPointF to) {
  const QPointF from = path.currentPosition();
  if (rx == 0.0 || ry == 0.0 || (from - to).manhattanLength() < 1e-6) {
    path.lineTo(to);
    return;
  }
  rx = std::fabs(rx);
  ry = std::fabs(ry);
  const qreal phi = qDegreesToRadians(xRot);
  const qreal cosPhi = std::cos(phi), sinPhi = std::sin(phi);
  const qreal dx = (from.x() - to.x()) / 2.0;
  const qreal dy = (from.y() - to.y()) / 2.0;
  const qreal x1p = cosPhi * dx + sinPhi * dy;
  const qreal y1p = -sinPhi * dx + cosPhi * dy;
  qreal lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
  if (lam > 1.0) {
    const qreal f = std::sqrt(lam);
    rx *= f;
    ry *= f;
  }
  qreal num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
  qreal den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
  qreal co = den > 0 ? std::sqrt(qMax(0.0, num / den)) : 0.0;
  if (large == sweep)
    co = -co;
  const qreal cxp = co * rx * y1p / ry;
  const qreal cyp = -co * ry * x1p / rx;
  const qreal cx = cosPhi * cxp - sinPhi * cyp + (from.x() + to.x()) / 2.0;
  const qreal cy = sinPhi * cxp + cosPhi * cyp + (from.y() + to.y()) / 2.0;

  auto angle = [](qreal ux, qreal uy, qreal vx, qreal vy) {
    const qreal d = std::sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
    qreal a = std::acos(qBound(-1.0, (ux * vx + uy * vy) / d, 1.0));
    if (ux * vy - uy * vx < 0)
      a = -a;
    return a;
  };
  qreal theta1 = angle(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry);
  qreal dTheta = angle((x1p - cxp) / rx, (y1p - cyp) / ry,
                       (-x1p - cxp) / rx, (-y1p - cyp) / ry);
  if (!sweep && dTheta > 0)
    dTheta -= 2.0 * M_PI;
  else if (sweep && dTheta < 0)
    dTheta += 2.0 * M_PI;

  const int segs = qMax(1, int(std::ceil(std::fabs(dTheta) / (M_PI / 2.0))));
  const qreal delta = dTheta / segs;
  for (int i = 0; i < segs; ++i) {
    const qreal t1 = theta1 + i * delta;
    const qreal t2 = t1 + delta;
    const qreal alpha =
        (4.0 / 3.0) * std::tan((t2 - t1) / 4.0);
    const qreal c1 = std::cos(t1), s1 = std::sin(t1);
    const qreal c2 = std::cos(t2), s2 = std::sin(t2);
    auto pt = [&](qreal ct, qreal st) {
      return QPointF(cx + rx * ct * cosPhi - ry * st * sinPhi,
                     cy + rx * ct * sinPhi + ry * st * cosPhi);
    };
    const QPointF p1 = pt(c1, s1);
    const QPointF p2 = pt(c2, s2);
    const QPointF d1(-rx * s1 * cosPhi - ry * c1 * sinPhi,
                     -rx * s1 * sinPhi + ry * c1 * cosPhi);
    const QPointF d2(-rx * s2 * cosPhi - ry * c2 * sinPhi,
                     -rx * s2 * sinPhi + ry * c2 * cosPhi);
    path.cubicTo(p1 + alpha * d1, p2 - alpha * d2, p2);
  }
}

void parsePathData(QPainterPath &path, const QString &d) {
  PathParser pp{d};
  QChar cmd;
  QPointF cur, start, prevC2, prevQ;
  bool haveC = false, haveQ = false;
  while (pp.pos < pp.s.size()) {
    QChar c = pp.peekCmd();
    if (!c.isNull())
      cmd = pp.takeCmd();
    else if (cmd == QLatin1Char('M'))
      cmd = QLatin1Char('L'); // implicit lineto after moveto
    else if (cmd == QLatin1Char('m'))
      cmd = QLatin1Char('l');
    const bool rel = cmd.isLower();
    const QChar up = cmd.toUpper();
    if (up != QLatin1Char('C') && up != QLatin1Char('S'))
      haveC = false;
    if (up != QLatin1Char('Q') && up != QLatin1Char('T'))
      haveQ = false;
    if (up == QLatin1Char('Z')) {
      if (pp.hasNumber())
        break; // malformed: coordinates after close
      path.closeSubpath();
      cur = start;
      continue;
    }
    if (up == QLatin1Char('M')) {
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.moveTo(pt);
      start = pt;
      cur = pt;
      continue;
    }
    if (!pp.hasNumber())
      break;
    if (up == QLatin1Char('L')) {
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.lineTo(pt);
      cur = pt;
    } else if (up == QLatin1Char('H')) {
      qreal x = pp.number();
      if (rel)
        x += cur.x();
      path.lineTo(x, cur.y());
      cur.setX(x);
    } else if (up == QLatin1Char('V')) {
      qreal y = pp.number();
      if (rel)
        y += cur.y();
      path.lineTo(cur.x(), y);
      cur.setY(y);
    } else if (up == QLatin1Char('C')) {
      const qreal c1x = pp.number();
      const qreal c1y = pp.number();
      const qreal c2x = pp.number();
      const qreal c2y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c1(c1x, c1y), c2(c2x, c2y), pt(x, y);
      if (rel) {
        c1 += cur;
        c2 += cur;
        pt += cur;
      }
      path.cubicTo(c1, c2, pt);
      prevC2 = c2;
      haveC = true;
      cur = pt;
    } else if (up == QLatin1Char('S')) {
      QPointF c1 = haveC ? 2.0 * cur - prevC2 : cur;
      const qreal c2x = pp.number();
      const qreal c2y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c2(c2x, c2y), pt(x, y);
      if (rel) {
        c2 += cur;
        pt += cur;
      }
      path.cubicTo(c1, c2, pt);
      prevC2 = c2;
      haveC = true;
      cur = pt;
    } else if (up == QLatin1Char('Q')) {
      const qreal c1x = pp.number();
      const qreal c1y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c1(c1x, c1y), pt(x, y);
      if (rel) {
        c1 += cur;
        pt += cur;
      }
      path.quadTo(c1, pt);
      prevQ = c1;
      haveQ = true;
      cur = pt;
    } else if (up == QLatin1Char('T')) {
      QPointF c1 = haveQ ? 2.0 * cur - prevQ : cur;
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.quadTo(c1, pt);
      prevQ = c1;
      haveQ = true;
      cur = pt;
    } else if (up == QLatin1Char('A')) {
      const qreal rx = pp.number();
      const qreal ry = pp.number();
      const qreal rot = pp.number();
      const int large = int(pp.number());
      const int sweep = int(pp.number());
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      arcTo(path, rx, ry, rot, large != 0, sweep != 0, pt);
      cur = pt;
    } else {
      break;
    }
  }
}

QVector<QPointF> parsePoints(const QString &pts) {
  QVector<QPointF> out;
  const auto parts = pts.simplified().split(QLatin1Char(' '));
  for (const auto &pair : parts) {
    const auto xy = pair.split(QLatin1Char(','));
    if (xy.size() == 2)
      out.append(QPointF(xy[0].toDouble(), xy[1].toDouble()));
  }
  return out;
}

void addElement(QPainterPath &path, const QString &el) {
  if (el.startsWith(QLatin1String("<path"))) {
    parsePathData(path, attr(el, QStringLiteral("d")));
  } else if (el.startsWith(QLatin1String("<circle"))) {
    const qreal r = num(el, QStringLiteral("r"));
    path.addEllipse(QPointF(num(el, QStringLiteral("cx")),
                            num(el, QStringLiteral("cy"))),
                    r, r);
  } else if (el.startsWith(QLatin1String("<ellipse"))) {
    path.addEllipse(QPointF(num(el, QStringLiteral("cx")),
                            num(el, QStringLiteral("cy"))),
                    num(el, QStringLiteral("rx")),
                    num(el, QStringLiteral("ry")));
  } else if (el.startsWith(QLatin1String("<rect"))) {
    const qreal x = num(el, QStringLiteral("x"));
    const qreal y = num(el, QStringLiteral("y"));
    const qreal w = num(el, QStringLiteral("width"));
    const qreal h = num(el, QStringLiteral("height"));
    qreal rx = num(el, QStringLiteral("rx"), -1);
    qreal ry = num(el, QStringLiteral("ry"), -1);
    if (rx < 0)
      rx = ry < 0 ? 0 : ry; // per spec: missing rx/ry defaults to the other
    if (ry < 0)
      ry = rx;
    if (rx > 0 || ry > 0)
      path.addRoundedRect(x, y, w, h, rx, ry);
    else
      path.addRect(x, y, w, h);
  } else if (el.startsWith(QLatin1String("<line"))) {
    path.moveTo(num(el, QStringLiteral("x1")), num(el, QStringLiteral("y1")));
    path.lineTo(num(el, QStringLiteral("x2")), num(el, QStringLiteral("y2")));
  } else if (el.startsWith(QLatin1String("<polyline")) ||
             el.startsWith(QLatin1String("<polygon"))) {
    const auto pts = parsePoints(attr(el, QStringLiteral("points")));
    if (pts.isEmpty())
      return;
    path.moveTo(pts[0]);
    for (int i = 1; i < pts.size(); ++i)
      path.lineTo(pts[i]);
    if (el.startsWith(QLatin1String("<polygon")))
      path.closeSubpath();
  }
}

const QHash<QString, QString> &lucideMap() {
  static const QHash<QString, QString> map = {
      {QStringLiteral("pen"), QStringLiteral("pen")},
      {QStringLiteral("pencil"), QStringLiteral("pencil")},
      {QStringLiteral("highlighter"), QStringLiteral("highlighter")},
      {QStringLiteral("eraser"), QStringLiteral("eraser")},
      {QStringLiteral("select"), QStringLiteral("lasso")},
      {QStringLiteral("lasso"), QStringLiteral("lasso")},
      {QStringLiteral("lasso_loop"), QStringLiteral("lasso")},
      {QStringLiteral("select_rect"), QStringLiteral("square-dashed")},
      {QStringLiteral("ruler"), QStringLiteral("ruler")},
      {QStringLiteral("measure"), QStringLiteral("ruler")},
      {QStringLiteral("shape"), QStringLiteral("shapes")},
      {QStringLiteral("rect"), QStringLiteral("square")},
      {QStringLiteral("ellipse"), QStringLiteral("circle")},
      {QStringLiteral("circle"), QStringLiteral("circle")},
      {QStringLiteral("arrow"), QStringLiteral("arrow-up-right")},
      {QStringLiteral("laser"), QStringLiteral("wand-sparkles")},
      {QStringLiteral("graph"), QStringLiteral("chart-spline")},
      {QStringLiteral("coordinategraph"), QStringLiteral("chart-spline")},
      {QStringLiteral("stickynote"), QStringLiteral("sticky-note")},
      {QStringLiteral("note"), QStringLiteral("sticky-note")},
      {QStringLiteral("note_bnote"), QStringLiteral("sticky-note")},
      {QStringLiteral("bnote"), QStringLiteral("sticky-note")},
      {QStringLiteral("text"), QStringLiteral("type")},
      {QStringLiteral("image"), QStringLiteral("image")},
      {QStringLiteral("hand"), QStringLiteral("hand")},
      {QStringLiteral("undo"), QStringLiteral("undo-2")},
      {QStringLiteral("redo"), QStringLiteral("redo-2")},
      {QStringLiteral("settings"), QStringLiteral("sliders-horizontal")},
      {QStringLiteral("more"), QStringLiteral("ellipsis-vertical")},
      {QStringLiteral("more_pill"), QStringLiteral("ellipsis-vertical")},
      {QStringLiteral("add"), QStringLiteral("plus")},
      {QStringLiteral("plus"), QStringLiteral("plus")},
      {QStringLiteral("zoom_in"), QStringLiteral("zoom-in")},
      {QStringLiteral("zoom_out"), QStringLiteral("zoom-out")},
      {QStringLiteral("fit_width"), QStringLiteral("move-horizontal")},
      {QStringLiteral("fit_page"), QStringLiteral("file")},
      {QStringLiteral("formula"), QStringLiteral("sigma")},
      {QStringLiteral("pi"), QStringLiteral("pi")},
      {QStringLiteral("set_square"), QStringLiteral("triangle-right")},
      {QStringLiteral("geodreieck"), QStringLiteral("triangle-right")},
      // custom
      {QStringLiteral("line"), QStringLiteral("line")},
      {QStringLiteral("axes"), QStringLiteral("axes")},
      {QStringLiteral("axes2d"), QStringLiteral("axes")},
      {QStringLiteral("sine"), QStringLiteral("sine")},
      {QStringLiteral("sinegraph"), QStringLiteral("sine")},
  };
  return map;
}

QString lucideName(const QString &name) { return lucideMap().value(name); }

QPainterPath iconPath(const QString &name, bool *ok) {
  static QHash<QString, QPainterPath> cache;
  if (auto it = cache.constFind(name); it != cache.constEnd()) {
    *ok = true;
    return it.value();
  }
  const QString ln = lucideName(name);
  if (ln.isEmpty()) {
    *ok = false;
    return {};
  }
  const LucideIcon *icon = nullptr;
  for (const auto &i : kIcons)
    if (ln == QLatin1String(i.name)) {
      icon = &i;
      break;
    }
  if (!icon) {
    *ok = false;
    return {};
  }
  QPainterPath path;
  for (const char *const *e = icon->elements; *e; ++e)
    addElement(path, QString::fromLatin1(*e));
  cache.insert(name, path);
  *ok = true;
  return path;
}

} // namespace

QStringList blopLucideGlyphNames() {
  static const QHash<QString, QString> map = lucideMap();
  return map.keys();
}

QString blopLucideSvgMarkup(const QString &name) {
  const QString ln = lucideName(name);
  if (ln.isEmpty())
    return QString();
  for (const auto &i : kIcons)
    if (ln == QLatin1String(i.name)) {
      QString out;
      for (const char *const *e = i.elements; *e; ++e) {
        out += QString::fromLatin1(*e);
        out += QLatin1Char('\n');
      }
      return out;
    }
  return QString();
}

bool blopDrawLucideGlyph64(QPainter *p, const QString &name,
                           const QColor &ink) {
  bool ok = false;
  const QPainterPath path = iconPath(name, &ok);
  if (!ok || path.isEmpty())
    return false;
  p->save();
  p->scale(64.0 / 24.0, 64.0 / 24.0);
  p->setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p->setBrush(Qt::NoBrush);
  p->drawPath(path);
  p->restore();
  return true;
}
