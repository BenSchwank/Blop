#include "GraphFormulaZone.h"
#include "GraphCanvasItem.h"
#include "notechrome.h"
#include "uiscale.h"
#include "math/LatexToBlopConverter.h"
#include "math/MathInkRecognitionService.h"

#include <QPainter>
#include <QGraphicsScene>
#include <QImage>
#include <QDebug>
#include <cmath>

// ============================================================================
// Constructor
// ============================================================================

GraphFormulaZone::GraphFormulaZone(int slotIndex, GraphCanvasItem *parentGraph)
    : QGraphicsObject(parentGraph)
    , m_slotIndex(slotIndex)
    , m_parentGraph(parentGraph)
{
    setFlag(ItemHasNoContents, false);
    // Don't intercept mouse — strokes are captured by MultiPageNoteView
    setAcceptedMouseButtons(Qt::NoButton);

    // Position relative to parent graph: right side, stacked vertically
    const QRectF gr = parentGraph->boundingRect();
    const qreal x = parentGraph->data().rect.width() + kMarginRight;
    const qreal y = 8.0 + static_cast<qreal>(slotIndex) * kMinHeight;
    setPos(x, y);

    // Timers
    m_recognizeTimer.setSingleShot(true);
    m_recognizeTimer.setInterval(600);
    connect(&m_recognizeTimer, &QTimer::timeout, this, &GraphFormulaZone::onRecognizeTimer);

    m_recog = new MathInkRecognitionService(this);
}

// ============================================================================
// Geometry
// ============================================================================
// Helper to resize around strokes
void GraphFormulaZone::updateSize()
{
    qreal newW = kMinWidth;
    qreal newH = kMinHeight;
    qreal minY = 0.0;
    qreal maxY = 0.0;

    if (!m_strokes.isEmpty()) {
        QRectF bb;
        for (const auto &s : m_strokes)
            bb = bb.united(s.path.boundingRect());
            
        newW = qMax(newW, bb.right() + 45.0);
        minY = bb.top();
        maxY = bb.bottom();
    }

    if (minY < -10.0 || maxY > kMinHeight + 10.0) {
        qreal topPadding = qMax(0.0, -minY + 20.0);
        qreal bottomPadding = qMax(0.0, maxY - kMinHeight + 20.0);
        newH = kMinHeight + topPadding + bottomPadding;
        m_baselineY = 36.0 + topPadding;
    } else {
        m_baselineY = 36.0;
        newH = kMinHeight;
    }

    if (newW != m_currentWidth || newH != m_currentHeight) {
        prepareGeometryChange();
        m_currentWidth = newW;
        m_currentHeight = newH;
    }
}

QRectF GraphFormulaZone::boundingRect() const
{
    return QRectF(0, 0, m_currentWidth, m_currentHeight);
}

QRectF GraphFormulaZone::catchAreaSceneRect() const
{
    return mapRectToScene(boundingRect());
}


// ============================================================================
// Paint
// ============================================================================

void GraphFormulaZone::paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *)
{
    p->setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = boundingRect();

    // ── Background (very subtle) ─────────────────────────────────────
    if (hasStrokes() || m_previewActive) {
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(NoteChrome::accent().red(), NoteChrome::accent().green(),
                           NoteChrome::accent().blue(), 12));
        p->drawRoundedRect(r, 6, 6);
    }

    // ── Solid writing baseline ───────────────────────────────────────
    {
        p->setPen(QPen(QColor(40, 40, 45, 200), 2.0, Qt::SolidLine, Qt::RoundCap));
        p->drawLine(QPointF(4, m_baselineY), QPointF(m_currentWidth - 4, m_baselineY));
    }

    // ── Draw captured strokes (they live in local coords, move with graph) ──
    for (const auto &s : m_strokes) {
        QPen pen(s.color, s.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(s.path);
    }

    // ── Status / recognized expression (below the line) ──────────────
    // Error feedback wins over the recognized string so parse failures
    // are visible even after OCR returned something.
    if (!m_editor && !m_statusMessage.isEmpty() && m_statusIsError) {
        QFont sFont = p->font();
        sFont.setPointSizeF(8.5);
        sFont.setItalic(true);
        p->setFont(sFont);
        p->setPen(QColor(200, 80, 80, 220));
        p->drawText(QRectF(4, m_baselineY + 3, m_currentWidth - 50, 14),
                    Qt::AlignLeft | Qt::AlignTop,
                    m_statusMessage);
    } else if (!m_recognizedExpr.isEmpty() && !m_editor) {
        QFont sFont = p->font();
        sFont.setPointSizeF(9.0);
        sFont.setItalic(true);
        sFont.setBold(false);
        sFont.setUnderline(true);   // hint that it's editable
        p->setFont(sFont);
        const QColor textColor = m_previewActive
            ? NoteChrome::accent()
            : QColor(100, 100, 110, 160);
        p->setPen(textColor);

        // Draw editable text with pencil icon hint
        const QString display = m_recognizedExpr + QStringLiteral("  \u270E"); // ✎
        p->drawText(QRectF(4, m_baselineY + 3, m_currentWidth - 50, 14),
                    Qt::AlignLeft | Qt::AlignTop,
                    display);
    } else if (!m_statusMessage.isEmpty() && !m_editor) {
        QFont sFont = p->font();
        sFont.setPointSizeF(8.5);
        sFont.setItalic(true);
        p->setFont(sFont);
        p->setPen(QColor(100, 100, 110, 180));
        p->drawText(QRectF(4, m_baselineY + 3, m_currentWidth - 50, 14),
                    Qt::AlignLeft | Qt::AlignTop,
                    m_statusMessage);
    }

    // ── Checkmark (Commit) button ───────────────────────────────────────────
    if (!m_recognizedExpr.isEmpty() || m_previewActive) {
        const qreal margin = 6.0;
        const qreal bxClear = m_currentWidth - kClearBtnSize - 4;
        const qreal bxCommit = bxClear - kCommitBtnSize - margin;
        const qreal byCommit = m_baselineY - 2; 
        const QRectF commitBtn(bxCommit, byCommit, kCommitBtnSize, kCommitBtnSize);
        
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(46, 204, 113, m_previewActive ? 255 : 200)); // green
        p->drawRoundedRect(commitBtn, 8, 8);
        
        // Draw tick mark
        p->setPen(QPen(Qt::white, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawLine(QPointF(bxCommit + 5, byCommit + 10), QPointF(bxCommit + 9, byCommit + 14));
        p->drawLine(QPointF(bxCommit + 9, byCommit + 14), QPointF(bxCommit + 16, byCommit + 6));
    }

    // ── Round clear button ───────────────────────────────────────────
    if (hasStrokes() || !m_recognizedExpr.isEmpty()) {
        const qreal bxClear = m_currentWidth - kClearBtnSize - 4;
        const qreal byClear = m_baselineY + 2;
        const QRectF btn(bxClear, byClear, kClearBtnSize, kClearBtnSize);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(180, 180, 190, 80));
        p->drawEllipse(btn);
        
        p->setPen(QPen(QColor(120, 120, 130), 1.5, Qt::SolidLine, Qt::RoundCap));
        p->drawLine(QPointF(btn.left() + 4, btn.top() + 4), QPointF(btn.right() - 4, btn.bottom() - 4));
        p->drawLine(QPointF(btn.left() + 4, btn.bottom() - 4), QPointF(btn.right() - 4, btn.top() + 4));
    }

    // ── Preview indicator (small pulsing dot) ────────────────────────
    if (m_previewActive) {
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(NoteChrome::accent().red(), NoteChrome::accent().green(),
                           NoteChrome::accent().blue(), 180));
        p->drawEllipse(QPointF(m_currentWidth - 8, 8), 3, 3);
    }
}

bool GraphFormulaZone::hitClearButton(const QPointF &scenePos) const
{
    if (!hasStrokes() && m_recognizedExpr.isEmpty())
        return false;
    const qreal bxClear = m_currentWidth - kClearBtnSize - 4;
    const qreal byClear = m_baselineY + 2;
    const QRectF btn(bxClear, byClear, kClearBtnSize, kClearBtnSize);
    return mapRectToScene(btn.adjusted(-5, -5, 5, 5)).contains(scenePos);
}

bool GraphFormulaZone::hitCommitButton(const QPointF &scenePos) const
{
    if (m_recognizedExpr.isEmpty() && !m_previewActive)
        return false;
    const qreal margin = 6.0;
    const qreal bxClear = m_currentWidth - kClearBtnSize - 4;
    const qreal bxCommit = bxClear - kCommitBtnSize - margin;
    const qreal byCommit = m_baselineY - 2;
    const QRectF commitBtn(bxCommit, byCommit, kCommitBtnSize, kCommitBtnSize);
    return mapRectToScene(commitBtn.adjusted(-5, -5, 5, 5)).contains(scenePos);
}

bool GraphFormulaZone::hitExpressionLabel(const QPointF &scenePos) const
{
    if (m_recognizedExpr.isEmpty())
        return false;
    const QRectF label(4, m_baselineY + 2, m_currentWidth - 60, 16);
    return mapRectToScene(label.adjusted(-4, -4, 4, 4)).contains(scenePos);
}

void GraphFormulaZone::openInlineEditor()
{
    if (m_editor) return; // already open

    m_editor = new QLineEdit();
    m_editor->setText(m_recognizedExpr);
    m_editor->setPlaceholderText(QStringLiteral("z.B. x^2, sin(x), 2*x+1"));
    m_editor->setFrame(false);
    m_editor->setFont([]{
        QFont f;
        f.setPointSizeF(9.5);
        f.setItalic(true);
        return f;
    }());
    const QColor acc = NoteChrome::accent();
    m_editor->setStyleSheet(QStringLiteral(
        "QLineEdit {"
        "  background: %1;"
        "  color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 4px;"
        "  padding: 1px 4px;"
        "  selection-background-color: %4;"
        "}"
    ).arg(NoteChrome::accentSoft().name(QColor::HexArgb),
          acc.name(QColor::HexRgb),
          QColor(acc.red(), acc.green(), acc.blue(), 80).name(QColor::HexArgb),
          QColor(acc.red(), acc.green(), acc.blue(), 60).name(QColor::HexArgb)));
    m_editor->selectAll();

    m_editorProxy = new QGraphicsProxyWidget(this);
    m_editorProxy->setWidget(m_editor);
    m_editorProxy->setPos(4, m_baselineY + 1);
    m_editorProxy->resize(m_currentWidth - 60, 18);

    // Accept mouse so the editor can be clicked/typed
    m_editorProxy->setAcceptedMouseButtons(Qt::AllButtons);
    m_editorProxy->setFlag(QGraphicsItem::ItemIsFocusable, true);
    m_editorProxy->setFocusPolicy(Qt::StrongFocus);
    m_editor->setFocus();

    // Enter/Return → apply and close
    connect(m_editor, &QLineEdit::returnPressed, this, [this]() {
        closeInlineEditor();
    });

    update();
}

void GraphFormulaZone::closeInlineEditor()
{
    if (!m_editor) return;

    const QString typed = m_editor->text().trimmed();

    // Destroy the editor
    m_editorProxy->setWidget(nullptr);
    delete m_editor;
    m_editor = nullptr;
    delete m_editorProxy;
    m_editorProxy = nullptr;

    if (!typed.isEmpty()) {
        m_recognizedExpr = LatexToBlopConverter::stripFunctionPrefix(typed);
        m_previewActive = true;
        clearStatusFeedback();
        update();
        emit expressionRecognized(m_recognizedExpr);
    }
}

// ============================================================================
// Stroke management
// ============================================================================

bool GraphFormulaZone::addStroke(const QPainterPath &path, const QColor &color, qreal width)
{
    // Check if the stroke actually overlaps our catch area
    const QRectF mySceneRect = catchAreaSceneRect();
    if (!mySceneRect.intersects(path.boundingRect()))
        return false;

    QPainterPath localPath = mapFromScene(path);

    // Deduplicate exact paths
    for (const auto &s : m_strokes) {
        if (s.path == localPath)
            return true;
    }

    m_strokes.append({localPath, color, width});

    updateSize();

    m_previewActive = false;

    scheduleRecognition();
    update();
    return true;
}

void GraphFormulaZone::removeStroke(const QPainterPath &path)
{
    for (int i = m_strokes.size() - 1; i >= 0; --i) {
        if (m_strokes[i].path == path) {
            m_strokes.removeAt(i);
            break;
        }
    }

    updateSize();

    if (m_strokes.isEmpty()) {
        cancelTimers();
        if (m_recog)
            m_recog->abortPending();
        m_recognizedExpr.clear();
        m_previewActive = false;
        clearStatusFeedback();
    } else {
        scheduleRecognition();
    }
    update();
}

void GraphFormulaZone::eraseStrokesIntersecting(const QPainterPath &eraserPath, qreal eraserWidth)
{
    const QPainterPath localEraserPath = mapFromScene(eraserPath);
    const QRectF eraserBounds = localEraserPath.boundingRect().adjusted(-eraserWidth, -eraserWidth, eraserWidth, eraserWidth);
    
    QPainterPathStroker stroker;
    stroker.setWidth(eraserWidth);
    stroker.setCapStyle(Qt::RoundCap);
    stroker.setJoinStyle(Qt::RoundJoin);
    const QPainterPath fatEraser = stroker.createStroke(localEraserPath);

    bool removedAny = false;
    for (int i = m_strokes.size() - 1; i >= 0; --i) {
        const QPainterPath &sp = m_strokes[i].path;
        if (sp.boundingRect().intersects(eraserBounds)) {
            // Check pointwise inclusion to avoid Qt path boolean op crashes
            bool hit = false;
            for (int k = 0; k < sp.elementCount(); ++k) {
                if (fatEraser.contains(QPointF(sp.elementAt(k).x, sp.elementAt(k).y))) {
                    hit = true;
                    break;
                }
            }
            if (hit) {
                m_strokes.removeAt(i);
                removedAny = true;
            }
        }
    }

    if (removedAny) {
        updateSize();

        if (m_strokes.isEmpty()) {
            cancelTimers();
            if (m_recog)
                m_recog->abortPending();
            m_recognizedExpr.clear();
            m_previewActive = false;
            clearStatusFeedback();
            emit zoneCleared();
        } else {
            scheduleRecognition();
        }
        update();
    }
}

void GraphFormulaZone::clearZone()
{
    m_strokes.clear();
    m_recognizedExpr.clear();
    m_previewActive = false;
    clearStatusFeedback();
    cancelTimers();
    updateSize();

    if (m_recog)
        m_recog->abortPending();

    update();
    emit zoneCleared();
}

void GraphFormulaZone::setStatusFeedback(const QString &message, bool isError)
{
    m_statusMessage = message;
    m_statusIsError = isError;
    update();
}

void GraphFormulaZone::clearStatusFeedback()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    m_statusIsError = false;
    update();
}

// ============================================================================
// Recognition
// ============================================================================

void GraphFormulaZone::scheduleRecognition()
{
    m_recognizeTimer.start(); // restart the 600ms timer
}

void GraphFormulaZone::cancelTimers()
{
    m_recognizeTimer.stop();
}

void GraphFormulaZone::onRecognizeTimer()
{
    if (m_strokes.isEmpty() || !m_recog)
        return;

    qDebug() << "[GraphFormulaZone] onRecognizeTimer: strokes=" << m_strokes.size();

    const QImage img = renderStrokesToImage();
    if (img.isNull()) {
        qDebug() << "[GraphFormulaZone] renderStrokesToImage returned null";
        setStatusFeedback(QStringLiteral("nicht erkannt"), true);
        return;
    }

    QVector<MathInkStrokeInput> inputs;
    inputs.reserve(m_strokes.size());
    for (const auto &s : m_strokes)
        inputs.append({s.path, s.width});

    m_recog->recognizeAsync(img, inputs, [this](const MathInkRecognitionResult &res) {
        if (!res.ok()) {
            qDebug() << "[GraphFormulaZone] recognition empty";
            setStatusFeedback(QStringLiteral("nicht erkannt"), true);
            return;
        }
        applyRecognitionResult(res.expression, res.source);
    });
}

void GraphFormulaZone::applyRecognitionResult(const QString &expr, const QString &source)
{
    qDebug() << "[GraphFormulaZone] recognized via" << source << ":" << expr;
    m_recognizedExpr = expr;
    m_previewActive = true;
    const QString srcLabel =
        source == QLatin1String("http")
            ? QStringLiteral("Server")
            : (source == QLatin1String("onnx") ? QStringLiteral("ONNX")
                                               : QStringLiteral("lokal"));
    setStatusFeedback(QStringLiteral("Erkannt (%1)").arg(srcLabel), false);
    update();
    emit expressionRecognized(expr);
}

// ============================================================================
// Render strokes to image
// ============================================================================

QImage GraphFormulaZone::renderStrokesToImage() const
{
    if (m_strokes.isEmpty())
        return {};

    // Compute bounding rect of all strokes
    QRectF bb;
    for (const auto &s : m_strokes)
        bb = bb.united(s.path.boundingRect());

    if (bb.isEmpty())
        return {};

    // Render at a decent resolution for OCR
    constexpr int kMaxWidth = 720;
    const qreal scale = qMin(1.0, static_cast<qreal>(kMaxWidth) / bb.width());
    const int w = qMax(16, static_cast<int>(bb.width() * scale + 20));
    const int h = qMax(16, static_cast<int>(bb.height() * scale + 20));

    QImage img(w, h, QImage::Format_ARGB32);
    img.fill(Qt::white);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.translate(10 - bb.left() * scale, 10 - bb.top() * scale);
    p.scale(scale, scale);

    for (const auto &s : m_strokes) {
        QPen pen(Qt::black, qMax(1.5, s.width), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.drawPath(s.path);
    }

    return img;
}
