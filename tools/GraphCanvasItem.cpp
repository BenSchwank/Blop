#include "GraphCanvasItem.h"
#include "notechrome.h"
#include "uiscale.h"
#include "math/MathEvaluator.h"
#include "math/MathExpressionParser.h"
#include "math/NumericAnalysis.h"

#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QLineF>
#include <QPainter>
#include <QFontMetricsF>
#include <cmath>

namespace {

constexpr qreal kCurveHitPx = 16.0;

double niceTickStep(double range, int targetDivisions) {
    if (range <= 0 || targetDivisions < 2)
        return 1.0;
    const double rough = range / static_cast<double>(targetDivisions - 1);
    const double p10 = std::pow(10.0, std::floor(std::log10(rough)));
    const double f = rough / p10;
    double nf = 10.0;
    if (f <= 1.0)
        nf = 1.0;
    else if (f <= 2.0)
        nf = 2.0;
    else if (f <= 5.0)
        nf = 5.0;
    return nf * p10;
}

QString formatAxisTick(double v) {
    const double av = std::abs(v);
    if (!std::isfinite(v))
        return QString();
    if (av < 1e-12)
        return QStringLiteral("0");
    if (av >= 10000.0 || av < 1e-4)
        return QString::number(v, 'g', 4);
    if (av < 0.01)
        return QString::number(v, 'f', 4);
    if (av < 1.0)
        return QString::number(v, 'g', 3);
    return QString::number(v, 'g', 4);
}

} // namespace

GraphCanvasItem::GraphCanvasItem(const QRectF& rect, QGraphicsItem* parent)
    : QGraphicsObject(parent), m_rect(0, 0, qMax(80.0, rect.width()), qMax(60.0, rect.height())) {
    setPos(rect.topLeft());
    // Fest wie ein Bild: nicht per Drag verschieben (nur Resize-Handle / Lasso-Transform).
    setFlags(ItemIsSelectable | ItemSendsGeometryChanges);
    m_data.rect = m_rect;
    m_committedPlusCount = 0;
}

QVariant GraphCanvasItem::itemChange(GraphicsItemChange change, const QVariant& value) {
    const QVariant v = QGraphicsObject::itemChange(change, value);
    if (change == ItemSelectedHasChanged)
        setZValue(value.toBool() ? 5.0 : 4.0);
    if (change == ItemPositionHasChanged && (flags() & ItemIsMovable))
        emit graphGeometryTweaked();
    return v;
}

QRectF GraphCanvasItem::boundingRect() const {
    QRectF b = m_rect.adjusted(-2, -2, 26, 14);
    if (!m_plusSuppressed)
        b = b.united(plusButtonHitLocalRect());
    return b;
}

QRectF GraphCanvasItem::plusButtonLocalRect() const {
    constexpr qreal kDy = 22.0;
    const qreal y = m_rect.top() + 8.0 + static_cast<qreal>(m_committedPlusCount) * kDy;
    return QRectF(m_rect.right() + 6.0, y, 16.0, 16.0);
}

QRectF GraphCanvasItem::plusButtonHitLocalRect() const {
    const qreal extra = qMax<qreal>(4.0, static_cast<qreal>(UiScale::dp(8)));
    return plusButtonLocalRect().adjusted(-6.0 - extra, -6.0 - extra, 6.0 + extra, 6.0 + extra);
}

QRectF GraphCanvasItem::plotAreaLocalRect() const {
    return m_rect.adjusted(10, 10, -10, -10);
}

bool GraphCanvasItem::hitXAxisAtLocal(const QPointF& localPos, double* outDataX) const {
    const QRectF pr = plotAreaLocalRect();
    if (!pr.contains(localPos))
        return false;
    if (!m_plusSuppressed && plusButtonHitLocalRect().contains(localPos))
        return false;
    const QRectF handle(m_rect.right() - 14, m_rect.bottom() - 14, 14, 14);
    if (handle.contains(localPos))
        return false;
    auto mapY = [&](double y) {
        return pr.bottom() - (y - m_data.yMin) / qMax(1e-6, (m_data.yMax - m_data.yMin)) * pr.height();
    };
    constexpr qreal kTol = 5.0;
    const qreal y0 = mapY(0.0);
    if (qAbs(localPos.y() - y0) > kTol)
        return false;
    if (outDataX) {
        *outDataX = m_data.xMin + (localPos.x() - pr.left()) / qMax(1e-6, pr.width()) *
            (m_data.xMax - m_data.xMin);
    }
    return true;
}

bool GraphCanvasItem::hitPlotBackgroundAtScene(const QPointF& scenePos) const {
    const QPointF lp = mapFromScene(scenePos);
    if (!plotAreaLocalRect().contains(lp))
        return false;
    if (!m_plusSuppressed && plusButtonHitLocalRect().contains(lp))
        return false;
    const QRectF handle(m_rect.right() - 14, m_rect.bottom() - 14, 14, 14);
    if (handle.contains(lp))
        return false;
    qreal dist = 0;
    const int idx = nearestFunctionAtScenePos(scenePos, &dist);
    if (idx >= 0 && dist < kCurveHitPx)
        return false;
    return true;
}

bool GraphCanvasItem::hitGraphChromeAtScene(const QPointF& scenePos) const {
    return boundingRect().contains(mapFromScene(scenePos));
}

void GraphCanvasItem::requestPlotBackgroundTap() {
    const QRectF pr = plotAreaLocalRect();
    emit plotBackgroundTapped(mapToScene(pr.center()));
}

void GraphCanvasItem::setCommittedFunctionCountForPlusLayout(int count) {
    count = qMax(0, count);
    if (m_committedPlusCount == count)
        return;
    prepareGeometryChange();
    m_committedPlusCount = count;
    update();
}

void GraphCanvasItem::setPlusButtonSuppressed(bool suppressed) {
    if (m_plusSuppressed == suppressed)
        return;
    prepareGeometryChange();
    m_plusSuppressed = suppressed;
    update();
}

QRectF GraphCanvasItem::plusButtonSceneRect() const {
    return mapRectToScene(plusButtonLocalRect().adjusted(-6, -6, 10, 10));
}

bool GraphCanvasItem::hitPlusButtonAtScene(const QPointF& scenePos) const {
    if (!isSelected() || m_plusSuppressed)
        return false;
    return plusButtonHitLocalRect().contains(mapFromScene(scenePos));
}

void GraphCanvasItem::requestPlusTap() {
    emit plusTapped();
}

void GraphCanvasItem::paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) {
    p->setRenderHint(QPainter::Antialiasing, true);
    if (isSelected()) {
        p->save();
        p->setPen(Qt::NoPen);
        const bool hasCurves = !m_data.functions.isEmpty();
        const int maxLayer = hasCurves ? 2 : 1;
        for (int layer = maxLayer; layer >= 1; --layer) {
            const qreal d = static_cast<qreal>(layer) * 1.25;
            const int alpha = hasCurves ? (24 - layer * 6) : 14;
            p->setBrush(QColor(76, 58, 168, alpha));
            p->drawRoundedRect(m_rect.translated(d, d), 8, 8);
        }
        p->setPen(QPen(QColor(107, 92, 230, 100), 2.0));
        p->setBrush(Qt::NoBrush);
        p->drawRoundedRect(m_rect.adjusted(-3, -3, 3, 3), 9, 9);
        p->restore();
    }
    const bool cleanPaper = !isSelected() || !m_data.showPlotGrid;
    if (!cleanPaper) {
        p->setPen(QPen(QColor(98, 98, 104, 1), 1.2));
        p->setBrush(QColor(188, 190, 198, 120));
        p->drawRoundedRect(m_rect, 8, 8);
    }

    const QRectF pr = m_rect.adjusted(10, 10, -10, -10);
    if (m_data.showPlotGrid && isSelected()) {
        p->setBrush(QColor(248, 248, 249, 220));
        p->setPen(QPen(QColor(20, 20, 22), 1.1));
        p->drawRect(pr);
    } else if (m_data.showPlotGrid) {
        p->setBrush(QColor(248, 248, 249, 40));
        p->setPen(QPen(QColor(20, 20, 22, 40), 1.0));
        p->drawRect(pr);
    }
    // else: transparent fill so page paper shows through

    auto mapX = [&](double x) { return pr.left() + (x - m_data.xMin) / qMax(1e-6, (m_data.xMax - m_data.xMin)) * pr.width(); };
    auto mapY = [&](double y) { return pr.bottom() - (y - m_data.yMin) / qMax(1e-6, (m_data.yMax - m_data.yMin)) * pr.height(); };

    const double xSpan = m_data.xMax - m_data.xMin;
    const double ySpan = m_data.yMax - m_data.yMin;
    const int xDivsAuto = qBound(3, int(pr.width() / 48.0), 12);
    const int yDivsAuto = qBound(3, int(pr.height() / 44.0), 10);
    double xStep = niceTickStep(xSpan, xDivsAuto);
    double yStep = niceTickStep(ySpan, yDivsAuto);
    if (m_data.xTickMode == 1 && m_data.xTickStep > 0.0)
        xStep = m_data.xTickStep;
    else if (m_data.xTickMode == 2) {
        const int c = qBound(2, m_data.xTickCount, 32);
        xStep = niceTickStep(xSpan, c);
    }
    if (m_data.yTickMode == 1 && m_data.yTickStep > 0.0)
        yStep = m_data.yTickStep;
    else if (m_data.yTickMode == 2) {
        const int c = qBound(2, m_data.yTickCount, 32);
        yStep = niceTickStep(ySpan, c);
    }

    if (m_data.showPlotGrid) {
        p->setPen(QPen(QColor(72, 72, 77), 1));
        if (xStep > 0 && std::isfinite(xStep)) {
            const double xStart = std::ceil(m_data.xMin / xStep - 1e-12) * xStep;
            for (double xv = xStart; xv <= m_data.xMax + xStep * 1e-9; xv += xStep) {
                if (xv < m_data.xMin - 1e-12)
                    continue;
                const qreal px = mapX(xv);
                if (px < pr.left() || px > pr.right())
                    continue;
                if (std::abs(xv) > xStep * 1e-9)
                    p->drawLine(QPointF(px, pr.top()), QPointF(px, pr.bottom()));
            }
        }
        if (yStep > 0 && std::isfinite(yStep)) {
            const double yStart = std::ceil(m_data.yMin / yStep - 1e-12) * yStep;
            for (double yv = yStart; yv <= m_data.yMax + yStep * 1e-9; yv += yStep) {
                if (yv < m_data.yMin - 1e-12)
                    continue;
                const qreal py = mapY(yv);
                if (py < pr.top() || py > pr.bottom())
                    continue;
                if (std::abs(yv) > yStep * 1e-9)
                    p->drawLine(QPointF(pr.left(), py), QPointF(pr.right(), py));
            }
        }
        p->setPen(QPen(QColor(18, 18, 20), 1.1));
        p->drawRect(pr);
    }

    const qreal x0 = mapX(0.0);
    const qreal y0 = mapY(0.0);
    p->setPen(QPen(QColor(8, 8, 8), 1.4));
    p->drawLine(QPointF(pr.left(), y0), QPointF(pr.right(), y0));
    p->drawLine(QPointF(x0, pr.top()), QPointF(x0, pr.bottom()));

    if (m_data.showPlotGrid) {
        QFont tickFont = p->font();
        tickFont.setPointSizeF(qMax(6.5, tickFont.pointSizeF() - 1.0));
        p->setFont(tickFont);
        QFontMetricsF fm(tickFont);
        constexpr qreal kTick = 5.0;
        p->setPen(QPen(QColor(12, 12, 12), 1));
        if (xStep > 0 && std::isfinite(xStep)) {
            const double xStart = std::ceil(m_data.xMin / xStep - 1e-12) * xStep;
            for (double xv = xStart; xv <= m_data.xMax + xStep * 1e-9; xv += xStep) {
                if (xv < m_data.xMin - 1e-12)
                    continue;
                const qreal px = mapX(xv);
                if (px < pr.left() || px > pr.right())
                    continue;
                p->drawLine(QPointF(px, pr.bottom()), QPointF(px, pr.bottom() + kTick));
                // Skip axis-origin zero — drawn once near (x0,y0) below.
                if (std::abs(xv) <= xStep * 1e-9)
                    continue;
                const QString txt = formatAxisTick(xv);
                const qreal tw = fm.horizontalAdvance(txt);
                qreal tx = px - tw * 0.5;
                tx = qBound(m_rect.left() + 2.0, tx, m_rect.right() - tw - 2.0);
                const qreal ty = pr.bottom() + kTick + 2.0;
                if (ty + fm.height() <= m_rect.bottom() - 1.0)
                    p->drawText(QPointF(tx, ty + fm.ascent()), txt);
            }
        }
        if (yStep > 0 && std::isfinite(yStep)) {
            const double yStart = std::ceil(m_data.yMin / yStep - 1e-12) * yStep;
            for (double yv = yStart; yv <= m_data.yMax + yStep * 1e-9; yv += yStep) {
                if (yv < m_data.yMin - 1e-12)
                    continue;
                const qreal py = mapY(yv);
                if (py < pr.top() || py > pr.bottom())
                    continue;
                p->drawLine(QPointF(pr.left() - kTick, py), QPointF(pr.left(), py));
                // Skip Y zero so it does not stack on the X-axis zero label.
                if (std::abs(yv) <= yStep * 1e-9)
                    continue;
                const QString txt = formatAxisTick(yv);
                const qreal tw = fm.horizontalAdvance(txt);
                qreal tx = pr.left() - kTick - tw - 3.0;
                tx = qBound(m_rect.left() + 2.0, tx, pr.left() - 2.0);
                const qreal th = fm.height();
                p->drawText(QRectF(tx, py - th * 0.5, tw, th), Qt::AlignRight | Qt::AlignVCenter, txt);
            }
        }
        // Single origin label, offset left/down from the axis cross.
        if (x0 >= pr.left() - 2.0 && x0 <= pr.right() + 2.0 &&
            y0 >= pr.top() - 2.0 && y0 <= pr.bottom() + 2.0) {
            const QString origin = QStringLiteral("0");
            const qreal tw = fm.horizontalAdvance(origin);
            const qreal ox = qBound(m_rect.left() + 2.0, x0 - tw - 4.0,
                                  m_rect.right() - tw - 2.0);
            const qreal oy = qBound(m_rect.top() + fm.ascent() + 2.0,
                                  y0 + fm.ascent() + 4.0,
                                  m_rect.bottom() - 2.0);
            p->drawText(QPointF(ox, oy), origin);
        }
        p->setPen(QPen(QColor(12, 12, 12), 1));
        p->drawText(QPointF(pr.right() - 12, qBound(pr.top() + 12.0, y0 - 5.0, pr.bottom() - 4.0)), QStringLiteral("x"));
        p->drawText(QPointF(qBound(pr.left() + 4.0, x0 + 4.0, pr.right() - 12.0), pr.top() + 12), QStringLiteral("y"));
    }

    p->save();
    p->setClipRect(pr);

    auto resolveExpr = [](const GraphFunction &f) -> ParsedExpression {
        QString src = f.isDerivativeCurve ? f.sourceExpression : f.expression;
        if (!f.paramName.isEmpty())
            src = NumericAnalysis::substituteParam(src, f.paramName, f.paramValue);
        return MathExpressionParser::parseFunctionExpression(src);
    };
    // Plotted y(x): for Ableitungskurven that is f', not the stored source f.
    auto asCurveExpr = [](const GraphFunction &f, const ParsedExpression &expr) -> ParsedExpression {
        if (!f.isDerivativeCurve)
            return expr;
        ParsedExpression curve;
        curve.ok = true;
        curve.fn = [expr](double x) { return NumericAnalysis::derivativeCentral(expr, x); };
        return curve;
    };

    for (int i = 0; i < m_data.functions.size(); ++i) {
        const auto& f = m_data.functions[i];
        if (!f.visible)
            continue;
        const ParsedExpression expr = resolveExpr(f);
        if (!expr.ok)
            continue;
        const ParsedExpression curve = asCurveExpr(f, expr);
        const bool isPreview = (i == m_livePreviewIndex);
        const bool isActiveFn = (i == m_data.selectedFunction) && !isPreview;
        QPainterPath path;
        bool started = false;
        constexpr int N = 260;
        for (int k = 0; k <= N; ++k) {
            const double x = m_data.xMin + (m_data.xMax - m_data.xMin) * (static_cast<double>(k) / N);
            const double y = MathEvaluator::evalAt(curve, x);
            if (!qIsFinite(y)) {
                started = false;
                continue;
            }
            const QPointF pt(mapX(x), mapY(y));
            if (!started) { path.moveTo(pt); started = true; }
            else path.lineTo(pt);
        }
        if (isActiveFn) {
            QColor glow = f.color;
            glow.setAlpha(100);
            p->setPen(QPen(glow, 7.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p->drawPath(path);
        }
        QColor stroke = f.color;
        if (isPreview && stroke.alpha() > 160)
            stroke.setAlpha(160);
        const qreal width = isPreview ? 1.7 : (isActiveFn ? 3.4 : 1.35);
        const Qt::PenStyle style = isPreview ? Qt::DashLine : Qt::SolidLine;
        p->setPen(QPen(stroke, width, style, Qt::RoundCap, Qt::RoundJoin));
        p->drawPath(path);

        if (f.showIntegral && !f.isDerivativeCurve) {
            const double a = qBound(m_data.xMin, qMin(f.integralA, f.integralB), m_data.xMax);
            const double b = qBound(m_data.xMin, qMax(f.integralA, f.integralB), m_data.xMax);
            if (b > a + 1e-9) {
                QPainterPath hatch;
                const QPointF leftBase(mapX(a), mapY(0.0));
                hatch.moveTo(leftBase);
                constexpr int Ni = 80;
                for (int k = 0; k <= Ni; ++k) {
                    const double x = a + (b - a) * (static_cast<double>(k) / Ni);
                    const double y = MathEvaluator::evalAt(expr, x);
                    if (!qIsFinite(y))
                        continue;
                    hatch.lineTo(mapX(x), mapY(y));
                }
                hatch.lineTo(mapX(b), mapY(0.0));
                hatch.closeSubpath();
                QColor fill = f.color;
                fill.setAlpha(55);
                p->setPen(Qt::NoPen);
                p->setBrush(fill);
                p->drawPath(hatch);
                const double area = NumericAnalysis::definiteIntegralSimpson(expr, a, b);
                if (qIsFinite(area)) {
                    p->setPen(QPen(f.color.darker(120), 1.0));
                    QFont lf = p->font();
                    lf.setPointSizeF(7.5);
                    p->setFont(lf);
                    p->drawText(QPointF(mapX(0.5 * (a + b)), mapY(0.0) - 6.0),
                                QStringLiteral("∫=%1").arg(area, 0, 'g', 4));
                }
            }
        }

        if (f.showDerivative) {
            p->setPen(QPen(f.color.lighter(145), 1.2, Qt::DashLine));
            QPainterPath dPath;
            bool dStarted = false;
            for (int k = 0; k <= N; ++k) {
                const double x = m_data.xMin + (m_data.xMax - m_data.xMin) * (static_cast<double>(k) / N);
                // Overlay of the curve's derivative: f' for normal, f'' for Ableitungskurve.
                const double y = f.isDerivativeCurve
                    ? NumericAnalysis::secondDerivativeCentral(expr, x)
                    : NumericAnalysis::derivativeCentral(expr, x);
                if (!qIsFinite(y)) {
                    dStarted = false;
                    continue;
                }
                const QPointF pt(mapX(x), mapY(y));
                if (!dStarted) { dPath.moveTo(pt); dStarted = true; }
                else dPath.lineTo(pt);
            }
            p->drawPath(dPath);
        }

        // Second-derivative overlay only for base curves (no 3rd derivative helper yet).
        if (f.showSecondDerivative && !f.isDerivativeCurve) {
            p->setPen(QPen(f.color.lighter(180), 1.1, Qt::DotLine));
            QPainterPath d2Path;
            bool d2Started = false;
            for (int k = 0; k <= N; ++k) {
                const double x = m_data.xMin + (m_data.xMax - m_data.xMin) * (static_cast<double>(k) / N);
                const double y = NumericAnalysis::secondDerivativeCentral(expr, x);
                if (!qIsFinite(y)) {
                    d2Started = false;
                    continue;
                }
                const QPointF pt(mapX(x), mapY(y));
                if (!d2Started) { d2Path.moveTo(pt); d2Started = true; }
                else d2Path.lineTo(pt);
            }
            p->drawPath(d2Path);
        }

        if (f.showTangent) {
            const double x0f = qBound(m_data.xMin, f.tangentX, m_data.xMax);
            const double y0f = MathEvaluator::evalAt(curve, x0f);
            const double mf = f.isDerivativeCurve
                ? NumericAnalysis::secondDerivativeCentral(expr, x0f)
                : NumericAnalysis::derivativeCentral(expr, x0f);
            if (qIsFinite(y0f) && qIsFinite(mf)) {
                p->setPen(QPen(f.color.darker(110), 1.1, Qt::DashDotLine));
                QPainterPath tPath;
                bool tStarted = false;
                for (int k = 0; k <= N; ++k) {
                    const double x = m_data.xMin + (m_data.xMax - m_data.xMin) * (static_cast<double>(k) / N);
                    const double y = y0f + mf * (x - x0f);
                    if (!qIsFinite(y)) {
                        tStarted = false;
                        continue;
                    }
                    const QPointF pt(mapX(x), mapY(y));
                    if (!tStarted) { tPath.moveTo(pt); tStarted = true; }
                    else tPath.lineTo(pt);
                }
                p->drawPath(tPath);
                p->setPen(Qt::NoPen);
                p->setBrush(f.color.darker(120));
                p->drawEllipse(QPointF(mapX(x0f), mapY(y0f)), 2.7, 2.7);
            }
        }

        if (f.showRoots) {
            const QColor rootColor = f.rootMarkerColor;
            const QVector<double> roots =
                NumericAnalysis::findRootsBisection(curve, m_data.xMin, m_data.xMax, 300);
            const bool selected = (i == m_data.selectedFunction);
            const bool drawLabels = m_data.showAnalysisLabels && selected;
            for (double rx : roots) {
                const QPointF c(mapX(rx), mapY(0.0));
                if (drawLabels) {
                    p->setPen(QPen(QColor(255, 255, 255, 230), 2.0));
                    p->setBrush(rootColor);
                    p->drawEllipse(c, 6.4, 6.4);
                    p->setPen(QPen(QColor(20, 20, 22), 0.9));
                    QFont rf = p->font();
                    rf.setPointSizeF(7.5);
                    rf.setBold(true);
                    p->setFont(rf);
                    const QString label = QString::number(rx, 'g', 3);
                    p->drawText(QRectF(c.x() - 22.0, c.y() + 8.0, 44.0, 12.0),
                                Qt::AlignHCenter | Qt::AlignTop, label);
                } else {
                    p->setPen(Qt::NoPen);
                    p->setBrush(rootColor);
                    p->drawEllipse(c, 2.8, 2.8);
                }
            }
        }

        if (f.showExtrema) {
            p->setPen(Qt::NoPen);
            const QColor extColor = f.extremaMarkerColor;
            p->setBrush(extColor);
            const QVector<double> ex =
                NumericAnalysis::findExtrema(curve, m_data.xMin, m_data.xMax, 300);
            for (double exx : ex) {
                const double y = MathEvaluator::evalAt(curve, exx);
                if (!qIsFinite(y))
                    continue;
                const QPointF c(mapX(exx), mapY(y));
                p->drawEllipse(c, 2.8, 2.8);
                if (m_data.showAnalysisLabels) {
                    p->setPen(QPen(QColor(20, 20, 22), 0.8));
                    QFont rf = p->font();
                    rf.setPointSizeF(7.0);
                    p->setFont(rf);
                    p->drawText(QRectF(c.x() - 24.0, c.y() - 16.0, 48.0, 12.0),
                                Qt::AlignHCenter | Qt::AlignBottom,
                                QStringLiteral("(%1|%2)")
                                    .arg(exx, 0, 'g', 3)
                                    .arg(y, 0, 'g', 3));
                }
            }
        }

        if (f.showInflection && !f.isDerivativeCurve) {
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(168, 85, 247));
            const QVector<double> wp =
                NumericAnalysis::findInflectionPoints(expr, m_data.xMin, m_data.xMax, 300);
            for (double wx : wp) {
                const double y = MathEvaluator::evalAt(expr, wx);
                if (!qIsFinite(y))
                    continue;
                const QPointF c(mapX(wx), mapY(y));
                p->drawEllipse(c, 3.2, 3.2);
                if (m_data.showAnalysisLabels) {
                    p->setPen(QPen(QColor(20, 20, 22), 0.8));
                    QFont rf = p->font();
                    rf.setPointSizeF(7.0);
                    p->setFont(rf);
                    p->drawText(QRectF(c.x() - 20.0, c.y() + 6.0, 40.0, 12.0),
                                Qt::AlignHCenter | Qt::AlignTop,
                                QString::number(wx, 'g', 3));
                }
            }
        }

        if (f.showIntersections && !f.isDerivativeCurve) {
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(14, 165, 233));
            for (int j = 0; j < m_data.functions.size(); ++j) {
                if (j == i || !m_data.functions[j].visible || m_data.functions[j].isDerivativeCurve)
                    continue;
                const ParsedExpression gExpr = resolveExpr(m_data.functions[j]);
                if (!gExpr.ok)
                    continue;
                const QVector<double> xs =
                    NumericAnalysis::findIntersections(expr, gExpr, m_data.xMin, m_data.xMax, 300);
                for (double sx : xs) {
                    const double y = MathEvaluator::evalAt(expr, sx);
                    if (!qIsFinite(y))
                        continue;
                    p->drawEllipse(QPointF(mapX(sx), mapY(y)), 3.0, 3.0);
                }
            }
        }
    }
    p->restore();

    if (isSelected() && !m_plusSuppressed) {
        const QRectF plusRect = plusButtonLocalRect();
        const QColor acc = NoteChrome::accent();
        p->setPen(QPen(acc.darker(130), 1.1));
        p->setBrush(NoteChrome::accentSoft());
        p->drawEllipse(plusRect);
        p->setPen(QPen(acc.darker(150), 1.6));
        const QPointF c = plusRect.center();
        p->drawLine(QPointF(c.x() - 4.0, c.y()), QPointF(c.x() + 4.0, c.y()));
        p->drawLine(QPointF(c.x(), c.y() - 4.0), QPointF(c.x(), c.y() + 4.0));
    }

    if (isSelected()) {
        const QColor acc = NoteChrome::accent();
        p->setPen(QPen(acc, 2.0, Qt::DashLine));
        p->setBrush(Qt::NoBrush);
        p->drawRoundedRect(m_rect.adjusted(-2, -2, 2, 2), 8, 8);
        p->setPen(Qt::NoPen);
        p->setBrush(acc);
        p->drawRect(QRectF(m_rect.right() - 8, m_rect.bottom() - 8, 8, 8));
    }
}

GraphObject GraphCanvasItem::toData() const {
    GraphObject d = m_data;
    d.rect = QRectF(pos(), QSizeF(m_rect.width(), m_rect.height()));
    return d;
}

void GraphCanvasItem::fromData(const GraphObject& d) {
    prepareGeometryChange();
    m_data = d;
    setPos(d.rect.topLeft());
    m_rect = QRectF(0, 0, qMax(80.0, d.rect.width()), qMax(60.0, d.rect.height()));
    m_data.rect = m_rect;
    // Hydrate = committed curves only.
    m_livePreviewIndex = -1;
    update();
}

void GraphCanvasItem::updateFunctions(const QVector<GraphFunction>& fns, int selectedFn,
                                      int previewFn) {
    m_data.functions = fns;
    m_data.selectedFunction = selectedFn;
    m_livePreviewIndex = previewFn;
    update();
    emit graphChanged();
}

void GraphCanvasItem::setLivePreviewIndex(int idx) {
    if (m_livePreviewIndex == idx)
        return;
    m_livePreviewIndex = idx;
    update();
}

void GraphCanvasItem::notifyGraphChanged() {
    emit graphChanged();
}

void GraphCanvasItem::setSelectedFunction(int idx) {
    if (m_data.functions.isEmpty()) {
        m_data.selectedFunction = -1;
    } else {
        m_data.selectedFunction = qBound(0, idx, m_data.functions.size() - 1);
    }
    update();
    emit graphChanged();
}

QPointF GraphCanvasItem::mapToLocalPlot(double x, double y) const {
    const QRectF pr = m_rect.adjusted(10, 10, -10, -10);
    const qreal px = pr.left() + (x - m_data.xMin) / qMax(1e-6, (m_data.xMax - m_data.xMin)) * pr.width();
    const qreal py = pr.bottom() - (y - m_data.yMin) / qMax(1e-6, (m_data.yMax - m_data.yMin)) * pr.height();
    return QPointF(px, py);
}

double GraphCanvasItem::mapLocalXToData(qreal localX) const {
    const QRectF pr = plotAreaLocalRect();
    return m_data.xMin + (localX - pr.left()) / qMax(1e-6, pr.width()) *
        (m_data.xMax - m_data.xMin);
}

QVector<double> GraphCanvasItem::selectedRoots() const {
    if (m_data.selectedFunction < 0 || m_data.selectedFunction >= m_data.functions.size())
        return {};
    const auto &f = m_data.functions[m_data.selectedFunction];
    QString src = f.isDerivativeCurve ? f.sourceExpression : f.expression;
    if (!f.paramName.isEmpty())
        src = NumericAnalysis::substituteParam(src, f.paramName, f.paramValue);
    const ParsedExpression expr = MathExpressionParser::parseFunctionExpression(src);
    if (!expr.ok)
        return {};
    if (!f.isDerivativeCurve)
        return NumericAnalysis::findRootsBisection(expr, m_data.xMin, m_data.xMax, 360);
    ParsedExpression curve;
    curve.ok = true;
    curve.fn = [expr](double x) { return NumericAnalysis::derivativeCentral(expr, x); };
    return NumericAnalysis::findRootsBisection(curve, m_data.xMin, m_data.xMax, 360);
}

int GraphCanvasItem::hitRootHandleAtScene(const QPointF &scenePos, double *outRootX) const {
    const QVector<double> roots = selectedRoots();
    if (roots.isEmpty())
        return -1;
    const QPointF lp = mapFromScene(scenePos);
    constexpr qreal kHit = 14.0;
    int best = -1;
    qreal bestD = kHit;
    for (int i = 0; i < roots.size(); ++i) {
        const QPointF c = mapToLocalPlot(roots[i], 0.0);
        const qreal d = QLineF(lp, c).length();
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    if (best >= 0 && outRootX)
        *outRootX = roots[best];
    return best;
}

void GraphCanvasItem::applyMovedRoot(double oldX, double newX) {
    if (m_data.selectedFunction < 0 || m_data.selectedFunction >= m_data.functions.size())
        return;
    auto &f = m_data.functions[m_data.selectedFunction];
    if (f.isDerivativeCurve)
        return;
    newX = qBound(m_data.xMin + 1e-4, newX, m_data.xMax - 1e-4);
    const QString next = NumericAnalysis::moveRootInExpression(
        f.expression, oldX, newX, m_data.xMin, m_data.xMax);
    if (next == f.expression)
        return;
    f.expression = next;
    f.showRoots = true;
    update();
}

int GraphCanvasItem::nearestFunctionAtScenePos(const QPointF& scenePos, qreal* outDist) const {
    const QPointF lp = mapFromScene(scenePos);
    const QRectF pr = m_rect.adjusted(10, 10, -10, -10);
    static constexpr qreal kSampleDx[] = {0.0, -5.0, 5.0, -10.0, 10.0, -2.5, 2.5};
    const double xSpan = m_data.xMax - m_data.xMin;
    const qreal invW = 1.0 / qMax(1e-6, pr.width());

    qreal best = 1e9;
    int bestIdx = -1;
    for (int i = 0; i < m_data.functions.size(); ++i) {
        const auto& f = m_data.functions[i];
        if (!f.visible)
            continue;
        QString src = f.isDerivativeCurve ? f.sourceExpression : f.expression;
        if (!f.paramName.isEmpty())
            src = NumericAnalysis::substituteParam(src, f.paramName, f.paramValue);
        const ParsedExpression expr = MathExpressionParser::parseFunctionExpression(src);
        if (!expr.ok)
            continue;
        qreal fnBest = 1e9;
        for (qreal dx : kSampleDx) {
            const qreal lx = lp.x() + dx;
            if (lx < pr.left() || lx > pr.right())
                continue;
            const double x = m_data.xMin + (lx - pr.left()) * invW * xSpan;
            const double y = f.isDerivativeCurve
                ? NumericAnalysis::derivativeCentral(expr, x)
                : MathEvaluator::evalAt(expr, x);
            if (!qIsFinite(y))
                continue;
            const QPointF onCurve = mapToLocalPlot(x, y);
            const qreal d = QLineF(lp, onCurve).length();
            if (d < fnBest)
                fnBest = d;
        }
        if (fnBest < best) {
            best = fnBest;
            bestIdx = i;
        }
    }
    if (outDist)
        *outDist = best;
    return bestIdx;
}

void GraphCanvasItem::processTapRelease(const QPointF& scenePos, int holdElapsedMs) {
    // Taps must NOT emit graphChanged — that re-synced the note + chrome and
    // made the graph feel "jumpy" on every touch.
    const QPointF localPos = mapFromScene(scenePos);
    qreal d = 1e9;
    const int idx = nearestFunctionAtScenePos(scenePos, &d);
    if (idx >= 0 && d < kCurveHitPx) {
        emit functionTapped(idx);
        if (holdElapsedMs >= 420)
            emit functionLongPressed(idx);
        return;
    }
    double ax = 0.0;
    if (isSelected() && hitXAxisAtLocal(localPos, &ax)) {
        emit xAxisTapped(ax, scenePos);
        return;
    }
    if (hitPlotBackgroundAtScene(scenePos)) {
        emit plotBackgroundTapped(scenePos);
        return;
    }
    if (scene()) {
        scene()->clearSelection();
        setSelected(true);
    }
}

void GraphCanvasItem::deliverTapFromScene(const QPointF& scenePos, int holdElapsedMs) {
    processTapRelease(scenePos, holdElapsedMs);
}

void GraphCanvasItem::mousePressEvent(QGraphicsSceneMouseEvent* e) {
    if (!m_plusSuppressed && plusButtonHitLocalRect().contains(e->pos())) {
        m_pressedPlus = true;
        e->accept();
        return;
    }
    const QRectF handle(m_rect.right() - 14, m_rect.bottom() - 14, 14, 14);
    if (isSelected() && handle.contains(e->pos())) {
        m_resizing = true;
        m_resizeStartScene = e->scenePos();
        m_resizeStartRect = m_rect;
        e->accept();
        return;
    }
    // Root-Drag nur wenn Nullstellen sichtbar — sonst versehentliche Hits.
    double rootX = 0.0;
    const int rootIdx = hitRootHandleAtScene(e->scenePos(), &rootX);
    if (rootIdx >= 0 && m_data.selectedFunction >= 0 &&
        m_data.selectedFunction < m_data.functions.size() &&
        m_data.functions[m_data.selectedFunction].showRoots) {
        m_draggingRoot = true;
        m_dragRootIndex = rootIdx;
        m_dragRootOrigX = rootX;
        m_rootDidMove = false;
        emit rootDragStarted();
        e->accept();
        return;
    }
    qreal d = 1e9;
    m_pressedFunction = nearestFunctionAtScenePos(e->scenePos(), &d);
    m_holdTimer.restart();
    // Select without base-class drag/move handling (graph is pinned).
    if (scene() && !isSelected()) {
        scene()->clearSelection();
        setSelected(true);
    }
    e->accept();
}

void GraphCanvasItem::mouseMoveEvent(QGraphicsSceneMouseEvent* e) {
    if (m_draggingRoot) {
        const double nx = mapLocalXToData(e->pos().x());
        applyMovedRoot(m_dragRootOrigX, nx);
        m_dragRootOrigX = nx;
        m_rootDidMove = true;
        emit graphGeometryTweaked();
        e->accept();
        return;
    }
    if (m_resizing) {
        const QPointF d = e->scenePos() - m_resizeStartScene;
        prepareGeometryChange();
        m_rect = QRectF(0, 0, qMax(80.0, m_resizeStartRect.width() + d.x()), qMax(60.0, m_resizeStartRect.height() + d.y()));
        m_data.rect = m_rect;
        update();
        emit graphChanged();
        e->accept();
        return;
    }
    // Pinned graph: ignore move (no ItemIsMovable drag).
    e->accept();
}

void GraphCanvasItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* e) {
    if (m_draggingRoot) {
        const bool moved = m_rootDidMove;
        m_draggingRoot = false;
        m_dragRootIndex = -1;
        m_rootDidMove = false;
        emit graphChanged();
        if (moved)
            emit rootDragFinished();
        e->accept();
        return;
    }
    if (m_pressedPlus) {
        m_pressedPlus = false;
        if (!m_plusSuppressed && plusButtonHitLocalRect().contains(e->pos()))
            emit plusTapped();
        e->accept();
        return;
    }
    if (m_resizing) {
        m_resizing = false;
        emit graphChanged();
        e->accept();
        return;
    }
    processTapRelease(e->scenePos(), m_holdTimer.isValid() ? int(m_holdTimer.elapsed()) : 0);
    e->accept();
}
