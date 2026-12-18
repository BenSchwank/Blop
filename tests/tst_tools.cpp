#include <QtTest>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QEvent>

#include "tools/ToolManager.h"
#include "tools/WritingTools.h"
#include "tools/EraserTool.h"
#include "tools/LassoTool.h"
#include "tools/RulerTool.h"
#include "tools/ShapeTool.h"
#include "tools/DimensionTool.h"
#include "tools/StrokeItem.h"
#include "tools/math/MathInkRecognitionService.h"
#include "tools/math/MathExpressionParser.h"
#include "tools/GraphCanvasItem.h"
#include "PageItem.h"

#include <QEventLoop>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>
#include <QStyleOptionGraphicsItem>
#include <QTimer>

namespace {

QGraphicsSceneMouseEvent *mouseEv(QEvent::Type t, const QPointF &scenePos,
                                  Qt::MouseButtons buttons = Qt::LeftButton) {
  auto *ev = new QGraphicsSceneMouseEvent(t);
  ev->setScenePos(scenePos);
  ev->setPos(scenePos);
  ev->setButton(Qt::LeftButton);
  ev->setButtons(buttons);
  return ev;
}

int strokeItemCount(QGraphicsScene *scene) {
  int n = 0;
  for (QGraphicsItem *it : scene->items())
    if (it->type() == StrokeItem::Type)
      ++n;
  return n;
}

} // namespace

class ToolTests : public QObject {
  Q_OBJECT
private slots:

  // ── Pen: press/move/release produces a stroke item with points ──
  void penDrawsStroke() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    PenTool tool;
    QVERIFY(mouseEv(QEvent::GraphicsSceneMousePress, QPointF(100, 100))
                    ? tool.handleMousePress(
                          mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(100, 100)),
                          &scene)
                    : false);
    for (int x = 110; x <= 300; x += 10)
      tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                   QPointF(x, 100 + x / 10)),
                             &scene);
    QVERIFY(tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(300, 130),
                Qt::NoButton),
        &scene));
    QCOMPARE(strokeItemCount(&scene), 1);
    auto *item = qgraphicsitem_cast<StrokeItem *>(
        tool.lastCompletedItem());
    QVERIFY(item);
    QVERIFY(item->points().size() > 10);
    QVERIFY(item->path().elementCount() > 1);
  }

  // ── Pen Dash: completed stroke keeps Qt::DashLine for harvest/ps JSON ──
  void penDashedCompletedItemKeepsPenStyle() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    PenTool tool;
    ToolConfig cfg = tool.config();
    cfg.penStrokeStyle = PenStrokeStyle::Dashed;
    cfg.holdEnableLine = false;
    cfg.holdEnableCircle = false;
    cfg.holdEnableTriangle = false;
    tool.setConfig(cfg);
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(40, 80)),
                          &scene);
    for (int x = 50; x <= 280; x += 10)
      tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                   QPointF(x, 90)),
                           &scene);
    QVERIFY(tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(280, 90),
                Qt::NoButton),
        &scene));
    auto *item =
        qgraphicsitem_cast<StrokeItem *>(tool.lastCompletedItem());
    QVERIFY(item);
    QCOMPARE(item->pen().style(), Qt::DashLine);
  }

  // ── Highlighter live item sits above the page (z > 0) ──
  void highlighterPreviewVisible() {
    QGraphicsScene scene;
    HighlighterTool tool;
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(50, 50)),
                          &scene);
    const auto items = scene.items();
    QCOMPARE(items.size(), 1);
    QVERIFY(items.first()->zValue() > 0.0);
    tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(60, 50),
                Qt::NoButton),
        &scene);
  }

  // ── Ruler appears via ensureRulerExists ──
  void rulerSpawns() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    RulerItem *r = RulerTool::ensureRulerExists(&scene, ToolConfig{});
    QVERIFY(r);
    QVERIFY(r->isVisible());
    QCOMPARE(findActiveRuler(&scene), r);

    // Compass mode applies live through setConfig.
    ToolConfig c;
    c.compassMode = true;
    r->setConfig(c);
    QCOMPARE(r->config().compassMode, true);
  }

  // Snap-only config refresh must not wipe a user-/restored size.
  void rulerKeepsSizeWhenSnapToggles() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    RulerItem *r = RulerTool::ensureRulerExists(&scene, ToolConfig{});
    r->setBodySizeKeepingCenter(900, 80);
    ToolConfig c = r->config();
    c.rulerSnap = !c.rulerSnap;
    r->setConfig(c);
    QCOMPARE(r->bodySize().width(), 900.0);
    QCOMPARE(r->bodySize().height(), 80.0);
    QCOMPARE(r->config().rulerSnap, c.rulerSnap);
  }

  // Lineal ↔ Geodreieck switches to the mode's default body size.
  void rulerCompassModeResetsSize() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    RulerItem *r = RulerTool::ensureRulerExists(&scene, ToolConfig{});
    r->setBodySizeKeepingCenter(900, 80);
    ToolConfig c;
    c.compassMode = true;
    r->setConfig(c);
    QCOMPARE(r->config().compassMode, true);
    QCOMPARE(r->bodySize().width(), 520.0);
    QCOMPARE(r->bodySize().height(), 520.0);

    c.compassMode = false;
    r->setConfig(c);
    QCOMPARE(r->config().compassMode, false);
    QCOMPARE(r->bodySize().width(), 700.0);
    QCOMPARE(r->bodySize().height(), 80.0);
  }

  // ── Ruler rotate via wheel delta ──
  void rulerRotates() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    RulerItem *r = RulerTool::ensureRulerExists(&scene, ToolConfig{});
    ToolConfig c;
    c.rulerSnap = false;
    r->setConfig(c);
    const qreal before = r->rotation();
    r->applyWheelDelta(120, Qt::NoModifier);
    QVERIFY(!qFuzzyCompare(r->rotation() + 1.0, before + 1.0));
  }

  // ── Lasso: marquee removed after release, no leftovers ──
  void lassoCleansUp() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    LassoTool tool;
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(10, 10)),
                          &scene);
    tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                 QPointF(200, 200)),
                         &scene);
    tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(200, 200),
                Qt::NoButton),
        &scene);
    // No dashed marquee path left behind.
    QCOMPARE(scene.items().size(), 0);
  }

  // ── Lasso: two successive gestures leave no marquee; marquee never selectable ──
  void lassoCleansUpTwiceAndMarqueeNotSelectable() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    LassoTool tool;
    auto gesture = [&](const QPointF &a, const QPointF &b) {
      tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress, a),
                            &scene);
      QCOMPARE(scene.items().size(), 1);
      QVERIFY(!(scene.items().first()->flags() &
                QGraphicsItem::ItemIsSelectable));
      tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove, b),
                           &scene);
      tool.handleMouseRelease(
          mouseEv(QEvent::GraphicsSceneMouseRelease, b, Qt::NoButton),
          &scene);
      QCOMPARE(scene.items().size(), 0);
    };
    gesture(QPointF(10, 10), QPointF(200, 200));
    gesture(QPointF(50, 50), QPointF(300, 300));
  }

  // ── Eraser (pixel) subtracts from a pen stroke ──
  void eraserCuts() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    PenTool pen;
    pen.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                 QPointF(100, 100)),
                         &scene);
    for (int x = 110; x <= 400; x += 10)
      pen.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                  QPointF(x, 100)),
                          &scene);
    pen.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(400, 100),
                Qt::NoButton),
        &scene);
    QCOMPARE(strokeItemCount(&scene), 1);

    EraserTool eraser;
    ToolConfig ec;
    ec.eraserMode = EraserMode::Pixel;
    ec.penWidth = 60;
    eraser.setConfig(ec);
    eraser.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                    QPointF(250, 100)),
                            &scene);
    // Stroke was converted to a filled outline with a hole → still one
    // item, but its path is no longer a simple open stroke.
    const auto items = scene.items();
    QCOMPARE(items.size(), 1);
    auto *pi = dynamic_cast<QGraphicsPathItem *>(items.first());
    QVERIFY(pi);
    QVERIFY(pi->pen().style() == Qt::NoPen);
    QVERIFY(pi->path().elementCount() > 4);
  }

  // ── Ink-to-shape: drawn rectangle + hold → fitted shape_item ──
  void inkToShapeRect() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    PenTool tool;
    ToolConfig cfg = tool.config();
    cfg.holdEnableLine = true;
    cfg.holdEnableCircle = true;
    cfg.holdEnableTriangle = true;
    cfg.holdStillDelayMs = 350;
    tool.setConfig(cfg);
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(100, 100)),
                          &scene);
    // Draw a rough rectangle.
    const QPointF corners[] = {{100, 100}, {300, 98}, {302, 250},
                               {98, 252}, {100, 100}};
    for (int c = 0; c < 4; ++c) {
      const QLineF seg(corners[c], corners[c + 1]);
      for (int i = 1; i <= 20; ++i)
        tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                     seg.pointAt(i / 20.0)),
                             &scene);
    }
    QTest::qWait(400); // hold still → fit fires on release
    tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, corners[4], Qt::NoButton),
        &scene);
    auto *item = tool.lastCompletedItem();
    QVERIFY(item);
    QCOMPARE(item->data(0).toString(), QStringLiteral("shape_item"));
  }

  // ── Hold toggles off → freehand stays freehand even after pause ──
  void inkHoldDisabledKeepsFreehand() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    PenTool tool;
    ToolConfig cfg = tool.config();
    cfg.holdEnableLine = false;
    cfg.holdEnableCircle = false;
    cfg.holdEnableTriangle = false;
    tool.setConfig(cfg);
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(100, 100)),
                          &scene);
    const QPointF corners[] = {{100, 100}, {300, 98}, {302, 250},
                               {98, 252}, {100, 100}};
    for (int c = 0; c < 4; ++c) {
      const QLineF seg(corners[c], corners[c + 1]);
      for (int i = 1; i <= 20; ++i)
        tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                     seg.pointAt(i / 20.0)),
                             &scene);
    }
    QTest::qWait(400);
    tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, corners[4], Qt::NoButton),
        &scene);
    auto *item = tool.lastCompletedItem();
    QVERIFY(item);
    QVERIFY(item->data(0).toString() != QStringLiteral("shape_item"));
  }

  // ── Dimension Area: N-gon close + shoelace label baked into path ──
  void dimensionAreaPolygon() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    DimensionTool tool;
    ToolConfig cfg = tool.config();
    cfg.dimensionKind = DimensionKind::Area;
    // unitsPerPx = 18.9/18.9 = 1 → area in px²
    cfg.measureUnitsPerCell = 18.9;
    tool.setConfig(cfg);

    const QVector<QPointF> corners = {
        {50, 50}, {150, 50}, {150, 150}, {50, 150}};
    auto click = [&](const QPointF &pt) {
      QVERIFY(tool.handleMousePress(
          mouseEv(QEvent::GraphicsSceneMousePress, pt), &scene));
      QVERIFY(tool.handleMouseRelease(
          mouseEv(QEvent::GraphicsSceneMouseRelease, pt, Qt::NoButton),
          &scene));
    };
    for (const QPointF &pt : corners)
      click(pt);
    // Close by clicking near the first vertex.
    QVERIFY(tool.handleMousePress(
        mouseEv(QEvent::GraphicsSceneMousePress, QPointF(52, 51)), &scene));
    auto *item = qgraphicsitem_cast<QGraphicsPathItem *>(
        tool.lastCompletedItem());
    QVERIFY(item);
    QCOMPARE(item->data(0).toString(), QStringLiteral("shape_item"));
    // 100×100 square → A=10000.00 u²
    QCOMPARE(item->toolTip(), QStringLiteral("A=10000.00 u²"));
    QVERIFY(item->path().elementCount() > 8); // outline + hatch strips
  }

  // ── Shape tool emits a selectable shape_item ──
  void shapeToolTags() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 1100);
    ShapeTool tool;
    tool.handleMousePress(mouseEv(QEvent::GraphicsSceneMousePress,
                                  QPointF(50, 50)),
                          &scene);
    tool.handleMouseMove(mouseEv(QEvent::GraphicsSceneMouseMove,
                                 QPointF(250, 200)),
                         &scene);
    tool.handleMouseRelease(
        mouseEv(QEvent::GraphicsSceneMouseRelease, QPointF(250, 200),
                Qt::NoButton),
        &scene);
    auto *item = tool.lastCompletedItem();
    QVERIFY(item);
    QCOMPARE(item->data(0).toString(), QStringLiteral("shape_item"));
  }

  // ── Grid page renders visibly: line pixels darker than paper ──
  void gridPageVisible() {
    QGraphicsScene scene;
    auto *page = new PageItem(0, 0, 800, 1120);
    page->setType(PageBackgroundType::Grid);
    scene.addItem(page);
    QImage img(800, 1120, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    scene.render(&p, QRectF(0, 0, 800, 1120), QRectF(0, 0, 800, 1120));
    p.end();

    // Debug: darkest pixel across the row.
    int minL = 255;
    int minX = -1;
    for (int x = 0; x < 800; ++x) {
      const int l = img.pixelColor(x, 400).lightness();
      if (l < minL) { minL = l; minX = x; }
    }
    qWarning() << "row400 min lightness" << minL << "at x" << minX;

    // First interior grid line sits at margin(24)+spacing(40) = 64.
    const QColor onLine = img.pixelColor(64, 400);
    const QColor paper = img.pixelColor(50, 400);
    QVERIFY2(onLine.lightness() < paper.lightness() - 15,
             qPrintable(QStringLiteral("line=%1 paper=%2")
                            .arg(onLine.name(), paper.name())));
    // Major line (5th minor, x=224) should be even stronger.
    const QColor major = img.pixelColor(224, 400);
    QVERIFY(major.lightness() <= onLine.lightness() + 4);
  }

  // ── Live-preview index is transient (cleared by fromData) ──
  void graph_livePreviewIndexIsTransient() {
    GraphCanvasItem item(QRectF(0, 0, 280, 180));
    QVector<GraphFunction> fns;
    GraphFunction a;
    a.expression = QStringLiteral("x");
    a.visible = true;
    GraphFunction b;
    b.expression = QStringLiteral("x^2");
    b.visible = true;
    fns << a << b;
    item.updateFunctions(fns, 1, 1);
    QCOMPARE(item.livePreviewIndex(), 1);
    QCOMPARE(item.selectedFunction(), 1);

    item.setLivePreviewIndex(0);
    QCOMPARE(item.livePreviewIndex(), 0);

    GraphObject d = item.toData();
    QCOMPARE(d.functions.size(), 2);
    item.fromData(d);
    QCOMPARE(item.livePreviewIndex(), -1);
    QCOMPARE(item.data().functions.size(), 2);

    // Offscreen paint must not crash with a dashed preview curve.
    item.updateFunctions(item.data().functions, 0, 0);
    QImage img(320, 220, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white);
    QPainter p(&img);
    QStyleOptionGraphicsItem opt;
    item.paint(&p, &opt, nullptr);
    p.end();
    QVERIFY(!img.isNull());
  }

  // ── Empty OCR URL → local heuristic (mobile / no-server path) ──
  void mathInk_emptyEndpointFallsBackToHeuristic() {
    // Non-zero height required — QRectF::isEmpty() is true for flat lines.
    QPainterPath stroke;
    stroke.moveTo(10, 50);
    stroke.lineTo(40, 10);
    stroke.lineTo(80, 55);
    QVector<MathInkStrokeInput> inputs;
    inputs.append({stroke, 2.0});

    const auto direct = MathInkRecognitionService::localHeuristic(inputs);
    QVERIFY(direct.ok());
    QCOMPARE(direct.source, QStringLiteral("local"));
    QVERIFY(!direct.expression.isEmpty());

    // qputenv(name, {}) unsets; whitespace → trimmed empty → skip HTTP.
    qputenv("BLOP_MATH_OCR_URL", QByteArray(" "));
    MathInkRecognitionService svc;
    MathInkRecognitionResult asyncResult;
    bool called = false;
    QEventLoop loop;
    svc.recognizeAsync(QImage(), inputs, [&](const MathInkRecognitionResult &r) {
      asyncResult = r;
      called = true;
      loop.quit();
    });
    if (!called) {
      QTimer::singleShot(2000, &loop, &QEventLoop::quit);
      loop.exec();
    }
    QVERIFY(called);
    QVERIFY(asyncResult.ok());
    QCOMPARE(asyncResult.source, QStringLiteral("local"));
  }

  // Cloud-first: dead localhost must not deliver a premature local guess.
  // First callback comes after HTTP fails → then local fallback.
  void mathInk_cloudFirstFallsBackToLocal() {
    QPainterPath stroke;
    stroke.moveTo(0, 40);
    stroke.lineTo(20, 0);
    stroke.lineTo(40, 40);
    QVector<MathInkStrokeInput> inputs;
    inputs.append({stroke, 2.0});

    // Force a dead endpoint so we exercise timeout → local fallback (not prod).
    qputenv("BLOP_MATH_OCR_URL",
            QByteArray("http://127.0.0.1:9/api/ai/math-ink/recognize"));
    MathInkRecognitionService svc;
    int calls = 0;
    MathInkRecognitionResult first;
    QEventLoop loop;
    svc.recognizeAsync(QImage(), inputs, [&](const MathInkRecognitionResult &r) {
      if (calls == 0)
        first = r;
      ++calls;
      loop.quit();
    });
    // Should NOT have answered synchronously with local anymore.
    QVERIFY2(calls == 0,
             "cloud-first must not deliver local before HTTP attempt");
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();
    QVERIFY(calls >= 1);
    QVERIFY(first.ok());
    QCOMPARE(first.source, QStringLiteral("local"));
    QVERIFY(first.candidates.size() >= 2);
    svc.abortPending();
    qunsetenv("BLOP_MATH_OCR_URL");
  }

  // #30: i/j imaginary (plot real part) + free param letters.
  void mathExpr_imagAndFreeParams() {
    const auto i2 = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("i^2"));
    QVERIFY2(i2.ok, qPrintable(i2.error));
    QVERIFY(qAbs(i2.fn(0.0) + 1.0) < 1e-9);

    const auto jx = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("x+j"));
    QVERIFY(jx.ok);
    QVERIFY(qAbs(jx.fn(3.0) - 3.0) < 1e-9); // Re(x+i)=x

    const auto ax = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("a*x"));
    QVERIFY2(ax.ok, qPrintable(ax.error));
    QVERIFY(qAbs(ax.fn(2.0) - 2.0) < 1e-9); // a→1 preview
  }

  // #29: bare e + xe^2 implicit multiply (Euler), exp() still a function.
  void mathExpr_eulerConstantAndXe2() {
    const auto eAlone = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("e"));
    QVERIFY(eAlone.ok);
    QVERIFY(qAbs(eAlone.fn(0.0) - M_E) < 1e-9);

    const auto xe2 = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("xe^2"));
    QVERIFY2(xe2.ok, qPrintable(xe2.error));
    QVERIFY(qAbs(xe2.fn(0.0)) < 1e-9);
    QVERIFY(qAbs(xe2.fn(1.0) - M_E * M_E) < 1e-9);
    QVERIFY(xe2.normalizedInput.contains(QLatin1Char('e')));

    const auto exp1 = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("exp(1)"));
    QVERIFY(exp1.ok);
    QVERIFY(qAbs(exp1.fn(0.0) - M_E) < 1e-9);

    // No real roots for 3x^2+1; poly still parses.
    const auto poly = MathExpressionParser::parseFunctionExpression(
        QStringLiteral("3x^2+1"));
    QVERIFY(poly.ok);
    QVERIFY(poly.fn(0.0) > 0.0);
  }

  // #28: ranking keeps several parseable chips; top expression is in the list.
  void mathInk_rankedCandidatesAreParseable() {
    // Wide wavy stroke → trig-ish family should rank high.
    QPainterPath wave;
    wave.moveTo(0, 40);
    for (int i = 1; i <= 24; ++i) {
      const qreal x = i * 6.0;
      const qreal y = 40.0 + 18.0 * qSin(i * 0.55);
      wave.lineTo(x, y);
    }
    QVector<MathInkStrokeInput> inputs;
    inputs.append({wave, 2.0});

    const auto r = MathInkRecognitionService::localHeuristic(inputs);
    QVERIFY(r.ok());
    QCOMPARE(r.source, QStringLiteral("local"));
    QVERIFY(r.candidates.size() >= 3);
    QVERIFY(r.candidates.size() <= 6);
    QVERIFY(r.candidates.contains(r.expression));
    for (const QString &c : r.candidates) {
      const ParsedExpression pe =
          MathExpressionParser::parseFunctionExpression(c);
      QVERIFY2(pe.ok, qPrintable(c));
    }
    QVERIFY(r.candidates.contains(QStringLiteral("sin(x)")) ||
            r.candidates.contains(QStringLiteral("cos(x)")) ||
            r.candidates.contains(QStringLiteral("x^2")));
  }
};

QTEST_MAIN(ToolTests)
#include "tst_tools.moc"
