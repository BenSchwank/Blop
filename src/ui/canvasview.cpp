#include <QGraphicsPixmapItem>
#include <QSaveFile>
#include "canvasview.h"
#include "SelectionMenuIcons.h"
#include "blop_theme.h"
#include "blop_modal.h"
#include "blop_dialogs.h"
#include "TransformOverlay.h"
#include "croptools.h"
#include "UIStyles.h"
#include "mainwindow.h"
#include "overlayscrollindicator.h"
#include "tools/AbstractTool.h"
#include "tools/AbstractStrokeTool.h"
#include "tools/RulerTool.h" // Wichtig: RulerTool Header
#include "tools/StrokeItem.h"
#include "tools/ToolEngine.h"
#include "tools/ToolManager.h"
#include "tools/GraphCanvasItem.h"
#include "graphaxissettingsdialog.h"
#include "uiscale.h"
#include "wordtextframe.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QGraphicsTextItem>
#include <QGuiApplication>
#include <QLineF>
#include <QPdfWriter>
#include <QStandardPaths>
#include <QUndoCommand>
#include <QtConcurrent/QtConcurrentRun>
#ifdef BLOP_HAS_PDF
#include <QPdfDocument>
#endif

namespace {
GraphCanvasItem *graphCanvasHittingPlus(QGraphicsScene *scene, const QPointF &scenePos) {
  if (!scene)
    return nullptr;
  const QList<QGraphicsItem *> stack = scene->items(scenePos);
  for (QGraphicsItem *raw : stack) {
    for (QGraphicsItem *w = raw; w; w = w->parentItem()) {
      if (w->type() == GraphCanvasItem::Type) {
        auto *gi = static_cast<GraphCanvasItem *>(w);
        if (gi->hitPlusButtonAtScene(scenePos))
          return gi;
        break;
      }
    }
  }
  return nullptr;
}

GraphCanvasItem *graphCanvasHittingChrome(QGraphicsScene *scene, const QPointF &scenePos) {
  if (!scene)
    return nullptr;
  const QList<QGraphicsItem *> stack = scene->items(scenePos);
  for (QGraphicsItem *raw : stack) {
    for (QGraphicsItem *w = raw; w; w = w->parentItem()) {
      if (w->type() == GraphCanvasItem::Type) {
        auto *gi = static_cast<GraphCanvasItem *>(w);
        if (gi->hitGraphChromeAtScene(scenePos))
          return gi;
        break;
      }
    }
  }
  return nullptr;
}
} // namespace

// ---------------------------------------------------------------------------
// Undo commands for canvas items
// ---------------------------------------------------------------------------
class AddItemCommand : public QUndoCommand {
public:
    AddItemCommand(QGraphicsScene *scene, QGraphicsItem *item)
        : m_scene(scene), m_item(item) {}

    ~AddItemCommand() override {
        if (m_ownsItem)
            delete m_item;
        m_item = nullptr;
    }

    void undo() override {
        if (m_item && m_scene)
            m_scene->removeItem(m_item);
        m_ownsItem = true;
    }

    // redo() is also called on first push — but item is already on scene then.
    // We use m_firstRedo to skip that initial add.
    void redo() override {
        if (m_firstRedo) { m_firstRedo = false; return; }
        if (m_item && m_scene)
            m_scene->addItem(m_item);
        m_ownsItem = false;
    }

private:
    QGraphicsScene *m_scene;
    QGraphicsItem *m_item;
    bool m_firstRedo{true};
    bool m_ownsItem{false};
};

class RemoveItemCommand : public QUndoCommand {
public:
    RemoveItemCommand(QGraphicsScene *scene, QGraphicsItem *item)
        : m_scene(scene), m_item(item) {}

    ~RemoveItemCommand() override {
        if (m_ownsItem)
            delete m_item;
        m_item = nullptr;
    }

    void undo() override {
        if (m_item && m_scene)
            m_scene->addItem(m_item);
        m_ownsItem = false;
    }

    void redo() override {
        if (m_item && m_scene)
            m_scene->removeItem(m_item);
        m_ownsItem = true;
    }

private:
    QGraphicsScene *m_scene;
    QGraphicsItem *m_item;
    bool m_ownsItem{false};
};

#include <QBitmap>
#include <QPalette>
#include <QShowEvent>
#include <QClipboard>
#include "editoroverlays.h"
#include <QCursor>
#include <QDataStream>
#include <QFile>
#include <QFileDialog>
#include <QGestureEvent>
#include <QGuiApplication>
#include <QGraphicsSceneMouseEvent>
#include <QInputDevice>
#include <QTabletEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QStyleOptionGraphicsItem>
#include <QVector2D>
#include <QPdfWriter>
#include <QUndoCommand>
#include <QtMath>
#include <QtGlobal>
#include <cmath>
#include <utility>
#ifdef BLOP_HAS_PDF
#include <QPdfDocument>
#endif

static float pageScale() {
#ifdef Q_OS_ANDROID
  return UiScale::dp(100) / 100.0f;
#else
  return 1.0f;
#endif
}
static float pageWidthPx() { return 794.0f * 1.5f * pageScale(); }
static float pageHeightPx() { return 1123.0f * 1.5f * pageScale(); }
static float pageGapPx() { return UiScale::dp(60); }
static float totalPageHeightPx() { return pageHeightPx() + pageGapPx(); }

static bool canvasScenePosOnPage(bool isInfinite, qreal a4Height,
                                 const QPointF &scenePos) {
  if (isInfinite)
    return true;
  qreal currentY = 0;
  while (currentY < a4Height) {
    const QRectF pageRect(0, currentY, pageWidthPx(), pageHeightPx());
    if (pageRect.contains(scenePos))
      return true;
    currentY += pageHeightPx() + pageGapPx();
  }
  return false;
}

#ifdef Q_OS_ANDROID
/// Solid canvas color via palette (no viewport stylesheet overlay). Android only.
static void applyGraphicsViewCanvasBackground(QGraphicsView *view) {
  if (!view)
    return;
  const QColor bg = UIStyles::SceneBackground;
  view->setBackgroundBrush(bg);
  view->setFrameShape(QFrame::NoFrame);
  view->setCacheMode(QGraphicsView::CacheNone);
  if (QWidget *vp = view->viewport()) {
    vp->setAutoFillBackground(true);
    QPalette pal = vp->palette();
    pal.setColor(QPalette::Window, bg);
    pal.setColor(QPalette::Base, bg);
    vp->setPalette(pal);
  }
}
#endif

// =============================================================================
// HELPER: BAKING TRANSFORM & CURSOR
// =============================================================================

// =============================================================================
// MENUS (Selection, Crop, Resizer, Transform)
// =============================================================================

class SelectionMenu : public QWidget {
  Q_OBJECT
public:
  explicit SelectionMenu(QWidget *parent = nullptr) : QWidget(parent) {
    setStyleSheet(BlopTheme::themed(
        "QWidget { background-color: #252526; border-radius: 8px; border: 1px "
        "solid #444; }"
        "QPushButton { background: transparent; border: none; color: #E0E0E0; "
        "font-weight: bold; padding: 5px 8px; font-size: 14px; }"
        "QPushButton:hover { background-color: #3E3E42; border-radius: 4px; }"));
    setAttribute(Qt::WA_StyledBackground);
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(2);
    auto addIconBtn = [&](const QIcon &ico, const QString &tip, auto signal) {
      auto *btn = new QPushButton(this);
      btn->setIcon(ico);
      btn->setIconSize(QSize(22, 22));
      btn->setToolTip(tip);
      btn->setFlat(true);
      connect(btn, &QPushButton::clicked, this, signal);
      layout->addWidget(btn);
    };
    addIconBtn(SelectionMenuIcons::cutIcon(), QStringLiteral("Ausschneiden"),
               &SelectionMenu::cutRequested);
    addIconBtn(SelectionMenuIcons::copyIcon(), QStringLiteral("Kopieren"),
               &SelectionMenu::copyRequested);
    addIconBtn(SelectionMenuIcons::duplicateIcon(), QStringLiteral("Duplizieren"),
               &SelectionMenu::duplicateRequested);
    addIconBtn(SelectionMenuIcons::colorIcon(), QStringLiteral("Farbe"),
               &SelectionMenu::colorRequested);
    addIconBtn(SelectionMenuIcons::cropIcon(), QStringLiteral("Zuschneiden"),
               &SelectionMenu::cropRequested);
    addIconBtn(SelectionMenuIcons::screenshotIcon(), QStringLiteral("Screenshot"),
               &SelectionMenu::screenshotRequested);
    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setStyleSheet("color: #555;");
    layout->addWidget(line);
    QPushButton *btnDel = new QPushButton(this);
    btnDel->setIcon(SelectionMenuIcons::trashIcon());
    btnDel->setIconSize(QSize(22, 22));
    btnDel->setToolTip(QStringLiteral("Löschen"));
    btnDel->setFlat(true);
    btnDel->setStyleSheet("color: #FF5555;");
    connect(btnDel, &QPushButton::clicked, this,
            &SelectionMenu::deleteRequested);
    layout->addWidget(btnDel);
    adjustSize();
    hide();
  }
signals:
  void deleteRequested();
  void duplicateRequested();
  void copyRequested();
  void cutRequested();
  void colorRequested();
  void screenshotRequested();
  void cropRequested();
};

// CropMenu + CropResizer wurden nach croptools.h/.cpp extrahiert (v3.18.0),
// damit MultiPageNoteView dieselbe Crop-Session anbieten kann.

// =============================================================================
// CANVAS VIEW IMPLEMENTATION
// =============================================================================

CanvasView::CanvasView(QWidget *parent)
    : QGraphicsView(parent), m_toolManager(nullptr), m_currentItem(nullptr),
      m_lassoItem(nullptr), m_isDrawing(false), m_isInfinite(true),
      m_penOnlyMode(false), m_pageColor(UIStyles::PageBackground)
      ,
      m_pageStyle(PageStyle::Squared), m_gridSize(40),
      m_currentTool(ToolType::Pen), m_penColor(Qt::black), m_penWidth(3),
      m_isPanning(false), m_pullDistance(0.0f), m_cropResizer(nullptr),
      m_transformOverlay(nullptr), m_transformGroup(nullptr) {
  m_scene = new QGraphicsScene(this);
  setScene(m_scene);
  m_scene->setItemIndexMethod(QGraphicsScene::NoIndex);
  m_a4Rect = QRectF(0, 0, pageWidthPx(), pageHeightPx());
  m_undoStack = new QUndoStack(this);

  setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);
#ifdef Q_OS_ANDROID
  setOptimizationFlags(QGraphicsView::DontAdjustForAntialiasing |
                       QGraphicsView::DontSavePainterState);
#else
  setOptimizationFlags(QGraphicsView::DontAdjustForAntialiasing);
#endif
  setRenderHint(QPainter::Antialiasing);
  setRenderHint(QPainter::SmoothPixmapTransform, false);
  setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
  setResizeAnchor(QGraphicsView::AnchorUnderMouse);

#ifdef Q_OS_ANDROID
  applyGraphicsViewCanvasBackground(this);
#endif

  grabGesture(Qt::PinchGesture);
  viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);

  setPageFormat(true);
  setMouseTracking(true);
  setDragMode(QGraphicsView::NoDrag);

  OverlayScrollIndicator::install(this);

  updateBackgroundTile();

  // v3.17.5: route contentModified -> updateSceneRect through a 50 ms
  // debouncer. updateSceneRect() walks itemsBoundingRect() (O(N) over
  // every item in the scene); previously a single multi-segment stroke
  // could trigger dozens of full walks. The timer is single-shot so a
  // burst becomes one walk per frame.
  m_sceneRectDebouncer = new QTimer(this);
  m_sceneRectDebouncer->setSingleShot(true);
  m_sceneRectDebouncer->setInterval(50);
  connect(m_sceneRectDebouncer, &QTimer::timeout, this,
          &CanvasView::updateSceneRect);
  connect(this, &CanvasView::contentModified, this, [this]() {
    if (m_sceneRectDebouncer && !m_sceneRectDebouncer->isActive())
      m_sceneRectDebouncer->start();
  });

  // --- MENUS ---
  m_selectionMenu = new SelectionMenu(this);
  connect(m_selectionMenu, &SelectionMenu::deleteRequested, this,
          &CanvasView::deleteSelection);
  connect(m_selectionMenu, &SelectionMenu::duplicateRequested, this,
          &CanvasView::duplicateSelection);
  connect(m_selectionMenu, &SelectionMenu::copyRequested, this,
          &CanvasView::copySelection);
  connect(m_selectionMenu, &SelectionMenu::cutRequested, this,
          &CanvasView::cutSelection);
  connect(m_selectionMenu, &SelectionMenu::colorRequested, this,
          &CanvasView::changeSelectionColor);
  connect(m_selectionMenu, &SelectionMenu::screenshotRequested, this,
          &CanvasView::screenshotSelection);
  connect(m_selectionMenu, &SelectionMenu::cropRequested, this,
          &CanvasView::startCropSession);


  m_cropMenu = new CropMenu(this);
  connect(m_cropMenu, &CropMenu::rectRequested, this,
          &CanvasView::setCropModeRect);
  connect(m_cropMenu, &CropMenu::freehandRequested, this,
          &CanvasView::setCropModeFreehand);
  connect(m_cropMenu, &CropMenu::applyRequested, this, &CanvasView::applyCrop);
  connect(m_cropMenu, &CropMenu::cancelRequested, this,
          &CanvasView::cancelCrop);
}

CanvasView::~CanvasView() {}

void CanvasView::setToolManager(ToolManager *manager) {
  m_toolManager = manager;
  if (m_toolManager) {
    connect(m_toolManager, &ToolManager::toolChanged, this,
            [this](AbstractTool *tool) {
              // FIX: Hier prüfen wir, ob das Lineal aktiviert wurde, und zeigen
              // es an.
              if (tool && tool->mode() == ToolMode::Ruler) {
                const QPointF spawn =
                    mapToScene(viewport()->rect().center());
                RulerTool::ensureRulerExists(m_scene, m_toolManager->config(),
                                             spawn);
              }
              // Ruler config changes (compass toggle, units, snap) must
              // reach the scene item live.
              disconnect(m_rulerToolConn);
              if (auto *rt = qobject_cast<RulerTool *>(tool)) {
                m_rulerToolConn =
                    connect(rt, &RulerTool::requestUpdate, this, [this]() {
                      RulerTool::ensureRulerExists(m_scene,
                                                   m_toolManager->config());
                    });
              }
              viewport()->update();
            });
  }
}

void CanvasView::setPageFormat(bool isInfinite) {
  m_isInfinite = isInfinite;
  if (m_isInfinite) {
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    updateSceneRect();
  } else {
    m_scene->setSceneRect(m_a4Rect);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  }
  // v3.17.5: viewport()->update() already invalidates the area the scene
  // would have repainted; the separate m_scene->update() call was a
  // double-invalidation that doubled paint work for every page-format
  // toggle (and every code path that reuses this helper).
  viewport()->update();
}

void CanvasView::updateSceneRect() {
  if (!m_isInfinite)
    return;
  QRectF contentRect = m_scene->itemsBoundingRect();
  qreal margin = 2000.0;
  if (contentRect.isNull()) {
    contentRect = QRectF(0, 0, width(), height());
  }
  contentRect.adjust(-margin, -margin, margin, margin);
  QRectF viewRect = mapToScene(viewport()->rect()).boundingRect();
  contentRect = contentRect.united(viewRect);
  m_scene->setSceneRect(contentRect);
}

void CanvasView::setPageColor(const QColor &color) {
  // Einfacher Dark-Mode Toggle für bestehende Striche
  bool isNowDark = (color.value() < 100);
  QList<QGraphicsItem *> items = m_scene->items();
  for (auto *item : std::as_const(items)) {
    if (item->type() == QGraphicsPathItem::Type) {
      QGraphicsPathItem *pathItem = static_cast<QGraphicsPathItem *>(item);
      if (pathItem->zValue() == 0.1)
        continue;
      QColor c = pathItem->pen().color();
      if (isNowDark && (c == Qt::black || c == QColor(0, 0, 0))) {
        QPen p = pathItem->pen();
        p.setColor(Qt::white);
        pathItem->setPen(p);
      } else if (!isNowDark && (c == Qt::white || c == QColor(255, 255, 255))) {
        QPen p = pathItem->pen();
        p.setColor(Qt::black);
        pathItem->setPen(p);
      }
    }
  }
  m_pageColor = color;
  updateBackgroundTile();
  viewport()->update();
  emit contentModified();
}

void CanvasView::setPageStyle(PageStyle style) {
  if (m_pageStyle != style) {
    m_pageStyle = style;
    updateBackgroundTile();
    viewport()->update();
  }
}

void CanvasView::setGridSize(int size) {
  if (m_gridSize != size && size > 5) {
    m_gridSize = size;
    updateBackgroundTile();
    viewport()->update();
  }
}

void CanvasView::updateBackgroundTile() {
  int baseSize = m_gridSize;
  if (baseSize < 1)
    baseSize = 40;
  int multiplier = 512 / baseSize;
  if (multiplier < 1)
    multiplier = 1;
  int texSize = baseSize * multiplier;
  m_bgTile = QPixmap(texSize, texSize);
  m_bgTile.fill(Qt::transparent);
  if (m_pageStyle == PageStyle::Blank)
    return;
  QPainter p(&m_bgTile);
  p.setRenderHint(QPainter::Antialiasing, false);
  
  // Sanftere Linienfarben gegen das Ausfransen/Brennen der weißen Linien
  QColor lineColor = (m_pageColor.value() < 128) ? QColor(255, 255, 255, 12)
                                                 : QColor(0, 0, 0, 15);
  p.setPen(QPen(lineColor, 1));
  if (m_pageStyle == PageStyle::Squared) {
    for (int i = 1; i <= multiplier; ++i) {
      int pos = i * baseSize - 1;
      p.drawLine(0, pos, texSize, pos);
      p.drawLine(pos, 0, pos, texSize);
    }
  } else if (m_pageStyle == PageStyle::Lined) {
    for (int i = 1; i <= multiplier; ++i) {
      int pos = i * baseSize - 1;
      p.drawLine(0, pos, texSize, pos);
    }
  } else if (m_pageStyle == PageStyle::Dotted) {
    p.setPen(Qt::NoPen);
    p.setBrush(lineColor);
    for (int x = 1; x <= multiplier; ++x) {
      for (int y = 1; y <= multiplier; ++y) {
        p.drawRect(x * baseSize - 2, y * baseSize - 2, 2, 2);
      }
    }
  }
}

void CanvasView::drawBackground(QPainter *painter, const QRectF &rect) {
#ifndef Q_OS_ANDROID
  // Desktop: single light/neutral fill (legacy behavior; avoids full blackscreen).
  painter->fillRect(rect, m_pageColor);
#else
  // Android: infinite uses page color; paged uses dark outside the sheet.
  if (m_isInfinite)
    painter->fillRect(rect, m_pageColor);
  else
    painter->fillRect(rect, UIStyles::SceneBackground);
#endif

  if (m_isInfinite && !m_bgTile.isNull() && m_pageStyle != PageStyle::Blank) {
    double zoomLevel = transform().m11();
    if (m_gridSize * zoomLevel < 8.0)
      return;
    painter->save();
    qreal w = m_bgTile.width();
    qreal h = m_bgTile.height();
    qreal ox = std::fmod(rect.left(), w);
    if (ox < 0)
      ox += w;
    qreal oy = std::fmod(rect.top(), h);
    if (oy < 0)
      oy += h;
    painter->drawTiledPixmap(rect, m_bgTile, QPointF(ox, oy));
    painter->restore();
  } else if (!m_isInfinite) {
    painter->save();
    int startPage =
        std::max(0, static_cast<int>(rect.top() / totalPageHeightPx()));
    int endPage = static_cast<int>(rect.bottom() / totalPageHeightPx());
    int maxPage = static_cast<int>(m_a4Rect.height() / totalPageHeightPx());
    if (endPage > maxPage)
      endPage = maxPage;
    for (int i = startPage; i <= endPage; ++i) {
      qreal y = i * totalPageHeightPx();
      QRectF pageRect(0, y, pageWidthPx(), pageHeightPx());
      painter->fillRect(pageRect, m_pageColor);
      painter->setBrushOrigin(pageRect.topLeft());
      painter->drawTiledPixmap(pageRect, m_bgTile);
    }
    painter->restore();
  }
}

void CanvasView::drawForeground(QPainter *painter, const QRectF &rect) {
  QGraphicsView::drawForeground(painter, rect);
  if (m_pullDistance > 1.0f)
    drawPullIndicator(painter);

  // TOOL OVERLAY ZEICHNEN
  // Hier nutzen wir jetzt den m_toolManager
  if (m_toolManager && m_toolManager->activeTool()) {
    painter->save();
    // v119 perf: clip overlay drawing to the actual exposed rect so
    // tools that paint a "full viewport" decoration (cursor halo,
    // ruler crosshair, lasso preview, ...) cannot inflate the dirty
    // region beyond what was actually invalidated.
    painter->setClipRect(rect, Qt::IntersectClip);
    m_toolManager->activeTool()->drawOverlay(painter, rect);
    painter->restore();
  }

  if (!m_isInfinite) {
    painter->save();
    painter->setPen(QPen(QColor(0, 0, 0, 60), 1, Qt::SolidLine));
    painter->setBrush(Qt::NoBrush);
    int startPage =
        std::max(0, static_cast<int>(rect.top() / totalPageHeightPx()));
    int endPage = static_cast<int>(rect.bottom() / totalPageHeightPx());
    int maxPage = static_cast<int>(m_a4Rect.height() / totalPageHeightPx());
    if (endPage > maxPage)
      endPage = maxPage;
    for (int i = startPage; i <= endPage; ++i) {
      QRectF pageRect(0, i * totalPageHeightPx(), pageWidthPx(), pageHeightPx());
      painter->drawRect(pageRect);
    }
    painter->restore();
  }
}

void CanvasView::drawPullIndicator(QPainter *painter) {
  painter->save();
  painter->resetTransform();
  painter->setClipping(false);
  int w = viewport()->width();
  int h = viewport()->height();
  float maxPull = 250.0f;
  float progress = qMin(m_pullDistance / maxPull, 1.0f);
  int size = 60;
  int yPos = h - size - 150 - (progress * 20);
  int xPos = (w - size) / 2;
  QRect circleRect(xPos, yPos, size, size);
  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setBrush(QColor(40, 40, 40, 200));
  painter->setPen(Qt::NoPen);
  painter->drawEllipse(circleRect);
  if (progress > 0.05f) {
    QPen arcPen(QColor(0x6c5ce7));
    arcPen.setWidth(4);
    arcPen.setCapStyle(Qt::RoundCap);
    painter->setPen(arcPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(circleRect.adjusted(8, 8, -8, -8), 90 * 16,
                     -progress * 360 * 16);
  }
  if (progress > 0.15f) {
    painter->setPen(QPen(Qt::white, 3, Qt::SolidLine, Qt::RoundCap));
    int center = size / 2;
    float growFactor = (progress - 0.15f) / 0.85f;
    int pSize = 12 * growFactor;
    QPoint c = circleRect.center();
    painter->drawLine(c.x(), c.y() - pSize, c.x(), c.y() + pSize);
    painter->drawLine(c.x() - pSize, c.y(), c.x() + pSize, c.y());
  }
  painter->restore();
}

void CanvasView::addNewPage() {
  m_a4Rect.setHeight(m_a4Rect.height() + pageHeightPx() + pageGapPx());
  setSceneRect(m_a4Rect);
  viewport()->update();
}

bool CanvasView::saveToFile() {
  if (m_filePath.isEmpty())
    return false;
  // QSaveFile: atomic replace, a crash mid-write keeps the previous version.
  QSaveFile file(m_filePath);
  if (!file.open(QIODevice::WriteOnly))
    return false;
  QDataStream out(&file);

  // V5: strokes + stickies + page style (so library tiles show lined/grid).
  out << (quint32)0xB10B0005;
  out << m_isInfinite;
  out << (qint32)m_pageStyle;
  out << (qint32)m_gridSize;
  out << m_pageColor;

  QList<QGraphicsItem *> items = m_scene->items(Qt::AscendingOrder);
  int count = 0;
  for (auto *item : std::as_const(items)) {
    if (item->type() == QGraphicsItem::UserType + 1 && item != m_lassoItem &&
        item != m_cropResizer && item != m_transformOverlay) {
        count++;
    }
  }

  out << count;

  for (auto *item : std::as_const(items)) {
    if (item->type() == QGraphicsItem::UserType + 1 && item != m_lassoItem &&
        item != m_cropResizer && item != m_transformOverlay) {

      StrokeItem *strokeItem = static_cast<StrokeItem *>(item);
      // Pixel eraser leaves a filled outline with Qt::NoPen. The legacy
      // color/width fields then read as black/1, so persist the brush color
      // there and the real pen/brush in the trailing style section.
      const bool filledOutline =
          strokeItem->pen().style() == Qt::NoPen &&
          strokeItem->brush().style() != Qt::NoBrush;
      const QColor legacyColor =
          filledOutline ? strokeItem->brush().color() : strokeItem->pen().color();
      const int legacyWidth =
          filledOutline ? qMax(1, qRound(strokeItem->pen().widthF()))
                        : strokeItem->pen().width();
      out << strokeItem->pos() << legacyColor << legacyWidth
          << strokeItem->path();

      // V3 Serialization: Pressure Points Buffer
      const QVector<StrokePoint>& pts = strokeItem->points();
      out << (qint32)pts.size();
      for(const auto& p : pts) {
          out << p.pos << p.pressure;
      }
    }
  }

  // Sticky notes (data(0) == "sticky_note")
  QList<QGraphicsRectItem *> stickies;
  for (auto *item : std::as_const(items)) {
    if (item->data(0).toString() != QLatin1String("sticky_note"))
      continue;
    if (auto *card = qgraphicsitem_cast<QGraphicsRectItem *>(item))
      stickies.append(card);
  }
  out << (qint32)stickies.size();
  for (QGraphicsRectItem *card : stickies) {
    QString text;
    int fontPt = 14;
    for (QGraphicsItem *ch : card->childItems()) {
      if (auto *ti = qgraphicsitem_cast<QGraphicsTextItem *>(ch)) {
        text = ti->toPlainText();
        fontPt = ti->font().pointSize() > 0 ? ti->font().pointSize() : 14;
        break;
      }
    }
    const QRectF r = card->rect();
    out << card->pos() << r.width() << r.height() << card->brush().color()
        << fontPt << text;
  }

  QList<QGraphicsTextItem *> texts;
  for (auto *item : std::as_const(items)) {
    if (item->data(0).toString() != QLatin1String("text_item"))
      continue;
    if (auto *ti = qgraphicsitem_cast<QGraphicsTextItem *>(item))
      texts.append(ti);
  }
  out << (qint32)texts.size();
  for (QGraphicsTextItem *ti : texts) {
    const TextObject data = WordText::toObject(ti);
    out << data.pos << data.width << data.html << data.text << data.color
        << (qint32)data.fontPointSize << data.fontFamily << data.freeMove;
  }

  // Trailing, optional section (older readers stop before it): ImageTool
  // pixmaps, identified by data(0) == "image_item".
  QList<QGraphicsPixmapItem *> images;
  for (auto *item : std::as_const(items)) {
    if (item->data(0).toString() != QLatin1String("image_item"))
      continue;
    if (auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(item))
      images.append(pix);
  }
  out << (quint32)0xB10B1A6E << (qint32)images.size();
  for (QGraphicsPixmapItem *pix : images) {
    out << pix->scenePos() << (qreal)pix->scale() << (qreal)pix->rotation()
        << (qreal)pix->opacity() << pix->pixmap().toImage();
  }

  // Optional stroke style (older readers stop after the image marker).
  // Keeps dashed pens and pixel-eraser remnants across save/reload.
  QList<StrokeItem *> styled;
  for (auto *item : std::as_const(items)) {
    if (item->type() == QGraphicsItem::UserType + 1 && item != m_lassoItem &&
        item != m_cropResizer && item != m_transformOverlay) {
      styled.append(static_cast<StrokeItem *>(item));
    }
  }
  out << (quint32)0xB10B57EA << (qint32)styled.size();
  for (StrokeItem *strokeItem : std::as_const(styled)) {
    const bool filledOutline =
        strokeItem->pen().style() == Qt::NoPen &&
        strokeItem->brush().style() != Qt::NoBrush;
    out << (qint32)strokeItem->pen().style()
        << (qreal)strokeItem->pen().widthF() << strokeItem->brush().color()
        << filledOutline;
  }
  if (out.status() != QDataStream::Ok)
    return false;
  return file.commit();
}

bool CanvasView::loadFromFile() {
  if (m_filePath.isEmpty())
    return false;
  QFile file(m_filePath);
  if (!file.open(QIODevice::ReadOnly))
    return false;
  QDataStream in(&file);
  quint32 magic;
  in >> magic;

  if (magic == 0xB10B0001) {
    m_isInfinite = true;
  } else if (magic == 0xB10B0005) {
    qint32 style = 2;
    qint32 grid = 40;
    QColor paper;
    in >> m_isInfinite >> style >> grid >> paper;
    m_pageStyle = static_cast<PageStyle>(qBound(0, int(style), 3));
    if (grid > 0)
      m_gridSize = grid;
    if (paper.isValid())
      m_pageColor = paper;
  } else if (magic == 0xB10B0002 || magic == 0xB10B0003 || magic == 0xB10B0004) {
    in >> m_isInfinite;
  } else {
    return false; // Unknown Corrupt Format
  }

  setPageFormat(m_isInfinite);
  updateBackgroundTile();
  m_undoStack->clear();
  rememberActiveRuler(m_scene, nullptr);
  m_scene->clear();
  m_graphPlusBypassItem = nullptr;
  m_graphPlotBypassItem = nullptr;
  m_graphTabletPendingItem = nullptr;

  int count = 0;
  in >> count;
  if (in.status() != QDataStream::Ok || count < 0 || count > 100000)
    count = 0;
  bool wasBlocked = m_scene->blockSignals(true);
  QList<StrokeItem *> loadedStrokes;
  for (int i = 0; i < count; ++i) {
    QPointF pos;
    QColor color;
    int width;
    QPainterPath path;
    in >> pos >> color >> width >> path;
    if (in.status() != QDataStream::Ok)
      break;
    QPen pen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    QVector<StrokePoint> pts;
    if (magic >= 0xB10B0003) {
        qint32 ptCount = 0;
        in >> ptCount;
        if (in.status() != QDataStream::Ok || ptCount < 0 || ptCount > 1000000)
          break;
        pts.reserve(ptCount);
        for(int j = 0; j < ptCount; ++j) {
            QPointF ppos; qreal ppress;
            in >> ppos >> ppress;
            pts.append({ppos, ppress});
        }
    }

    StrokeItem *item = new StrokeItem(path, pen, pts, StrokeItem::Normal);
    m_scene->addItem(item);
    item->setPos(pos);
    loadedStrokes.append(item);
    if (color.alpha() < 255)
      item->setZValue(0.1);
    else
      item->setZValue(1.0);
  }

  // V4 sticky notes
  if (magic >= 0xB10B0004) {
    qint32 stickyCount = 0;
    in >> stickyCount;
    if (in.status() != QDataStream::Ok || stickyCount < 0 || stickyCount > 100000)
      stickyCount = 0;
    for (qint32 i = 0; i < stickyCount; ++i) {
      QPointF pos;
      qreal w = 168, h = 148;
      QColor fill(255, 236, 120);
      int fontPt = 14;
      QString text;
      in >> pos >> w >> h >> fill >> fontPt >> text;
      auto *card = new QGraphicsRectItem(0, 0, w, h);
      card->setPos(pos);
      card->setBrush(fill);
      card->setPen(QPen(QColor(210, 175, 55), 1.2));
      card->setFlags(QGraphicsItem::ItemIsSelectable |
                     QGraphicsItem::ItemIsMovable |
                     QGraphicsItem::ItemSendsGeometryChanges);
      card->setZValue(6);
      card->setData(0, QStringLiteral("sticky_note"));
      auto *ti = new QGraphicsTextItem(card);
      ti->setPos(10, 10);
      ti->setTextWidth(w - 20);
      QFont font = ti->font();
      font.setPointSize(qBound(8, fontPt, 72));
      ti->setFont(font);
      ti->setDefaultTextColor(QColor(40, 36, 20));
      ti->setPlainText(text);
      ti->setTextInteractionFlags(Qt::TextEditorInteraction);
      ti->setFlag(QGraphicsItem::ItemIsFocusable, true);
      m_scene->addItem(card);
    }
  }

  if (magic >= 0xB10B0005 && !in.atEnd()) {
    qint32 textCount = 0;
    in >> textCount;
    if (in.status() == QDataStream::Ok && textCount > 0 && textCount < 100000) {
      for (qint32 i = 0; i < textCount; ++i) {
        TextObject data;
        qint32 fontPt = 16;
        in >> data.pos >> data.width >> data.html >> data.text >> data.color >>
            fontPt >> data.fontFamily >> data.freeMove;
        data.fontPointSize = fontPt;
        if (in.status() != QDataStream::Ok)
          break;
        auto *word = WordText::make();
        WordText::loadContent(word, data, m_gridSize);
        m_scene->addItem(word);
        if (!word->property("wordSaveHook").toBool()) {
          word->setProperty("wordSaveHook", true);
          connect(word->document(), &QTextDocument::contentsChanged, this,
                  [this]() { emit contentModified(); });
        }
      }
    }
  }

  // Optional trailing image section (see saveToFile).
  if (magic >= 0xB10B0005 && in.status() == QDataStream::Ok && !in.atEnd()) {
    quint32 marker = 0;
    in >> marker;
    if (marker == 0xB10B1A6E) {
      qint32 imageCount = 0;
      in >> imageCount;
      if (in.status() == QDataStream::Ok && imageCount > 0 &&
          imageCount < 10000) {
        for (qint32 i = 0; i < imageCount; ++i) {
          QPointF pos;
          qreal scale = 1.0, rotation = 0.0, opacity = 1.0;
          QImage img;
          in >> pos >> scale >> rotation >> opacity >> img;
          if (in.status() != QDataStream::Ok || img.isNull())
            break;
          auto *pix = new QGraphicsPixmapItem(QPixmap::fromImage(img));
          pix->setPos(pos);
          pix->setScale(scale > 0.0 ? scale : 1.0);
          pix->setRotation(rotation);
          pix->setOpacity(qBound(0.1, opacity, 1.0));
          pix->setFlags(QGraphicsItem::ItemIsSelectable |
                        QGraphicsItem::ItemIsMovable);
          pix->setZValue(5);
          pix->setData(0, QStringLiteral("image_item"));
          m_scene->addItem(pix);
        }
      }
      if (in.status() == QDataStream::Ok && !in.atEnd()) {
        quint32 styleMarker = 0;
        in >> styleMarker;
        if (styleMarker == 0xB10B57EA)
          marker = styleMarker;
        else
          marker = 0;
      } else {
        marker = 0;
      }
    }
    if (marker == 0xB10B57EA) {
      qint32 styleCount = 0;
      in >> styleCount;
      if (in.status() == QDataStream::Ok && styleCount == loadedStrokes.size()) {
        for (int i = 0; i < styleCount; ++i) {
          qint32 penStyle = int(Qt::SolidLine);
          qreal widthF = 1.0;
          QColor brush;
          bool filledOutline = false;
          in >> penStyle >> widthF >> brush >> filledOutline;
          if (in.status() != QDataStream::Ok)
            break;
          StrokeItem *item = loadedStrokes.at(i);
          if (!item)
            continue;
          if (filledOutline) {
            item->setPen(Qt::NoPen);
            if (brush.isValid())
              item->setBrush(brush);
            item->setPoints({});
          } else {
            QPen pen = item->pen();
            const Qt::PenStyle ps = static_cast<Qt::PenStyle>(
                qBound(int(Qt::SolidLine), int(penStyle), int(Qt::CustomDashLine)));
            pen.setStyle(ps);
            if (widthF > 0.0)
              pen.setWidthF(widthF);
            item->setPen(pen);
          }
        }
      }
    }
  }

  m_scene->blockSignals(wasBlocked);
  if (m_isInfinite)
    updateSceneRect();
  return true;
}

bool CanvasView::importPdfIntoCanvas(const QString &pdfPath) {
#ifdef BLOP_HAS_PDF
  if (pdfPath.isEmpty() || !m_scene)
    return false;

  auto progress = BlopDialogs::presentProgress(
      window(), QStringLiteral("PDF importieren"),
      QStringLiteral("PDF wird geladen…"));

  const int targetW = static_cast<int>(pageWidthPx());
  const int targetH = static_cast<int>(pageHeightPx());

  QEventLoop loop;
  QVector<QImage> images;
  auto *watcher = new QFutureWatcher<QVector<QImage>>(this);
  QObject::connect(watcher, &QFutureWatcher<QVector<QImage>>::finished, &loop,
                   &QEventLoop::quit);
  watcher->setFuture(QtConcurrent::run([pdfPath, targetW, targetH]() {
    QVector<QImage> out;
    QPdfDocument doc;
    if (doc.load(pdfPath) != QPdfDocument::Error::None)
      return out;
    const int count = doc.pageCount();
    out.reserve(count);
    for (int i = 0; i < count; ++i) {
      QImage img = doc.render(i, QSize(targetW, targetH));
      if (!img.isNull() && img.format() != QImage::Format_RGB32)
        img = img.convertToFormat(QImage::Format_RGB32);
      out.append(img);
    }
    return out;
  }));
  loop.exec();
  images = watcher->result();
  watcher->deleteLater();
  if (images.isEmpty()) {
    progress.close();
    return false;
  }

  QRectF bounds = m_scene->itemsBoundingRect();
  qreal y = bounds.isNull() ? 0.0 : (bounds.bottom() + 30.0);
  bool importedAny = false;
  progress.setRange(0, images.size());
  for (int i = 0; i < images.size(); ++i) {
    progress.setValue(i);
    progress.setMessage(QStringLiteral("Seite %1 von %2…")
                            .arg(i + 1)
                            .arg(images.size()));
    if (images[i].isNull())
      continue;
    auto *pix = m_scene->addPixmap(QPixmap::fromImage(images[i]));
    pix->setPos(0.0, y);
    pix->setZValue(0.2);
    pix->setFlags(QGraphicsItem::ItemIsSelectable |
                  QGraphicsItem::ItemIsMovable);
    y += images[i].height() + 20.0;
    importedAny = true;
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
  }
  progress.setValue(images.size());
  progress.close();

  if (importedAny) {
    if (m_isInfinite)
      updateSceneRect();
    emit contentModified();
  }
  return importedAny;
#else
  Q_UNUSED(pdfPath);
  return false;
#endif
}

void CanvasView::toggleRuler(bool active) {
    if (active) {
        if (m_toolManager) {
            const QPointF spawn = mapToScene(viewport()->rect().center());
            RulerTool::ensureRulerExists(scene(), m_toolManager->config(), spawn);
        }
    } else {
        if (RulerItem* ruler = findActiveRuler(m_scene))
            ruler->setVisible(false);
    }
}

void CanvasView::setTool(ToolType tool) {
  m_currentTool = tool;

  // FIX: Wenn das Ruler-Tool über die UI ausgewählt wurde, sicherstellen, dass
  // es existiert
  if (tool == ToolType::Ruler) {
    if (m_toolManager) {
      const QPointF spawn = mapToScene(viewport()->rect().center());
      RulerTool::ensureRulerExists(m_scene, m_toolManager->config(), spawn);
    }
    // Keine Cursor-Änderung hier, RulerTool steuert das nicht direkt
  } else if (tool == ToolType::Select) {
    setCursor(Qt::ArrowCursor);
    setDragMode(QGraphicsView::RubberBandDrag);
  } else if (tool == ToolType::Text) {
    setCursor(Qt::IBeamCursor);
    setDragMode(QGraphicsView::NoDrag);
  } else if (tool == ToolType::Hand) {
    setCursor(Qt::OpenHandCursor);
    setDragMode(QGraphicsView::NoDrag);
  } else if (tool == ToolType::StickyNote) {
    setCursor(Qt::PointingHandCursor);
    setDragMode(QGraphicsView::NoDrag);
  } else {
    clearSelection();
    setDragMode(QGraphicsView::NoDrag);
    if (tool == ToolType::Pen || tool == ToolType::Pencil)
      setCursor(Qt::CrossCursor);
    else if (tool == ToolType::Highlighter)
      setCursor(Qt::CrossCursor);
    else if (tool == ToolType::Eraser)
      setCursor(Qt::ForbiddenCursor);
    else if (tool == ToolType::Lasso || tool == ToolType::Shape ||
             tool == ToolType::Image)
      setCursor(Qt::CrossCursor);
  }
}

void CanvasView::fitToWidth() {
  if (!m_scene)
    return;
  QRectF bounds = m_isInfinite ? m_scene->itemsBoundingRect() : m_a4Rect;
  if (bounds.isEmpty())
    bounds = QRectF(0, 0, 800, 600);
  bounds.adjust(-40, -40, 40, 40);
  const qreal viewW = qMax(1.0, static_cast<qreal>(viewport()->width()));
  const qreal scaleX = viewW / qMax(1.0, bounds.width());
  const qreal cur = transform().m11();
  if (cur > 1e-6)
    scale(scaleX / cur, scaleX / cur);
  centerOn(bounds.center());
}

void CanvasView::fitPage() {
  if (!m_scene)
    return;
  QRectF bounds = m_isInfinite ? m_scene->itemsBoundingRect() : m_a4Rect;
  if (bounds.isEmpty())
    bounds = QRectF(0, 0, 800, 1131);
  bounds.adjust(-50, -50, 50, 50);
  fitInView(bounds, Qt::KeepAspectRatio);
}

void CanvasView::setPenColor(const QColor &color) { m_penColor = color; }
void CanvasView::setPenWidth(int width) { m_penWidth = width; }

void CanvasView::undo() {
  m_undoStack->undo();
  emit contentModified();
}
void CanvasView::redo() {
  m_undoStack->redo();
  emit contentModified();
}
bool CanvasView::canUndo() const { return m_undoStack->canUndo(); }
bool CanvasView::canRedo() const { return m_undoStack->canRedo(); }

void CanvasView::deleteSelection() {
  const QList<QGraphicsItem *> selected = m_scene->selectedItems();
  if (selected.isEmpty())
    return;
  for (auto *item : std::as_const(selected))
    m_undoStack->push(new RemoveItemCommand(m_scene, item));
  m_selectionMenu->hide();
  emit contentModified();
}

void CanvasView::duplicateSelection() {
  const QList<QGraphicsItem *> selected = m_scene->selectedItems();
  if (selected.isEmpty())
    return;
  clearSelection();
  for (auto *item : std::as_const(selected)) {
    auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
    if (!pathItem)
      continue;
    QGraphicsPathItem *newItem =
        m_scene->addPath(pathItem->path(), pathItem->pen(), pathItem->brush());
    newItem->setPos(item->pos() + QPointF(20, 20));
    newItem->setFlags(QGraphicsItem::ItemIsSelectable |
                      QGraphicsItem::ItemIsMovable);
    newItem->setZValue(pathItem->zValue());
    newItem->setSelected(true);
    m_undoStack->push(new AddItemCommand(m_scene, newItem));
  }
  updateSelectionMenuPosition();
  emit contentModified();
}

void CanvasView::copySelection() {
  const QList<QGraphicsItem *> selected = m_scene->selectedItems();
  if (selected.isEmpty())
    return;
  QRectF selRect;
  for (auto *i : selected)
    selRect = selRect.united(i->sceneBoundingRect());
  if (!selRect.isEmpty()) {
    QImage img(selRect.size().toSize(), QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    QPainter p(&img);
    m_scene->render(&p, QRectF(0, 0, img.width(), img.height()), selRect);
    QGuiApplication::clipboard()->setImage(img);
  }
  m_selectionMenu->hide();
}

void CanvasView::cutSelection() {
  copySelection();
  deleteSelection();
}

void CanvasView::changeSelectionColor() {
  QColor c = Qt::black;
  for (auto *item : m_scene->selectedItems()) {
    if (auto *pi = dynamic_cast<QGraphicsPathItem *>(item)) {
      c = pi->pen().color();
      break;
    }
  }
  if (!showColorPickerOverlay(this, &c, QStringLiteral("Farbe ändern"))) {
    m_selectionMenu->hide();
    return;
  }
  for (auto *item : m_scene->selectedItems()) {
    if (auto *pi = dynamic_cast<QGraphicsPathItem *>(item)) {
      QPen p = pi->pen();
      p.setColor(c);
      pi->setPen(p);
    }
  }
  m_scene->update();
  m_selectionMenu->hide();
}

void CanvasView::screenshotSelection() {
  const QList<QGraphicsItem *> selected = m_scene->selectedItems();
  if (selected.isEmpty())
    return;
  QRectF selRect;
  for (auto *i : selected)
    selRect = selRect.united(i->sceneBoundingRect());
  if (!selRect.isEmpty()) {
    QImage img(selRect.size().toSize(), QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    QPainter p(&img);
    m_scene->render(&p, QRectF(0, 0, img.width(), img.height()), selRect);
#ifdef Q_OS_ANDROID
    const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QDir().mkpath(dir);
    const QString fileName =
        QStringLiteral("Blop_%1.png")
            .arg(QDateTime::currentDateTime().toString(
                QStringLiteral("yyyyMMdd_HHmmss")));
    const QString path = dir + QLatin1Char('/') + fileName;
    if (img.save(path))
      BlopDialogs::notify(this, QStringLiteral("Screenshot"),
                          QStringLiteral("Gespeichert: %1").arg(fileName));
    else
      BlopDialogs::notify(this, QStringLiteral("Screenshot"),
                          QStringLiteral("Speichern fehlgeschlagen."));
#else
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Screenshot speichern"),
        QStringLiteral("auswahl.png"), QStringLiteral("PNG-Bild (*.png)"));
    if (!path.isEmpty() && !img.save(path))
      BlopDialogs::notify(this, QStringLiteral("Screenshot"),
                          QStringLiteral("Speichern fehlgeschlagen."));
#endif
  }
  m_selectionMenu->hide();
}

// === CROP SYSTEM ===

void CanvasView::startCropSession() {
  m_selectionMenu->hide();
  m_interactionMode = InteractionMode::Crop;
  updateCropMenuPosition();
  m_cropMenu->show();
  setCropModeRect();
}

void CanvasView::setCropModeRect() {
  m_cropSubMode = 1;
  m_cropMenu->setMode(true);
  QRectF totalRect;
  for (auto *i : m_scene->selectedItems())
    totalRect = totalRect.united(i->sceneBoundingRect());
  if (m_cropResizer) {
    m_scene->removeItem(m_cropResizer);
    delete m_cropResizer;
  }
  m_cropResizer =
      new CropResizer(totalRect.isEmpty() ? QRectF(0, 0, 200, 200) : totalRect);
  m_cropResizer->setZValue(99999);
  m_scene->addItem(m_cropResizer);
  m_lassoItem = nullptr;
}

void CanvasView::setCropModeFreehand() {
  m_cropSubMode = 2;
  m_cropMenu->setMode(false);
  if (m_cropResizer) {
    m_scene->removeItem(m_cropResizer);
    delete m_cropResizer;
    m_cropResizer = nullptr;
  }
}

void CanvasView::applyCrop() {
  QPainterPath clipPath;
  if (m_cropSubMode == 1 && m_cropResizer) {
    clipPath.addRect(m_cropResizer->currentRect());
    m_scene->removeItem(m_cropResizer);
    delete m_cropResizer;
    m_cropResizer = nullptr;
  } else if (m_cropSubMode == 2 && m_lassoItem) {
    clipPath = m_lassoItem->path();
    m_scene->removeItem(m_lassoItem);
    delete m_lassoItem;
    m_lassoItem = nullptr;
  }
  if (clipPath.isEmpty()) {
    m_cropMenu->hide();
    m_interactionMode = InteractionMode::None;
    return;
  }
  for (auto *item : m_scene->selectedItems()) {
    if (auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item)) {
      QPainterPath localClip = item->mapFromScene(clipPath);
      localClip.setFillRule(Qt::WindingFill);
      pathItem->setPath(pathItem->path().intersected(localClip));
    }
  }
  m_cropMenu->hide();
  m_interactionMode = InteractionMode::None;
  emit contentModified();
}

void CanvasView::cancelCrop() {
  if (m_cropResizer) {
    m_scene->removeItem(m_cropResizer);
    delete m_cropResizer;
    m_cropResizer = nullptr;
  }
  if (m_lassoItem) {
    m_scene->removeItem(m_lassoItem);
    delete m_lassoItem;
    m_lassoItem = nullptr;
  }
  m_cropMenu->hide();
  m_interactionMode = InteractionMode::None;
}

// === TRANSFORM SYSTEM ===

void CanvasView::startTransformSession() {
  QList<QGraphicsItem *> items = m_scene->selectedItems();
  if (items.isEmpty())
    return;

  // Clean up previous session if still active
  if (m_transformOverlay) {
    m_scene->removeItem(m_transformOverlay);
    delete m_transformOverlay;
    m_transformOverlay = nullptr;
  }
  if (m_transformGroup) {
    m_scene->destroyItemGroup(m_transformGroup);
    m_transformGroup = nullptr;
  }
  m_interactionMode = InteractionMode::Transform;
  if (items.count() == 1) {
    QGraphicsItem *singleItem = items.first();
    m_transformGroup = nullptr;
    QPointF oldCenter = singleItem->sceneBoundingRect().center();
    singleItem->setTransformOriginPoint(singleItem->boundingRect().center());
    QPointF newCenter = singleItem->sceneBoundingRect().center();
    singleItem->moveBy(oldCenter.x() - newCenter.x(),
                       oldCenter.y() - newCenter.y());
    bakeTransform(singleItem);
    m_transformOverlay = new TransformOverlay(singleItem);
    connect(m_transformOverlay, &TransformOverlay::transformChanged, this, &CanvasView::updateSelectionMenuPosition);
    connect(m_transformOverlay, &TransformOverlay::interactionStarted, m_selectionMenu, &QWidget::hide);
    connect(m_transformOverlay, &TransformOverlay::interactionEnded, this, &CanvasView::updateSelectionMenuPosition);
  } else {
    m_transformGroup = m_scene->createItemGroup(items);
    QRectF grpRect = m_transformGroup->boundingRect();
    m_transformGroup->setTransformOriginPoint(grpRect.center());
    m_transformOverlay = new TransformOverlay(m_transformGroup);
    connect(m_transformOverlay, &TransformOverlay::transformChanged, this, &CanvasView::updateSelectionMenuPosition);
    connect(m_transformOverlay, &TransformOverlay::interactionStarted, m_selectionMenu, &QWidget::hide);
    connect(m_transformOverlay, &TransformOverlay::interactionEnded, this, &CanvasView::updateSelectionMenuPosition);
  }
  m_transformOverlay->setZValue(99999);
  m_scene->addItem(m_transformOverlay);
}

void CanvasView::applyTransform() {
  if (m_transformOverlay) {
    m_scene->removeItem(m_transformOverlay);
    delete m_transformOverlay;
    m_transformOverlay = nullptr;
  }
  if (m_transformGroup) {
    m_scene->destroyItemGroup(m_transformGroup);
    m_transformGroup = nullptr;
  }
  m_interactionMode = InteractionMode::None;
  emit contentModified();
}

void CanvasView::updateSelectionMenuPosition() {
  if (m_scene->selectedItems().isEmpty()) {
    m_selectionMenu->hide();
    return;
  }
  QRectF totalRect;
  for (auto *item : m_scene->selectedItems())
    totalRect = totalRect.united(item->sceneBoundingRect());
  QPoint viewPos = mapFromScene(totalRect.topLeft());
  int x = viewPos.x() +
          (mapFromScene(totalRect.bottomRight()).x() - viewPos.x()) / 2 -
          m_selectionMenu->width() / 2;
  int y = viewPos.y() - m_selectionMenu->height() - 55;
  x = qMax(0, qMin(x, width() - m_selectionMenu->width()));
  y = qMax(0, y);
  m_selectionMenu->move(x, y);
  m_selectionMenu->show();
  m_selectionMenu->raise();
}

void CanvasView::updateCropMenuPosition() {
  QRectF totalRect;
  for (auto *item : m_scene->selectedItems())
    totalRect = totalRect.united(item->sceneBoundingRect());
  if (totalRect.isEmpty())
    totalRect = mapToScene(viewport()->rect()).boundingRect();
  QPoint viewPos = mapFromScene(totalRect.topLeft());
  int x = viewPos.x() +
          (mapFromScene(totalRect.bottomRight()).x() - viewPos.x()) / 2 -
          m_cropMenu->width() / 2;
  int y = viewPos.y() - m_cropMenu->height() - 10;
  x = qMax(0, qMin(x, width() - m_cropMenu->width()));
  y = qMax(0, y);
  m_cropMenu->move(x, y);
}

void CanvasView::clearSelection() {
  if (m_interactionMode != InteractionMode::None)
    return;
  m_scene->clearSelection();
  if (m_lassoItem) {
    m_scene->removeItem(m_lassoItem);
    delete m_lassoItem;
    m_lassoItem = nullptr;
  }
  m_selectionMenu->hide();
}

void CanvasView::wheelEvent(QWheelEvent *event) {
  if (m_toolManager && m_toolManager->activeToolMode() == ToolMode::Ruler) {
      RulerItem* ruler = findActiveRuler(m_scene);
      if (ruler && ruler->isVisible()) {
          qreal delta = event->angleDelta().y();
          qreal step = (event->modifiers() & Qt::ShiftModifier) ? 1.0 : 15.0;
          if (delta > 0) ruler->setRotation(ruler->rotation() - step);
          else if (delta < 0) ruler->setRotation(ruler->rotation() + step);
          ruler->update();
          event->accept();
          return;
      }
  }

  if (event->modifiers() & Qt::ControlModifier) {
    double angle = event->angleDelta().y();
    double factor = std::pow(1.0015, angle);
    double currentScale = transform().m11();
    if ((currentScale < 0.1 && factor < 1) || (currentScale > 10 && factor > 1))
      return;
    scale(factor, factor);
    viewport()->update();
    event->accept();
  } else {
    if (!m_isInfinite) {
      QScrollBar *vb = verticalScrollBar();
      if (vb->value() >= vb->maximum() && event->angleDelta().y() < 0) {
        m_pullDistance += std::abs(event->angleDelta().y()) * 0.5;
        viewport()->update();
        if (m_pullDistance > 250.0f) {
          addNewPage();
          m_pullDistance = 0;
        }
        event->accept();
        return;
      } else {
        if (m_pullDistance > 0) {
          m_pullDistance = 0;
          viewport()->update();
        }
      }
    }
    QGraphicsView::wheelEvent(event);
  }
}

void CanvasView::resizeEvent(QResizeEvent *event) {
  QGraphicsView::resizeEvent(event);
#ifdef Q_OS_ANDROID
  if (m_isInfinite) {
    updateSceneRect();
  } else if (viewport() && viewport()->width() > 0 && viewport()->height() > 0) {
    const QRectF vis = mapToScene(viewport()->rect()).boundingRect();
    if (!vis.isEmpty()) {
      QRectF sr = m_scene->sceneRect();
      m_scene->setSceneRect(sr.united(vis.adjusted(-100, -100, 100, 100)));
    }
  }
#else
  updateSceneRect();
#endif
}

void CanvasView::showEvent(QShowEvent *event) {
  QGraphicsView::showEvent(event);
#ifdef Q_OS_ANDROID
  if (m_isInfinite) {
    updateSceneRect();
  } else if (viewport() && viewport()->width() > 0 && viewport()->height() > 0) {
    const QRectF vis = mapToScene(viewport()->rect()).boundingRect();
    if (!vis.isEmpty()) {
      QRectF sr = m_scene->sceneRect();
      m_scene->setSceneRect(sr.united(vis.adjusted(-100, -100, 100, 100)));
    }
  }
#endif
}

// === WICHTIG: EVENT DELEGATION AN TOOL MANAGER ===

void CanvasView::tabletEvent(QTabletEvent *event) {
    const QPointF scenePos = mapToScene(event->position().toPoint());

    const bool lassoTool =
        m_toolManager && m_toolManager->activeTool() &&
        m_toolManager->activeTool()->mode() == ToolMode::Lasso;
    if (m_scene && m_interactionMode == InteractionMode::None && !lassoTool) {
        if (event->type() == QEvent::TabletRelease && m_graphTabletPendingItem) {
            GraphCanvasItem *const gi = m_graphTabletPendingItem.data();
            const QPointF pressScene = m_graphTabletPressScene;
            const qint64 pressMs = m_graphTabletPressMs;
            m_graphTabletPendingItem = nullptr;
            if (gi && QLineF(scenePos, pressScene).length() < 22.0) {
                const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
                const qint64 elapsedMs = nowMs - pressMs;
                const qint64 clampedMs = qBound(qint64{0}, elapsedMs, qint64{600000});
                gi->deliverTapFromScene(pressScene, static_cast<int>(clampedMs));
            }
            event->accept();
            return;
        }
        if (event->type() == QEvent::TabletMove && m_graphTabletPendingItem) {
            if (QLineF(scenePos, m_graphTabletPressScene).length() > 24.0)
                m_graphTabletPendingItem = nullptr;
            event->accept();
            return;
        }
        if (event->type() == QEvent::TabletPress &&
            canvasScenePosOnPage(m_isInfinite, m_a4Rect.height(), scenePos)) {
            if (GraphCanvasItem *hitGraph = graphCanvasHittingPlus(m_scene, scenePos)) {
                hitGraph->requestPlusTap();
                event->accept();
                return;
            }
            if (GraphCanvasItem *hitGraph = graphCanvasHittingChrome(m_scene, scenePos)) {
                m_graphTabletPendingItem = hitGraph;
                m_graphTabletPressScene = scenePos;
                m_graphTabletPressMs = QDateTime::currentMSecsSinceEpoch();
                event->accept();
                return;
            }
        }
    }

    if (m_toolManager && m_toolManager->activeTool() &&
        m_interactionMode == InteractionMode::None) {
        if (ToolEngine::tablet(m_scene, event, scenePos)) {
            if (event->type() == QEvent::TabletPress) {
                m_isDrawing = true;
            } else if (event->type() == QEvent::TabletRelease) {
                m_isDrawing = false;
                if (auto *item = m_toolManager->activeTool()->lastCompletedItem()) {
                    m_undoStack->push(new AddItemCommand(m_scene, item));
                    if (auto *gi = qgraphicsitem_cast<GraphCanvasItem *>(item)) {
                        GraphAxisSettingsDialog dlg(gi, window());
                        BlopModal::execBlocking(window(), &dlg);
                    }
                    m_toolManager->activeTool()->clearLastCompletedItem();
                }
                emit contentModified();
                if (m_toolManager->activeTool()->mode() == ToolMode::Lasso) {
                    finishLasso();
                }
            }
            event->accept();
            return;
        }
    }
    QGraphicsView::tabletEvent(event);
}


void CanvasView::mousePressEvent(QMouseEvent *event) {
  const QInputDevice *dev = event->device();

  // Hand tool: pan the infinite canvas (mirrors MultiPageNoteView).
  if (event->button() == Qt::LeftButton && m_toolManager &&
      m_toolManager->activeToolMode() == ToolMode::Hand) {
    m_isPanning = true;
    m_lastPanPos = event->pos();
    setCursor(Qt::ClosedHandCursor);
    event->accept();
    return;
  }

  if (event->button() == Qt::LeftButton && m_interactionMode == InteractionMode::None &&
      m_scene) {
    const QPointF scenePos = mapToScene(event->pos());
    if (canvasScenePosOnPage(m_isInfinite, m_a4Rect.height(), scenePos)) {
      if (GraphCanvasItem *hitGraph = graphCanvasHittingPlus(m_scene, scenePos)) {
        m_graphPlusBypassItem = hitGraph;
        if (m_selectionMenu->isVisible() && !itemAt(event->pos()))
          m_selectionMenu->hide();
        QGraphicsView::mousePressEvent(event);
        return;
      }
      if (GraphCanvasItem *hitGraph = graphCanvasHittingChrome(m_scene, scenePos)) {
        m_graphPlotBypassItem = hitGraph;
        if (m_selectionMenu->isVisible() && !itemAt(event->pos()))
          m_selectionMenu->hide();
        QGraphicsView::mousePressEvent(event);
        return;
      }
    }
  }

  // Ignore fallback mouse events generated by the OS for Stylus EXCEPT when using tools like Lasso that rely on mouse events,
  // or when we are interacting with Transform overlays.
  if (dev && dev->type() == QInputDevice::DeviceType::Stylus) {
      if (m_interactionMode == InteractionMode::None && 
          m_toolManager && m_toolManager->activeTool() &&
          m_toolManager->activeTool()->mode() != ToolMode::Lasso) {
          event->accept();
          return;
      }
  }

  bool isTouch = (dev && dev->type() == QInputDevice::DeviceType::TouchScreen);
  if (!isTouch && event->source() == Qt::MouseEventSynthesizedBySystem)
    isTouch = true;

  // 1. Prüfen ob wir im Transform-Modus sind (höchste Prio)
  bool hitHandle = false;
  if (m_interactionMode == InteractionMode::Transform && m_transformOverlay) {
    TransformOverlay::Handle h =
        m_transformOverlay->handleAt(mapToScene(event->pos()));
    if (h != TransformOverlay::None)
      hitHandle = true;
  }

  // Panning: only apply when touch events are used AND pen-only mode is enabled
  // Regular mouse (left button) should ALWAYS reach tool delegation, not pan.
  bool isRegularMouse = (dev == nullptr || dev->type() == QInputDevice::DeviceType::Mouse);
  if (m_penOnlyMode && isTouch && !hitHandle && !isRegularMouse) {
    m_isPanning = true;
    m_lastPanPos = event->pos();
    setCursor(Qt::ClosedHandCursor);
    event->accept();
    return;
  }
  if (event->button() == Qt::MiddleButton) {
    m_isPanning = true;
    m_lastPanPos = event->pos();
    setCursor(Qt::ClosedHandCursor);
    event->accept();
    return;
  }

  // 2. Crop Modus
  if (m_interactionMode == InteractionMode::Crop) {
    if (m_cropSubMode == 2) { // Freehand
      m_isDrawing = true;
      m_currentPath = QPainterPath();
      m_currentPath.moveTo(mapToScene(event->pos()));
      if (!m_lassoItem) {
        m_lassoItem = new QGraphicsPathItem();
        m_lassoItem->setPen(QPen(Qt::red, 2, Qt::DashLine));
        m_lassoItem->setZValue(99999);
        m_scene->addItem(m_lassoItem);
      }
    }
    QGraphicsView::mousePressEvent(event);
    return;
  }

  if (m_interactionMode == InteractionMode::Transform) {
    if (m_transformOverlay && !m_transformOverlay->isHandleAt(mapToScene(event->pos())))
      applyTransform();
    else {
      QGraphicsView::mousePressEvent(event);
      return;
    }
  }

  // 3. TOOL MANAGER DELEGATION
  // Wir nutzen m_toolManager, NICHT instance(), um sicherzugehen
  if (m_toolManager && m_toolManager->activeTool() &&
      event->button() == Qt::LeftButton) {
    const QPointF scenePos = mapToScene(event->pos());

    // NOTE: removed the previous full-scene snapshot used for the
    // "items added during this stroke" diff. Every concrete tool now
    // exposes lastCompletedItem() for that purpose (see release path
    // below), which is O(1) instead of an O(N) scene walk + N hash
    // lookups on every stroke press.
    if (m_toolManager->activeTool()->mode() == ToolMode::Text && m_scene) {
      m_scene->setProperty("wordGrid", m_gridSize);
      m_scene->setProperty("wordPageWidth",
                           m_isInfinite ? 0.0 : double(pageWidthPx()));
      m_scene->setProperty("wordPageHeight",
                           m_isInfinite ? 0.0 : double(pageHeightPx()));
    }
    ToolEngine::Pointer ptr;
    ptr.scenePos = scenePos;
    ptr.button = event->button();
    ptr.buttons = event->buttons();
    ptr.modifiers = event->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (ToolEngine::begin(m_scene, ptr)) {
      m_isDrawing = true;
      if (m_toolManager->activeTool()->mode() == ToolMode::Text) {
        if (auto *ti = qgraphicsitem_cast<QGraphicsTextItem *>(
                m_toolManager->activeTool()->lastCompletedItem())) {
          if (!ti->property("wordSaveHook").toBool()) {
            ti->setProperty("wordSaveHook", true);
            connect(ti->document(), &QTextDocument::contentsChanged, this,
                    [this]() { emit contentModified(); });
          }
        }
      }
      event->accept();
      return;
    }
  }

  // 4. Standard Selektion Logic (wenn kein Tool aktiv war)
  if (event->button() == Qt::LeftButton) {
    QPointF scenePos = mapToScene(event->pos());
    if (m_selectionMenu->isVisible() && !itemAt(event->pos()))
      m_selectionMenu->hide();
    bool onPage = false;
    if (!m_isInfinite) {
      qreal currentY = 0;
      while (currentY < m_a4Rect.height()) {
        QRectF pageRect(0, currentY, pageWidthPx(), pageHeightPx());
        if (pageRect.contains(scenePos)) {
          onPage = true;
          break;
        }
        currentY += pageHeightPx() + pageGapPx();
      }
      if (!onPage)
        return;
    }
  }
  QGraphicsView::mousePressEvent(event);
}

void CanvasView::mouseDoubleClickEvent(QMouseEvent *event) {
  if (m_toolManager && m_toolManager->activeToolMode() == ToolMode::Text &&
      event->button() == Qt::LeftButton) {
    QGraphicsItem *clicked = itemAt(event->pos());
    while (clicked &&
           clicked->data(0).toString() != QLatin1String("text_item"))
      clicked = clicked->parentItem();
    if (auto *ti = qgraphicsitem_cast<QGraphicsTextItem *>(clicked)) {
      ti->setTextInteractionFlags(Qt::TextEditorInteraction);
      ti->setFocus(Qt::MouseFocusReason);
      if (!ti->property("wordSaveHook").toBool()) {
        ti->setProperty("wordSaveHook", true);
        connect(ti->document(), &QTextDocument::contentsChanged, this,
                [this]() { emit contentModified(); });
      }
      event->accept();
      return;
    }
  }
  QGraphicsView::mouseDoubleClickEvent(event);
}

void CanvasView::mouseMoveEvent(QMouseEvent *event) {
  if ((m_graphPlusBypassItem || m_graphPlotBypassItem) && m_interactionMode == InteractionMode::None &&
      (event->buttons() & Qt::LeftButton)) {
    QGraphicsView::mouseMoveEvent(event);
    return;
  }

  const QInputDevice *dev = event->device();
  if (dev && dev->type() == QInputDevice::DeviceType::Stylus) {
      event->accept();
      return;
  }

  if (m_isPanning) {
    QPoint delta = event->pos() - m_lastPanPos;
    m_lastPanPos = event->pos();
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    event->accept();
    return;
  }

  if (m_interactionMode == InteractionMode::Crop && m_cropSubMode == 2 &&
      m_isDrawing && m_lassoItem) {
    m_currentPath.lineTo(mapToScene(event->pos()));
    m_lassoItem->setPath(m_currentPath);
    return;
  }

  // ToolEngine
  if (m_toolManager && m_toolManager->activeTool() &&
      m_interactionMode == InteractionMode::None) {
    ToolEngine::Pointer ptr;
    ptr.scenePos = mapToScene(event->pos());
    ptr.button = event->button();
    ptr.buttons = event->buttons();
    ptr.modifiers = event->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (ToolEngine::move(m_scene, ptr)) {
      event->accept();
      return;
    }
  }
  QGraphicsView::mouseMoveEvent(event);
}

void CanvasView::mouseReleaseEvent(QMouseEvent *event) {
  if (m_graphPlusBypassItem && m_interactionMode == InteractionMode::None &&
      event->button() == Qt::LeftButton) {
    QGraphicsView::mouseReleaseEvent(event);
    m_graphPlusBypassItem = nullptr;
    return;
  }
  if (m_graphPlotBypassItem && m_interactionMode == InteractionMode::None &&
      event->button() == Qt::LeftButton) {
    QGraphicsView::mouseReleaseEvent(event);
    m_graphPlotBypassItem = nullptr;
    return;
  }

  const QInputDevice *dev = event->device();
  if (dev && dev->type() == QInputDevice::DeviceType::Stylus) {
      event->accept();
      return;
  }

  bool isTouch = (dev && dev->type() == QInputDevice::DeviceType::TouchScreen);
  if (!isTouch && event->source() == Qt::MouseEventSynthesizedBySystem)
    isTouch = true;

  if (m_penOnlyMode && isTouch) {
    m_isPanning = false;
    if (m_pullDistance > 0) {
      m_pullDistance = 0;
      viewport()->update();
    }
    setTool(m_currentTool);
    if (m_toolManager && m_toolManager->activeToolMode() == ToolMode::Hand)
      setCursor(Qt::OpenHandCursor);
    event->accept();
    return;
  }
  if (event->button() == Qt::MiddleButton) {
    m_isPanning = false;
    if (m_pullDistance > 0) {
      m_pullDistance = 0;
      viewport()->update();
    }
    setTool(m_currentTool);
    if (m_toolManager && m_toolManager->activeToolMode() == ToolMode::Hand)
      setCursor(Qt::OpenHandCursor);
    event->accept();
    return;
  }

  if (m_interactionMode == InteractionMode::Crop && m_cropSubMode == 2 &&
      m_isDrawing) {
    m_isDrawing = false;
    m_currentPath.closeSubpath();
    if (m_lassoItem)
      m_lassoItem->setPath(m_currentPath);
    return;
  }

  // ToolEngine
  if (m_toolManager && m_toolManager->activeTool() &&
      m_interactionMode == InteractionMode::None) {
    ToolEngine::Pointer ptr;
    ptr.scenePos = mapToScene(event->pos());
    ptr.button = event->button();
    ptr.buttons = event->buttons();
    ptr.modifiers = event->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (ToolEngine::end(m_scene, ptr)) {
      m_isDrawing = false;
      if (auto *item = m_toolManager->activeTool()->lastCompletedItem()) {
        m_undoStack->push(new AddItemCommand(m_scene, item));
        if (auto *gi = qgraphicsitem_cast<GraphCanvasItem *>(item)) {
          GraphAxisSettingsDialog dlg(gi, window());
          BlopModal::execBlocking(window(), &dlg);
        }
        m_toolManager->activeTool()->clearLastCompletedItem();
      }
      emit contentModified();
      if (m_toolManager->activeTool()->mode() == ToolMode::Lasso) {
        finishLasso();
      }
      event->accept();
      return;
    }
  }
  QGraphicsView::mouseReleaseEvent(event);
}

bool CanvasView::event(QEvent *event) {
  if (event->type() == QEvent::Gesture) {
    gestureEvent(static_cast<QGestureEvent *>(event));
    return true;
  }
  return QGraphicsView::event(event);
}

void CanvasView::gestureEvent(QGestureEvent *event) {
  if (QGesture *pinch = event->gesture(Qt::PinchGesture))
    pinchTriggered(static_cast<QPinchGesture *>(pinch));
}

void CanvasView::pinchTriggered(QPinchGesture *gesture) {
  QPointF scenePos = mapToScene(gesture->centerPoint().toPoint());
  QGraphicsItem *hoveredItem = scene()->itemAt(scenePos, transform());
  while (hoveredItem && hoveredItem->type() != QGraphicsItem::UserType + 100) {
    hoveredItem = hoveredItem->parentItem();
  }

  if (hoveredItem && hoveredItem->type() == QGraphicsItem::UserType + 100) {
    qreal rotationDelta = gesture->rotationAngle() - gesture->lastRotationAngle();
    hoveredItem->setRotation(hoveredItem->rotation() + rotationDelta);

    QPointF diff = mapToScene(gesture->centerPoint().toPoint()) -
                   mapToScene(gesture->lastCenterPoint().toPoint());
    hoveredItem->moveBy(diff.x(), diff.y());
    return;
  }

  if (m_interactionMode == InteractionMode::Transform && m_transformOverlay) {
    if (gesture->state() == Qt::GestureStarted) {
      bakeTransform(m_transformOverlay->target());
      m_transformOverlay->sync();
    }
    QGraphicsItem *item = m_transformOverlay->target();
    qreal scaleFactor = gesture->scaleFactor();
    qreal rotationAngle =
        gesture->rotationAngle() - gesture->lastRotationAngle();
    QPointF diff = mapToScene(gesture->centerPoint().toPoint()) -
                   mapToScene(gesture->lastCenterPoint().toPoint());
    item->moveBy(diff.x(), diff.y());
    QPointF scenePivot = mapToScene(gesture->centerPoint().toPoint());
    QPointF localPivot = item->transform().inverted().map(scenePivot);
    QTransform delta;
    delta.translate(localPivot.x(), localPivot.y());
    delta.rotate(-rotationAngle);
    delta.scale(scaleFactor, scaleFactor);
    delta.translate(-localPivot.x(), -localPivot.y());
    item->setTransform(delta * item->transform());
    m_transformOverlay->sync();
    return;
  }
  if (m_isDrawing) {
    m_isDrawing = false;
  }
  if (m_isPanning)
    m_isPanning = false;
  QPinchGesture::ChangeFlags changeFlags = gesture->changeFlags();
  if (changeFlags & QPinchGesture::ScaleFactorChanged) {
    qreal factor = gesture->scaleFactor();
    double currentScale = transform().m11();
    if (!((currentScale < 0.1 && factor < 1) ||
          (currentScale > 10 && factor > 1)))
      scale(factor, factor);
  }
  if (gesture->state() == Qt::GestureUpdated) {
    QPoint delta =
        gesture->centerPoint().toPoint() - gesture->lastCenterPoint().toPoint();
    if (!delta.isNull()) {
      horizontalScrollBar()->setValue(horizontalScrollBar()->value() -
                                      delta.x());
      verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    }
  }
}

void CanvasView::finishLasso() {
  if (!m_scene->selectedItems().isEmpty()) {
    startTransformSession();
    updateSelectionMenuPosition();
  } else {
    m_selectionMenu->hide();
  }
}

void CanvasView::applyEraser(const QPointF &pos) {
  QRectF eraserRect(pos.x() - 10, pos.y() - 10, 20, 20);
  const QList<QGraphicsItem *> items = m_scene->items(eraserRect);
  bool erased = false;
  for (auto *item : std::as_const(items)) {
    if (item->type() == QGraphicsPathItem::Type) {
      m_scene->removeItem(item);
      m_undoStack->push(new RemoveItemCommand(m_scene, item));
      erased = true;
    }
  }
  if (erased)
    emit contentModified();
}

bool CanvasView::exportToPDF(const QString &path) {
    if (path.isEmpty() || !m_scene)
      return false;

    auto progress = BlopDialogs::presentProgress(
        window(), QStringLiteral("PDF exportieren"),
        QStringLiteral("Szene wird gerendert…"));

    QPdfWriter pdfWriter(path);
    pdfWriter.setPageSize(QPageSize(QPageSize::A4));
    pdfWriter.setResolution(150);
    pdfWriter.setCreator(QStringLiteral("Blop Notes"));

    QPainter painter(&pdfWriter);
    if (!painter.isActive()) {
      progress.close();
      return false;
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QRectF bounds;
    if (m_isInfinite) {
        bounds = m_scene->itemsBoundingRect();
        if (bounds.isEmpty())
          bounds = QRectF(0, 0, 800, 1130);
        else
          bounds.adjust(-50, -50, 50, 50);
    } else {
        bounds = m_scene->sceneRect();
    }

    // Map scene source rect into the PDF paint area — do NOT also apply a
    // manual scale/translate (that double-transform produced blank pages).
    const QRectF target =
        pdfWriter.pageLayout().paintRectPixels(pdfWriter.resolution());
    painter.fillRect(target, m_pageColor.isValid() ? m_pageColor : Qt::white);
    m_scene->render(&painter, target, bounds);

    painter.end();
    progress.close();
    return true;
}

bool CanvasView::exportToImage(const QString &path) {
    if (path.isEmpty()) return false;
    
    QRectF bounds;
    if (m_isInfinite) {
        bounds = m_scene->itemsBoundingRect();
        if (bounds.isEmpty()) bounds = QRectF(0, 0, 1920, 1080);
        else bounds.adjust(-50, -50, 50, 50);
    } else {
        bounds = m_scene->sceneRect();
    }
    
    QImage image(bounds.size().toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(m_pageColor);
    
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Translate painter to match image zero coordinate logic
    painter.translate(-bounds.topLeft());
    
    // Render the grid background
    drawBackground(&painter, bounds);
    
    // Render strokes
    m_scene->render(&painter, bounds, bounds);
    
    return image.save(path);
}

#include "canvasview.moc"
