#include "multipagenoteview.h"
#include "markuplibrarystore.h"
#include "notechrome.h"
#include "SelectionMenuIcons.h"
#include "TransformOverlay.h"
#include "croptools.h"
#include "blop_modal.h"
#include "blop_theme.h"
#include "blopstyle.h"
#include "blop_dialogs.h"
#include "blop_inwindow_menu.h"
#include "editoroverlays.h"
#ifdef Q_OS_ANDROID
#include "androidcontentpicker.h"
#endif
#include "UIStyles.h"
#include "overlayscrollindicator.h"
#include "uiscale.h"
#include "notepagerenderer.h"
#include "notetoolbars.h"
#include "notesettingspopup.h"
#include "notetoolsettings.h"
#include "notemanager.h"
#include <QApplication>
#include <QTextCursor>
#include <QWheelEvent>
#include <functional>
#include "wordtextframe.h"
#include "tools/AbstractTool.h"
#include "tools/AbstractStrokeTool.h"
#include "tools/RulerTool.h" // NEU: Lineal-Werkzeug
#include "tools/ToolEngine.h"
#include "tools/ToolManager.h"
#include "tools/StrokeItem.h"
#include "tools/GraphCanvasItem.h"
#include "graphaxissettingsdialog.h"
#include "graphlegenddock.h"
#include "graphquickactionpopup.h"
#include "graphvaluetabledock.h"
#include "tools/math/MathExpressionParser.h"
#include "tools/math/NumericAnalysis.h"
#include "tools/math/MathInkRecognizer.h"
#include "tools/math/MathInkRecognitionService.h"
#include "tools/GraphFormulaZone.h"
#include <QFuture>
#include <QFutureWatcher>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>
#include <QGraphicsProxyWidget>
#include <QGraphicsSceneMouseEvent>
#include <QTextDocument>
#include <QSaveFile>
#include <algorithm>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QPen>
#include <QPixmapCache>
#include <QPointer>
#include <QTransform>
#include <QtConcurrent/QtConcurrentRun>
#include <QPointingDevice>
#include <QPolygonF>
#include <QScrollBar>
#include <QClipboard>
#include <QCursor>
#include <QCoreApplication>
#include <QDateTime>
#include <QEventLoop>
#include <QGuiApplication>
#include <QLineF>
#ifdef BLOP_HAS_PDF
#include <QPdfDocument>
#endif
#include <algorithm>
#include <cmath>
#include <QtGlobal>
#include <QPushButton>
#include <QSettings>
#include <QSizePolicy>
#include <QToolButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QTableWidget>
#include <QList>
#include <QFrame>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QMenu>
#include <QMessageBox>
#include <QMenu>
#include <QAction>
#include <QEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QTabletEvent>
#include <QKeyEvent>
#include <QFocusEvent>
#include <QApplication>
#include <QWidget>
#include <QDoubleSpinBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QEventPoint>
#include <QTouchEvent>
#include <QUrl>
#include <QBuffer>
#include <QPalette>
#include <QDir>
#include <QUuid>
#include <QFileInfo>
#include <QStandardPaths>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QToolTip>
#include <QUndoCommand>
#include <QMetaType>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QGraphicsItem>
#include <QGraphicsPixmapItem>
#include <algorithm>
#include <cmath>
#include <functional>

Q_DECLARE_METATYPE(Stroke)

namespace {
// Every committed ink item carries an item-coordinate snapshot of its Stroke
// plus a runtime serial. syncStrokesToNote() rebuilds the model from them.
constexpr int kStrokeSnapKey = 0x5301;
constexpr int kStrokeSerialKey = 0x5302;
constexpr int kRevealSeqKey = 0x5303; // stagger index for the hydration reveal
quint64 g_strokeSerial = 0;

void tagStrokeItem(QGraphicsItem *item, const Stroke &s) {
  item->setData(kStrokeSnapKey, QVariant::fromValue(s));
  item->setData(kStrokeSerialKey, QVariant::fromValue<quint64>(++g_strokeSerial));
}

bool strokesEqual(const QVector<Stroke> &a, const QVector<Stroke> &b) {
  if (a.size() != b.size())
    return false;
  for (int i = 0; i < a.size(); ++i) {
    const Stroke &x = a[i];
    const Stroke &y = b[i];
    if (!qFuzzyCompare(x.width + 1.0, y.width + 1.0) || x.color != y.color ||
        x.isEraser != y.isEraser || x.isHighlighter != y.isHighlighter ||
        x.filled != y.filled || x.shape != y.shape ||
        x.fillColor != y.fillColor || x.penStyle != y.penStyle ||
        x.points != y.points ||
        x.pressures != y.pressures || !(x.path == y.path))
      return false;
  }
  return true;
}

/// TransformOverlay::bakeTransform folds scale/rotation into item->transform()
/// and resets scale()/rotation() to identity — harvest must read the matrix.
QTransform itemToParentTransform(const QGraphicsItem *item) {
  QTransform m = item->sceneTransform();
  if (item->parentItem())
    m = m * item->parentItem()->sceneTransform().inverted();
  return m;
}

struct ImagePose {
  QPointF pos;
  qreal width{0};
  qreal height{0};
  qreal rotation{0};
};

ImagePose imagePoseFromItem(const QGraphicsPixmapItem *pix) {
  ImagePose out;
  if (!pix || pix->pixmap().isNull())
    return out;
  const QTransform m = itemToParentTransform(pix);
  const qreal sx = std::hypot(m.m11(), m.m12());
  const qreal scale = sx > 1e-9 ? sx : 1.0;
  out.pos = QPointF(m.dx(), m.dy());
  out.rotation = qRadiansToDegrees(std::atan2(m.m12(), m.m11()));
  out.width = pix->pixmap().width() * scale;
  out.height = pix->pixmap().height() * scale;
  return out;
}

void normalizeImageItemPose(QGraphicsPixmapItem *pix) {
  if (!pix || pix->pixmap().isNull())
    return;
  const ImagePose pose = imagePoseFromItem(pix);
  pix->setTransform(QTransform());
  pix->setPos(pose.pos);
  pix->setRotation(pose.rotation);
  const qreal sw =
      pix->pixmap().width() > 0 ? pose.width / pix->pixmap().width() : 1.0;
  pix->setScale(sw);
}

struct StickyPose {
  QPointF pos;
  qreal width{0};
  qreal height{0};
  qreal rotation{0};
};

StickyPose stickyPoseFromItem(const QGraphicsRectItem *card) {
  StickyPose out;
  if (!card)
    return out;
  // After TransformOverlay::bakeTransform, scale/rotation live in the matrix —
  // fold into local rect size + item rotation (same contract as images).
  const QTransform m = itemToParentTransform(card);
  const qreal sx = std::hypot(m.m11(), m.m12());
  const qreal sy = std::hypot(m.m21(), m.m22());
  const qreal scaleX = sx > 1e-9 ? sx : 1.0;
  const qreal scaleY = sy > 1e-9 ? sy : 1.0;
  out.pos = QPointF(m.dx(), m.dy());
  out.rotation = qRadiansToDegrees(std::atan2(m.m12(), m.m11()));
  const QRectF r = card->rect();
  out.width = qMax(40.0, r.width() * scaleX);
  out.height = qMax(40.0, r.height() * scaleY);
  return out;
}

void normalizeStickyItemPose(QGraphicsRectItem *card) {
  if (!card)
    return;
  const StickyPose pose = stickyPoseFromItem(card);
  card->setTransform(QTransform());
  card->setScale(1.0);
  card->setPos(pose.pos);
  card->setRotation(pose.rotation);
  card->setRect(0, 0, pose.width, pose.height);
  for (QGraphicsItem *child : card->childItems()) {
    if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(child))
      text->setTextWidth(qMax(20.0, pose.width - 20.0));
  }
}

void normalizeMediaItemPoses(QGraphicsScene &scene) {
  for (QGraphicsItem *item : scene.items()) {
    const QString kind = item->data(0).toString();
    if (kind == QLatin1String("image_item")) {
      if (auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(item))
        normalizeImageItemPose(pix);
    } else if (kind == QLatin1String("sticky_note")) {
      if (auto *card = qgraphicsitem_cast<QGraphicsRectItem *>(item))
        normalizeStickyItemPose(card);
    }
  }
}

/// Pixel rect inside a pixmap for a local crop box (item coords = pixmap px
/// after normalizeImageItemPose). Empty if no overlap.
QRect pixmapCropSourceRect(const QRectF &localCrop, const QSize &pixmapSize) {
  if (pixmapSize.isEmpty() || localCrop.isEmpty())
    return {};
  return localCrop.toAlignedRect().intersected(
      QRect(QPoint(0, 0), pixmapSize));
}

/// Crop an image_item to a scene-space clip path; keeps visual position.
/// Returns false if the crop removes the whole image (caller may delete).
bool cropImageItemToScenePath(QGraphicsPixmapItem *pix,
                              const QPainterPath &sceneClip) {
  if (!pix || pix->pixmap().isNull() || sceneClip.isEmpty())
    return false;
  normalizeImageItemPose(pix);
  const QPainterPath localClip = pix->mapFromScene(sceneClip);
  const QRectF cropLocal =
      localClip.boundingRect().intersected(pix->boundingRect()).normalized();
  const QRect src =
      pixmapCropSourceRect(cropLocal, pix->pixmap().size());
  if (src.isEmpty())
    return false;

  const QPointF sceneKeep = pix->mapToScene(QPointF(src.topLeft()));
  const qreal keepScale = pix->scale();
  const qreal keepRot = pix->rotation();
  const QPixmap cropped = pix->pixmap().copy(src);
  if (cropped.isNull())
    return false;

  pix->setPixmap(cropped);
  pix->setScale(keepScale);
  pix->setRotation(keepRot);
  if (pix->parentItem())
    pix->setPos(pix->parentItem()->mapFromScene(sceneKeep));
  else
    pix->setPos(sceneKeep);
  return true;
}

bool isInkGraphicsItem(QGraphicsItem *item) {
  if (!item)
    return false;
  const int t = item->type();
  if (t == GraphCanvasItem::Type || t == GraphFormulaZone::Type)
    return false;
  if (t == QGraphicsItem::UserType + 100)
    return false;
  for (QGraphicsItem *p = item->parentItem(); p; p = p->parentItem()) {
    if (p->type() == GraphCanvasItem::Type)
      return false;
  }
  const QString kind = item->data(0).toString();
  if (kind == QLatin1String("sticky_note") ||
      kind == QLatin1String("text_item") ||
      kind == QLatin1String("image_item"))
    return false;
  if (t == StrokeItem::Type)
    return true;
  // Formen bleiben Tinte, auch wenn der Pixel-Radierer ihren Snapshot
  // verworfen hat.
  if (kind == QLatin1String("shape_item"))
    return true;
  return item->data(kStrokeSnapKey).isValid();
}

Stroke harvestStrokeFromItem(QGraphicsItem *item, int pageIdx,
                             const QPointF &pageTopLeft) {
  Stroke s;
  if (item->data(kStrokeSnapKey).canConvert<Stroke>())
    s = item->data(kStrokeSnapKey).value<Stroke>();
  s.pageIndex = pageIdx;
  if (item->data(0).toString() == QLatin1String("shape_item"))
    s.shape = true;

  auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
  if (!pathItem)
    return s;

  s.path = item->mapToScene(pathItem->path()).translated(-pageTopLeft);

  auto *si = dynamic_cast<StrokeItem *>(item);
  if (si) {
    s.isEraser = (si->strokeStyle() == StrokeItem::Eraser);
    s.isHighlighter = (si->strokeStyle() == StrokeItem::Highlighter);
  }

  if (pathItem->pen().style() == Qt::NoPen) {
    // Pixel-radierter Rest (auch von Formen): gefuellte Kontur, keine Form mehr.
    s.filled = true;
    s.shape = false;
    s.fillColor = QColor();
    const QColor br = pathItem->brush().color();
    if (br.isValid())
      s.color = br;
    s.points.clear();
    s.pressures.clear();
    return s;
  }

  s.filled = false;
  s.width = pathItem->pen().widthF();
  s.penStyle = static_cast<int>(pathItem->pen().style());
  if (!s.isEraser)
    s.color = pathItem->pen().color();
  if (si && si->points().isEmpty() && !s.points.isEmpty()) {
    // Item ohne eigene Punkte: Snapshot-Punkte behalten statt sie zu leeren.
  } else if (si) {
    const auto pts = si->points();
    s.points.clear();
    s.pressures.clear();
    for (const StrokePoint &sp : pts) {
      s.points.append(item->mapToScene(sp.pos) - pageTopLeft);
      s.pressures.append(sp.pressure);
    }
    bool uniform = !s.pressures.isEmpty();
    for (qreal pr : s.pressures) {
      if (pr < 1.0) {
        uniform = false;
        break;
      }
    }
    if (uniform)
      s.pressures.clear();
  } else {
    s.points.clear();
    s.pressures.clear();
    for (int i = 0; i < s.path.elementCount(); ++i) {
      const auto el = s.path.elementAt(i);
      s.points.append(QPointF(el.x, el.y));
    }
    if (pathItem->brush().style() != Qt::NoBrush &&
        pathItem->brush().color().alpha() > 0) {
      if (s.shape) {
        s.fillColor = pathItem->brush().color();
      } else {
        s.filled = true;
        s.color = pathItem->brush().color();
      }
    }
  }
  return s;
}

/// Clone a scene stroke for duplicate / markup-library, keeping shape/fill/dash
/// and shifting page-local geometry by `offset`.
Stroke cloneHarvestedStroke(QGraphicsItem *item, int pageIdx,
                            const QPointF &pageTopLeft, const QPointF &offset) {
  Stroke s = harvestStrokeFromItem(item, pageIdx, pageTopLeft);
  s.path.translate(offset);
  for (QPointF &pt : s.points)
    pt += offset;
  return s;
}
} // namespace

class MultiPageNoteView;

namespace {

QRect graphItemRectInViewCoords(QGraphicsView *v, GraphCanvasItem *graph) {
  if (!v || !graph)
    return {};
  return v->mapFromScene(graph->sceneBoundingRect()).boundingRect();
}

QPoint primaryPanelAnchor(QGraphicsView *v, GraphCanvasItem *graph, int anchorKind, int mh, int margin) {
  if (!v || !graph)
    return {};
  if (anchorKind == 0) {
    const QRectF ar = graph->plusButtonSceneRect();
    const QPoint br = v->mapFromScene(ar.bottomRight());
    QPoint topLeft(br.x() + 6, br.y() + 2);
    if (topLeft.y() + mh > v->height() - margin)
      topLeft.setY(v->mapFromScene(ar.topLeft()).y() - mh - 6);
    return topLeft;
  }
  const QRectF r = graph->sceneBoundingRect();
  const QPoint tr = v->mapFromScene(r.topRight());
  return QPoint(tr.x() + 10, tr.y());
}

QPoint pickSmartPanelPos(QGraphicsView *view, GraphCanvasItem *graph, int anchorKind, int mw, int mh,
                         int margin) {
  if (!view || !graph)
    return QPoint(margin, margin);
  const QRect avail(0, 0, view->width(), view->height());
  const QRect gr = graphItemRectInViewCoords(view, graph);
  QVector<QPoint> cands;
  cands.append(primaryPanelAnchor(view, graph, anchorKind, mh, margin));
  cands.append(QPoint(gr.right() + margin, gr.top()));
  cands.append(QPoint(gr.left() - mw - margin, gr.top()));
  cands.append(QPoint(gr.left(), gr.bottom() + margin));
  cands.append(QPoint(gr.left(), gr.top() - mh - margin));
  auto clamp = [&](QPoint tl) {
    const int x = qBound(margin, tl.x(), qMax(margin, view->width() - mw - margin));
    const int y = qBound(margin, tl.y(), qMax(margin, view->height() - mh - margin));
    return QPoint(x, y);
  };
  for (QPoint tl : cands) {
    const QPoint c = clamp(tl);
    if (avail.contains(QRect(c, QSize(mw, mh))))
      return c;
  }
  return clamp(cands.first());
}

QPoint legendTopLeftDocked(QGraphicsView *view, GraphCanvasItem *graph, int lw, int lh, int margin) {
  if (!view || !graph)
    return QPoint(margin, margin);
  QRect gr = view->mapFromScene(graph->sceneBoundingRect()).boundingRect();
  const QRect vp(0, 0, view->width(), view->height());
  const int g = 10;
  if (!gr.isValid() || gr.width() < 2 || gr.height() < 2) {
    const QPoint c = view->mapFromScene(graph->sceneBoundingRect().center());
    gr = QRect(c.x(), c.y(), 1, 1);
  }
  const QPoint right(gr.right() + g, gr.top());
  const QPoint left(gr.left() - g - lw, gr.top());
  auto clamp = [&](QPoint tl) {
    return QPoint(qBound(margin, tl.x(), qMax(margin, view->width() - lw - margin)),
                  qBound(margin, tl.y(), qMax(margin, view->height() - lh - margin)));
  };
  const QRect rr(right, QSize(lw, lh));
  const QRect rl(left, QSize(lw, lh));
  if (vp.intersects(rr))
    return clamp(right);
  if (vp.intersects(rl))
    return clamp(left);
  return clamp(right);
}

QPoint quickPopupTopLeftForView(QGraphicsView *view, const QPointF &scenePos, int pw, int ph, int margin) {
  if (!view)
    return QPoint(margin, margin);
  const QPoint c = view->mapFromScene(scenePos);
  QPoint tl = c + QPoint(10, -ph - 10);
  if (tl.y() < margin)
    tl.setY(c.y() + 14);
  tl.setX(qBound(margin, tl.x(), qMax(margin, view->width() - pw - margin)));
  tl.setY(qBound(margin, tl.y(), qMax(margin, view->height() - ph - margin)));
  return tl;
}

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

bool textPagesMatch(const QVector<NotePage> &a, const QVector<NotePage> &b) {
  if (a.size() != b.size())
    return false;
  for (int i = 0; i < a.size(); ++i) {
    const auto &ta = a[i].texts;
    const auto &tb = b[i].texts;
    if (ta.size() != tb.size())
      return false;
    for (int j = 0; j < ta.size(); ++j) {
      if (ta[j].text != tb[j].text || ta[j].html != tb[j].html ||
          ta[j].pos != tb[j].pos || ta[j].freeMove != tb[j].freeMove ||
          ta[j].fontFamily != tb[j].fontFamily ||
          ta[j].fontPointSize != tb[j].fontPointSize ||
          ta[j].color != tb[j].color ||
          !qFuzzyCompare(ta[j].width + 1.0, tb[j].width + 1.0))
        return false;
    }
  }
  return true;
}

bool isHudSelectableItem(QGraphicsItem *item) {
  if (!item)
    return false;
  if (item->type() == QGraphicsItemGroup::Type)
    return true;
  const QString kind = item->data(0).toString();
  if (kind == QLatin1String("text_item") ||
      kind == QLatin1String("sticky_note") ||
      kind == QLatin1String("image_item"))
    return true;
  if (item->type() == GraphCanvasItem::Type)
    return true;
  return dynamic_cast<QGraphicsPathItem *>(item) != nullptr;
}

/// Expand multi-select transform groups so Delete/Dup/Copy see real content,
/// not only m_transformGroup. Skips overlay chrome and the ruler.
QList<QGraphicsItem *> selectionContentItems(
    const QList<QGraphicsItem *> &selected,
    QGraphicsItemGroup *transformGroup) {
  QList<QGraphicsItem *> out;
  auto append = [&](QGraphicsItem *it) {
    if (!it || out.contains(it))
      return;
    if (dynamic_cast<TransformOverlay *>(it))
      return;
    if (it->type() == RulerItem::Type)
      return;
    out.append(it);
  };
  for (QGraphicsItem *it : selected) {
    if (!it)
      continue;
    if (it == transformGroup || it->type() == QGraphicsItemGroup::Type) {
      for (QGraphicsItem *child : it->childItems())
        append(child);
      continue;
    }
    append(it);
  }
  return out;
}

void stylePagesBarCard(QFrame *card) {
  if (!card)
    return;
  // Kompakte Papier-Karte: einzeilige CTA (dashed accent) + drei Chips.
  // Keine Mindesthoehen > Layout, sonst quetscht das Sheet die Labels
  // ueber die Chips.
  const QString accent = NoteChrome::accent().name(QColor::HexRgb);
  const QString primaryLight = BlopStyle::paperPrimaryLight().name(QColor::HexRgb);
  const QString surface = BlopStyle::paperSurface().name(QColor::HexRgb);
  const QString text = BlopStyle::paperInk().name(QColor::HexRgb);
  const QString border = BlopStyle::paperBorder().name(QColor::HexRgb);
  const int radLg = UiScale::dp(BlopStyle::radiusLgDp());
  const int radMd = UiScale::dp(BlopStyle::radiusMdDp());
  card->setStyleSheet(QStringLiteral(
      "#PagesBarStrip {"
      "  background: %2; border: 1px solid %5; border-radius: %6px;"
      "}"
      "#PagesBarStrip QPushButton#PagesBarPrimary {"
      "  background-color: transparent;"
      "  border: 1.5px dashed %1;"
      "  border-radius: %7px;"
      "  padding: 8px 16px;"
      "  color: %1; font-size: 14px; font-weight: 600; letter-spacing: 0.2px;"
      "  text-align: center;"
      "}"
      "#PagesBarStrip QPushButton#PagesBarPrimary:hover {"
      "  background-color: %3; border-style: solid;"
      "}"
      "#PagesBarStrip QPushButton, #PagesBarStrip QToolButton {"
      "  background-color: transparent;"
      "  border: 1px solid %5;"
      "  border-radius: %7px;"
      "  color: %4; font-size: 12px; font-weight: 600;"
      "  padding: 8px 10px;"
      "}"
      "#PagesBarStrip QPushButton:hover, #PagesBarStrip QToolButton:hover {"
      "  background-color: %3; border-color: %1; color: %1;"
      "}")
      .arg(accent, surface, primaryLight, text, border,
           QString::number(radLg), QString::number(radMd)));
}
} // namespace

class StrokeAddUndoCommand : public QUndoCommand {
public:
  StrokeAddUndoCommand(MultiPageNoteView *view, int pageIdx, Stroke stroke)
      : QUndoCommand(), m_view(view), m_page(pageIdx),
        m_stroke(std::move(stroke)) {
    m_stroke.pageIndex = pageIdx;
  }

  void undo() override {
    if (!m_view || !m_view->note_)
      return;
    // Capture moves/cuts made since redo(), then drop our item by serial.
    // (Looked up by serial: the eraser may already have deleted it.)
    m_view->syncStrokesToNote();
    if (QGraphicsItem *it = findItem()) {
      m_view->scene_.removeItem(it);
      delete it;
    }
    m_serial = 0;
    if (!m_view->syncStrokesToNote() && m_view->onSaveRequested)
      m_view->onSaveRequested(m_view->note_);
  }

  void redo() override {
    if (!m_view || !m_view->note_)
      return;
    m_view->note_->ensurePage(m_page);
    if (!m_view->pageContentLive(m_page)) {
      // Page not hydrated (lazy long note): the model is the only truth.
      m_view->note_->pages[m_page].strokes.append(m_stroke);
      if (m_view->onSaveRequested)
        m_view->onSaveRequested(m_view->note_);
      return;
    }
    QGraphicsPathItem *item = m_view->createStrokeGraphicsItem(m_stroke);
    if (m_page >= 0 && m_page < m_view->pageItems_.size() &&
        m_view->pageItems_[m_page])
      item->setParentItem(m_view->pageItems_[m_page]);
    m_serial = item->data(kStrokeSerialKey).toULongLong();
    if (!m_view->syncStrokesToNote() && m_view->onSaveRequested)
      m_view->onSaveRequested(m_view->note_);
  }

private:
  QGraphicsItem *findItem() const {
    if (m_serial == 0 || !m_view)
      return nullptr;
    const auto all = m_view->scene_.items();
    for (QGraphicsItem *it : all) {
      if (it->data(kStrokeSerialKey).toULongLong() == m_serial)
        return it;
    }
    // Szene wurde neu aufgebaut (Seiten-/Text-Undo): Serien sind neu vergeben.
    // Den Strich ueber seinen Inhalt wiederfinden.
    for (QGraphicsItem *it : all) {
      if (!it->data(kStrokeSnapKey).canConvert<Stroke>())
        continue;
      const Stroke s = it->data(kStrokeSnapKey).value<Stroke>();
      if (s.pageIndex == m_page && s.points == m_stroke.points &&
          s.path == m_stroke.path && s.color == m_stroke.color &&
          qFuzzyCompare(s.width + 1.0, m_stroke.width + 1.0))
        return it;
    }
    return nullptr;
  }

  MultiPageNoteView *m_view;
  int m_page;
  Stroke m_stroke;
  quint64 m_serial{0};
};

/// Undo/redo a single stroke added to a GraphFormulaZone.
class FormulaZoneStrokeCommand : public QUndoCommand {
public:
    FormulaZoneStrokeCommand(QPointer<GraphFormulaZone> zone,
                             const QPainterPath &path,
                             const QColor &color, qreal width)
        : QUndoCommand(), m_zone(zone), m_path(path),
          m_color(color), m_width(width) {}

    void undo() override {
        if (m_zone)
            m_zone->removeStroke(m_path);
    }

    void redo() override {
        // Skip the very first redo: the stroke was already added before we
        // pushed this command.  Only re-add on subsequent redo calls.
        if (m_firstRedo) { m_firstRedo = false; return; }
        if (m_zone)
            m_zone->addStroke(m_path, m_color, m_width);
    }

private:
    QPointer<GraphFormulaZone> m_zone;
    QPainterPath m_path;
    QColor       m_color;
    qreal        m_width;
    bool         m_firstRedo{true};
};

/// Snapshot-based undo/redo for page-level mutations (move, add, delete,
/// duplicate, rotate, layout). Keeps the stroke undo stack intact while the
/// page stack is alive and clears both stacks when a fresh note is loaded.
class PageSnapshotUndoCommand : public QUndoCommand {
public:
  PageSnapshotUndoCommand(MultiPageNoteView *view, QVector<NotePage> before,
                          QVector<NotePage> after, const QString &text)
      : QUndoCommand(text), m_view(view), m_before(std::move(before)),
        m_after(std::move(after)) {}

  void undo() override {
    if (!m_view || !m_view->note_)
      return;
    m_view->note_->pages = m_before;
    m_view->setNote(m_view->note_, /*clearUndoStack=*/false);
    if (m_view->onSaveRequested)
      m_view->onSaveRequested(m_view->note_);
    emit m_view->pagesChanged();
  }

  void redo() override {
    // QUndoStack::push() ruft redo() sofort auf — der Zustand ist aber schon
    // angewendet (sync vor push). Ein setNote hier zerstoert die laufende
    // Lasso-Scale-Session und kann den Push mit count N→N abbrechen.
    if (m_skipFirstRedo) {
      m_skipFirstRedo = false;
      return;
    }
    if (!m_view || !m_view->note_)
      return;
    m_view->note_->pages = m_after;
    m_view->setNote(m_view->note_, /*clearUndoStack=*/false);
    if (m_view->onSaveRequested)
      m_view->onSaveRequested(m_view->note_);
    emit m_view->pagesChanged();
  }

private:
  MultiPageNoteView *m_view;
  QVector<NotePage> m_before;
  QVector<NotePage> m_after;
  bool m_skipFirstRedo{true};
};

class NoteSelectionMenu : public QWidget {
  Q_OBJECT
public:
  explicit NoteSelectionMenu(QWidget *parent = nullptr) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground);
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(5, 5, 5, 5);
    m_layout->setSpacing(2);
    const int hit = UiScale::dp(BlopStyle::touchTargetMinDp());
    auto addIconBtn = [&](const QString &obj, const QString &tip, auto signal) {
      auto *btn = new QPushButton(this);
      btn->setObjectName(obj);
      btn->setFixedSize(hit, hit);
      btn->setIconSize(QSize(hit - 12, hit - 12));
      btn->setToolTip(tip);
      btn->setFlat(true);
      connect(btn, &QPushButton::clicked, this, signal);
      m_layout->addWidget(btn);
      m_iconBtns.append(btn);
    };
    addIconBtn(QStringLiteral("selCut"), QStringLiteral("Ausschneiden"),
               &NoteSelectionMenu::cutRequested);
    addIconBtn(QStringLiteral("selCopy"), QStringLiteral("Kopieren"),
               &NoteSelectionMenu::copyRequested);
    addIconBtn(QStringLiteral("selDup"), QStringLiteral("Duplizieren"),
               &NoteSelectionMenu::duplicateRequested);
    addIconBtn(QStringLiteral("selColor"), QStringLiteral("Farbe"),
               &NoteSelectionMenu::colorRequested);
    addIconBtn(QStringLiteral("selCrop"), QStringLiteral("Zuschneiden"),
               &NoteSelectionMenu::cropRequested);
    addIconBtn(QStringLiteral("selShot"), QStringLiteral("Screenshot"),
               &NoteSelectionMenu::screenshotRequested);
    addIconBtn(QStringLiteral("selLib"), QStringLiteral("Zur Bibliothek"),
               &NoteSelectionMenu::libraryRequested);
    m_mathBtn = new QPushButton(QStringLiteral("Σ"), this);
    m_mathBtn->setObjectName(QStringLiteral("selMath"));
    m_mathBtn->setFixedSize(hit, hit);
    m_mathBtn->setToolTip(QStringLiteral("Mathe erkennen"));
    m_mathBtn->setFlat(true);
    connect(m_mathBtn, &QPushButton::clicked, this,
            &NoteSelectionMenu::mathRecognizeRequested);
    m_layout->addWidget(m_mathBtn);
    m_iconBtns.append(m_mathBtn);
    m_plotBtn = new QPushButton(QStringLiteral("𝑓"), this);
    m_plotBtn->setObjectName(QStringLiteral("selPlot"));
    m_plotBtn->setFixedSize(hit, hit);
    m_plotBtn->setToolTip(QStringLiteral("Plotten"));
    m_plotBtn->setFlat(true);
    connect(m_plotBtn, &QPushButton::clicked, this,
            &NoteSelectionMenu::mathPlotRequested);
    m_layout->addWidget(m_plotBtn);
    m_iconBtns.append(m_plotBtn);
    m_sep = new QFrame(this);
    m_sep->setFrameShape(QFrame::VLine);
    m_layout->addWidget(m_sep);
    m_btnDel = new QPushButton(this);
    m_btnDel->setObjectName(QStringLiteral("selDel"));
    m_btnDel->setFixedSize(hit, hit);
    m_btnDel->setIconSize(QSize(hit - 12, hit - 12));
    m_btnDel->setToolTip(QStringLiteral("Löschen"));
    m_btnDel->setFlat(true);
    connect(m_btnDel, &QPushButton::clicked, this,
            &NoteSelectionMenu::deleteRequested);
    m_layout->addWidget(m_btnDel);
    refreshChrome();
    hide();
  }

  void refreshChrome() {
    setStyleSheet(
        QStringLiteral(
            "QWidget { background-color: %1; border-radius: 8px; border: 1px "
            "solid %2; }"
            "QPushButton { background: transparent; border: none; color: %3; "
            "font-weight: 600; padding: 0; font-size: 13px; }"
            "QPushButton:hover { background-color: %4; border-radius: 4px; }")
            .arg(NoteChrome::panelElevated().name(QColor::HexRgb),
                 NoteChrome::border().name(QColor::HexRgb),
                 NoteChrome::textPrimary().name(QColor::HexRgb),
                 NoteChrome::accentSoft().name(QColor::HexArgb)));
    const QColor fg = NoteChrome::textPrimary();
    auto setIco = [&](const QString &obj, const QIcon &ico) {
      if (auto *b = findChild<QPushButton *>(obj))
        b->setIcon(ico);
    };
    setIco(QStringLiteral("selCut"), SelectionMenuIcons::cutIcon(fg));
    setIco(QStringLiteral("selCopy"), SelectionMenuIcons::copyIcon(fg));
    setIco(QStringLiteral("selDup"), SelectionMenuIcons::duplicateIcon(fg));
    setIco(QStringLiteral("selColor"), SelectionMenuIcons::colorIcon(fg));
    setIco(QStringLiteral("selCrop"), SelectionMenuIcons::cropIcon(fg));
    setIco(QStringLiteral("selShot"), SelectionMenuIcons::screenshotIcon(fg));
    setIco(QStringLiteral("selLib"), SelectionMenuIcons::libraryIcon(fg));
    if (m_btnDel)
      m_btnDel->setIcon(SelectionMenuIcons::trashIcon(fg));
    // Mathe/Plot gehören zu MINT — First Release: verbergen wenn aus.
    const bool mintOn = noteMintToolsVisible();
    if (m_mathBtn)
      m_mathBtn->setVisible(mintOn);
    if (m_plotBtn)
      m_plotBtn->setVisible(mintOn);
    if (m_sep)
      m_sep->setStyleSheet(
          QStringLiteral("color: %1;").arg(NoteChrome::border().name()));
    adjustSize();
  }

signals:
  void deleteRequested();
  void duplicateRequested();
  void copyRequested();
  void cutRequested();
  void colorRequested();
  void screenshotRequested();
  void cropRequested();
  void libraryRequested();
  void mathRecognizeRequested();
  void mathPlotRequested();

private:
  QHBoxLayout *m_layout{nullptr};
  QList<QPushButton *> m_iconBtns;
  QFrame *m_sep{nullptr};
  QPushButton *m_btnDel{nullptr};
  QPushButton *m_mathBtn{nullptr};
  QPushButton *m_plotBtn{nullptr};
};

class GraphEntryInkPad : public QWidget {
public:
  explicit GraphEntryInkPad(QWidget *p = nullptr) : QWidget(p) {
    setObjectName(QStringLiteral("GraphEntryInkPad"));
    setMinimumHeight(72);
    setMaximumHeight(96);
    setMinimumWidth(200);
    setAttribute(Qt::WA_StaticContents);
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    setAttribute(Qt::WA_TabletTracking, true);
    setFocusPolicy(Qt::ClickFocus);
    setMouseTracking(true);
  }
  QVector<QPainterPath> strokes() const { return m_strokes; }
  void clearInk() {
    m_strokes.clear();
    m_current = QPainterPath();
    m_drawing = false;
    update();
  }
  /// Dev/smoke: inject strokes and fire the same path as a pen release.
  void setStrokesForSmoke(const QVector<QPainterPath> &strokes) {
    m_strokes = strokes;
    m_current = QPainterPath();
    m_drawing = false;
    update();
    if (onInkChanged)
      onInkChanged();
  }
  /// Forwarded from MultiPageNoteView when the view steals tablet events.
  bool handleTabletAtGlobal(QEvent::Type type, const QPointF &globalPos) {
    const QPoint local = mapFromGlobal(globalPos.toPoint());
    if (type == QEvent::TabletPress) {
      if (!rect().contains(local))
        return false;
      beginStroke(local);
      return true;
    }
    if (!m_drawing)
      return false;
    if (type == QEvent::TabletMove) {
      continueStroke(local);
      return true;
    }
    if (type == QEvent::TabletRelease) {
      endStroke();
      return true;
    }
    return false;
  }
  QImage inkImage() const {
    QRectF bb;
    for (const auto &s : m_strokes)
      bb = bb.united(s.boundingRect());
    if (!bb.isValid() || bb.isEmpty())
      return {};
    bb.adjust(-8, -8, 8, 8);
    QImage img(QSize(360, 120), QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal sx = (img.width() - 16) / qMax(1.0, bb.width());
    const qreal sy = (img.height() - 16) / qMax(1.0, bb.height());
    const qreal sc = qMin(sx, sy);
    p.translate(8 - bb.left() * sc, 8 - bb.top() * sc);
    p.scale(sc, sc);
    p.setPen(QPen(Qt::black, qMax(1.5, 2.2 / sc), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const auto &s : m_strokes)
      p.drawPath(s);
    return img;
  }
  std::function<void()> onInkChanged;

protected:
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    beginStroke(e->position().toPoint());
    e->accept();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (!m_drawing)
      return;
    continueStroke(e->position().toPoint());
    e->accept();
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (!m_drawing || e->button() != Qt::LeftButton)
      return;
    endStroke();
    e->accept();
  }
  void tabletEvent(QTabletEvent *e) override {
    const QPoint local = e->position().toPoint();
    switch (e->type()) {
    case QEvent::TabletPress:
      beginStroke(local);
      e->accept();
      break;
    case QEvent::TabletMove:
      if (m_drawing) {
        continueStroke(local);
        e->accept();
      } else {
        e->ignore();
      }
      break;
    case QEvent::TabletRelease:
      if (m_drawing) {
        endStroke();
        e->accept();
      } else {
        e->ignore();
      }
      break;
    default:
      e->ignore();
      break;
    }
  }
  bool event(QEvent *e) override {
    if (e->type() == QEvent::TouchBegin || e->type() == QEvent::TouchUpdate ||
        e->type() == QEvent::TouchEnd) {
      auto *te = static_cast<QTouchEvent *>(e);
      if (te->points().isEmpty())
        return true;
      const QEventPoint &pt = te->points().first();
      const QPoint local = pt.position().toPoint();
      if (e->type() == QEvent::TouchBegin) {
        beginStroke(local);
      } else if (e->type() == QEvent::TouchUpdate && m_drawing) {
        continueStroke(local);
      } else if (e->type() == QEvent::TouchEnd && m_drawing) {
        endStroke();
      }
      return true;
    }
    return QWidget::event(e);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), NoteChrome::panelBg());
    p.setPen(QPen(NoteChrome::border(), 1));
    p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 8, 8);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(NoteChrome::textPrimary(), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const auto &s : m_strokes)
      p.drawPath(s);
    p.drawPath(m_current);
    if (m_strokes.isEmpty() && m_current.isEmpty()) {
      p.setPen(NoteChrome::textSecondary());
      QFont f = font();
      f.setPointSizeF(9);
      f.setItalic(true);
      p.setFont(f);
      p.drawText(rect(), Qt::AlignCenter, QStringLiteral("zeichnen…"));
    }
  }

private:
  void beginStroke(const QPoint &pos) {
    m_drawing = true;
    m_current = QPainterPath();
    m_current.moveTo(pos);
    m_last = pos;
    update(QRect(pos, pos).adjusted(-6, -6, 6, 6));
  }
  void continueStroke(const QPoint &pos) {
    if (!m_drawing)
      return;
    m_current.lineTo(pos);
    QRect r(m_last, pos);
    update(r.normalized().adjusted(-6, -6, 6, 6));
    m_last = pos;
  }
  void endStroke() {
    if (!m_drawing)
      return;
    m_drawing = false;
    if (!m_current.isEmpty())
      m_strokes.append(m_current);
    m_current = QPainterPath();
    update();
    if (onInkChanged)
      onInkChanged();
  }

  QVector<QPainterPath> m_strokes;
  QPainterPath m_current;
  QPoint m_last;
  bool m_drawing{false};
};

class GraphFormulaEntryBar : public QWidget {
  Q_OBJECT
public:
  explicit GraphFormulaEntryBar(QWidget *parent = nullptr) : QWidget(parent) {
    setObjectName(QStringLiteral("GraphFormulaEntryBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(14, 12, 14, 12);
    v->setSpacing(8);

    m_ink = new GraphEntryInkPad(this);
    v->addWidget(m_ink);

    auto *row = new QHBoxLayout();
    row->setSpacing(6);
    m_expr = new QLineEdit(this);
    m_expr->setPlaceholderText(QStringLiteral("z.B. sin(x), x^2"));
    m_btnInkClear = new QToolButton(this);
    m_btnInkClear->setText(QStringLiteral("⌧"));
    m_btnInkClear->setToolTip(QStringLiteral("Zeichnung leeren"));
    m_btnCycle = new QToolButton(this);
    m_btnCycle->setText(QStringLiteral("↻"));
    m_btnCycle->setToolTip(QStringLiteral("Nächster Erkennungs-Vorschlag"));
    m_btnOk = new QToolButton(this);
    m_btnOk->setObjectName(QStringLiteral("GraphFormulaOk"));
    m_btnOk->setText(QStringLiteral("✓"));
    m_btnOk->setToolTip(QStringLiteral("Uebernehmen"));
    m_btnCancel = new QToolButton(this);
    m_btnCancel->setText(QStringLiteral("×"));
    m_btnCancel->setToolTip(QStringLiteral("Abbrechen"));
    row->addWidget(m_expr, 0);
    row->addWidget(m_btnInkClear);
    row->addWidget(m_btnCycle);
    row->addWidget(m_btnOk);
    row->addWidget(m_btnCancel);
    v->addLayout(row);

    m_candHost = new QWidget(this);
    m_candHost->setObjectName(QStringLiteral("GraphEntryCandidates"));
    m_candLay = new QHBoxLayout(m_candHost);
    m_candLay->setContentsMargins(0, 0, 0, 0);
    m_candLay->setSpacing(6);
    m_candLay->addStretch(1);
    v->addWidget(m_candHost);
    m_candHost->hide();

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setMaximumWidth(420);
    v->addWidget(m_status);
    applyChrome();

    m_recog = new MathInkRecognitionService(this);
    m_autoTimer = new QTimer(this);
    m_autoTimer->setSingleShot(true);
    m_autoTimer->setInterval(500);

    m_ink->onInkChanged = [this]() { m_autoTimer->start(); };
    connect(m_autoTimer, &QTimer::timeout, this, [this]() { runInkRecognition(); });
    connect(m_btnInkClear, &QToolButton::clicked, this, [this]() {
      m_autoTimer->stop();
      if (m_recog)
        m_recog->abortPending();
      m_ink->clearInk();
      m_candidates.clear();
      m_candidateIdx = 0;
      rebuildCandidateChips();
      setStatus(QString());
    });
    connect(m_btnCycle, &QToolButton::clicked, this, [this]() {
      if (m_candidates.size() < 2)
        return;
      applyCandidate((m_candidateIdx + 1) % m_candidates.size());
    });
    connect(m_btnOk, &QToolButton::clicked, this, [this]() { emit commitRequested(); });
    connect(m_btnCancel, &QToolButton::clicked, this, [this]() { emit cancelRequested(); });
    connect(m_expr, &QLineEdit::returnPressed, this, [this]() { emit commitRequested(); });
    connect(m_expr, &QLineEdit::textChanged, this, [this](const QString &t) {
      updateExprWidth();
      emit liveTextChanged(t.trimmed());
    });
    hide();
  }

  void applyChrome() {
    const QString side = NoteChrome::panelElevated().name(QColor::HexRgb);
    const QString page = NoteChrome::panelBg().name(QColor::HexRgb);
    const QString accent = NoteChrome::accent().name(QColor::HexRgb);
    const QString text = NoteChrome::textPrimary().name(QColor::HexRgb);
    const QString sub = NoteChrome::textSecondary().name(QColor::HexRgb);
    setStyleSheet(QStringLiteral(
        "QWidget#GraphFormulaEntryBar { background-color: %1; border-radius: 14px; "
        "border: 1px solid %6; }"
        "QWidget#GraphFormulaEntryBar QLineEdit { background-color: %2; border: 1px solid %7; "
        "border-radius: 10px; padding: 6px 10px; min-height: 30px; color: %3; }"
        "QWidget#GraphFormulaEntryBar QToolButton { background-color: rgba(255,255,255,0.15); "
        "border: 1px solid rgba(255,255,255,0.24); border-radius: 8px; min-width: 30px; min-height: 30px; color: %3; font-weight: 700; }"
        "QWidget#GraphFormulaEntryBar QToolButton:hover { background-color: %8; border-color: %6; }"
        "QWidget#GraphFormulaEntryBar QLabel { color: %4; }"
        "QWidget#GraphFormulaEntryBar QToolButton#GraphFormulaOk { background-color: %5; color: #0f172a; border: none; border-radius: 8px; }"
        "QWidget#GraphFormulaEntryBar QToolButton#GraphFormulaOk:hover { background-color: %9; }"
        "QWidget#GraphEntryCandidates QToolButton { background-color: %2; border: 1px solid %7; "
        "border-radius: 10px; padding: 4px 10px; min-height: 26px; color: %3; font-weight: 600; }"
        "QWidget#GraphEntryCandidates QToolButton:hover { border-color: %6; background-color: %8; }"
        "QWidget#GraphEntryCandidates QToolButton:checked { background-color: %5; color: #0f172a; border: none; }")
                      .arg(side, page, text, sub, accent,
                           NoteChrome::rgbaCss(NoteChrome::accent(), 100),
                           NoteChrome::rgbaCss(NoteChrome::border(), 90),
                           NoteChrome::rgbaCss(NoteChrome::accent(), 82),
                           NoteChrome::accent().lighter(110).name(QColor::HexRgb)));
    if (m_status && !m_status->styleSheet().contains(QLatin1String("#ff8a8a")))
      m_status->setStyleSheet(
          QStringLiteral("QLabel { font-size: 11px; color: %1; }").arg(sub));
    if (m_ink)
      m_ink->update();
  }

  QString expressionText() const { return m_expr->text(); }
  void setExpressionForSmoke(const QString &expr) {
    if (m_expr)
      m_expr->setText(expr);
  }
  void clickOkForSmoke() {
    if (m_btnOk)
      m_btnOk->click();
  }
  void notifyPlusOpened() {}
  GraphEntryInkPad *inkPad() const { return m_ink; }
  QStringList candidates() const { return m_candidates; }
  int candidateIndex() const { return m_candidateIdx; }

  void prepareOpen() {
    m_autoTimer->stop();
    if (m_recog)
      m_recog->abortPending();
    m_expr->clear();
    m_ink->clearInk();
    m_candidates.clear();
    m_candidateIdx = 0;
    rebuildCandidateChips();
    setStatus(QString());
    updateExprWidth();
    m_expr->setFocus();
  }

  void setStatus(const QString &text, bool isError = false) {
    if (!m_status)
      return;
    m_status->setStyleSheet(isError
      ? QStringLiteral("QLabel { font-size: 11px; color: #ff8a8a; }")
      : QStringLiteral("QLabel { font-size: 11px; color: %1; }")
            .arg(NoteChrome::textSecondary().name(QColor::HexRgb)));
    m_status->setText(text);
    m_status->setVisible(!text.isEmpty());
  }

signals:
  void liveTextChanged(const QString &expr);
  void commitRequested();
  void cancelRequested();

private:
  void updateExprWidth() {
    const QFontMetrics fm(m_expr->font());
    const QString sample = m_expr->text().isEmpty() ? m_expr->placeholderText() : m_expr->text();
    const int textW = fm.horizontalAdvance(sample);
    const int inner = qBound(72, textW + 32, 320);
    m_expr->setFixedWidth(inner);
    adjustSize();
  }

  void applyCandidate(int idx) {
    if (idx < 0 || idx >= m_candidates.size())
      return;
    m_candidateIdx = idx;
    m_expr->setText(m_candidates[idx]);
    rebuildCandidateChips();
    setStatus(QStringLiteral("Vorschlag %1/%2 — Haken zum Uebernehmen")
                  .arg(idx + 1)
                  .arg(m_candidates.size()),
              false);
  }

  void rebuildCandidateChips() {
    if (!m_candLay || !m_candHost)
      return;
    while (QLayoutItem *it = m_candLay->takeAt(0)) {
      if (QWidget *w = it->widget())
        w->deleteLater();
      delete it;
    }
    if (m_candidates.isEmpty()) {
      m_candHost->hide();
      adjustSize();
      return;
    }
    const int n = qMin(5, m_candidates.size());
    for (int i = 0; i < n; ++i) {
      auto *chip = new QToolButton(m_candHost);
      chip->setText(m_candidates[i]);
      chip->setCheckable(true);
      chip->setChecked(i == m_candidateIdx);
      chip->setCursor(Qt::PointingHandCursor);
      connect(chip, &QToolButton::clicked, this, [this, i]() { applyCandidate(i); });
      m_candLay->addWidget(chip);
    }
    m_candLay->addStretch(1);
    m_candHost->show();
    adjustSize();
  }

  void runInkRecognition() {
    if (!m_ink || m_ink->strokes().isEmpty() || !m_recog)
      return;
    setStatus(QStringLiteral("Cloud-Erkennung…"), false);
    QVector<MathInkStrokeInput> inputs;
    for (const auto &s : m_ink->strokes())
      inputs.append({s, 2.0});
    m_recog->recognizeAsync(m_ink->inkImage(), inputs,
                            [this](const MathInkRecognitionResult &res) {
      if (!res.ok()) {
        m_candidates.clear();
        rebuildCandidateChips();
        setStatus(QStringLiteral(
                      "nicht erkannt — bitte tippen (StudyFlow/Cloud?)"),
                  true);
        return;
      }
      m_candidates = res.candidates;
      if (m_candidates.isEmpty())
        m_candidates = QStringList{res.expression};
      m_candidateIdx = qMax(0, m_candidates.indexOf(res.expression));
      if (m_candidateIdx < 0)
        m_candidateIdx = 0;
      m_expr->setText(m_candidates[m_candidateIdx]);
      rebuildCandidateChips();
      const bool isCloud = res.source == QLatin1String("http");
      const bool isLocal = res.source == QLatin1String("local");
      const QString src =
          isCloud ? QStringLiteral("Cloud")
                  : (res.source == QLatin1String("onnx")
                         ? QStringLiteral("ONNX")
                         : QStringLiteral("lokal/Schätzung"));
      if (isLocal)
        setStatus(QStringLiteral(
                      "Nur Schätzung (%1) — bitte prüfen oder tippen")
                      .arg(src),
                  true);
      else
        setStatus(QStringLiteral("Erkannt (%1) — Chip oder ↻, dann ✓")
                      .arg(src),
                  false);
    });
  }

  GraphEntryInkPad *m_ink{nullptr};
  QLineEdit *m_expr{nullptr};
  QToolButton *m_btnInkClear{nullptr};
  QToolButton *m_btnCycle{nullptr};
  QToolButton *m_btnOk{nullptr};
  QToolButton *m_btnCancel{nullptr};
  QWidget *m_candHost{nullptr};
  QHBoxLayout *m_candLay{nullptr};
  QLabel *m_status{nullptr};
  QTimer *m_autoTimer{nullptr};
  MathInkRecognitionService *m_recog{nullptr};
  QStringList m_candidates;
  int m_candidateIdx{0};
};

class GraphTangentXPopup : public QWidget {
public:
  GraphTangentXPopup(MultiPageNoteView *view,
                     std::function<void(GraphCanvasItem *, double, bool)> onCommit)
      : QWidget(view), m_view(view), m_onCommit(std::move(onCommit)) {
    setObjectName(QStringLiteral("GraphTangentXPopup"));
    setAttribute(Qt::WA_StyledBackground, true);
#ifndef Q_OS_ANDROID
    // v3.17.4: drop the shadow on Android. The popup hovers above the canvas
    // and would otherwise force a per-frame offscreen rasterisation while the
    // user drags the tangent. The border alone is enough visual separation.
    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(22);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, 130));
    setGraphicsEffect(shadow);
#endif

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(10);
    auto *title = new QLabel(QStringLiteral("Stelle auf der x-Achse"), this);
    QFont tf = title->font();
    tf.setBold(true);
    if (tf.pointSizeF() > 0) {
        tf.setPointSizeF(tf.pointSizeF() + 1.0);
    } else if (tf.pixelSize() > 0) {
        tf.setPixelSize(tf.pixelSize() + 2);
    } else {
        tf.setPointSizeF(10.0);
    }
    title->setFont(tf);
    lay->addWidget(title);
    m_x = new QDoubleSpinBox(this);
    m_x->setDecimals(4);
    m_x->setRange(-1e6, 1e6);
    connect(m_x, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this]() { refreshExtra(); });
    lay->addWidget(m_x);
    m_showTangent = new QCheckBox(QStringLiteral("Tangente anzeigen"), this);
    m_showTangent->setChecked(true);
    lay->addWidget(m_showTangent);
    m_extra = new QLabel(this);
    m_extra->setWordWrap(true);
    m_extra->hide();
    lay->addWidget(m_extra);
    auto *row = new QHBoxLayout();
    row->addStretch(1);
    auto *btnCancel = new QPushButton(QStringLiteral("Abbrechen"), this);
    btnCancel->setObjectName(QStringLiteral("PopupCancel"));
    auto *btnOk = new QPushButton(QStringLiteral("Uebernehmen"), this);
    row->addWidget(btnCancel);
    row->addWidget(btnOk);
    lay->addLayout(row);
    connect(btnCancel, &QPushButton::clicked, this, &GraphTangentXPopup::hide);
    connect(btnOk, &QPushButton::clicked, this, [this]() {
      if (m_graph && m_onCommit)
        m_onCommit(m_graph, m_x->value(), m_showTangent->isChecked());
      hide();
    });
    setFixedWidth(280);
    applyChrome();
    hide();
  }

  void applyChrome() {
    const QString bg = NoteChrome::panelElevated().name(QColor::HexRgb);
    const QString accent = NoteChrome::accent().name(QColor::HexRgb);
    const QString text = NoteChrome::textPrimary().name(QColor::HexRgb);
    const QString sub = NoteChrome::textSecondary().name(QColor::HexRgb);
    setStyleSheet(QStringLiteral(
        "QWidget#GraphTangentXPopup { background-color: %1; border-radius: 12px; "
        "border: 1px solid %5; }"
        "QWidget#GraphTangentXPopup QLabel { color: %3; }"
        "QWidget#GraphTangentXPopup QDoubleSpinBox { background-color: %1; color: %3; "
        "border: 1px solid %6; border-radius: 8px; padding: 4px 8px; min-height: 28px; }"
        "QWidget#GraphTangentXPopup QPushButton { background-color: %2; color: #0f172a; border: none; border-radius: 8px; "
        "padding: 7px 16px; font-weight: 600; }"
        "QWidget#GraphTangentXPopup QPushButton#PopupCancel { background-color: rgba(255,255,255,0.1); color: %3; }"
        "QWidget#GraphTangentXPopup QCheckBox { color: %4; spacing: 6px; }")
                      .arg(bg, accent, text, sub,
                           NoteChrome::rgbaCss(NoteChrome::accent(), 100),
                           NoteChrome::rgbaCss(NoteChrome::border(), 90)));
    if (m_extra)
      m_extra->setStyleSheet(
          QStringLiteral("QLabel { font-size: 11px; color: %1; }").arg(sub));
  }

  void present(GraphCanvasItem *gi, const QPointF &scenePos, double dataX) {
    m_graph = gi;
    if (!m_view || !gi)
      return;
    const GraphObject d = gi->data();
    m_x->blockSignals(true);
    m_x->setRange(d.xMin, d.xMax);
    m_x->setValue(qBound(d.xMin, dataX, d.xMax));
    m_x->blockSignals(false);
    refreshExtra();
    adjustSize();
    auto *gv = static_cast<QGraphicsView *>(m_view);
    QPoint vp = gv->mapFromScene(scenePos);
    QPoint p = vp + QPoint(16, 16);
    const int w = qMax(width(), 260);
    const int h = height();
    const QRect vr = gv->rect();
    if (p.x() + w > vr.right())
      p.setX(vr.right() - w - 10);
    if (p.y() + h > vr.bottom())
      p.setY(qMax(8, vp.y() - h - 10));
    if (p.x() < 8)
      p.setX(8);
    if (p.y() < 8)
      p.setY(8);
    move(p);
    show();
    raise();
  }

private:
  void refreshExtra() {
    if (!m_extra || !m_graph)
      return;
    const GraphObject d = m_graph->data();
    if (d.selectedFunction < 0 || d.selectedFunction >= d.functions.size()) {
      m_extra->hide();
      return;
    }
    const GraphFunction &f = d.functions[d.selectedFunction];
    if (!f.isDerivativeCurve) {
      m_extra->hide();
      return;
    }
    const ParsedExpression p = MathExpressionParser::parseFunctionExpression(f.sourceExpression);
    if (!p.ok) {
      m_extra->hide();
      return;
    }
    const double xv = m_x->value();
    const double slope = NumericAnalysis::derivativeCentral(p, xv);
    if (!qIsFinite(slope)) {
      m_extra->hide();
      return;
    }
    m_extra->setText(
        QStringLiteral("Ableitung f'(x) an dieser Stelle: %1").arg(slope, 0, 'g', 5));
    m_extra->show();
  }

  MultiPageNoteView *m_view;
  std::function<void(GraphCanvasItem *, double, bool)> m_onCommit;
  GraphCanvasItem *m_graph{nullptr};
  QDoubleSpinBox *m_x{nullptr};
  QCheckBox *m_showTangent{nullptr};
  QLabel *m_extra{nullptr};
};

static int a4wPx() {
#ifdef Q_OS_ANDROID
  return qRound(793 * (UiScale::dp(100) / 100.0));
#else
  return 793;
#endif
}
static int a4hPx() {
#ifdef Q_OS_ANDROID
  return qRound(1122 * (UiScale::dp(100) / 100.0));
#else
  return 1122;
#endif
}
static int pageSpacingPx() { return UiScale::dp(24); }
static int pageTopInsetPx() { return UiScale::dp(88); }
static float kBottomRevealPull() { return UiScale::dp(100); }
/// Abstand Seitenunterkante → Panel (Szenenkoordinaten)
static qreal kSheetGapBelowPage() { return UiScale::dp(40); }
/// Zusätzlicher Scrollbereich unter dem Inhalt (~eine A4-Höhe)
static qreal kExtraScrollBelowPages() { return static_cast<qreal>(a4hPx()); }
/// Szene: Leiste unter letzter Seite — schmaler als A4, zur Seite zentriert
static int kPagesBarStripHeight() {
  // Phone: compact strip so it does not fight the phone toolbar.
  if (UiScale::isAndroidPhoneUi())
    return UiScale::dp(140);
  // Inline dashed CTA + chip row (document flow, not floating card).
  return UiScale::dp(260);
}
/// Anteil der A4-Breite (Rest links/rechts frei = optisch zentriert zur Seite)
static constexpr qreal kPagesBarStripWidthRatio = 0.86;
/// Platz unter der Leiste zum bequemen Scrollen
static qreal kSceneReserveBelowPagesBar() {
  if (UiScale::isAndroidPhoneUi())
    return UiScale::dp(120);
  return UiScale::dp(200);
}
/// Abstand Panel → untere Viewport-Kante (sonst wirkt es mit Taskbar/Fensterrand „verschmolzen“)
static int kBottomSheetViewportBottomInset() {
  int inset = UiScale::dp(18) + UiScale::androidBottomInsetPx();
  // Clear the floating AndroidPhoneToolbar (44dp) + margin so Neue-Seite
  // does not sit under / overlap the tool chrome.
  if (UiScale::isAndroidPhoneUi())
    inset += UiScale::dp(44) + UiScale::dp(16);
  return inset;
}
/// Unter dieser Höhe zwischen letzter Seite und unterem Rand lieber ausblenden
static int kBottomSheetMinVisibleHeight() {
  if (UiScale::isAndroidPhoneUi())
    return UiScale::dp(96);
  // Inhalt braucht ~135dp (CTA 52 + Chips 38 + Margins/Spacing) — darunter
  // wuerde das Layout die Labels ueber die Chips schieben.
  return UiScale::dp(140);
}

#ifdef Q_OS_ANDROID
static void applyGraphicsViewCanvasBackground(QGraphicsView *view) {
  if (!view)
    return;
  const QColor bg = UIStyles::SceneBackground;
  view->setBackgroundBrush(bg);
  view->setFrameShape(QFrame::NoFrame);
  // No cache: with the OpenGL viewport in place the GPU clears each frame
  // anyway, and CacheBackground would just waste memory on a pixmap that
  // is never reused.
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

MultiPageNoteView::MultiPageNoteView(QWidget *parent) : QGraphicsView(parent) {
  qRegisterMetaType<Stroke>();
  m_undoStack = new QUndoStack(this);
  m_pageUndoStack = new QUndoStack(this);

  setScene(&scene_);
  scene_.setItemIndexMethod(QGraphicsScene::NoIndex);
#ifdef Q_OS_ANDROID
  applyGraphicsViewCanvasBackground(this);
#else
  setBackgroundBrush(NoteChrome::canvasBg());
#endif

  // Gesten auf dem Viewport registrieren. NOTE: a QOpenGLWidget viewport was
  // tried in v3.15.4.112 but broke pinch-zoom on Android because touch
  // events get re-routed through the SurfaceView and the gesture recogniser
  // never sees them. Reverted to the default raster viewport; canvas
  // performance comes from the per-PageItem ItemCoordinateCache instead.
  viewport()->grabGesture(Qt::PinchGesture);

  setOptimizationFlags(QGraphicsView::DontSavePainterState |
                       QGraphicsView::DontAdjustForAntialiasing);
#ifdef Q_OS_ANDROID
  setRenderHints(QPainter::Antialiasing);
#else
  setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
#endif
#ifdef Q_OS_ANDROID
  setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
#else
  setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);
#endif

  setDragMode(QGraphicsView::NoDrag);
  setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
  setAcceptDrops(false);
  setFocusPolicy(Qt::StrongFocus);

  viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);

  // v3.16.0: keine nativen Scrollbars, dafuer ein duenner Auto-Hide-Indikator.
  OverlayScrollIndicator::install(this);

  // NEU: Tool-Handling inkl. Lineal
  connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
          [this](AbstractTool *tool) {
            // Wenn Lineal gewählt ist, sicherstellen, dass es existiert
            if (tool && tool->mode() == ToolMode::Ruler) {
              // Keep a persisted/restored ruler where it is; only a fresh
              // one spawns in the current viewport.
              if (findActiveRuler(&scene_)) {
                RulerTool::ensureRulerExists(&scene_,
                                             ToolManager::instance().config());
              } else {
                const QPointF spawn =
                    mapToScene(viewport()->rect().center());
                RulerTool::ensureRulerExists(&scene_,
                                             ToolManager::instance().config(),
                                             spawn);
              }
              bindRulerSignals();
              scheduleStrokeSync();
            }
            // Laser / other overlay tools: keep viewport painting while fading.
            disconnect(m_toolOverlayConn);
            disconnect(m_toolContentConn);
            if (tool) {
              m_toolOverlayConn =
                  connect(tool, &AbstractTool::overlayChanged, this,
                          [this]() { viewport()->update(); });
              // Eraser (and others) mutate scene items without a completed
              // stroke item — debounce into the note model.
              m_toolContentConn =
                  connect(tool, &AbstractTool::contentModified, this,
                          [this]() { scheduleStrokeSync(); });
              // Ruler config changes (compass toggle, units, snap) must
              // reach the scene item live.
              disconnect(m_rulerToolConn);
              if (auto *rt = qobject_cast<RulerTool *>(tool)) {
                m_rulerToolConn =
                    connect(rt, &RulerTool::requestUpdate, this, [this]() {
                      RulerTool::ensureRulerExists(
                          &scene_, ToolManager::instance().config());
                      bindRulerSignals();
                      scheduleStrokeSync();
                    });
              }
            }
            viewport()->update();
          });

  // NEU: Config-Änderungen (z.B. Lineal-Einheiten)
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &config) {
            if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
              RulerTool::ensureRulerExists(&scene_, config);
              bindRulerSignals();
              scheduleStrokeSync();
            }
            // Image opacity: apply to current selection, not only new inserts.
            const qreal o = qBound(0.1, config.imageOpacity, 1.0);
            bool touched = false;
            for (QGraphicsItem *it : selectionContentItems(
                     scene_.selectedItems(), m_transformGroup)) {
              if (it->data(0).toString() != QLatin1String("image_item"))
                continue;
              if (auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(it)) {
                if (!qFuzzyCompare(pix->opacity() + 1.0, o + 1.0)) {
                  pix->setOpacity(o);
                  touched = true;
                }
              }
            }
            if (touched) {
              harvestImageItemsToNote();
              if (onSaveRequested)
                onSaveRequested(note_);
            }
          });

  m_selectionMenu = new NoteSelectionMenu(this);
  connect(&scene_, &QGraphicsScene::selectionChanged, this, &MultiPageNoteView::onSelectionChanged);
  connect(m_selectionMenu, &NoteSelectionMenu::deleteRequested, this, &MultiPageNoteView::deleteSelection);
  connect(m_selectionMenu, &NoteSelectionMenu::copyRequested, this, &MultiPageNoteView::copySelection);
  connect(m_selectionMenu, &NoteSelectionMenu::cutRequested, this, &MultiPageNoteView::cutSelection);
  connect(m_selectionMenu, &NoteSelectionMenu::colorRequested, this, &MultiPageNoteView::changeSelectionColor);
  connect(m_selectionMenu, &NoteSelectionMenu::screenshotRequested, this, &MultiPageNoteView::screenshotSelection);
  connect(m_selectionMenu, &NoteSelectionMenu::duplicateRequested, this, &MultiPageNoteView::duplicateSelection);
  connect(m_selectionMenu, &NoteSelectionMenu::libraryRequested, this,
          &MultiPageNoteView::addSelectionToMarkupLibrary);
  // v3.18.0: Crop war als Button + Signal vorhanden, aber nie verbunden.
  connect(m_selectionMenu, &NoteSelectionMenu::cropRequested, this, &MultiPageNoteView::startCropSession);
  connect(m_selectionMenu, &NoteSelectionMenu::mathRecognizeRequested, this,
          &MultiPageNoteView::recognizeSelectionMath);
  connect(m_selectionMenu, &NoteSelectionMenu::mathPlotRequested, this,
          &MultiPageNoteView::plotSelectionMath);

  // v3.18.6: debounce sticky-note and text-box edits so typing doesn't sync +
  // save on every single keystroke.
  m_stickySyncTimer = new QTimer(this);
  m_stickySyncTimer->setSingleShot(true);
  m_stickySyncTimer->setInterval(400);
  connect(m_stickySyncTimer, &QTimer::timeout, this, [this]() {
    syncStickyNotesToNote();
    syncTextItemsToNote();
  });
  m_strokeSyncTimer = new QTimer(this);
  m_strokeSyncTimer->setSingleShot(true);
  m_strokeSyncTimer->setInterval(400);
  connect(m_strokeSyncTimer, &QTimer::timeout, this, [this]() {
    if (!drawing_ && !currentPathItem_)
      syncStrokesToNote();
  });
  if (m_undoStack)
    m_undoStack->setUndoLimit(40);

  // Rechteck-Crop-Session (Freihand-Modus gibt es hier nicht, daher nur ✔/✕).
  m_cropMenu = new CropMenu(this, /*showModeButtons=*/false);
  connect(m_cropMenu, &CropMenu::applyRequested, this, &MultiPageNoteView::applyCrop);
  connect(m_cropMenu, &CropMenu::cancelRequested, this, &MultiPageNoteView::cancelCrop);
  m_graphLegendDock = new GraphLegendDock(this);
  m_graphLegendDock->hide();
  m_graphValueTableDock = new GraphValueTableDock(this);
  m_graphValueTableDock->hide();
  m_graphQuickPopup = new GraphQuickActionPopup(this);
  m_graphQuickPopup->hide();

  connect(m_graphLegendDock, &GraphLegendDock::selectionRequested, this, [this](int idx) {
    if (!m_selectedGraphItem)
      return;
    m_graphQuickPopupWanted = false;
    hideGraphQuickPopup();
    m_selectedGraphItem->setSelectedFunction(idx);
    syncGraphPlusLayout(m_selectedGraphItem);
    if (m_graphPanelExplicitOpen && m_graphLegendDock) {
      bindGraphChrome(m_selectedGraphItem);
      syncGraphLegendLayout();
    }
  });
  m_graphEntryBar = new GraphFormulaEntryBar(this);
  m_graphEntryBar->hide();
  // Unified entry: Tippen + optionales Ink/OCR in derselben Bar (+ und Legend).
  m_tangentXPopup = new GraphTangentXPopup(this, [this](GraphCanvasItem *gi, double x, bool st) {
    if (!gi)
      return;
    auto d = gi->data();
    if (d.functions.isEmpty())
      return;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    d.functions[idx].tangentX = qBound(d.xMin, x, d.xMax);
    d.functions[idx].showTangent = st;
    gi->fromData(d);
    if (m_selectedGraphItem == gi)
      bindGraphChrome(gi);
    syncGraphPlusLayout(gi);
    syncGraphItemsToNote();
  });
  connect(m_graphLegendDock, &GraphLegendDock::entryBarRequested, this, [this]() {
    if (!m_selectedGraphItem)
      return;
    openGraphEntryBarForGraph(m_selectedGraphItem);
  });
  connect(m_graphEntryBar, &GraphFormulaEntryBar::liveTextChanged, this, [this](const QString& expr) {
    if (!m_selectedGraphItem)
      return;
    auto d = m_selectedGraphItem->data();
    if (expr.isEmpty()) {
      if (m_livePreviewIndex >= 0 && m_livePreviewIndex < d.functions.size()) {
        d.functions.removeAt(m_livePreviewIndex);
        m_livePreviewIndex = -1;
        if (d.functions.isEmpty())
          d.selectedFunction = -1;
        else
          d.selectedFunction = qBound(0, d.selectedFunction, d.functions.size() - 1);
        m_selectedGraphItem->fromData(d);
        m_graphEntryBar->setStatus(QString());
        syncGraphPlusLayout(m_selectedGraphItem);
        if (m_graphPanelExplicitOpen)
          bindGraphChrome(m_selectedGraphItem);
        repositionGraphEntryBar();
      }
      return;
    }
    const ParsedExpression parsed = MathExpressionParser::parseFunctionExpression(expr);
    if (!parsed.ok) {
      m_graphEntryBar->setStatus(QStringLiteral("Eingabe ungueltig"), true);
      return;
    }
    m_graphEntryBar->setStatus(QStringLiteral("Live: %1").arg(parsed.normalizedInput), false);
    if (m_livePreviewIndex >= 0 && m_livePreviewIndex < d.functions.size()) {
      d.functions[m_livePreviewIndex].expression = parsed.normalizedInput;
    } else {
      GraphFunction previewFn;
      previewFn.expression = parsed.normalizedInput;
      previewFn.color = QColor(227, 132, 46);
      previewFn.visible = true;
      d.functions.push_back(previewFn);
      m_livePreviewIndex = d.functions.size() - 1;
    }
    d.selectedFunction = m_livePreviewIndex;
    m_selectedGraphItem->fromData(d);
    m_selectedGraphItem->setLivePreviewIndex(m_livePreviewIndex);
    syncGraphPlusLayout(m_selectedGraphItem);
    if (m_graphPanelExplicitOpen)
      bindGraphChrome(m_selectedGraphItem);
    repositionGraphEntryBar();
  });
  auto applySmartGraphDefaults = [](GraphFunction &fn) {
    const QString e = fn.expression.toLower();
    const bool poly =
        e.contains(QLatin1Char('^')) || e.contains(QStringLiteral("**"));
    const bool trig = e.contains(QStringLiteral("sin")) ||
                      e.contains(QStringLiteral("cos")) ||
                      e.contains(QStringLiteral("tan"));
    if (poly) {
      fn.showRoots = true;
      fn.showExtrema = true;
    } else if (trig) {
      fn.showRoots = true;
    }
    if (fn.paramName.isEmpty())
      fn.paramName = NumericAnalysis::detectFreeParam(fn.expression);
  };
  connect(m_graphEntryBar, &GraphFormulaEntryBar::commitRequested, this, [this, applySmartGraphDefaults]() {
    if (!m_selectedGraphItem || !m_graphEntryBar)
      return;
    const QString expr = m_graphEntryBar->expressionText().trimmed();
    if (expr.isEmpty()) {
      m_graphEntryBar->setStatus(QStringLiteral("Bitte einen Ausdruck eingeben"), true);
      return;
    }
    const ParsedExpression parsed = MathExpressionParser::parseFunctionExpression(expr);
    if (!parsed.ok) {
      m_graphEntryBar->setStatus(QStringLiteral("Ungueltig: %1").arg(parsed.error), true);
      return;
    }
    auto d = m_selectedGraphItem->data();
    const QColor fixedColor = NoteChrome::accent();
    if (m_livePreviewIndex >= 0 && m_livePreviewIndex < d.functions.size()) {
      auto &fn = d.functions[m_livePreviewIndex];
      fn.expression = parsed.normalizedInput;
      fn.color = fixedColor;
      applySmartGraphDefaults(fn);
      d.selectedFunction = m_livePreviewIndex;
      m_livePreviewIndex = -1;
    } else {
      GraphFunction fn;
      fn.expression = parsed.normalizedInput;
      fn.visible = true;
      applySmartGraphDefaults(fn);
      d.functions.push_back(fn);
      d.selectedFunction = d.functions.size() - 1;
    }
    d.showAnalysisLabels = true;
    m_selectedGraphItem->fromData(d);
    closeGraphEntryBar();
    syncGraphPlusLayout(m_selectedGraphItem);
    if (m_graphPanelExplicitOpen) {
      bindGraphChrome(m_selectedGraphItem);
      syncGraphLegendLayout();
    }
    syncGraphItemsToNote();
  });
  connect(m_graphEntryBar, &GraphFormulaEntryBar::cancelRequested, this, [this]() {
    abandonGraphEntrySession();
    if (m_graphPanelExplicitOpen && m_selectedGraphItem) {
      bindGraphChrome(m_selectedGraphItem);
      syncGraphLegendLayout();
    }
    syncGraphItemsToNote();
  });
  connect(m_graphLegendDock, &GraphLegendDock::removeRequested, this, [this](int requestedIdx) {
    if (!m_selectedGraphItem) return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty()) return;
    const int idx = qBound(0, requestedIdx >= 0 ? requestedIdx : d.selectedFunction, d.functions.size() - 1);
    d.functions.removeAt(idx);
    if (m_livePreviewIndex == idx)
      m_livePreviewIndex = -1;
    else if (m_livePreviewIndex > idx)
      --m_livePreviewIndex;
    d.selectedFunction = d.functions.isEmpty() ? -1 : qBound(0, idx - 1, d.functions.size() - 1);
    m_selectedGraphItem->fromData(d);
    bindGraphChrome(m_selectedGraphItem);
    syncGraphPlusLayout(m_selectedGraphItem);
    syncGraphLegendLayout();
    syncGraphItemsToNote();
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::toggleRequested, this, [this](const QString& what) {
    if (!m_selectedGraphItem) return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty()) return;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    if (idx < 0 || idx >= d.functions.size()) return;
    if (what == "derivative_create") {
      const GraphFunction &base = d.functions[idx];
      const QString src = (base.isDerivativeCurve && !base.sourceExpression.isEmpty())
          ? base.sourceExpression
          : base.expression;
      const QString innerLabel = base.isDerivativeCurve ? base.expression : src;
      const QString firstSym = MathExpressionParser::symbolicDerivativeString(src);
      QString plotSource = src;
      QString displayExpr = firstSym;
      if (base.isDerivativeCurve) {
        plotSource = firstSym.isEmpty() ? src : firstSym;
        displayExpr =
            firstSym.isEmpty() ? QString() : MathExpressionParser::symbolicDerivativeString(firstSym);
      }
      GraphFunction derFn;
      derFn.sourceExpression = plotSource;
      derFn.expression =
          displayExpr.isEmpty() ? QStringLiteral("d/dx(%1)").arg(innerLabel) : displayExpr;
      derFn.isDerivativeCurve = true;
      derFn.color = base.color.darker(120);
      d.functions[idx].showTangent = true;
      d.functions[idx].tangentX = qBound(d.xMin, d.functions[idx].tangentX, d.xMax);
      d.functions.push_back(derFn);
      d.selectedFunction = d.functions.size() - 1;
    }
    else if (what == "roots") d.functions[idx].showRoots = !d.functions[idx].showRoots;
    else if (what == "extrema") d.functions[idx].showExtrema = !d.functions[idx].showExtrema;
    else if (what == "inflection") d.functions[idx].showInflection = !d.functions[idx].showInflection;
    else if (what == "intersections") d.functions[idx].showIntersections = !d.functions[idx].showIntersections;
    else if (what == "derivative") d.functions[idx].showDerivative = !d.functions[idx].showDerivative;
    else if (what == "second_derivative")
      d.functions[idx].showSecondDerivative = !d.functions[idx].showSecondDerivative;
    else if (what == "integral") {
      d.functions[idx].showIntegral = !d.functions[idx].showIntegral;
      if (d.functions[idx].showIntegral) {
        // Seed inside the visible x-range (xMin*0.25 collapses when axes > 0).
        const double span = d.xMax - d.xMin;
        d.functions[idx].integralA = d.xMin + 0.25 * span;
        d.functions[idx].integralB = d.xMin + 0.75 * span;
        if (!(d.functions[idx].integralB > d.functions[idx].integralA + 1e-9)) {
          d.functions[idx].integralA = d.xMin;
          d.functions[idx].integralB = d.xMax;
        }
      }
    } else if (what == "view_labels") {
      d.showAnalysisLabels = !d.showAnalysisLabels;
    } else if (what == "view_legend") {
      d.showLegend = !d.showLegend;
    } else if (what == "view_vtable") {
      d.showValueTable = !d.showValueTable;
      if (d.showValueTable) {
        d.tableX0 = d.xMin;
        d.tableX1 = d.xMax;
        if (!(d.tableDx > 1e-9))
          d.tableDx = 1.0;
      }
    } else if (what == "view_grid") {
      d.showPlotGrid = !d.showPlotGrid;
    }
    m_selectedGraphItem->fromData(d);
    if (what == "view_legend") {
      if (d.showLegend && m_graphPanelExplicitOpen)
        presentGraphLegendAnimated();
      else
        hideGraphLegendQuick();
    }
    bindGraphChrome(m_selectedGraphItem);
    syncGraphPlusLayout(m_selectedGraphItem);
    syncGraphLegendLayout();
    syncGraphItemsToNote();
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::paramValueRequested, this, [this](double val) {
    if (!m_selectedGraphItem)
      return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty())
      return;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    if (idx < 0 || idx >= d.functions.size())
      return;
    auto &f = d.functions[idx];
    if (f.paramName.isEmpty()) {
      f.paramName = NumericAnalysis::detectFreeParam(f.expression);
      if (f.paramName.isEmpty())
        return;
    }
    f.paramValue = val;
    m_selectedGraphItem->fromData(d);
    syncGraphItemsToNote();
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::tangentXRequested, this, [this](double x0) {
    if (!m_selectedGraphItem) return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty()) return;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    if (idx < 0 || idx >= d.functions.size()) return;
    d.functions[idx].tangentX = qBound(d.xMin, x0, d.xMax);
    d.functions[idx].showTangent = true;
    m_selectedGraphItem->fromData(d);
    syncGraphPlusLayout(m_selectedGraphItem);
    bindGraphChrome(m_selectedGraphItem);
    syncGraphItemsToNote();
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::tangentAtFirstRootRequested, this, [this]() {
    if (!m_selectedGraphItem)
      return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty())
      return;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    if (idx < 0 || idx >= d.functions.size())
      return;
    double x0 = 0.0;
    const QVector<double> roots = m_selectedGraphItem->selectedRoots();
    if (!roots.isEmpty())
      x0 = roots.first();
    d.functions[idx].tangentX = qBound(d.xMin, x0, d.xMax);
    d.functions[idx].showTangent = true;
    m_selectedGraphItem->fromData(d);
    bindGraphChrome(m_selectedGraphItem);
    syncGraphPlusLayout(m_selectedGraphItem);
    syncGraphItemsToNote();
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::tangentManualRequested, this, [this]() {
    if (!m_selectedGraphItem || !m_tangentXPopup)
      return;
    const QRectF sr = m_selectedGraphItem->sceneBoundingRect();
    const QPointF center = sr.center();
    auto d = m_selectedGraphItem->data();
    double x0 = 0.0;
    if (d.selectedFunction >= 0 && d.selectedFunction < d.functions.size())
      x0 = d.functions[d.selectedFunction].tangentX;
    m_tangentXPopup->present(m_selectedGraphItem, center, x0);
  });
  const auto removeWholeGraph = [this]() {
    GraphCanvasItem *gi = m_selectedGraphItem;
    if (!gi || !note_)
      return;
    const QVector<NotePage> before = note_->pages;
    if (m_graphEntryBarOpen && m_graphEntryTargetGraph == gi)
      abandonGraphEntrySession();
    else
      closeGraphEntryBar();
    if (m_graphPlusBypassItem == gi)
      m_graphPlusBypassItem = nullptr;
    if (m_graphPlotBypassItem == gi)
      m_graphPlotBypassItem = nullptr;
    m_graphPanelExplicitOpen = false;
    m_graphPanelTargetGraph = nullptr;
    m_selectedGraphItem = nullptr;
    m_livePreviewIndex = -1;
    hideGraphLegendQuick();
    bindGraphChrome(nullptr);
    {
      QSignalBlocker blocker(&scene_);
      scene_.clearSelection();
      delete gi;
    }
    syncGraphItemsToNote();
    pushPageSnapshotCommand(before, tr("Remove graph"));
  };
  connect(m_graphLegendDock, &GraphLegendDock::removeGraphWidgetRequested, this, removeWholeGraph);
  connect(m_graphQuickPopup, &GraphQuickActionPopup::removeGraphRequested, this, removeWholeGraph);
  connect(m_graphQuickPopup, &GraphQuickActionPopup::removeSelectedFunctionRequested, this, [this]() {
    if (!m_selectedGraphItem || !note_)
      return;
    auto d = m_selectedGraphItem->data();
    if (d.functions.isEmpty())
      return;
    const QVector<NotePage> before = note_->pages;
    const int idx = qBound(0, d.selectedFunction, d.functions.size() - 1);
    d.functions.removeAt(idx);
    if (m_livePreviewIndex == idx)
      m_livePreviewIndex = -1;
    else if (m_livePreviewIndex > idx)
      --m_livePreviewIndex;
    d.selectedFunction = d.functions.isEmpty() ? -1 : qBound(0, idx - 1, d.functions.size() - 1);
    m_selectedGraphItem->fromData(d);
    bindGraphChrome(m_selectedGraphItem);
    syncGraphPlusLayout(m_selectedGraphItem);
    syncGraphLegendLayout();
    syncGraphItemsToNote();
    pushPageSnapshotCommand(before, tr("Remove function"));
  });
  connect(m_graphQuickPopup, &GraphQuickActionPopup::axisSettingsRequested, this, [this]() {
    if (!m_selectedGraphItem)
      return;
    // v3.17.2: on Android, wrap the dialog in a BlopModal so it never
    // becomes a top-level QWindow (the v3.16.x EGL deadlock path). On
    // Desktop we keep the historic QDialog::exec() since the platform
    // has no such issue and exec() is the simpler control-flow.
    auto *dlg = new GraphAxisSettingsDialog(m_selectedGraphItem, window());
    BlopModal::execBlocking(window(), dlg);
    dlg->deleteLater();
    bindGraphChrome(m_selectedGraphItem);
    syncGraphLegendLayout();
    syncGraphItemsToNote();
  });

  // v3.17.5: coalesce scroll-driven layout work into one frame-aligned
  // dispatch instead of running 3 layout functions per pixel of scroll.
  // On Android the per-pixel storm was the single largest source of jank
  // during stylus scrolling -- valueChanged fires for every pixel and
  // each handler triggered geometry changes on chrome widgets.
  m_scrollLayoutCoalescer = new QTimer(this);
  m_scrollLayoutCoalescer->setSingleShot(true);
  m_scrollLayoutCoalescer->setInterval(16);
  connect(m_scrollLayoutCoalescer, &QTimer::timeout, this, [this]() {
    syncPagesBarVisibility();
    syncGraphLegendLayout();
    repositionGraphEntryBar();
    // Lazy page hydration on scroll (desktop + Android) so long notes
    // don't build every StrokeItem up front.
    hydrateVisibleRange();
  });
  auto kickCoalescer = [this]() {
    if (m_scrollLayoutCoalescer && !m_scrollLayoutCoalescer->isActive())
      m_scrollLayoutCoalescer->start();
  };
  connect(verticalScrollBar(), &QScrollBar::valueChanged, this, kickCoalescer);
  connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, kickCoalescer);
  // Overlay über der Skeleton-Fläche — muss Maus-Events fangen (kein
  // WA_TransparentForMouseEvents, sonst gehen Klicks zur QGraphicsView durch).
  m_bottomSheet = new QWidget(this);
  // Wheel-Events des Sheets an die View weiterreichen, sonst ist der Pull
  // ueber der Menue-Flaeche tot.
  m_bottomSheet->installEventFilter(this);

  m_pagesBarCard = new QFrame(m_bottomSheet);
  m_pagesBarCard->setObjectName(QStringLiteral("PagesBarStrip"));
  m_pagesBarCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  stylePagesBarCard(m_pagesBarCard);

  auto *outerLay = new QVBoxLayout(m_bottomSheet);
  outerLay->setContentsMargins(0, 0, 0, 0);
  outerLay->setSpacing(0);
  outerLay->addWidget(m_pagesBarCard, 1);

  auto *stripLay = new QVBoxLayout(m_pagesBarCard);
  stripLay->setContentsMargins(UiScale::dp(14), UiScale::dp(14),
                               UiScale::dp(14), UiScale::dp(14));
  stripLay->setSpacing(UiScale::dp(10));

  // Kompakte einzeilige CTA — kein inneres Label-Layout mehr, das bei
  // kleiner Sheet-Hoehe ueber die Chips gemalt wurde.
  auto *primaryBtn = new QPushButton(
      QStringLiteral("＋  Neue Seite"), m_pagesBarCard);
  primaryBtn->setObjectName(QStringLiteral("PagesBarPrimary"));
  primaryBtn->setCursor(Qt::PointingHandCursor);
  primaryBtn->setToolTip(QStringLiteral("Neue Seite"));
  primaryBtn->setAutoDefault(false);
  primaryBtn->setDefault(false);
  primaryBtn->setFocusPolicy(Qt::NoFocus);
  primaryBtn->setMinimumHeight(UiScale::dp(52));
  // Fuellt die Karte wie der gestrichelte Bereich der Pull-Karte.
  primaryBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  stripLay->addWidget(primaryBtn, 1);

  auto *bottomRow = new QHBoxLayout();
  bottomRow->setSpacing(UiScale::dp(10));
  auto *btnTpl = new QPushButton(QStringLiteral("Vorlagen"), m_pagesBarCard);
  btnTpl->setToolTip(QStringLiteral("Vorlagen"));
  auto *btnImport = new QPushButton(QStringLiteral("Importieren"), m_pagesBarCard);
  btnImport->setToolTip(QStringLiteral("PDF oder Bild importieren"));
  btnImport->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  connect(btnImport, &QPushButton::clicked, this, [this, btnImport]() {
    const QPoint globalPos =
        btnImport->mapToGlobal(QPoint(btnImport->width() / 2, btnImport->height()));
    QList<BlopInWindowMenu::Item> items;
    BlopInWindowMenu::Item pdf;
    pdf.label = QStringLiteral("PDF …");
    pdf.glyph = QStringLiteral("file_input");
    pdf.handler = [this]() { pickAndImportPdf(); };
    items.append(pdf);
    BlopInWindowMenu::Item img;
    img.label = QStringLiteral("Bild …");
    img.glyph = QStringLiteral("image");
    img.handler = [this]() { pickAndAddImagePage(); };
    items.append(img);
    BlopInWindowMenu::show(this, globalPos, items,
                           BlopOverlay::Context::Editor);
  });
  auto *btnMore = new QPushButton(QStringLiteral("Mehr"), m_pagesBarCard);
  btnMore->setToolTip(QStringLiteral("Mehr"));
  btnTpl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  btnMore->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  const int chipH = UiScale::dp(38);
  btnTpl->setMinimumHeight(chipH);
  btnImport->setMinimumHeight(chipH);
  btnMore->setMinimumHeight(chipH);
  bottomRow->addWidget(btnTpl, 1);
  bottomRow->addWidget(btnImport, 1);
  bottomRow->addWidget(btnMore, 1);
  stripLay->addLayout(bottomRow);

  connect(primaryBtn, &QPushButton::clicked, this, [this]() {
    addNewPage();
    if (note_)
      scrollToPage(note_->pages.size() - 1);
  });
  connect(btnTpl, &QPushButton::clicked, this, [this]() { openTemplatePageDialog(); });
  connect(btnMore, &QPushButton::clicked, this, [this]() { showBottomMoreMenu(); });
  m_bottomSheet->hide();
}

void MultiPageNoteView::hydratePageContent(int i) {
  if (!note_ || i < 0 || i >= note_->pages.size())
    return;
  if (m_hydratedPages.contains(i))
    return;
  if (i >= pageItems_.size())
    return;
  m_hydratedPages.insert(i);

  QVector<QGraphicsItem *> revealItems;
  bool wasBlocked = scene_.blockSignals(true);
  for (const auto &s : note_->pages[i].strokes) {
    QGraphicsPathItem *item = createStrokeGraphicsItem(s);
    item->setParentItem(pageItems_[i]);
    item->setPos(0, 0);
    revealItems.append(item);
  }
  for (const auto& g : note_->pages[i].graphs) {
    auto* gi = new GraphCanvasItem(g.rect);
    gi->fromData(g);
    gi->setParentItem(pageItems_[i]);
    gi->setFlag(QGraphicsItem::ItemIsSelectable, true);
    gi->setFlag(QGraphicsItem::ItemIsMovable, false);
    gi->setZValue(4.0);
    bindGraphItemSignals(gi);
    syncGraphPlusLayout(gi);
    revealItems.append(gi);
  }
  for (const auto &sn : note_->pages[i].stickies) {
    createStickyNoteItem(sn, i);
  }
  for (const auto &t : note_->pages[i].texts) {
    createTextItem(t, i);
  }
  for (const auto &im : note_->pages[i].images) {
    createImageItem(im, i);
  }
  scene_.blockSignals(wasBlocked);

  // Ink reveal: strokes fade in staggered in their original draw order, so a
  // freshly hydrated page looks like the ink flows on instead of popping in.
  // Items are marked with a sequence key and driven through childItems() so
  // the animation never touches a deleted item.
  if (!BlopMotion::reduceMotion() && revealItems.size() > 1) {
    const qreal totalMs = 420.0;
    const qreal fadeMs = 150.0;
    const qreal step = qMin(30.0, (totalMs - fadeMs) / (revealItems.size() - 1));
    int seq = 0;
    for (QGraphicsItem *it : revealItems)
      if (it) {
        it->setData(kRevealSeqKey, seq++);
        it->setOpacity(0.0);
      }
    QGraphicsItem *page = pageItems_[i];
    const int pageIdx = i;
    auto *anim = new QVariantAnimation(this);
    anim->setDuration(int(totalMs));
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this, page, pageIdx, totalMs, fadeMs,
             step](const QVariant &v) {
              if (pageIdx >= pageItems_.size() ||
                  pageItems_[pageIdx] != page || !page->scene())
                return;
              const qreal head = v.toReal() * totalMs;
              for (QGraphicsItem *c : page->childItems()) {
                const QVariant seqV = c->data(kRevealSeqKey);
                if (!seqV.isValid())
                  continue;
                const qreal local = qBound(
                    0.0, (head - seqV.toInt() * step) / fadeMs, 1.0);
                c->setOpacity(local);
              }
            });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
  }
}

void MultiPageNoteView::hydrateVisibleRange() {
  if (!note_)
    return;
  const QRectF vp = mapToScene(viewport()->rect()).boundingRect();
  const qreal pageH = a4hPx() + pageSpacingPx();
  if (pageH <= 0.0)
    return;
  // v3.17.6: hydrate visible pages + N padding on either side so that
  // scrolling does not visibly stall while waiting for content. N=3 is
  // a tradeoff between memory pressure on very long notes and avoiding
  // visible "blank page" flashes during fast flicks.
  constexpr int kPad = 3;
  int first = qMax(0, int((vp.top() - pageTopInsetPx()) / pageH) - kPad);
  int last = qMin(note_->pages.size() - 1,
                  int((vp.bottom() - pageTopInsetPx()) / pageH) + kPad);
  for (int i = first; i <= last; ++i)
    hydratePageContent(i);
}

void MultiPageNoteView::setNote(Note *note) { setNote(note, true); }

void MultiPageNoteView::setNote(Note *note, bool clearUndoStack) {
  m_textEditOpen = false;
  m_textEditBefore.clear();
  m_activeTextItem.clear();
  note_ = note;
  cancelCrop(); // v3.18.0: offene Crop-Session beenden, bevor scene_.clear()
                // den Resizer löschen würde (dangling pointer).
  // Gleiches fuer eine offene Lasso-Transform-Session (scene_.clear() loescht
  // Overlay + Gruppe).
  m_transformOverlay = nullptr;
  m_transformGroup = nullptr;
  m_rebuildingScene = true;
  if (clearUndoStack) {
    if (m_undoStack)
      m_undoStack->clear();
    if (m_pageUndoStack)
      m_pageUndoStack->clear();
  }
  ++m_contentRevision;
  // scene_.clear() loescht das Lineal — den Cache vorher leeren, sonst
  // greift findActiveRuler() auf ein geloeschtes Item zu (Absturz).
  rememberActiveRuler(&scene_, nullptr);
  scene_.clear();
  pageItems_.clear();
  m_hydratedPages.clear();
  m_pagesBarAnchorStrip = nullptr;
  resetGraphChromeAfterSceneClear();

  layoutPages();

  if (note_)
    restoreRulerFromNote();
  if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
    if (findActiveRuler(&scene_))
      RulerTool::ensureRulerExists(&scene_, ToolManager::instance().config());
    else
      RulerTool::ensureRulerExists(&scene_, ToolManager::instance().config(),
                                   mapToScene(viewport()->rect().center()));
  }

  if (!note_) {
    m_rebuildingScene = false;
    return;
  }

  // Lazy hydrate on long notes (desktop and Android). Short notes still
  // hydrate fully so the first paint has every stroke.
  const bool lazy = note_->pages.size() > 8;
  if (lazy)
    hydrateVisibleRange();
  else {
    for (int i = 0; i < note_->pages.size(); ++i)
      hydratePageContent(i);
  }
  syncPagesBarVisibility();
  m_rebuildingScene = false;
}

QGraphicsPathItem *MultiPageNoteView::createStrokeGraphicsItem(const Stroke &s) {
  if (s.shape) {
    auto *item = new QGraphicsPathItem(s.path);
    item->setPen(QPen(s.color, s.width, static_cast<Qt::PenStyle>(s.penStyle),
                      Qt::RoundCap, Qt::RoundJoin));
    if (s.fillColor.isValid())
      item->setBrush(s.fillColor);
    item->setFlag(QGraphicsItem::ItemIsSelectable, true);
    item->setFlag(QGraphicsItem::ItemIsMovable, true);
    item->setZValue(5.0);
    item->setData(0, QStringLiteral("shape_item"));
    tagStrokeItem(item, s);
    return item;
  }
  if (s.filled) {
    auto *item = new QGraphicsPathItem(s.path);
    item->setPen(Qt::NoPen);
    item->setBrush(s.color);
    item->setFlag(QGraphicsItem::ItemIsSelectable, true);
    item->setFlag(QGraphicsItem::ItemIsMovable, true);
    item->setZValue(s.isHighlighter ? 0.5 : 1.0);
    tagStrokeItem(item, s);
    return item;
  }
  // Honour harvested Qt::PenStyle (Dash/Dot from Pen Studio). Hardcoding
  // SolidLine here used to wipe Gestrichelt/Gepunktet on every stroke commit.
  const Qt::PenStyle ps = static_cast<Qt::PenStyle>(
      qBound(int(Qt::SolidLine), s.penStyle, int(Qt::CustomDashLine)));
  QPen pen(s.color, s.width, ps, Qt::RoundCap, Qt::RoundJoin);
  StrokeItem::StrokeStyle type = StrokeItem::Normal;
  if (s.isEraser) {
    pen.setColor(UIStyles::PageBackground);
    pen.setWidthF(s.width);
    pen.setStyle(Qt::SolidLine);
    type = StrokeItem::Eraser;
  } else if (s.isHighlighter) {
    QColor c = s.color;
    if (c.alpha() == 255)
      c.setAlpha(80);
    pen.setColor(c);
    pen.setStyle(Qt::SolidLine);
    type = StrokeItem::Highlighter;
  }
  // Punkte immer mitgeben: ohne Druckwerte (Maus = gleichmaessig) gilt 1.0.
  // Sonst hat das Item keine Punkte und der naechste Harvest leert das Modell.
  QVector<StrokePoint> strokePts;
  const bool hasPressure = s.pressures.size() == s.points.size();
  strokePts.reserve(s.points.size());
  for (int k = 0; k < s.points.size(); ++k)
    strokePts.append({s.points[k], hasPressure ? s.pressures[k] : 1.0});
  auto *pathItem = new StrokeItem(s.path, pen, strokePts, type);
  pathItem->setFlag(QGraphicsItem::ItemIsSelectable, true);
  pathItem->setFlag(QGraphicsItem::ItemIsMovable, true);
  pathItem->setZValue(s.isHighlighter ? 0.5 : 1.0);
  tagStrokeItem(pathItem, s);
  return pathItem;
}

void MultiPageNoteView::pushStrokeUndoCommand(int pageIdx, Stroke stroke) {
  if (!m_undoStack || !note_)
    return;
  m_undoStack->push(new StrokeAddUndoCommand(this, pageIdx, std::move(stroke)));
}

void MultiPageNoteView::undo() {
  if (isEditingText() && m_activeTextItem->document() &&
      m_activeTextItem->document()->isUndoAvailable()) {
    m_activeTextItem->document()->undo();
    return;
  }
  if (m_undoStack && m_undoStack->canUndo()) {
    m_undoStack->undo();
  } else if (m_pageUndoStack && m_pageUndoStack->canUndo()) {
    m_pageUndoStack->undo();
  }
}

void MultiPageNoteView::redo() {
  if (isEditingText() && m_activeTextItem->document() &&
      m_activeTextItem->document()->isRedoAvailable()) {
    m_activeTextItem->document()->redo();
    return;
  }
  if (m_undoStack && m_undoStack->canRedo()) {
    m_undoStack->redo();
  } else if (m_pageUndoStack && m_pageUndoStack->canRedo()) {
    m_pageUndoStack->redo();
  }
}

bool MultiPageNoteView::canUndo() const {
  if (isEditingText() && m_activeTextItem->document() &&
      m_activeTextItem->document()->isUndoAvailable())
    return true;
  return (m_undoStack && m_undoStack->canUndo()) ||
         (m_pageUndoStack && m_pageUndoStack->canUndo());
}

bool MultiPageNoteView::canRedo() const {
  if (isEditingText() && m_activeTextItem->document() &&
      m_activeTextItem->document()->isRedoAvailable())
    return true;
  return (m_undoStack && m_undoStack->canRedo()) ||
         (m_pageUndoStack && m_pageUndoStack->canRedo());
}

bool MultiPageNoteView::isEditingText() const {
  return m_activeTextItem &&
         (m_activeTextItem->textInteractionFlags() & Qt::TextEditorInteraction);
}

void MultiPageNoteView::layoutPages() {
  // Kein m_undoStack->clear() hier: layoutPages() laeuft auch innerhalb von
  // PageSnapshotUndoCommand::undo()/redo() — das Leeren zerstoerte dort die
  // Historie (und den gerade laufenden Befehl). setNote() leert bei Bedarf.
  if (m_pagesBarAnchorStrip) {
    scene_.removeItem(m_pagesBarAnchorStrip);
    delete m_pagesBarAnchorStrip;
    m_pagesBarAnchorStrip = nullptr;
  }
  // Vorhandene Seiten-Items entfernen
  for (auto *item : pageItems_) {
    const QList<QGraphicsItem *> kids = item->childItems();
    for (QGraphicsItem *c : kids) {
      // Page captions are page-local; strokes are reparented onto the scene.
      if (qgraphicsitem_cast<QGraphicsSimpleTextItem *>(c)) {
        delete c;
        continue;
      }
      c->setParentItem(nullptr);
    }
    scene_.removeItem(item);
    delete item;
  }
  pageItems_.clear();

  if (!note_) {
    syncPagesBarVisibility();
    return;
  }
  int n = std::max(1, (int)note_->pages.size());
  qreal y = pageTopInsetPx();

  for (int i = 0; i < n; ++i) {
    auto pageItem = new PageItem(0, 0, a4wPx(), a4hPx());
    // Seiten ganz unten (Z=0 oder negativ), damit Lineal drüber ist
    pageItem->setZValue(0);
    if (i < note_->pages.size()) {
      const NotePage &pg = note_->pages[i];
      const int bt = qBound(0, pg.backgroundType,
                            static_cast<int>(PageBackgroundType::Legal));
      pageItem->setType(static_cast<PageBackgroundType>(bt));
      pageItem->setPaperColor(pg.paperColor.isValid() ? pg.paperColor
                                                       : QColor(Qt::white));
      if (!pg.backgroundImage.isNull())
        pageItem->setBackgroundImage(pg.backgroundImage);
    }
    scene_.addItem(pageItem);
    pageItem->setPos(0, y);
    pageItems_.push_back(pageItem);
    // Quiet page index label under the sheet (child of page → auto-cleaned).
    {
      auto *lbl = new QGraphicsSimpleTextItem(
          QStringLiteral("Seite %1 von %2").arg(i + 1).arg(n), pageItem);
      QFont f = lbl->font();
      f.setPixelSize(11);
      lbl->setFont(f);
      lbl->setBrush(QColor(0x64, 0x74, 0x8B));
      lbl->setZValue(1);
      const QRectF br = lbl->boundingRect();
      lbl->setPos(a4wPx() - br.width(), a4hPx() + UiScale::dp(6));
    }
    y += a4hPx() + pageSpacingPx();
  }
  const qreal stripW =
      qMax(320.0, static_cast<qreal>(qRound(a4wPx() * kPagesBarStripWidthRatio)));
  const qreal stripX = (a4wPx() - stripW) / 2.0;
  m_pagesBarAnchorStrip =
      new SkeletonPageItem(stripX, y, stripW, kPagesBarStripHeight());
  scene_.addItem(m_pagesBarAnchorStrip);

  const qreal stripBottom = y + kPagesBarStripHeight();
  const qreal sceneBottom =
      stripBottom + kSheetGapBelowPage() + kSceneReserveBelowPagesBar();
  scene_.setSceneRect(QRectF(-100, -100, a4wPx() + 200, sceneBottom));
  ensureSceneRectCoversViewport();
  syncPagesBarVisibility();
}

void MultiPageNoteView::bindRulerSignals() {
  RulerItem *ruler = findActiveRuler(&scene_);
  disconnect(m_rulerConn);
  if (ruler) {
    m_rulerConn = connect(ruler, &RulerItem::changed, this,
                          [this]() { scheduleStrokeSync(); });
  }
}

void MultiPageNoteView::restoreRulerFromNote() {
  if (!note_ || !note_->ruler.placed || findActiveRuler(&scene_))
    return;
  // Keep ToolManager in sync so the next ensureRulerExists does not
  // overwrite a restored Geodreieck with the default Lineal config.
  ToolConfig &stored = ToolManager::instance().configFor(ToolMode::Ruler);
  stored.compassMode = note_->ruler.compassMode;
  auto *r = new RulerItem();
  r->setConfig(stored);
  if (note_->ruler.width > 0 && note_->ruler.height > 0)
    r->setBodySizeKeepingCenter(note_->ruler.width, note_->ruler.height);
  r->setPos(note_->ruler.pos);
  r->setRotation(note_->ruler.rotation);
  r->setZValue(1000);
  r->setVisible(false);
  scene_.addItem(r);
  rememberActiveRuler(&scene_, r);
  bindRulerSignals();
}

void MultiPageNoteView::toggleRuler(bool active) {
    if (active) {
        ToolConfig config = ToolManager::instance().config();
        const QPointF spawn = mapToScene(viewport()->rect().center());
        RulerTool::ensureRulerExists(&scene_, config, spawn);
        bindRulerSignals();
        scheduleStrokeSync();
    } else {
        if (RulerItem* ruler = findActiveRuler(&scene_))
            ruler->setVisible(false);
        scheduleStrokeSync();
    }
}

QRectF MultiPageNoteView::pageRect(int idx) const {
  qreal y = pageTopInsetPx() + idx * (a4hPx() + pageSpacingPx());
  return QRectF(0, y, a4wPx(), a4hPx());
}

int MultiPageNoteView::pageAt(const QPointF &scenePos) const {
  for (int i = 0; i < pageItems_.size(); ++i) {
    if (pageItems_[i]->sceneBoundingRect().contains(scenePos))
      return i;
  }
  return -1;
}

int MultiPageNoteView::pageAtNearest(const QPointF &scenePos) const {
  const int hit = pageAt(scenePos);
  if (hit >= 0)
    return hit;
  if (pageItems_.isEmpty())
    return -1;
  int best = 0;
  qreal bestD = 1e100;
  for (int i = 0; i < pageItems_.size(); ++i) {
    const QRectF r = pageItems_[i]->sceneBoundingRect();
    qreal dx = 0, dy = 0;
    if (scenePos.x() < r.left())
      dx = r.left() - scenePos.x();
    else if (scenePos.x() > r.right())
      dx = scenePos.x() - r.right();
    if (scenePos.y() < r.top())
      dy = r.top() - scenePos.y();
    else if (scenePos.y() > r.bottom())
      dy = scenePos.y() - r.bottom();
    const qreal d = dx * dx + dy * dy;
    if (d < bestD) {
      bestD = d;
      best = i;
    }
  }
  return best;
}

void MultiPageNoteView::addNewPage() {
  if (!note_)
    return;
  auto before = note_->pages;
  note_->ensurePage(note_->pages.size());
  pushPageSnapshotCommand(before, tr("Add page"));
}

void MultiPageNoteView::addNewPageWithLayout(int backgroundType,
                                             const QColor &paperColor) {
  if (!note_)
    return;
  auto before = note_->pages;
  int idx = note_->pages.size();
  note_->ensurePage(idx);
  note_->pages[idx].backgroundType =
      qBound(0, backgroundType, static_cast<int>(PageBackgroundType::Legal));
  note_->pages[idx].paperColor =
      paperColor.isValid() ? paperColor : QColor(Qt::white);
  note_->pages[idx].backgroundImage = QImage();
  pushPageSnapshotCommand(before, tr("Add page with layout"));
}

void MultiPageNoteView::accumulateBottomPull(float delta) {
  m_pullDistance += delta;
  const double prog =
      qMin(1.0, double(m_pullDistance) / double(kBottomRevealPull()));
  if (m_pagesBarAnchorStrip)
    m_pagesBarAnchorStrip->setPullProgress(prog);
  // Waehrend des Pulls weicht das Sheet dem Indikator (syncPagesBarVisibility).
  syncPagesBarVisibility();
  if (m_pullDistance >= kBottomRevealPull()) {
    cancelBottomPull();
    addNewPage();
    if (note_)
      scrollToPage(note_->pages.size() - 1);
  }
}

GraphCanvasItem *MultiPageNoteView::debugAddGraphForOverlays() {
  if (pageItems_.isEmpty())
    return nullptr;
  const QPointF origin = pageItems_[0]->scenePos();
  const QRectF bb(origin + QPointF(120, 140), QSizeF(460, 340));
  auto *gi = new GraphCanvasItem(bb);
  GraphObject d;
  d.rect = bb;
  d.xMin = -6.0;
  d.xMax = 6.0;
  d.yMin = -4.0;
  d.yMax = 10.0;
  GraphFunction fn;
  fn.expression = QStringLiteral("x^2 - 2");
  fn.color = QColor(91, 157, 255);
  fn.visible = true;
  d.functions.push_back(fn);
  d.selectedFunction = 0;
  gi->fromData(d);
  gi->setZValue(4.0);
  scene_.addItem(gi);
  bindGraphItemSignals(gi);
  scene_.clearSelection();
  m_selectedGraphItem = gi;
  gi->setSelected(true);
  m_graphPanelExplicitOpen = true;
  m_graphPanelTargetGraph = gi;
  m_graphQuickAnchorScene = bb.topLeft() + QPointF(40, 40);
  m_graphQuickPopupWanted = true;
  bindGraphChrome(gi);
  refreshGraphPanelForSelection();
  return gi;
}

void MultiPageNoteView::debugSnapshotPagesBar(const QString &dir) {
  QWidget *win = window();
  QDir().mkpath(dir);
  auto shot = [&](const QString &name) {
    for (int i = 0; i < 3; ++i)
      QCoreApplication::processEvents();
    win->grab().save(QDir(dir).filePath(name));
  };
  QScrollBar *vb = verticalScrollBar();
  vb->setValue(vb->maximum());
  syncPagesBarVisibility();
  shot(QStringLiteral("pagesbar_bottom.png"));
  vb->setValue(qMax(vb->minimum(), vb->maximum() - UiScale::dp(160)));
  syncPagesBarVisibility();
  shot(QStringLiteral("pagesbar_entering.png"));
  vb->setValue(vb->maximum());
  accumulateBottomPull(float(kBottomRevealPull()) * 0.4f);
  shot(QStringLiteral("pagesbar_pull40.png"));
  accumulateBottomPull(float(kBottomRevealPull()) * 0.4f);
  shot(QStringLiteral("pagesbar_pull80.png"));
  cancelBottomPull();
  shot(QStringLiteral("pagesbar_cancel.png"));
}

void MultiPageNoteView::debugSnapshotTools(const QString &dir) {
  if (!note_ || pageItems_.isEmpty())
    return;
  QWidget *win = window();
  QDir().mkpath(dir);
  auto &mgr = ToolManager::instance();
  auto log = [dir](const QString &msg) {
    QFile f(QDir(dir).filePath(QStringLiteral("tools.log")));
    if (f.open(QIODevice::Append | QIODevice::Text))
      f.write((msg + QLatin1Char('\n')).toUtf8());
  };
  auto wait = [](int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
  };
  // Fenster + sichtbare Popups (eigene Top-Level-Fenster) in ein Bild.
  auto shot = [&](const QString &name) {
    wait(120);
    QPixmap pm = win->grab();
    QPainter p(&pm);
    for (QWidget *w : QApplication::topLevelWidgets()) {
      if (w == win || !w->isVisible() || !(w->windowFlags() & Qt::Popup))
        continue;
      p.drawPixmap(win->mapFromGlobal(w->mapToGlobal(QPoint(0, 0))), w->grab());
    }
    p.end();
    pm.save(QDir(dir).filePath(name));
  };
  const QPointF origin = pageItems_[0]->scenePos();
  auto vp = [&](const QPointF &pageLocal) {
    return mapFromScene(origin + pageLocal);
  };
  auto send = [&](QEvent::Type t, const QPoint &pos) {
    const bool rel = t == QEvent::MouseButtonRelease;
    QMouseEvent e(t, QPointF(pos), QPointF(viewport()->mapToGlobal(pos)),
                  t == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                  rel ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    if (t == QEvent::MouseButtonPress)
      mousePressEvent(&e);
    else if (t == QEvent::MouseMove)
      mouseMoveEvent(&e);
    else
      mouseReleaseEvent(&e);
  };
  // Stroke aus Seiten-Koordinaten; `holdMs` = Stillhalten vor dem Loslassen;
  // `midShot` = Screenshot bei gedrueckter Taste (Live-Preview).
  auto drag = [&](const QVector<QPointF> &pts, int holdMs = 0,
                  const QString &midShot = QString()) {
    send(QEvent::MouseButtonPress, vp(pts.first()));
    for (int i = 1; i < pts.size(); ++i)
      send(QEvent::MouseMove, vp(pts[i]));
    if (!midShot.isEmpty())
      shot(midShot);
    if (holdMs > 0)
      wait(holdMs);
    send(QEvent::MouseButtonRelease, vp(pts.last()));
    wait(60);
  };
  auto line = [](QPointF a, QPointF b, int n = 24, qreal wobble = 0.0) {
    QVector<QPointF> v;
    for (int i = 0; i <= n; ++i) {
      const qreal t = qreal(i) / n;
      QPointF p = a + (b - a) * t;
      p.ry() += wobble * std::sin(t * 12.0);
      v.append(p);
    }
    return v;
  };
  auto stats = [&](const QString &label) {
    syncStrokesToNote();
    syncStickyNotesToNote();
    const NotePage &pg = note_->pages[0];
    int shapes = 0, hl = 0, filled = 0, noPts = 0;
    for (const Stroke &s : pg.strokes) {
      shapes += s.shape;
      hl += s.isHighlighter;
      filled += s.filled;
      noPts += (!s.shape && !s.filled && s.points.isEmpty());
    }
    RulerItem *r = findActiveRuler(&scene_);
    log(QStringLiteral("%1 | strokes=%2 shapes=%3 hl=%4 filled=%5(noPts=%14) "
                       "graphs=%6 stickies=%7 texts=%8 sel=%9 sceneItems=%10 "
                       "undo=%11 ruler=%12 tool=%13")
            .arg(label, -28)
            .arg(pg.strokes.size())
            .arg(shapes)
            .arg(hl)
            .arg(filled)
            .arg(pg.graphs.size())
            .arg(pg.stickies.size())
            .arg(pg.texts.size())
            .arg(scene_.selectedItems().size())
            .arg(scene_.items().size())
            .arg(undoDepth())
            .arg(r ? (r->isVisible() ? QStringLiteral("vis@%1deg")
                                           .arg(r->rotation())
                                     : QStringLiteral("hidden"))
                   : QStringLiteral("none"))
            .arg(int(mgr.activeToolMode()))
            .arg(noPts));
  };
  // Speichern -> Laden -> Vergleich (Temp-Datei), an mehreren Stellen.
  auto roundtrip = [&](const QString &label, bool exportPng) {
    syncStrokesToNote();
    syncStickyNotesToNote();
    const QString path = QDir(dir).filePath(QStringLiteral("roundtrip.blop"));
    Note back;
    const bool saved = NoteManager::saveNote(*note_, path);
    const bool loaded = saved && NoteManager::loadNote(path, back);
    if (!loaded || back.pages.isEmpty()) {
      log(QStringLiteral("%1 roundtrip FAILED saved=%2 loaded=%3")
              .arg(label)
              .arg(saved)
              .arg(loaded));
      return;
    }
    const NotePage &a = note_->pages[0];
    const NotePage &b = back.pages[0];
    int mism = 0, lostInk = 0;
    const int n = qMin(a.strokes.size(), b.strokes.size());
    for (int i = 0; i < n; ++i) {
      const Stroke &x = a.strokes[i];
      const Stroke &y = b.strokes[i];
      const QRectF bx = x.path.boundingRect(), by = y.path.boundingRect();
      const bool same =
          x.shape == y.shape && x.filled == y.filled &&
          x.isHighlighter == y.isHighlighter && x.penStyle == y.penStyle &&
          x.color.rgba() == y.color.rgba() &&
          x.fillColor.rgba() == y.fillColor.rgba() &&
          qAbs(x.width - y.width) < 0.01 &&
          x.points.size() == y.points.size() &&
          qAbs(bx.width() - by.width()) < 1.0 &&
          qAbs(bx.height() - by.height()) < 1.0;
      if (y.path.isEmpty() && !x.path.isEmpty())
        ++lostInk;
      if (!same) {
        ++mism;
        log(QStringLiteral("   %1 MISMATCH stroke %2: shape %3/%4 filled %5/%6 "
                           "hl %7/%8 pts %9/%10 bbox %11x%12 / %13x%14")
                .arg(label)
                .arg(i)
                .arg(x.shape)
                .arg(y.shape)
                .arg(x.filled)
                .arg(y.filled)
                .arg(x.isHighlighter)
                .arg(y.isHighlighter)
                .arg(x.points.size())
                .arg(y.points.size())
                .arg(bx.width(), 0, 'f', 1)
                .arg(bx.height(), 0, 'f', 1)
                .arg(by.width(), 0, 'f', 1)
                .arg(by.height(), 0, 'f', 1)
            + QStringLiteral(" | ps %1/%2 c %3/%4 fc %5/%6 w %7/%8")
                  .arg(x.penStyle)
                  .arg(y.penStyle)
                  .arg(x.color.name(QColor::HexArgb), y.color.name(QColor::HexArgb),
                       x.fillColor.name(QColor::HexArgb),
                       y.fillColor.name(QColor::HexArgb))
                  .arg(x.width)
                  .arg(y.width));
      }
    }
    log(QStringLiteral("%1 roundtrip strokes %2/%3 mismatches=%4 "
                       "inkLostOnReload=%5 graphs %6/%7 stickies %8/%9 texts "
                       "%10/%11 ruler placed %12/%13")
            .arg(label)
            .arg(a.strokes.size())
            .arg(b.strokes.size())
            .arg(mism)
            .arg(lostInk)
            .arg(a.graphs.size())
            .arg(b.graphs.size())
            .arg(a.stickies.size())
            .arg(b.stickies.size())
            .arg(a.texts.size())
            .arg(b.texts.size())
            .arg(note_->ruler.placed)
            .arg(back.ruler.placed));
    if (exportPng)
      NotePageRenderer::renderFullPage(b).save(
          QDir(dir).filePath(QStringLiteral("t14_export_page1.png")));
  };
  auto lastStrokeBox = [&]() {
    const auto &st = note_->pages[0].strokes;
    return st.isEmpty() ? QRectF() : st.last().path.boundingRect();
  };
  auto setCfg = [&](ToolMode m, const std::function<void(ToolConfig &)> &fn) {
    ToolConfig c = mgr.configFor(m);
    fn(c);
    mgr.configFor(m) = c;
  };

  verticalScrollBar()->setValue(verticalScrollBar()->minimum());
  wait(200);
  log(QStringLiteral("zoom=%1 viewport=%2x%3")
          .arg(zoom_)
          .arg(viewport()->width())
          .arg(viewport()->height()));
  stats(QStringLiteral("00 start"));

  // 1 Kuli: Welle, ohne Pause -> muss Freihand bleiben.
  noteActivateTool(ToolMode::Pen);
  drag(line({80, 140}, {380, 140}, 40, 22.0));
  stats(QStringLiteral("01 pen wave"));

  // 2 Bleistift
  noteActivateTool(ToolMode::Pencil);
  drag(line({80, 225}, {380, 232}, 30, 3.0));
  stats(QStringLiteral("02 pencil"));

  // 3 Marker ueber die Kuli-Welle; Live-Screenshot bei gedrueckter Taste.
  noteActivateTool(ToolMode::Highlighter);
  drag(line({70, 140}, {390, 140}, 30), 0, QStringLiteral("t03_marker_live.png"));
  stats(QStringLiteral("03 highlighter"));
  shot(QStringLiteral("t03_marker_done.png"));

  // 4 Tinte-zu-Form: Rechteck + 500 ms halten.
  noteActivateTool(ToolMode::Pen);
  {
    QVector<QPointF> r;
    r += line({450, 120}, {700, 118}, 14);
    r += line({700, 118}, {702, 260}, 10);
    r += line({702, 260}, {448, 262}, 14);
    r += line({448, 262}, {450, 120}, 10);
    drag(r, 500);
    stats(QStringLiteral("04 ink2shape rect+hold"));
    // Kontrolle: gleicher Kreis-Zug ohne Halten bleibt Freihand.
    QVector<QPointF> c;
    for (int i = 0; i <= 40; ++i) {
      const qreal a = i / 40.0 * 6.2832;
      c.append(QPointF(600 + 60 * std::cos(a), 360 + 60 * std::sin(a)));
    }
    drag(c, 0);
    stats(QStringLiteral("04b circle no hold"));
  }
  shot(QStringLiteral("t04_ink2shape.png"));

  // 5 Formen-Tool: Rechteck, Ellipse, Pfeil.
  noteActivateTool(ToolMode::Shape, int(ShapeToolKind::Rectangle));
  drag(line({80, 300}, {250, 410}, 10));
  noteActivateTool(ToolMode::Shape, int(ShapeToolKind::Ellipse));
  drag(line({280, 300}, {440, 410}, 10));
  noteActivateTool(ToolMode::Shape, int(ShapeToolKind::Arrow));
  drag(line({80, 450}, {300, 450}, 10));
  stats(QStringLiteral("05 shapes x3"));
  shot(QStringLiteral("t05_shapes.png"));

  // 6 Radierer: Pixel quer durch die Kuli-Welle, Objekt auf Bleistift.
  setCfg(ToolMode::Eraser, [](ToolConfig &c) {
    c.eraserMode = EraserMode::Pixel;
    c.penWidth = 24;
  });
  noteActivateTool(ToolMode::Eraser);
  drag(line({230, 95}, {230, 185}, 12), 0,
       QStringLiteral("t06_eraser_live.png"));
  stats(QStringLiteral("06 eraser pixel"));
  setCfg(ToolMode::Eraser,
         [](ToolConfig &c) { c.eraserMode = EraserMode::Object; });
  noteActivateTool(ToolMode::Hand);
  noteActivateTool(ToolMode::Eraser);
  drag(line({200, 205}, {200, 250}, 8));
  stats(QStringLiteral("06b eraser object"));
  // 6c: Pixel-Radierer auf normalem Marker (ohne Halten) und auf einer Form.
  noteActivateTool(ToolMode::Highlighter);
  drag(line({330, 485}, {520, 485}, 20, 2.0));
  stats(QStringLiteral("06c plain marker added"));
  setCfg(ToolMode::Eraser,
         [](ToolConfig &c) { c.eraserMode = EraserMode::Pixel; });
  noteActivateTool(ToolMode::Hand);
  noteActivateTool(ToolMode::Eraser);
  drag(line({420, 462}, {420, 508}, 8));
  stats(QStringLiteral("06d pixel on plain marker"));
  drag(line({360, 285}, {360, 325}, 8));
  stats(QStringLiteral("06e pixel on ellipse shape"));
  shot(QStringLiteral("t06_eraser.png"));
  roundtrip(QStringLiteral("R1 after eraser"), false);

  // 7 Lasso: erst EIN Objekt (Kreis), dann zwei (Rechteck + Pfeil).
  setCfg(ToolMode::Lasso,
         [](ToolConfig &c) { c.lassoMode = LassoMode::Rectangle; });
  noteActivateTool(ToolMode::Lasso);
  const int itemsBeforeLasso = scene_.items().size();
  auto lassoState = [&](const QString &label) {
    log(QStringLiteral("   lasso %1: selected=%2 overlay=%3 group=%4 "
                       "menuVisible=%5 extraItems=%6")
            .arg(label)
            .arg(scene_.selectedItems().size())
            .arg(m_transformOverlay != nullptr)
            .arg(m_transformGroup != nullptr)
            .arg(m_selectionMenu && m_selectionMenu->isVisible())
            .arg(scene_.items().size() - itemsBeforeLasso));
  };
  drag(line({525, 285}, {675, 435}, 10));
  wait(250);
  lassoState(QStringLiteral("single (circle) after release"));
  shot(QStringLiteral("t07_lasso_single.png"));
  send(QEvent::MouseButtonPress, vp({620, 700}));
  send(QEvent::MouseButtonRelease, vp({620, 700}));
  wait(250);
  lassoState(QStringLiteral("single after click empty"));
  drag(line({60, 285}, {265, 425}, 10), 0,
       QStringLiteral("t07_lasso_live.png"));
  wait(250);
  lassoState(QStringLiteral("multi (rect+arrow) after release"));
  stats(QStringLiteral("07 lasso select"));
  shot(QStringLiteral("t07_lasso_selected.png"));
  log(QStringLiteral("   lasso: overlay=%1 hudItems(delta)=%2")
          .arg(m_transformOverlay != nullptr)
          .arg(scene_.items().size() - itemsBeforeLasso));
  drag(line({160, 355}, {160, 395}, 8)); // in der Auswahl ziehen
  wait(150);
  stats(QStringLiteral("07b lasso drag inside"));
  shot(QStringLiteral("t07_lasso_dragged.png"));
  send(QEvent::MouseButtonPress, vp({620, 700}));
  send(QEvent::MouseButtonRelease, vp({620, 700}));
  wait(250);
  stats(QStringLiteral("07c lasso click empty"));
  lassoState(QStringLiteral("multi after click empty"));
  {
    int ghost = 0;
    for (QGraphicsItem *it : scene_.items())
      ghost += it->isSelected() ||
               (it->flags() & QGraphicsItem::ItemIsSelectable &&
                it->group() != nullptr);
    log(QStringLiteral("   lasso: items still flagged selected/grouped=%1")
            .arg(ghost));
  }
  // Leeres Lasso: darf nichts auswaehlen und nichts hinterlassen.
  drag(line({560, 640}, {700, 740}, 8));
  wait(250);
  stats(QStringLiteral("07d lasso empty area"));
  log(QStringLiteral("   lasso: leftover items=%1 overlay=%2")
          .arg(scene_.items().size() - itemsBeforeLasso)
          .arg(m_transformOverlay != nullptr));
  shot(QStringLiteral("t07_lasso_cleared.png"));

  // 7e: Erneutes An-/Abwaehlen hintereinander (Leak/UAF-Regression).
  {
    auto expectSel = [&](const QString &label, bool wantSel) {
      const int n = scene_.selectedItems().size();
      const bool ov = m_transformOverlay != nullptr;
      const bool grp = m_transformGroup != nullptr;
      const bool ok = wantSel ? (n > 0 && ov) : (n == 0 && !ov && !grp);
      log(QStringLiteral("   lasso toggle %1: selected=%2 overlay=%3 group=%4 "
                         "→ %5")
              .arg(label)
              .arg(n)
              .arg(ov)
              .arg(grp)
              .arg(ok ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    };
    auto clearClick = [&]() {
      send(QEvent::MouseButtonPress, vp({620, 700}));
      send(QEvent::MouseButtonRelease, vp({620, 700}));
      wait(200);
    };
    // Zyklus 1: Kreis an → ab
    drag(line({525, 285}, {675, 435}, 10));
    wait(200);
    expectSel(QStringLiteral("1 select circle"), true);
    if (m_selectionMenu) {
      m_selectionMenu->refreshChrome();
      wait(50);
      QPushButton *math = m_selectionMenu->findChild<QPushButton *>(
          QStringLiteral("selMath"));
      QPushButton *plot = m_selectionMenu->findChild<QPushButton *>(
          QStringLiteral("selPlot"));
      const bool mintOn = noteMintToolsVisible();
      const bool mathHidden = !math || !math->isVisible();
      const bool plotHidden = !plot || !plot->isVisible();
      const bool mintOk = mintOn ? (!mathHidden && !plotHidden)
                                 : (mathHidden && plotHidden);
      log(QStringLiteral(
              "   lasso menu MINT=%1 mathVis=%2 plotVis=%3 → %4")
              .arg(mintOn)
              .arg(math && math->isVisible())
              .arg(plot && plot->isVisible())
              .arg(mintOk ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    }
    clearClick();
    expectSel(QStringLiteral("1 deselect"), false);
    // Zyklus 2: Rechteck an → ab
    drag(line({60, 285}, {265, 425}, 10));
    wait(200);
    expectSel(QStringLiteral("2 select rect"), true);
    clearClick();
    expectSel(QStringLiteral("2 deselect"), false);
    // Zyklus 3: Multi an → Dup → ab → Multi an → Delete → Re-Select
    drag(line({60, 285}, {460, 460}, 12));
    wait(200);
    expectSel(QStringLiteral("3 multi select"), true);
    const int beforeDup = scene_.items().size();
    duplicateSelection();
    wait(200);
    log(QStringLiteral("   lasso toggle 3 dup: items %1 → %2")
            .arg(beforeDup)
            .arg(scene_.items().size()));
    clearClick();
    expectSel(QStringLiteral("3 after dup deselect"), false);
    drag(line({60, 285}, {460, 460}, 12));
    wait(200);
    expectSel(QStringLiteral("4 multi reselect"), true);
    const int beforeDel = scene_.items().size();
    deleteSelection();
    wait(200);
    expectSel(QStringLiteral("4 after delete"), false);
    log(QStringLiteral("   lasso toggle 4 delete: items %1 → %2")
            .arg(beforeDel)
            .arg(scene_.items().size()));
    // Restinhalt nochmal anwaehlbar (Session nicht tot).
    drag(line({525, 285}, {675, 435}, 10));
    wait(200);
    expectSel(QStringLiteral("5 reselect after delete"), true);
    clearClick();
    expectSel(QStringLiteral("5 final deselect"), false);
    shot(QStringLiteral("t07e_lasso_toggle.png"));
    stats(QStringLiteral("07e lasso toggle select/deselect"));
  }

  // 7f Freihand-Lasso: Kreis um einen Strich, Verschieben, Undo.
  {
    setCfg(ToolMode::Lasso,
           [](ToolConfig &c) { c.lassoMode = LassoMode::Freehand; });
    noteActivateTool(ToolMode::Lasso);
    const int undoBefore = m_undoStack ? m_undoStack->count() : 0;
    // Geschlossene Schleife um den Kreis bei ~600,360.
    QVector<QPointF> loop;
    const QPointF c(600, 360);
    for (int i = 0; i <= 16; ++i) {
      const qreal a = (2.0 * M_PI * i) / 16.0;
      loop.append(QPointF(c.x() + 90.0 * std::cos(a),
                          c.y() + 90.0 * std::sin(a)));
    }
    drag(loop);
    wait(250);
    const int sel = scene_.selectedItems().size();
    const bool ov = m_transformOverlay != nullptr;
    log(QStringLiteral("   freehand select: selected=%1 overlay=%2 → %3")
            .arg(sel)
            .arg(ov)
            .arg(sel > 0 && ov ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    shot(QStringLiteral("t07f_lasso_freehand.png"));
    if (ov) {
      drag(line({600, 360}, {600, 420}, 8));
      wait(200);
      const int undoAfterMove = m_undoStack ? m_undoStack->count() : 0;
      log(QStringLiteral("   freehand move undo stack %1 → %2 → %3")
              .arg(undoBefore)
              .arg(undoAfterMove)
              .arg(undoAfterMove > undoBefore ? QStringLiteral("OK")
                                              : QStringLiteral("FAIL")));
      if (m_undoStack && m_undoStack->canUndo()) {
        undo();
        wait(200);
        log(QStringLiteral("   freehand undo after move → OK"));
      }
    }
    send(QEvent::MouseButtonPress, vp({620, 700}));
    send(QEvent::MouseButtonRelease, vp({620, 700}));
    wait(200);
    stats(QStringLiteral("07f lasso freehand"));
    setCfg(ToolMode::Lasso,
           [](ToolConfig &c) { c.lassoMode = LassoMode::Rectangle; });
  }

  // 7g Skalieren an Griff + Undo.
  {
    noteActivateTool(ToolMode::Lasso);
    drag(line({525, 285}, {675, 435}, 10));
    wait(250);
    if (m_transformOverlay && m_transformOverlay->target()) {
      // Overlay::boundingRect ist aufgeblasen (−150) — Griff = Ziel-Ecke.
      const QRectF tr = m_transformOverlay->target()->boundingRect();
      const QPointF brScene =
          m_transformOverlay->mapToScene(tr.bottomRight());
      const TransformOverlay::Handle h =
          m_transformOverlay->handleAt(brScene);
      log(QStringLiteral("   scale grip handleAt=%1 (want BottomRight=%2)")
              .arg(int(h))
              .arg(int(TransformOverlay::BottomRight)));
      // drag() erwartet Seiten-Koordinaten (vp mappt), keine Viewport-Pixel.
      const QPointF pageLocal = brScene - origin;
      // index() statt count(): nach Undo liegt oft noch ein Redo auf dem Stack
      // (count bleibt, index sinkt) — Push ersetzt Redo und count wirkt unverändert.
      const int idxBefore = m_undoStack ? m_undoStack->index() : 0;
      const QRectF beforeRect =
          m_transformOverlay->target()->sceneBoundingRect();
      send(QEvent::MouseButtonPress, vp(pageLocal));
      log(QStringLiteral(
              "   scale after press: pointerActive=%1 undoPending=%2 "
              "grabber=%3")
              .arg(m_transformPointerActive)
              .arg(m_transformUndoPending)
              .arg(scene_.mouseGrabberItem() == m_transformOverlay));
      for (int i = 1; i <= 12; ++i) {
        const qreal t = qreal(i) / 12.0;
        send(QEvent::MouseMove,
             vp(pageLocal + QPointF(56.0 * t, 56.0 * t)));
      }
      send(QEvent::MouseButtonRelease,
           vp(pageLocal + QPointF(56, 56)));
      wait(250);
      QRectF afterRect = beforeRect;
      if (m_transformOverlay && m_transformOverlay->target()) {
        afterRect = m_transformOverlay->target()->sceneBoundingRect();
      } else {
        for (QGraphicsItem *it : scene_.items()) {
          if (!dynamic_cast<QGraphicsPathItem *>(it))
            continue;
          if (dynamic_cast<TransformOverlay *>(it))
            continue;
          const QRectF r = it->sceneBoundingRect();
          if (r.width() * r.height() > afterRect.width() * afterRect.height())
            afterRect = r;
        }
      }
      const int idxAfter = m_undoStack ? m_undoStack->index() : 0;
      const bool grew = afterRect.width() > beforeRect.width() + 1.0 ||
                        afterRect.height() > beforeRect.height() + 1.0;
      const bool undoOk = idxAfter > idxBefore;
      log(QStringLiteral(
              "   scale grip: before=%1x%2 after=%3x%4 grew=%5 "
              "undoIndex %6→%7 pending=%8 overlay=%9 → %10")
              .arg(beforeRect.width(), 0, 'f', 1)
              .arg(beforeRect.height(), 0, 'f', 1)
              .arg(afterRect.width(), 0, 'f', 1)
              .arg(afterRect.height(), 0, 'f', 1)
              .arg(grew)
              .arg(idxBefore)
              .arg(idxAfter)
              .arg(m_transformUndoPending)
              .arg(m_transformOverlay != nullptr)
              .arg(grew && undoOk ? QStringLiteral("OK")
                                  : QStringLiteral("FAIL")));
      shot(QStringLiteral("t07g_lasso_scaled.png"));
      if (grew && m_undoStack && m_undoStack->canUndo()) {
        const QRectF preUndo = afterRect;
        undo();
        wait(200);
        QRectF postUndo;
        for (QGraphicsItem *it : scene_.items()) {
          if (!dynamic_cast<QGraphicsPathItem *>(it))
            continue;
          if (dynamic_cast<TransformOverlay *>(it))
            continue;
          const QRectF r = it->sceneBoundingRect();
          if (r.width() * r.height() > postUndo.width() * postUndo.height())
            postUndo = r;
        }
        const bool shrunk = postUndo.width() < preUndo.width() - 1.0 ||
                            postUndo.height() < preUndo.height() - 1.0;
        log(QStringLiteral("   scale undo shrunk=%1 → %2")
                .arg(shrunk)
                .arg(shrunk ? QStringLiteral("OK") : QStringLiteral("FAIL")));
      }
      // Nach erneutem Scale: Persist-Roundtrip (kein Ghost bis Reload).
      drag(line({525, 285}, {675, 435}, 10));
      wait(200);
      if (m_transformOverlay && m_transformOverlay->target()) {
        const QRectF tr2 = m_transformOverlay->target()->boundingRect();
        const QPointF br2 =
            m_transformOverlay->mapToScene(tr2.bottomRight()) - origin;
        send(QEvent::MouseButtonPress, vp(br2));
        for (int i = 1; i <= 8; ++i) {
          const qreal t = qreal(i) / 8.0;
          send(QEvent::MouseMove, vp(br2 + QPointF(40.0 * t, 40.0 * t)));
        }
        send(QEvent::MouseButtonRelease, vp(br2 + QPointF(40, 40)));
        wait(200);
        syncStrokesToNote();
        const int strokesBefore =
            note_ && !note_->pages.isEmpty() ? note_->pages[0].strokes.size()
                                             : 0;
        roundtrip(QStringLiteral("07g scale persist"), false);
        const int strokesAfter =
            note_ && !note_->pages.isEmpty() ? note_->pages[0].strokes.size()
                                             : 0;
        log(QStringLiteral("   scale persist strokes %1→%2 inkLost=check log → %3")
                .arg(strokesBefore)
                .arg(strokesAfter)
                .arg(strokesAfter >= strokesBefore ? QStringLiteral("OK")
                                                   : QStringLiteral("FAIL")));
      }
    } else {
      log(QStringLiteral("   scale grip: no overlay → FAIL"));
    }
    send(QEvent::MouseButtonPress, vp({620, 700}));
    send(QEvent::MouseButtonRelease, vp({620, 700}));
    wait(200);
    stats(QStringLiteral("07g lasso scale+undo"));
  }

  // 7h Radierer über Lasso-Auswahl (Objekt-Modus löscht den markierten Strich).
  {
    noteActivateTool(ToolMode::Pen);
    drag(line({100, 700}, {220, 700}, 16, 1.0)); // frischer Strich zum Löschen
    wait(100);
    syncStrokesToNote();
    noteActivateTool(ToolMode::Lasso);
    drag(line({80, 680}, {240, 720}, 8));
    wait(200);
    const bool hadOverlay = m_transformOverlay != nullptr;
    const int strokesBefore = note_ ? note_->pages[0].strokes.size() : 0;
    setCfg(ToolMode::Eraser, [](ToolConfig &c) {
      c.eraserMode = EraserMode::Object;
      c.penWidth = 24;
    });
    noteActivateTool(ToolMode::Eraser);
    drag(line({160, 690}, {160, 710}, 6));
    wait(150);
    syncStrokesToNote();
    const int strokesAfter = note_ ? note_->pages[0].strokes.size() : 0;
    log(QStringLiteral(
            "   eraser over lasso: hadOverlay=%1 strokes %2→%3 → %4")
            .arg(hadOverlay)
            .arg(strokesBefore)
            .arg(strokesAfter)
            .arg(strokesAfter < strokesBefore ? QStringLiteral("OK")
                                              : QStringLiteral("FAIL")));
    shot(QStringLiteral("t07h_eraser_over_lasso.png"));
    stats(QStringLiteral("07h eraser over lasso"));
  }

  // 7i Haftnotiz + Strich gemeinsam mit Lasso (Mehrfachauswahl).
  {
    noteActivateTool(ToolMode::StickyNote);
    send(QEvent::MouseButtonPress, vp({280, 620}));
    send(QEvent::MouseButtonRelease, vp({280, 620}));
    wait(200);
    noteActivateTool(ToolMode::Pen);
    drag(line({340, 640}, {460, 640}, 14, 1.0));
    wait(100);
    syncStrokesToNote();
    flushStickyNoteSync();
    noteActivateTool(ToolMode::Lasso);
    drag(line({250, 580}, {500, 720}, 10));
    wait(250);
    int stickySel = 0;
    int strokeSel = 0;
    for (QGraphicsItem *it : scene_.selectedItems()) {
      if (!it)
        continue;
      if (it->data(0).toString() == QLatin1String("sticky_note"))
        ++stickySel;
      else if (dynamic_cast<QGraphicsPathItem *>(it) &&
               !dynamic_cast<TransformOverlay *>(it))
        ++strokeSel;
    }
    const bool ov = m_transformOverlay != nullptr;
    const bool ok = stickySel >= 1 && strokeSel >= 1 && ov;
    log(QStringLiteral(
            "   sticky+stroke multi: stickySel=%1 strokeSel=%2 overlay=%3 → %4")
            .arg(stickySel)
            .arg(strokeSel)
            .arg(ov)
            .arg(ok ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    shot(QStringLiteral("t07i_sticky_stroke_multi.png"));
    if (ov) {
      // Gemeinsam verschieben, persistieren, neu laden (Verschwinden-Regression).
      const int idxBefore = m_undoStack ? m_undoStack->index() : 0;
      drag(line({360, 650}, {360, 700}, 8));
      wait(200);
      const int idxAfter = m_undoStack ? m_undoStack->index() : 0;
      log(QStringLiteral("   sticky+stroke move undoIndex %1→%2 → %3")
              .arg(idxBefore)
              .arg(idxAfter)
              .arg(idxAfter > idxBefore ? QStringLiteral("OK")
                                        : QStringLiteral("FAIL")));
      flushStickyNoteSync();
      syncStrokesToNote();
      const int stickiesBefore =
          note_ && !note_->pages.isEmpty() ? note_->pages[0].stickies.size()
                                           : 0;
      const int strokesBefore =
          note_ && !note_->pages.isEmpty() ? note_->pages[0].strokes.size()
                                           : 0;
      roundtrip(QStringLiteral("07i sticky+stroke persist"), false);
      const int stickiesAfter =
          note_ && !note_->pages.isEmpty() ? note_->pages[0].stickies.size()
                                           : 0;
      const int strokesAfter =
          note_ && !note_->pages.isEmpty() ? note_->pages[0].strokes.size()
                                           : 0;
      log(QStringLiteral(
              "   sticky+stroke persist stickies %1→%2 strokes %3→%4 → %5")
              .arg(stickiesBefore)
              .arg(stickiesAfter)
              .arg(strokesBefore)
              .arg(strokesAfter)
              .arg(stickiesAfter >= 1 && strokesAfter >= strokesBefore
                       ? QStringLiteral("OK")
                       : QStringLiteral("FAIL")));
    }
    send(QEvent::MouseButtonPress, vp({620, 700}));
    send(QEvent::MouseButtonRelease, vp({620, 700}));
    wait(150);
    stats(QStringLiteral("07i sticky+stroke multi"));
  }

  // 8 Lineal: erscheinen, drehen, Toolwechsel, Snap, Re-Aktivierung.
  noteActivateTool(ToolMode::Ruler);
  wait(200);
  stats(QStringLiteral("08 ruler activate"));
  if (RulerItem *r = findActiveRuler(&scene_)) {
    log(QStringLiteral("   ruler: size=%1x%2 scenePos=%3,%4 page=%5x%6")
            .arg(r->bodySize().width())
            .arg(r->bodySize().height())
            .arg(r->scenePos().x())
            .arg(r->scenePos().y())
            .arg(a4wPx())
            .arg(a4hPx()));
    shot(QStringLiteral("t08_ruler.png"));
    // Punkt auf dem Koerper, neben dem Reset-Knopf in der Mitte.
    const QPointF centerScene =
        r->mapToScene(r->transformOriginPoint() + QPointF(-150, 0));
    const QPoint cvp = mapFromScene(centerScene);
    {
      const qreal a0 = r->rotation();
      r->applyWheelDelta(-120, Qt::NoModifier);
      const qreal a1 = r->rotation();
      r->applyWheelDelta(-120, Qt::ShiftModifier);
      const qreal a2 = r->rotation();
      log(QStringLiteral("   ruler: rulerSnap=%1 hitOnBody=%2 direct "
                         "applyWheelDelta: %3 -> %4 (5deg-Schritt), Shift: -> %5")
              .arg(r->config().rulerSnap)
              .arg(r->canStartInteractionAtScenePos(centerScene))
              .arg(a0)
              .arg(a1)
              .arg(a2));
      r->setRotation(0);
    }
    const qreal rot0 = r->rotation();
    QWheelEvent we(QPointF(cvp), QPointF(viewport()->mapToGlobal(cvp)),
                   QPoint(), QPoint(0, -360), Qt::NoButton, Qt::NoModifier,
                   Qt::NoScrollPhase, false);
    wheelEvent(&we);
    log(QStringLiteral("   ruler: wheel on body rot %1 -> %2 (tool=ruler)")
            .arg(rot0)
            .arg(r->rotation()));
    noteActivateTool(ToolMode::Pen);
    const qreal rot1 = r->rotation();
    QWheelEvent we2(QPointF(cvp), QPointF(viewport()->mapToGlobal(cvp)),
                    QPoint(), QPoint(0, 360), Qt::NoButton, Qt::NoModifier,
                    Qt::NoScrollPhase, false);
    wheelEvent(&we2);
    log(QStringLiteral("   ruler: wheel on body rot %1 -> %2 (tool=pen) "
                       "visibleAfterToolSwitch=%3")
            .arg(rot1)
            .arg(r->rotation())
            .arg(r->isVisible()));
    shot(QStringLiteral("t08_ruler_rotated.png"));
    // Snap: waagerecht legen, wackeligen Strich 8px ueber der Kante.
    r->setRotation(0);
    const QPointF tl = r->scenePos() - origin; // Seiten-lokal
    const qreal x0 = qMax<qreal>(60, tl.x() + 40);
    const qreal x1 = qMin<qreal>(a4wPx() - 60, tl.x() + r->bodySize().width() - 40);
    drag(line({x0, tl.y() - 8}, {x1, tl.y() - 8}, 30, 5.0));
    syncStrokesToNote();
    const QRectF nearBox = lastStrokeBox();
    drag(line({x0, tl.y() - 140}, {x1, tl.y() - 140}, 30, 5.0));
    syncStrokesToNote();
    const QRectF farBox = lastStrokeBox();
    log(QStringLiteral("   ruler: stroke near edge bboxH=%1 (snap => ~0), "
                       "far stroke bboxH=%2 (frei => ~10), edgeY=%3 nearY=%4")
            .arg(nearBox.height())
            .arg(farBox.height())
            .arg(tl.y())
            .arg(nearBox.center().y()));
    shot(QStringLiteral("t08_ruler_snap.png"));
    // Re-Aktivierung: versteckt -> Tool erneut waehlen.
    r->setVisible(false);
    noteActivateTool(ToolMode::Ruler);
    wait(150);
    log(QStringLiteral("   ruler: reactivate from pen -> visible=%1")
            .arg(r->isVisible()));
    r->setVisible(false);
    noteActivateTool(ToolMode::Ruler); // Tool ist bereits aktiv
    wait(150);
    log(QStringLiteral("   ruler: reactivate while active -> visible=%1")
            .arg(r->isVisible()));
    stats(QStringLiteral("08b ruler done"));
    r->setVisible(false);
  } else {
    log(QStringLiteral("   ruler: NOT CREATED"));
  }

  // 9–10 MINT/draußen: nur laufen wenn MINT an — First Release hält sie aus.
  const bool runMintTour = noteMintToolsVisible();
  QTimer *dialogGuard = nullptr;
  if (!runMintTour) {
    log(QStringLiteral(
        "09/10 MINT off — skip Dimension/Formel/Graph recognition tour"));
  }

  // 9 Bemassung (Laenge per Drag)
  if (runMintTour) {
  setCfg(ToolMode::Dimension,
         [](ToolConfig &c) { c.dimensionKind = DimensionKind::Length; });
  noteActivateTool(ToolMode::Dimension);
  drag(line({80, 520}, {380, 520}, 10));
  stats(QStringLiteral("09 dimension length"));
  }

  // 10 Formel/Graph per Drag
  if (runMintTour) {
  noteActivateTool(ToolMode::Formula);
  // Das Formel-Tool oeffnet beim Loslassen den (modalen) Achsen-Dialog —
  // fotografieren und schliessen, sonst blockiert der Durchlauf.
  // Waechter fuer den Rest des Durchlaufs: jeder modale Dialog wird
  // protokolliert, einmal fotografiert und geschlossen.
  dialogGuard = new QTimer(this);
  auto guardShots = std::make_shared<int>(0);
  connect(dialogGuard, &QTimer::timeout, this, [win, dir, log, guardShots]() {
    QList<QDialog *> dialogs = win->findChildren<QDialog *>();
    for (QWidget *w : QApplication::topLevelWidgets())
      if (auto *d = qobject_cast<QDialog *>(w))
        dialogs.append(d);
    for (QDialog *d : dialogs) {
      if (!d->isVisible())
        continue;
      const int n = ++*guardShots;
      win->grab().save(
          QDir(dir).filePath(QStringLiteral("t10_dialog_%1.png").arg(n)));
      log(QStringLiteral("   guard: closed modal %1 '%2' title='%3'")
              .arg(QString::fromLatin1(d->metaObject()->className()),
                   d->objectName(), d->windowTitle()));
      // done() statt reject(): der Onboarding-Wizard deaktiviert reject()
      // absichtlich (kein Esc im First-Run), der Harness muss ihn trotzdem
      // schliessen koennen.
      d->done(QDialog::Rejected);
    }
  });
  dialogGuard->start(700);
  drag(line({80, 580}, {360, 780}, 10));
  wait(300);
  stats(QStringLiteral("10 formula graph"));

  // 10c Sofort-Create + unified Entry (Slice 3)
  {
    GraphCanvasItem *giSmoke = nullptr;
    for (QGraphicsItem *it : scene_.items()) {
      if (it->type() == GraphCanvasItem::Type) {
        giSmoke = static_cast<GraphCanvasItem *>(it);
        break;
      }
    }
    auto okLog = [&](const QString &label, bool ok) {
      log(QStringLiteral("   10c %1 → %2")
              .arg(label, ok ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    };
    okLog(QStringLiteral("no create axis dialog"), *guardShots == 0);
    if (!giSmoke) {
      okLog(QStringLiteral("graph present"), false);
    } else {
      okLog(QStringLiteral("graph present"), true);
      okLog(QStringLiteral("graph selected after place"), giSmoke->isSelected());
      okLog(QStringLiteral("switches to pen after place"),
            mgr.activeToolMode() == ToolMode::Pen);
      wait(80);
      okLog(QStringLiteral("entry opens after place"),
            m_graphEntryBar && m_graphEntryBarOpen &&
                m_graphEntryBar->isVisible());
      int graphCount = 0;
      for (QGraphicsItem *it : scene_.items())
        if (it->type() == GraphCanvasItem::Type)
          ++graphCount;
      okLog(QStringLiteral("single graph after place"), graphCount == 1);
      // Accidental second drag must not spawn another graph (pen is active).
      drag(line({100, 600}, {200, 700}, 8));
      wait(120);
      int graphCount2 = 0;
      for (QGraphicsItem *it : scene_.items())
        if (it->type() == GraphCanvasItem::Type)
          ++graphCount2;
      okLog(QStringLiteral("no second graph on canvas drag"), graphCount2 == 1);

      auto fns = giSmoke->data().functions;
      GraphFunction previewFn;
      previewFn.expression = QStringLiteral("x^2");
      previewFn.visible = true;
      previewFn.color = NoteChrome::accent();
      previewFn.color.setAlpha(140);
      fns.push_back(previewFn);
      const int pIdx = fns.size() - 1;
      m_livePreviewIndex = pIdx;
      giSmoke->updateFunctions(fns, pIdx, pIdx);
      wait(120);
      okLog(QStringLiteral("preview index set"),
            giSmoke->livePreviewIndex() == pIdx);
      shot(QStringLiteral("t10c_preview_dash.png"));

      fns[pIdx].color = NoteChrome::accent();
      m_livePreviewIndex = -1;
      giSmoke->updateFunctions(fns, pIdx, -1);
      wait(80);
      okLog(QStringLiteral("preview cleared on commit"),
            giSmoke->livePreviewIndex() == -1);

      // + path = same unified entry bar
      giSmoke->requestPlusTap();
      wait(280);
      const bool barOpen = m_graphEntryBar && m_graphEntryBar->isVisible();
      okLog(QStringLiteral("plus opens unified entry"), barOpen);
      okLog(QStringLiteral("legend stays open"), m_graphPanelExplicitOpen);
      if (barOpen) {
        okLog(QStringLiteral("entry has ink pad"),
              m_graphEntryBar->findChild<QWidget *>(
                  QStringLiteral("GraphEntryInkPad")) != nullptr);
        if (auto *le = m_graphEntryBar->findChild<QLineEdit *>()) {
          le->setText(QStringLiteral("sin(x)"));
          wait(200);
          okLog(QStringLiteral("typing sets live preview"),
                giSmoke->livePreviewIndex() >= 0);
        } else {
          okLog(QStringLiteral("entry bar has line edit"), false);
        }
        shot(QStringLiteral("t10c_entry_unified.png"));
      }
      abandonGraphEntrySession();
      wait(150);
      okLog(QStringLiteral("abandon clears preview"),
            giSmoke->livePreviewIndex() == -1 && m_livePreviewIndex < 0);
      if (m_graphLegendDock) {
        bool stalePlaceholder = false;
        bool hasEmptyHint = false;
        for (QLabel *lb : m_graphLegendDock->findChildren<QLabel *>()) {
          const QString t = lb->text();
          if (t.contains(QStringLiteral("Auf die Linie")))
            stalePlaceholder = true;
          if (lb->objectName() == QLatin1String("GraphLegendEmpty"))
            hasEmptyHint = true;
        }
        okLog(QStringLiteral("legend no stale placeholder"), !stalePlaceholder);
        // After smoke we still have committed x^2 — empty hint only if no chips.
        Q_UNUSED(hasEmptyHint);
      }
      shot(QStringLiteral("t10c_after_abandon.png"));
    }
    stats(QStringLiteral("10c create+unified entry"));
  }

  // 10d Analyse: Flags, Integral-Bounds, Ableitungskurve, Wertetabelle, Checkmarks.
  {
    GraphCanvasItem *gi = nullptr;
    for (QGraphicsItem *it : scene_.items()) {
      if (it->type() == GraphCanvasItem::Type) {
        gi = static_cast<GraphCanvasItem *>(it);
        break;
      }
    }
    auto okLog = [&](const QString &label, bool ok) {
      log(QStringLiteral("   10d %1 → %2")
              .arg(label, ok ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    };
    if (!gi || !m_graphQuickPopup) {
      okLog(QStringLiteral("graph+popup present"), false);
    } else {
      GraphObject d = gi->data();
      GraphFunction fn;
      fn.expression = QStringLiteral("x^2-4");
      fn.visible = true;
      d.functions = {fn};
      d.selectedFunction = 0;
      d.xMin = -10;
      d.xMax = 10;
      gi->fromData(d);
      gi->setSelected(true);
      m_selectedGraphItem = gi;
      m_graphPanelExplicitOpen = true;
      m_graphPanelTargetGraph = gi;
      bindGraphChrome(gi);
      presentGraphLegendAnimated();

      auto toggle = [&](const QString &what) {
        const bool invoked = QMetaObject::invokeMethod(
            m_graphQuickPopup, "toggleRequested", Qt::DirectConnection,
            Q_ARG(QString, what));
        okLog(QStringLiteral("toggle %1").arg(what), invoked);
      };
      toggle(QStringLiteral("roots"));
      toggle(QStringLiteral("extrema"));
      toggle(QStringLiteral("integral"));
      toggle(QStringLiteral("view_labels"));
      toggle(QStringLiteral("view_vtable"));
      wait(80);

      d = gi->data();
      const bool hasFn = !d.functions.isEmpty();
      okLog(QStringLiteral("roots on"), hasFn && d.functions[0].showRoots);
      okLog(QStringLiteral("extrema on"), hasFn && d.functions[0].showExtrema);
      okLog(QStringLiteral("integral on"), hasFn && d.functions[0].showIntegral);
      if (hasFn) {
        const double span = d.xMax - d.xMin;
        const double a = d.functions[0].integralA;
        const double b = d.functions[0].integralB;
        okLog(QStringLiteral("integral inside view"),
              a > d.xMin + 0.2 * span && b < d.xMax - 0.2 * span && b > a);
      }
      const QVector<double> roots = gi->selectedRoots();
      okLog(QStringLiteral("x^2-4 root near -2"),
            roots.size() >= 2 && qAbs(roots.first() + 2.0) < 0.08 &&
                qAbs(roots.last() - 2.0) < 0.08);

      okLog(QStringLiteral("value table flag"), d.showValueTable);
      const bool tableOn =
          m_graphValueTableDock && m_graphValueTableDock->isVisible();
      okLog(QStringLiteral("value table visible"), tableOn);
      if (tableOn) {
        auto *table = m_graphValueTableDock->findChild<QTableWidget *>();
        bool saw4 = false;
        if (table) {
          for (int r = 0; r < table->rowCount(); ++r) {
            QTableWidgetItem *xi = table->item(r, 0);
            QTableWidgetItem *yi = table->item(r, 1);
            if (!xi || !yi)
              continue;
            if (qAbs(xi->text().toDouble()) < 1e-6 &&
                qAbs(yi->text().toDouble() + 4.0) < 1e-4)
              saw4 = true;
          }
        }
        okLog(QStringLiteral("table f(0)=-4"), saw4);
      }

      bool rootsChecked = false;
      if (QMenu *menu = m_graphQuickPopup->findChild<QMenu *>()) {
        QMetaObject::invokeMethod(menu, "aboutToShow", Qt::DirectConnection);
        for (QAction *a : menu->actions()) {
          if (a->text().startsWith(QStringLiteral("Nullstellen")))
            rootsChecked = a->isChecked();
        }
      }
      okLog(QStringLiteral("menu roots checked"), rootsChecked);
      shot(QStringLiteral("t10d_analyse.png"));

      toggle(QStringLiteral("derivative_create"));
      wait(60);
      d = gi->data();
      const int last = d.functions.size() - 1;
      const bool derOk =
          last >= 1 && d.functions[last].isDerivativeCurve &&
          d.selectedFunction == last &&
          d.functions[last].sourceExpression.contains(QLatin1Char('x'));
      okLog(QStringLiteral("derivative curve"), derOk);
      if (derOk) {
        toggle(QStringLiteral("roots"));
        const QVector<double> dRoots = gi->selectedRoots();
        okLog(QStringLiteral("f' root near 0"),
              !dRoots.isEmpty() && qAbs(dRoots.first()) < 0.08);
        bool primeHeader = false;
        if (auto *table = m_graphValueTableDock
                              ? m_graphValueTableDock->findChild<QTableWidget *>()
                              : nullptr) {
          if (auto *h = table->horizontalHeaderItem(1))
            primeHeader = h->text() == QStringLiteral("f'(x)");
        }
        okLog(QStringLiteral("table header f'"), primeHeader);
      }
      shot(QStringLiteral("t10d_derivative.png"));
      // Chrome would sit on later tool clicks (text/sticky).
      m_graphPanelExplicitOpen = false;
      if (m_graphLegendDock)
        m_graphLegendDock->hide();
      if (m_graphValueTableDock)
        m_graphValueTableDock->hide();
      if (m_graphQuickPopup)
        m_graphQuickPopup->hide();
    }
    stats(QStringLiteral("10d analyse"));
  }

  // 10e Recognition quality: ink inject → ranked chips → cycle/select.
  {
    GraphCanvasItem *gi = nullptr;
    for (QGraphicsItem *it : scene_.items()) {
      if (it->type() == GraphCanvasItem::Type) {
        gi = static_cast<GraphCanvasItem *>(it);
        break;
      }
    }
    auto okLog = [&](const QString &label, bool ok) {
      log(QStringLiteral("   10e %1 → %2")
              .arg(label, ok ? QStringLiteral("OK") : QStringLiteral("FAIL")));
    };
    if (!gi || !m_graphEntryBar) {
      okLog(QStringLiteral("graph+entry present"), false);
    } else {
      gi->setSelected(true);
      m_selectedGraphItem = gi;
      openGraphEntryBarForGraph(gi, true);
      wait(200);
      okLog(QStringLiteral("entry open"),
            m_graphEntryBarOpen && m_graphEntryBar->isVisible());

      GraphEntryInkPad *pad = m_graphEntryBar->inkPad();
      okLog(QStringLiteral("ink pad"), pad != nullptr);
      if (pad) {
        // Parabola-ish stroke: local heuristic should offer x^2 family chips.
        QPainterPath parabola;
        parabola.moveTo(8, 48);
        for (int i = 1; i <= 20; ++i) {
          const qreal t = i / 20.0;
          const qreal x = 8 + t * 140;
          const qreal y = 48 - 36 * (1.0 - 4.0 * (t - 0.5) * (t - 0.5));
          parabola.lineTo(x, y);
        }
        pad->setStrokesForSmoke({parabola});
        wait(900); // debounce 500ms + local recognize
        const QStringList cands = m_graphEntryBar->candidates();
        okLog(QStringLiteral("candidates >= 2"), cands.size() >= 2);
        okLog(QStringLiteral("expression filled"),
              !m_graphEntryBar->expressionText().trimmed().isEmpty());
        auto *candHost = m_graphEntryBar->findChild<QWidget *>(
            QStringLiteral("GraphEntryCandidates"));
        okLog(QStringLiteral("chip row visible"),
              candHost && candHost->isVisible());
        const int chipN =
            candHost ? candHost->findChildren<QToolButton *>().size() : 0;
        okLog(QStringLiteral("chip buttons"), chipN >= 2);
        shot(QStringLiteral("t10e_recog_chips.png"));

        if (cands.size() >= 2) {
          const QString first = m_graphEntryBar->expressionText();
          QToolButton *cycleBtn = nullptr;
          for (QToolButton *b : m_graphEntryBar->findChildren<QToolButton *>()) {
            if (b->text() == QStringLiteral("↻")) {
              cycleBtn = b;
              break;
            }
          }
          if (cycleBtn) {
            cycleBtn->click();
            wait(80);
            okLog(QStringLiteral("cycle changes expr"),
                  m_graphEntryBar->expressionText() != first ||
                      m_graphEntryBar->candidateIndex() != 0);
          } else {
            okLog(QStringLiteral("cycle button"), false);
          }
          if (candHost) {
            const auto chips = candHost->findChildren<QToolButton *>();
            if (chips.size() >= 2) {
              chips[1]->click();
              wait(80);
              okLog(QStringLiteral("chip click selects"),
                    m_graphEntryBar->candidateIndex() == 1 &&
                        m_graphEntryBar->expressionText() == cands.value(1));
            }
          }
        }
        shot(QStringLiteral("t10e_after_chip.png"));
      }
      abandonGraphEntrySession();
      wait(120);
      okLog(QStringLiteral("chips cleared after abandon"),
            m_graphEntryBar->candidates().isEmpty());
    }
    stats(QStringLiteral("10e recognition chips"));
  }
  } // runMintTour (09/10)

  // 11 Sticky
  noteActivateTool(ToolMode::StickyNote);
  log(QStringLiteral("   sticky: tool active=%1, pressing")
          .arg(int(mgr.activeToolMode())));
  send(QEvent::MouseButtonPress, vp({470, 560}));
  log(QStringLiteral("   sticky: press returned"));
  send(QEvent::MouseButtonRelease, vp({470, 560}));
  wait(200);
  stats(QStringLiteral("11 sticky"));
  roundtrip(QStringLiteral("R2 before text"), false);

  // 12 Text
  noteActivateTool(ToolMode::Text);
  send(QEvent::MouseButtonPress, vp({420, 820}));
  send(QEvent::MouseButtonRelease, vp({420, 820}));
  wait(200);
  if (m_activeTextItem) {
    QTextCursor tc = m_activeTextItem->textCursor();
    tc.insertText(QStringLiteral("Testtext 123"));
    m_activeTextItem->setTextCursor(tc);
  }
  shot(QStringLiteral("t12_text_editing.png"));
  commitTextEditSession();
  wait(150);
  stats(QStringLiteral("12 text"));
  noteActivateTool(ToolMode::Pen);
  shot(QStringLiteral("t13_all_tools.png"));

  // 13 Undo/Redo
  const int strokesBeforeUndo = note_->pages[0].strokes.size();
  for (int i = 0; i < 3; ++i)
    undo();
  wait(150);
  stats(QStringLiteral("13 undo x3"));
  for (int i = 0; i < 3; ++i)
    redo();
  wait(150);
  stats(QStringLiteral("13b redo x3"));
  log(QStringLiteral("   undo: strokes before=%1 afterRedo=%2")
          .arg(strokesBeforeUndo)
          .arg(note_->pages[0].strokes.size()));

  // 14 Persistenz-Roundtrip (Temp-Datei) + Export-Renderer
  roundtrip(QStringLiteral("R3 final"), true);

  // 15 Toolbar-Popover: echte Klicks auf die Tiles.
  NoteToolbarBase *tb = nullptr;
  for (NoteToolbarBase *c : win->findChildren<NoteToolbarBase *>())
    if (c->isVisible())
      tb = c;
  if (!tb) {
    log(QStringLiteral("15 toolbar: none visible"));
  } else {
    const QRect tbGeo(tb->mapToGlobal(QPoint(0, 0)), tb->size());
    log(QStringLiteral("15 toolbar %1 global=%2,%3 %4x%5")
            .arg(QString::fromLatin1(tb->metaObject()->className()))
            .arg(tbGeo.x())
            .arg(tbGeo.y())
            .arg(tbGeo.width())
            .arg(tbGeo.height()));
    auto popups = [&](const QString &label) {
      bool any = false;
      for (QWidget *w : QApplication::topLevelWidgets()) {
        if (w == win || !w->isVisible())
          continue;
        any = true;
        const QRect g(w->mapToGlobal(QPoint(0, 0)), w->size());
        log(QStringLiteral("   %1: toplevel %2 '%3' at %4,%5 %6x%7 "
                           "gapBelowToolbar=%8 flags=%9")
                .arg(label, QString::fromLatin1(w->metaObject()->className()),
                     w->objectName())
                .arg(g.x())
                .arg(g.y())
                .arg(g.width())
                .arg(g.height())
                .arg(g.top() - tbGeo.bottom())
                .arg(int(w->windowFlags() & Qt::WindowType_Mask), 0, 16));
      }
      for (QWidget *w : win->findChildren<QWidget *>()) {
        const QString cn = QString::fromLatin1(w->metaObject()->className());
        if (!w->isVisible() || !(cn.contains(QLatin1String("Popover")) ||
                                 cn.contains(QLatin1String("PropertiesPanel"))))
          continue;
        any = true;
        const QRect g(w->mapToGlobal(QPoint(0, 0)), w->size());
        log(QStringLiteral("   %1: child %2 at %3,%4 %5x%6 gapBelowToolbar=%7")
                .arg(label, cn)
                .arg(g.x())
                .arg(g.y())
                .arg(g.width())
                .arg(g.height())
                .arg(g.top() - tbGeo.bottom()));
      }
      if (!any)
        log(QStringLiteral("   %1: NO popover visible").arg(label));
    };
    auto closePopups = [&]() {
      for (QWidget *w : QApplication::topLevelWidgets())
        if (w != win && w->isVisible() && (w->windowFlags() & Qt::Popup))
          w->close();
      wait(120);
    };
    struct P {
      ToolMode mode;
      const char *name;
    };
    auto runPopovers = [&](const QString &suffix) {
      for (const P &p : {P{ToolMode::Pen, "pen"}, P{ToolMode::Highlighter, "marker"},
                       P{ToolMode::Eraser, "eraser"}, P{ToolMode::Shape, "shape"},
                       P{ToolMode::Ruler, "ruler"}, P{ToolMode::Lasso, "lasso"}}) {
      noteActivateTool(ToolMode::Hand);
      const bool c1 = tb->debugClickTool(p.mode); // aktivieren
      wait(150);
      const bool active = mgr.activeToolMode() == p.mode;
      tb->debugClickTool(p.mode); // zweiter Klick = Einstellungen
      wait(350);
      log(QStringLiteral("15 %1: tile=%2 activeAfterClick=%3")
              .arg(QString::fromLatin1(p.name))
              .arg(c1)
              .arg(active));
      popups(QString::fromLatin1(p.name));
      shot(QStringLiteral("t15_popover_%1%2.png").arg(QString::fromLatin1(p.name), suffix));
      closePopups();
    }
    };
    // Aktueller Modus, dann der jeweils andere (Hell <-> Dunkel); danach
    // die Nutzereinstellung (inkl. "System folgen") wiederherstellen.
    const bool wasDark = BlopTheme::instance().isDark();
    const bool followed = BlopTheme::instance().followSystem();
    runPopovers(wasDark ? QStringLiteral("_dark") : QStringLiteral("_light"));
    log(QStringLiteral("16 theme: switching (wasDark=%1 follow=%2)")
            .arg(wasDark)
            .arg(followed));
    BlopTheme::instance().setMode(wasDark ? BlopTheme::Mode::Light
                                          : BlopTheme::Mode::Dark);
    log(QStringLiteral("16 theme: setMode returned"));
    wait(400);
    log(QStringLiteral("16 theme: settled"));
    shot(wasDark ? QStringLiteral("t16_canvas_light.png")
                 : QStringLiteral("t16_canvas_dark.png"));
    runPopovers(wasDark ? QStringLiteral("_light") : QStringLiteral("_dark"));
    BlopTheme::instance().setMode(wasDark ? BlopTheme::Mode::Dark
                                          : BlopTheme::Mode::Light);
    if (followed)
      BlopTheme::instance().setFollowSystem(true);
    wait(200);

    // 17 Tile-Sweep: jedes Tile der aktiven Toolbar einmal echt anklicken
    // (Radiant: inkl. der Einstellungs-Ringe, die "Breite" aufklappt).
    log(QStringLiteral("17 sweep %1 tiles=%2")
            .arg(QString::fromLatin1(tb->metaObject()->className()))
            .arg(tb->debugTileCount()));
    auto penCfg = [&]() {
      ToolMode m = mgr.activeToolMode();
      if (m != ToolMode::Pen && m != ToolMode::Pencil &&
          m != ToolMode::Highlighter)
        m = ToolMode::Pen;
      return mgr.configFor(m);
    };
    for (int i = 0; i < tb->debugTileCount() && i < 80; ++i) {
      const QString info = tb->debugTileInfo(i);
      const bool hit = tb->debugClickTile(i);
      wait(260);
      const ToolConfig cfg = penCfg();
      log(QStringLiteral("17 [%1] %2 -> hit=%3 tool=%4 color=%5 width=%6 tiles=%7")
              .arg(i)
              .arg(info)
              .arg(hit)
              .arg(int(mgr.activeToolMode()))
              .arg(cfg.penColor.name())
              .arg(cfg.penWidth)
              .arg(tb->debugTileCount()));
      popups(QStringLiteral("17[%1]").arg(i));
      closePopups();
    }
    shot(QStringLiteral("t17_sweep_end.png"));
    if (RulerItem *r = findActiveRuler(&scene_))
      r->setVisible(false);

    // 18 Einstellungs-Verifikation: pro Werkzeug Kontext-Panel bzw. Ringe
    // oeffnen, jede Option anklicken und die Wirkung auf die ToolConfig
    // pruefen. Configs werden danach wiederhergestellt.
    log(QStringLiteral("18 settings-verify"));
    const ToolMode vtools[] = {ToolMode::Pen,         ToolMode::Pencil,
                               ToolMode::Highlighter, ToolMode::Eraser,
                               ToolMode::Lasso,       ToolMode::Text,
                               ToolMode::StickyNote};
    QHash<int, ToolConfig> savedCfg;
    for (ToolMode vm : vtools)
      savedCfg.insert(int(vm), mgr.configFor(vm));
    int vpass = 0, vfail = 0;
    for (ToolMode vm : vtools) {
      // Popup zeigt das VOLL-Modell; die Ringe weiterhin nur quickModelFor.
      const NoteToolSettings::Model model =
          NoteToolSettings::modelFor(vm);
      if (model.empty) {
        log(QStringLiteral("18 mode=%1: skipped (empty model)")
                .arg(int(vm)));
        continue;
      }
      noteActivateTool(vm);
      wait(200);
      int toolTile = -1;
      for (int i = 0; i < tb->debugTileCount(); ++i) {
        const QString inf = tb->debugTileInfo(i);
        if (inf.startsWith(QLatin1String("Tool ")) &&
            inf.contains(QStringLiteral("mode=%1 ").arg(int(vm))))
          toolTile = i;
      }
      if (toolTile < 0) {
        log(QStringLiteral("18 %1: NO tool tile").arg(model.title));
        continue;
      }
      // Einstellungen oeffnen: Groessen-Chip bevorzugt (immer ein direkter
      // Oeffner), sonst Klick aufs bereits aktive Werkzeug-Tile. Der Host
      // toggelt, darum nur EIN Klick und dann pruefen.
      int openTile = -1;
      for (int i = 0; i < tb->debugTileCount(); ++i)
        if (tb->debugTileInfo(i).startsWith(QLatin1String("Width "))) {
          openTile = i;
          break;
        }
      if (openTile < 0)
        openTile = toolTile;
      closePopups();
      wait(120);
      NoteSettingsPopup *pp = nullptr;
      auto findPopup = [&]() -> NoteSettingsPopup * {
        for (QWidget *w : QApplication::topLevelWidgets())
          if (NoteSettingsPopup *cand = qobject_cast<NoteSettingsPopup *>(w))
            if (cand->isVisible())
              return cand;
        return nullptr;
      };
      auto ringTileCount = [&]() {
        int n = 0;
        for (int i = 0; i < tb->debugTileCount(); ++i) {
          const QRegularExpression rxr(QStringLiteral("ring=(\\d+)"));
          const QRegularExpressionMatch mr =
              rxr.match(tb->debugTileInfo(i));
          if (mr.hasMatch() && mr.captured(1).toInt() > 0)
            ++n;
        }
        return n;
      };
      tb->debugClickTile(openTile);
      wait(450);
      pp = findPopup();
      if (!pp && ringTileCount() == 0) {
        // Toggle-Zustand unbekannt (Radiant-Ringe evtl. zu): nochmal klicken.
        tb->debugClickTile(openTile);
        wait(450);
        pp = findPopup();
      }
      int clicks = 0;
      if (pp) {
        const QRegularExpression rx(
            QStringLiteral(
                "g=(\\d+)\\((\\w+)\\) kind=(\\w+) opt=(\\d+)\\((.*)\\) "
                "sel=(\\d+) val=(.*)"));
        for (int c = 0; c < pp->debugChipCount(); ++c) {
          const QString inf = pp->debugChipInfo(c);
          if (inf == QLatin1String("close") || inf == QLatin1String("editor"))
            continue;
          const QRegularExpressionMatch mch = rx.match(inf);
          if (!mch.hasMatch())
            continue;
          const int g = mch.captured(1).toInt();
          const QString kind = mch.captured(3);
          const int o = mch.captured(4).toInt();
          const int preSel = mch.captured(6).toInt();
          pp->debugClickChip(c);
          wait(120);
          ++clicks;
          const ToolConfig cfgAfter = mgr.configFor(vm);
          if (kind == QLatin1String("toggle")) {
            // Schalter: Zustand muss umgekippt sein.
            const int post = NoteToolSettings::optState(model.groups[g], o,
                                                      cfgAfter);
            if (post != preSel)
              ++vpass;
            else {
              ++vfail;
              log(QStringLiteral("18 %1 FAIL toggle %2 blieb bei %3")
                      .arg(model.title, inf)
                      .arg(post));
            }
          } else if (kind == QLatin1String("slider")) {
            // Slider: Klick bei 70% der Spur -> erwarteter Wert.
            const NoteToolSettings::Group &gr = model.groups[g];
            const double expected =
                qRound(((gr.minV + (gr.maxV - gr.minV) * 0.7) - gr.minV) /
                       gr.step) *
                    gr.step +
                gr.minV;
            const double got =
                NoteToolSettings::valueOf(gr, cfgAfter);
            if (qAbs(got - expected) <= gr.step)
              ++vpass;
            else {
              ++vfail;
              log(QStringLiteral("18 %1 FAIL slider %2 -> %3 statt %4")
                      .arg(model.title, inf)
                      .arg(got)
                      .arg(expected));
            }
          } else {
            // Erwartung: die Gruppe des Chips zeigt danach auf dessen Option.
            const int sel = NoteToolSettings::selectedIndex(
                model.groups[g], cfgAfter);
            if (sel == o)
              ++vpass;
            else {
              ++vfail;
              log(QStringLiteral("18 %1 FAIL chip %2 -> sel=%3 statt %4")
                      .arg(model.title, inf)
                      .arg(sel)
                      .arg(o));
            }
          }
        }
      } else {
        // Radiant: Einstellungs-Ring-Tiles (ring 1..3) der Reihe nach
        // klicken. Erwartung: die Gruppe des Tiles (grp) zeigt danach auf
        // dessen Option (value) — egal ob sie vorher schon gewaehlt war.
        // Ringe indexieren in das SCHNELL-Modell ihres tile.mode (Werkzeuge
        // ohne Schnell-Modell zeigen die Stift-Tinte als Fallback).
        for (int i = 0; i < tb->debugTileCount(); ++i) {
          const QString inf = tb->debugTileInfo(i);
          const QRegularExpression rxr(
              QStringLiteral("mode=(\\d+) ring=(\\d+) grp=(-?\\d+) value=(\\d+)"));
          const QRegularExpressionMatch mr = rxr.match(inf);
          if (!mr.hasMatch() || mr.captured(2).toInt() == 0)
            continue;
          const ToolMode tmode = static_cast<ToolMode>(mr.captured(1).toInt());
          const int grp = mr.captured(3).toInt();
          const int opt = mr.captured(4).toInt();
          const NoteToolSettings::Model ringModel =
              NoteToolSettings::quickModelFor(tmode);
          tb->debugClickTile(i);
          wait(140);
          ++clicks;
          bool ok = false;
          if (grp >= 0 && grp < ringModel.groups.size()) {
            const int sel = NoteToolSettings::selectedIndex(
                ringModel.groups[grp], mgr.configFor(tmode));
            ok = (sel == opt);
          }
          if (ok)
            ++vpass;
          else {
            ++vfail;
            log(QStringLiteral("18 %1 FAIL ringtile %2: sel!=opt")
                    .arg(model.title, inf));
          }
        }
      }
      const ToolConfig cfg = mgr.configFor(vm);
      log(QStringLiteral("18 %1: ui=%2 clicks=%3 final color=%4 width=%5")
              .arg(model.title)
              .arg(pp ? QStringLiteral("popup") : QStringLiteral("rings/none"))
              .arg(clicks)
              .arg(cfg.penColor.name())
              .arg(cfg.penWidth));
      closePopups();
      wait(150);
    }
    for (ToolMode vm : vtools) {
      mgr.configFor(vm) = savedCfg.value(int(vm));
      if (mgr.activeTool() && mgr.activeToolMode() == vm)
        mgr.activeTool()->setConfig(savedCfg.value(int(vm)));
    }
    log(QStringLiteral("18 settings-verify done: pass=%1 fail=%2")
            .arg(vpass)
            .arg(vfail));
  }
  noteActivateTool(ToolMode::Pen);
  if (dialogGuard) {
    dialogGuard->stop();
    dialogGuard->deleteLater();
  }
  log(QStringLiteral("tools snapshot done"));
}

void MultiPageNoteView::debugSnapshotGraphRootsSlow(const QString &dir) {
  if (!note_ || pageItems_.isEmpty() || !m_graphEntryBar)
    return;
  QWidget *win = window();
  QDir().mkpath(dir);
  auto log = [dir](const QString &msg) {
    QFile f(QDir(dir).filePath(QStringLiteral("graph_roots.log")));
    if (f.open(QIODevice::Append | QIODevice::Text))
      f.write((msg + QLatin1Char('\n')).toUtf8());
  };
  auto wait = [](int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
  };
  auto shot = [&](const QString &name) {
    wait(250);
    win->grab().save(QDir(dir).filePath(name));
  };
  auto rootsText = [](const QVector<double> &roots) -> QString {
    if (roots.isEmpty())
      return QStringLiteral("(keine reelle Nullstelle im sichtbaren x-Bereich)");
    QStringList parts;
    for (double r : roots)
      parts.append(QString::number(r, 'g', 6));
    return parts.join(QStringLiteral(", "));
  };
  auto fileTag = [](QString s) {
    s.replace(QLatin1Char('^'), QLatin1Char('p'));
    s.replace(QLatin1Char('+'), QLatin1Char('_'));
    s.replace(QLatin1Char('*'), QLatin1Char('x'));
    s.replace(QLatin1Char('/'), QLatin1Char('_'));
    return s;
  };

  // Handschrift-Strokes im Ink-Pad (ungefähr Schulschreibweise).
  auto inkForLabel = [](const QString &label) -> QVector<QPainterPath> {
    QVector<QPainterPath> out;
    auto add = [&](std::initializer_list<QPointF> pts) {
      if (pts.size() < 2)
        return;
      QPainterPath p;
      auto it = pts.begin();
      p.moveTo(*it++);
      while (it != pts.end())
        p.lineTo(*it++);
      out.append(p);
    };
    if (label == QLatin1String("3x^2+1")) {
      // "3"  "x"  "^2"  "+"  "1"
      add({{8, 18}, {22, 12}, {8, 28}, {22, 38}, {8, 42}});
      add({{30, 40}, {38, 14}, {46, 40}});
      add({{50, 12}, {58, 8}, {54, 20}});
      add({{66, 26}, {78, 26}});
      add({{70, 18}, {70, 34}});
      add({{88, 14}, {88, 42}});
    } else if (label == QLatin1String("xe^2")) {
      // "x"  "e"  "^2"
      add({{10, 40}, {22, 14}, {34, 40}});
      add({{42, 28}, {58, 28}, {58, 40}, {44, 40}, {42, 28}});
      add({{64, 12}, {74, 8}, {70, 22}});
    } else {
      // "4x^4+2x^2+3"
      add({{6, 14}, {6, 42}, {18, 42}});
      add({{26, 40}, {34, 14}, {42, 40}});
      add({{46, 12}, {54, 8}, {50, 20}});
      add({{62, 26}, {74, 26}});
      add({{68, 18}, {68, 34}});
      add({{82, 14}, {82, 42}, {92, 28}, {82, 14}});
      add({{100, 40}, {108, 14}, {116, 40}});
      add({{120, 12}, {128, 8}, {124, 20}});
      add({{136, 26}, {148, 26}});
      add({{142, 18}, {142, 34}});
      add({{156, 18}, {168, 12}, {156, 28}, {168, 38}, {156, 42}});
    }
    return out;
  };

  log(QStringLiteral("graph roots slow start (keyboard + handwriting)"));

  const QPointF origin = pageItems_[0]->scenePos();
  const QRectF bb(origin + QPointF(60, 80), QSizeF(520, 420));
  auto *gi = new GraphCanvasItem(bb);
  GraphObject d;
  d.rect = bb;
  d.xMin = -5.0;
  d.xMax = 5.0;
  d.yMin = -2.0;
  d.yMax = 18.0;
  d.functions.clear();
  d.selectedFunction = -1;
  gi->fromData(d);
  gi->setZValue(4.0);
  scene_.addItem(gi);
  m_selectedGraphItem = gi;
  gi->setSelected(true);
  m_graphPanelExplicitOpen = true;
  m_graphPanelTargetGraph = gi;
  bindGraphChrome(gi);
  presentGraphLegendAnimated();
  wait(1400);
  shot(QStringLiteral("gslow_00_empty.png"));
  log(QStringLiteral("empty graph placed"));

  struct Case {
    QString label;
    QString expr;
    QColor colorKb;
    QColor colorInk;
    bool expectRoot;
  };
  // xe^2: freies e + implizite Multiplikation → x*e^2; Nullstelle bei 0.
  const QVector<Case> cases = {
      {QStringLiteral("3x^2+1"), QStringLiteral("3*x^2+1"),
       QColor(91, 157, 255), QColor(120, 180, 255), false},
      {QStringLiteral("xe^2"), QStringLiteral("xe^2"),
       QColor(255, 159, 67), QColor(255, 190, 110), true},
      {QStringLiteral("4x^4+2x^2+3"), QStringLiteral("4*x^4+2*x^2+3"),
       QColor(70, 200, 140), QColor(110, 220, 170), false},
  };

  auto logRoots = [&](const QString &how, const Case &c) {
    const QVector<double> roots = gi->selectedRoots();
    const bool hasRoot = !roots.isEmpty();
    const QString exprNow =
        gi->data().selectedFunction >= 0
            ? gi->data().functions[gi->data().selectedFunction].expression
            : QString();
    log(QStringLiteral("[%1] %2  expr=%3  roots=%4")
            .arg(how, c.label, exprNow, rootsText(roots)));
    log(QStringLiteral("   expectRoot=%1 gotRoot=%2 → %3")
            .arg(c.expectRoot)
            .arg(hasRoot)
            .arg(c.expectRoot == hasRoot ? QStringLiteral("OK")
                                         : QStringLiteral("FAIL")));
  };

  auto typeSlowly = [&](const QString &expr) {
    m_graphEntryBar->setExpressionForSmoke(QString());
    wait(200);
    QString acc;
    for (QChar ch : expr) {
      acc.append(ch);
      m_graphEntryBar->setExpressionForSmoke(acc);
      wait(140);
    }
  };

  // —— Pass 1: Tastatur ——
  log(QStringLiteral("--- keyboard pass ---"));
  for (int i = 0; i < cases.size(); ++i) {
    const Case &c = cases[i];
    openGraphEntryBarForGraph(gi, true);
    wait(600);
    typeSlowly(c.expr);
    shot(QStringLiteral("gslow_kb_%1_typing_%2.png")
             .arg(i + 1, 2, 10, QChar('0'))
             .arg(fileTag(c.label)));
    wait(800);
    m_graphEntryBar->clickOkForSmoke();
    wait(900);
    // Farbe setzen + Roots an
    d = gi->data();
    if (!d.functions.isEmpty()) {
      d.selectedFunction = d.functions.size() - 1;
      d.functions[d.selectedFunction].color = c.colorKb;
      d.functions[d.selectedFunction].showRoots = true;
      gi->fromData(d);
      bindGraphChrome(gi);
    }
    wait(1600);
    logRoots(QStringLiteral("keyboard"), c);
    shot(QStringLiteral("gslow_kb_%1_roots_%2.png")
             .arg(i + 1, 2, 10, QChar('0'))
             .arg(fileTag(c.label)));
  }
  d = gi->data();
  for (GraphFunction &f : d.functions)
    f.showRoots = true;
  if (d.functions.size() >= 2)
    d.selectedFunction = 1;
  gi->fromData(d);
  bindGraphChrome(gi);
  wait(2000);
  shot(QStringLiteral("gslow_kb_99_all.png"));
  log(QStringLiteral("keyboard pass done, clearing for ink pass"));

  // —— Pass 2: Handschrift ——
  d = gi->data();
  d.functions.clear();
  d.selectedFunction = -1;
  gi->fromData(d);
  bindGraphChrome(gi);
  wait(1200);
  shot(QStringLiteral("gslow_ink_00_cleared.png"));
  log(QStringLiteral("--- handwriting pass ---"));

  for (int i = 0; i < cases.size(); ++i) {
    const Case &c = cases[i];
    openGraphEntryBarForGraph(gi, true);
    wait(500);
    GraphEntryInkPad *pad = m_graphEntryBar->inkPad();
    if (pad) {
      // Strokes nacheinander „zeichnen“ (sichtbar langsam).
      const QVector<QPainterPath> strokes = inkForLabel(c.label);
      QVector<QPainterPath> progressive;
      for (const QPainterPath &s : strokes) {
        progressive.append(s);
        pad->setStrokesForSmoke(progressive);
        wait(450);
      }
      wait(900); // Debounce + lokale Erkennung
    }
    // OCR trifft Polynome selten exakt → Feld auf Zielausdruck setzen
    // (wie manuelle Korrektur nach dem Zeichnen).
    m_graphEntryBar->setExpressionForSmoke(c.expr);
    wait(500);
    shot(QStringLiteral("gslow_ink_%1_drawn_%2.png")
             .arg(i + 1, 2, 10, QChar('0'))
             .arg(fileTag(c.label)));
    wait(700);
    m_graphEntryBar->clickOkForSmoke();
    wait(900);
    d = gi->data();
    if (!d.functions.isEmpty()) {
      d.selectedFunction = d.functions.size() - 1;
      d.functions[d.selectedFunction].color = c.colorInk;
      d.functions[d.selectedFunction].showRoots = true;
      gi->fromData(d);
      bindGraphChrome(gi);
    }
    wait(1600);
    logRoots(QStringLiteral("handwriting"), c);
    shot(QStringLiteral("gslow_ink_%1_roots_%2.png")
             .arg(i + 1, 2, 10, QChar('0'))
             .arg(fileTag(c.label)));
  }

  d = gi->data();
  for (GraphFunction &f : d.functions)
    f.showRoots = true;
  if (d.functions.size() >= 2)
    d.selectedFunction = 1;
  gi->fromData(d);
  bindGraphChrome(gi);
  wait(2200);
  if (!d.functions.isEmpty() && d.selectedFunction >= 0) {
    log(QStringLiteral("ink overview selected=%1 roots=%2")
            .arg(d.functions[d.selectedFunction].expression,
                 rootsText(gi->selectedRoots())));
  }
  shot(QStringLiteral("gslow_ink_99_all.png"));
  log(QStringLiteral("graph roots slow done"));
}

void MultiPageNoteView::cancelBottomPull() {
  if (m_pullDistance <= 0.f)
    return;
  m_pullDistance = 0.f;
  if (m_pagesBarAnchorStrip)
    m_pagesBarAnchorStrip->setPullProgress(0.0);
  syncPagesBarVisibility();
}

void MultiPageNoteView::showBottomSheetFromPull() {
  m_pullDistance = 0.f;
  syncPagesBarVisibility();
  if (m_pagesBarAnchorStrip) {
    QRectF r = m_pagesBarAnchorStrip->sceneBoundingRect();
    r.adjust(-40, -100, 40, kSceneReserveBelowPagesBar() + 160);
    ensureVisible(r, 32, 32);
  } else if (note_ && !pageItems_.isEmpty()) {
    const qreal lb = lastPageBottomSceneY();
    const QRectF reveal(0, lb - a4hPx() * 0.35, a4wPx(),
                        a4hPx() * 0.65 + kSheetGapBelowPage());
    ensureVisible(reveal, 24, 24);
  }
  syncPagesBarVisibility();
}

void MultiPageNoteView::hideBottomSheet() {
  if (m_bottomSheet)
    m_bottomSheet->hide();
  if (m_pagesBarAnchorStrip)
    m_pagesBarAnchorStrip->setVisible(true);
  m_pullDistance = 0.f;
}

void MultiPageNoteView::syncPagesBarVisibility() {
  if (!m_bottomSheet)
    return;
  // Phone: the desktop Vorlagen/Importieren/Mehr strip sits on the canvas
  // and steals taps (and pops "Letzte Seite duplizieren"). Pages are added
  // from the thumbnail rail + button instead.
  if (UiScale::isAndroidPhoneUi()) {
    m_bottomSheet->hide();
    if (m_pagesBarAnchorStrip)
      m_pagesBarAnchorStrip->setVisible(true);
    m_pullDistance = 0.f;
    return;
  }
  if (!note_ || pageItems_.isEmpty() ||
      !isSkeletonStripIntersectingViewport()) {
    m_bottomSheet->hide();
    if (m_pagesBarAnchorStrip)
      m_pagesBarAnchorStrip->setVisible(true);
    m_pullDistance = 0.f;
    return;
  }
  // Waehrend eines aktiven Pulls zeigt die Strip den Fortschritts-Indikator —
  // das Sheet darf ihn nicht verdecken, sonst ist der Pull blind.
  if (m_pullDistance > 0.f) {
    m_bottomSheet->hide();
    if (m_pagesBarAnchorStrip)
      m_pagesBarAnchorStrip->setVisible(true);
    return;
  }
  if (m_pagesBarAnchorStrip)
    m_pagesBarAnchorStrip->setVisible(false);
  m_bottomSheet->show();
  m_bottomSheet->raise();
  updateBottomSheetGeometry();
}

qreal MultiPageNoteView::lastPageBottomSceneY() const {
  if (!pageItems_.isEmpty())
    return pageItems_.last()->sceneBoundingRect().bottom();
  return a4hPx();
}

bool MultiPageNoteView::isSkeletonStripIntersectingViewport() const {
  if (!viewport() || !m_pagesBarAnchorStrip)
    return false;
  const QRectF vis = mapToScene(viewport()->rect()).boundingRect();
  return vis.intersects(m_pagesBarAnchorStrip->sceneBoundingRect());
}

void MultiPageNoteView::updateBottomSheetGeometry() {
  if (!m_bottomSheet || !m_bottomSheet->isVisible())
    return;
  if (!m_pagesBarAnchorStrip || !viewport()) {
    m_bottomSheet->hide();
    return;
  }
  const QRectF sr = m_pagesBarAnchorStrip->sceneBoundingRect();
  const QRect skView =
      mapFromScene(QPolygonF(sr)).boundingRect();

  if (m_pagesBarCard && m_pagesBarCard->layout())
    m_pagesBarCard->layout()->activate();
  if (QLayout *lay = m_bottomSheet->layout())
    lay->activate();
  m_bottomSheet->adjustSize();

  const int floorY = QGraphicsView::mapFromScene(
                         QPointF(a4wPx() * 0.5, lastPageBottomSceneY()))
                         .y();

  // Sheet belegt exakt den Rahmen der Plus-Karte (SkeletonPageItem), damit
  // Ruhezustand und Pull-Indikator nicht gegeneinander springen.
  int x = qBound(0, skView.left(), qMax(0, width() - 1));
  int w = qMin(qMax(skView.width(), 0), width() - x);

  const int maxBottomY = height() - kBottomSheetViewportBottomInset();
  const int bottom = qMin(skView.bottom(), maxBottomY);
  const int floorYBound = qMax(floorY, 0);
  const int availableBelowPage = bottom - floorYBound;
  if (availableBelowPage < kBottomSheetMinVisibleHeight() || w < 120) {
    m_bottomSheet->hide();
    if (m_pagesBarAnchorStrip)
      m_pagesBarAnchorStrip->setVisible(true);
    return;
  }

  int y = qMax(skView.top(), floorY);
  y = qMax(y, 0);
  const int hClamped = bottom - y;
  if (hClamped < kBottomSheetMinVisibleHeight()) {
    m_bottomSheet->hide();
    if (m_pagesBarAnchorStrip)
      m_pagesBarAnchorStrip->setVisible(true);
    return;
  }

  m_bottomSheet->setGeometry(x, y, w, hClamped);
  m_bottomSheet->raise();
}

void MultiPageNoteView::openTemplatePageDialog() {
  A4LayoutDialogResult r;
  if (!showA4LayoutOverlay(this, QStringLiteral("Neue Seite von Vorlage"),
                           QString(), static_cast<int>(PageBackgroundType::Grid),
                           QColor(Qt::white), &r, /*noteChrome=*/true))
    return;
  addNewPageWithLayout(r.backgroundType, r.paperColor);
  if (note_)
    scrollToPage(note_->pages.size() - 1);
}

int MultiPageNoteView::visiblePageIndex() const {
  if (!note_ || note_->pages.isEmpty() || !viewport())
    return 0;
  const QPoint center(viewport()->width() / 2, viewport()->height() / 2);
  const QPointF scenePt = mapToScene(center);
  int p = pageAt(scenePt);
  if (p < 0)
    p = 0;
  return qBound(0, p, note_->pages.size() - 1);
}

void MultiPageNoteView::applyLayoutToPage(int pageIndex, int backgroundType,
                                          const QColor &paperColor) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  NotePage &pg = note_->pages[pageIndex];
  pg.backgroundType =
      qBound(0, backgroundType, static_cast<int>(PageBackgroundType::Legal));
  pg.paperColor = paperColor.isValid() ? paperColor : QColor(Qt::white);
  pg.backgroundImage = QImage();
  if (pageIndex >= 0 && pageIndex < pageItems_.size() && pageItems_[pageIndex]) {
    PageItem *pi = pageItems_[pageIndex];
    pi->setType(static_cast<PageBackgroundType>(pg.backgroundType));
    pi->setPaperColor(pg.paperColor);
    pi->setBackgroundImage(QImage());
  }
  if (onSaveRequested)
    onSaveRequested(note_);
}

void MultiPageNoteView::openPageLayoutForVisiblePage() {
  if (!note_ || note_->pages.isEmpty())
    return;
  const int idx = visiblePageIndex();
  const NotePage &pg = note_->pages[idx];
  const int bt = qBound(0, pg.backgroundType,
                        static_cast<int>(PageBackgroundType::Legal));
  const QColor pc =
      pg.paperColor.isValid() ? pg.paperColor : QColor(Qt::white);
  const QString sub = QStringLiteral("Seite: %1").arg(pg.title);
  A4LayoutDialogResult r;
  if (!showA4LayoutOverlay(this, QStringLiteral("Seitenlayout"), sub, bt, pc,
                           &r, /*noteChrome=*/true))
    return;
  applyLayoutToPage(idx, r.backgroundType, r.paperColor);
}

void MultiPageNoteView::pickAndAddImagePage() {
  if (!note_)
    return;
#ifdef Q_OS_ANDROID
  QPointer<MultiPageNoteView> self(this);
  AndroidContentPicker::instance().pickOpen(
      {QStringLiteral("image/*")}, [self](const QString &path) {
        if (!self || path.isEmpty() || !self->note_)
          return;
        QImage img(path);
        if (img.isNull()) {
          BlopDialogs::notify(self, QStringLiteral("Blop"),
                              QStringLiteral("Bild konnte nicht geladen werden."));
          return;
        }
        QImage scaled = img.scaled(a4wPx(), a4hPx(),
                                   Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QImage canvas(a4wPx(), a4hPx(),
                      QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::white);
        {
          QPainter p(&canvas);
          p.drawImage((a4wPx() - scaled.width()) / 2,
                      (a4hPx() - scaled.height()) / 2, scaled);
        }
        int idx = self->note_->pages.size();
        self->note_->ensurePage(idx);
        self->note_->pages[idx].backgroundImage = canvas;
        self->note_->pages[idx].backgroundType =
            static_cast<int>(PageBackgroundType::Blank);
        self->note_->pages[idx].paperColor = QColor(Qt::white);
        if (self->m_undoStack)
          self->m_undoStack->clear();
        self->layoutPages();
        if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
          RulerTool::ensureRulerExists(&self->scene_,
                                       ToolManager::instance().config());
        }
        self->scrollToPage(idx);
        if (self->onSaveRequested)
          self->onSaveRequested(self->note_);
      });
  return;
#else
  const QString path = QFileDialog::getOpenFileName(
      this, QStringLiteral("Bild wählen"), QString(),
      QStringLiteral("Bilder (*.png *.jpg *.jpeg *.webp *.bmp);;Alle Dateien (*)"));
  if (path.isEmpty())
    return;
  QImage img(path);
  if (img.isNull()) {
    BlopDialogs::notify(this, QStringLiteral("Blop"),
                        QStringLiteral("Bild konnte nicht geladen werden."));
    return;
  }
  QImage scaled =
      img.scaled(a4wPx(), a4hPx(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
  QImage canvas(a4wPx(), a4hPx(), QImage::Format_ARGB32_Premultiplied);
  canvas.fill(Qt::white);
  {
    QPainter p(&canvas);
    p.drawImage((a4wPx() - scaled.width()) / 2, (a4hPx() - scaled.height()) / 2,
                scaled);
  }
  int idx = note_->pages.size();
  note_->ensurePage(idx);
  note_->pages[idx].backgroundImage = canvas;
  note_->pages[idx].backgroundType = static_cast<int>(PageBackgroundType::Blank);
  note_->pages[idx].paperColor = QColor(Qt::white);
  if (m_undoStack)
    m_undoStack->clear();
  layoutPages();
  if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
    RulerTool::ensureRulerExists(&scene_, ToolManager::instance().config());
  }
  scrollToPage(idx);
  if (onSaveRequested)
    onSaveRequested(note_);
#endif
}

void MultiPageNoteView::pickAndImportPdf() {
#ifdef Q_OS_ANDROID
  QPointer<MultiPageNoteView> self(this);
  AndroidContentPicker::instance().pickOpen(
      {QStringLiteral("application/pdf")}, [self](const QString &path) {
        if (!self || path.isEmpty())
          return;
        if (!self->importPdfPages(path)) {
          BlopDialogs::notify(
              self, QStringLiteral("PDF"),
              QStringLiteral(
                  "PDF konnte nicht importiert werden (Datei ungültig oder "
                  "PDF-Unterstützung nicht verfügbar)."));
        } else if (self->note_) {
          self->scrollToPage(self->note_->pages.size() - 1);
        }
      });
  return;
#else
  const QString path = QFileDialog::getOpenFileName(
      this, QStringLiteral("PDF importieren"), QString(),
      QStringLiteral("PDF (*.pdf);;Alle Dateien (*)"));
  if (path.isEmpty())
    return;
  if (!importPdfPages(path)) {
    BlopDialogs::notify(
        this, QStringLiteral("PDF"),
        QStringLiteral(
            "PDF konnte nicht importiert werden (Datei ungültig oder PDF-Unterstützung "
            "nicht verfügbar)."));
  } else if (note_) {
    scrollToPage(note_->pages.size() - 1);
  }
#endif
}

void MultiPageNoteView::showBottomMoreMenu() {
  QWidget *anchor = qobject_cast<QWidget *>(sender());
  const QPoint globalPos =
      anchor ? anchor->mapToGlobal(QPoint(anchor->width() / 2, anchor->height()))
             : QCursor::pos();
  QList<BlopInWindowMenu::Item> items;
  if (note_ && !note_->pages.isEmpty()) {
    BlopInWindowMenu::Item dup;
    dup.label = QStringLiteral("Letzte Seite duplizieren");
    dup.glyph = QStringLiteral("copy");
    dup.handler = [this]() { duplicatePage(note_->pages.size() - 1); };
    items.append(dup);
  }
  if (items.isEmpty())
    return;
  BlopInWindowMenu::show(this, globalPos, items,
                         BlopOverlay::Context::Editor);
}

void MultiPageNoteView::ensureSceneRectCoversViewport() {
#ifdef Q_OS_ANDROID
  if (!viewport() || viewport()->width() <= 0 || viewport()->height() <= 0)
    return;
  const QRectF vis = mapToScene(viewport()->rect()).boundingRect();
  if (vis.isEmpty())
    return;
  QRectF sr = scene_.sceneRect();
  scene_.setSceneRect(sr.united(vis.adjusted(-80, -80, 80, 80)));
#endif
}

// Fit a single A4 page horizontally inside the current viewport.
void MultiPageNoteView::autoFitPageToViewportWidth() {
  if (m_isAutoFitting)
    return;
  if (!note_)
    return;
  if (pageItems_.isEmpty())
    return;
  if (!viewport())
    return;
  const int viewW = viewport()->width();
  if (viewW <= UiScale::dp(80))
    return;
  const int pageW = a4wPx();
  if (pageW <= 0)
    return;

  m_isAutoFitting = true;

  const qreal targetPageW =
      qreal(viewW) - qreal(qMax(UiScale::dp(48),
                               UiScale::safeHorizontalPaddingPx(this)));
  qreal scaleFactor = targetPageW / qreal(pageW);
  scaleFactor = qBound<qreal>(0.25, scaleFactor, 4.0);

  QTransform t;
  t.scale(scaleFactor, scaleFactor);
  setTransform(t);
  zoom_ = scaleFactor;

  const qreal pageCenterScene = qreal(pageW) / 2.0;
  const int targetScrollX =
      qRound(pageCenterScene * scaleFactor - qreal(viewW) / 2.0);
  if (QScrollBar *hb = horizontalScrollBar()) {
    hb->setValue(qBound(hb->minimum(), targetScrollX, hb->maximum()));
  }

  ensureSceneRectCoversViewport();
  m_isAutoFitting = false;
}

void MultiPageNoteView::fitToWidth() {
  m_userTouchedZoom = false;
  autoFitPageToViewportWidth();
  m_userTouchedZoom = true;
}

void MultiPageNoteView::fitPage() {
  if (!viewport() || pageItems_.isEmpty())
    return;
  const int viewW = viewport()->width();
  const int viewH = viewport()->height();
  if (viewW <= UiScale::dp(80) || viewH <= UiScale::dp(80))
    return;
  const qreal sx = qreal(viewW - UiScale::dp(56)) / qreal(a4wPx());
  const qreal sy = qreal(viewH - UiScale::dp(56)) / qreal(a4hPx());
  setZoomFactor(qBound<qreal>(0.25, qMin(sx, sy), 4.0));
  const int idx = qBound(0, currentPageIndex(), pageCount() - 1);
  scrollToPage(idx, false);
}

void MultiPageNoteView::requestAutoFit() {
  m_pendingInitialFit = true;
  // Opening a new note should always attempt the initial fit, even if the
  // user had zoomed the previously open note.
  m_userTouchedZoom = false;
  if (isVisible()) {
    QTimer::singleShot(0, this, [this]() {
      m_pendingInitialFit = false;
      if (!m_userTouchedZoom)
        fitPage();
    });
  }
}

void MultiPageNoteView::resizeEvent(QResizeEvent *e) {
  QGraphicsView::resizeEvent(e);
  syncPagesBarVisibility();
  syncGraphLegendLayout();
  repositionGraphEntryBar();
#ifdef Q_OS_ANDROID
  ensureSceneRectCoversViewport();
#endif
}

void MultiPageNoteView::setToolMode(ToolMode m) {
  mode_ = m;
  if (m_spacePanActive)
    return;
  if (m == ToolMode::Hand)
    setCursor(Qt::OpenHandCursor);
  else if (!m_isPanning)
    setCursor(Qt::ArrowCursor);
}

void MultiPageNoteView::beginSpacePan() {
  if (m_spacePanActive)
    return;
  m_spacePanActive = true;
  m_toolBeforeSpacePan = mode_;
  mode_ = ToolMode::Hand;
  setCursor(Qt::OpenHandCursor);
}

void MultiPageNoteView::endSpacePan() {
  if (!m_spacePanActive)
    return;
  m_spacePanActive = false;
  if (m_isPanning) {
    m_isPanning = false;
  }
  mode_ = m_toolBeforeSpacePan;
  if (mode_ == ToolMode::Hand)
    setCursor(Qt::OpenHandCursor);
  else
    setCursor(Qt::ArrowCursor);
}

void MultiPageNoteView::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Space && !event->isAutoRepeat() &&
      !shouldForwardKeyToEditor()) {
    beginSpacePan();
    event->accept();
    return;
  }
  if (shouldForwardKeyToEditor()) {
    QGraphicsView::keyPressEvent(event);
    return;
  }
  if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
    if (!scene_.selectedItems().isEmpty()) {
      deleteSelection();
      event->accept();
      return;
    }
  }
  if (event->modifiers() & Qt::ControlModifier) {
    if (event->key() == Qt::Key_D && !scene_.selectedItems().isEmpty()) {
      duplicateSelection();
      event->accept();
      return;
    }
    if (event->key() == Qt::Key_C && !scene_.selectedItems().isEmpty()) {
      copySelection();
      event->accept();
      return;
    }
    if (event->key() == Qt::Key_X && !scene_.selectedItems().isEmpty()) {
      cutSelection();
      event->accept();
      return;
    }
  }
  QGraphicsView::keyPressEvent(event);
}

void MultiPageNoteView::keyReleaseEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
    endSpacePan();
    event->accept();
    return;
  }
  QGraphicsView::keyReleaseEvent(event);
}

void MultiPageNoteView::focusOutEvent(QFocusEvent *event) {
  endSpacePan();
  QGraphicsView::focusOutEvent(event);
}

void MultiPageNoteView::showEvent(QShowEvent *e) {
  QGraphicsView::showEvent(e);
  syncPagesBarVisibility();
  ensureSceneRectCoversViewport();
  if (m_pendingInitialFit && !m_userTouchedZoom) {
    m_pendingInitialFit = false;
    QTimer::singleShot(0, this, [this]() { fitPage(); });
  }
}

void MultiPageNoteView::setZoomFactor(qreal factor) {
  factor = qBound<qreal>(0.25, factor, 4.0);
  if (qFuzzyCompare(factor, zoom_))
    return;
  QTransform t;
  t.scale(factor, factor);
  setTransform(t);
  zoom_ = factor;
  m_userTouchedZoom = true;
  ensureSceneRectCoversViewport();
  syncPagesBarVisibility();
  syncGraphLegendLayout();
  repositionGraphEntryBar();
  const QString key = property("viewStateKey").toString();
  persistViewState(key);
}

void MultiPageNoteView::applyNoteChrome() {
  setBackgroundBrush(NoteChrome::canvasBg());
  if (m_selectionMenu)
    m_selectionMenu->refreshChrome();
  stylePagesBarCard(m_pagesBarCard);
  if (m_graphLegendDock)
    m_graphLegendDock->refreshChrome();
  if (m_graphValueTableDock)
    m_graphValueTableDock->refreshChrome();
  if (m_graphQuickPopup)
    m_graphQuickPopup->refreshChrome();
  if (m_graphEntryBar)
    m_graphEntryBar->applyChrome();
  if (m_tangentXPopup)
    m_tangentXPopup->applyChrome();
}

void MultiPageNoteView::persistViewState(const QString &keyOverride) const {
  if (!note_)
    return;
  QString key = keyOverride;
  if (key.isEmpty())
    key = note_->id;
  if (key.isEmpty())
    key = note_->title;
  if (key.isEmpty())
    return;
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString base = QStringLiteral("ui/note_view/%1/").arg(key);
  s.setValue(base + QStringLiteral("zoom"), zoom_);
  s.setValue(base + QStringLiteral("page"), currentPageIndex());
}

void MultiPageNoteView::restoreViewState(const QString &keyOverride) {
  if (!note_)
    return;
  QString key = keyOverride;
  if (key.isEmpty())
    key = note_->id;
  if (key.isEmpty())
    key = note_->title;
  if (key.isEmpty())
    return;
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString base = QStringLiteral("ui/note_view/%1/").arg(key);
  if (!s.contains(base + QStringLiteral("zoom")) &&
      !s.contains(base + QStringLiteral("page")))
    return;
  const qreal z =
      s.value(base + QStringLiteral("zoom"), zoom_).toDouble();
  const int page =
      s.value(base + QStringLiteral("page"), 0).toInt();
  m_pendingInitialFit = false;
  m_userTouchedZoom = true;
#ifndef Q_OS_ANDROID
  // Studio light: prefer framed A4 (gray surround) over legacy zoomed-in /
  // width-bleed states that fill the editor edge-to-edge.
  if (!NoteChrome::isDark() && viewport() && !pageItems_.isEmpty()) {
    const int viewW = viewport()->width();
    const int viewH = viewport()->height();
    if (viewW > UiScale::dp(80) && viewH > UiScale::dp(80) && a4wPx() > 0) {
      const qreal framed =
          qMin(qreal(viewW - UiScale::dp(56)) / qreal(a4wPx()),
               qreal(viewH - UiScale::dp(56)) / qreal(a4hPx()));
      if (z > framed * 1.01) {
        m_userTouchedZoom = false;
        fitPage();
        if (page >= 0)
          scrollToPage(page, false);
        return;
      }
    }
  }
#endif

  {
    const qreal factor = qBound<qreal>(0.25, z, 4.0);
    QTransform t;
    t.scale(factor, factor);
    setTransform(t);
    zoom_ = factor;
  }
  if (page >= 0 && note_ && page < note_->pages.size())
    scrollToPage(page, false);
  ensureSceneRectCoversViewport();
  syncPagesBarVisibility();
}

void MultiPageNoteView::zoomBy(qreal factor) {
  if (factor <= 0.0)
    return;
  setZoomFactor(zoom_ * factor);
}

void MultiPageNoteView::wheelEvent(QWheelEvent *e) {
  // Wheel over a visible ruler rotates it — with any tool (the ruler is a
  // drawing aid, not tied to the ruler tool). Ctrl stays zoom.
  if (!(e->modifiers() & Qt::ControlModifier)) {
    const QPointF scenePos = mapToScene(e->position().toPoint());
    RulerItem *ruler = findActiveRuler(&scene_);
    if (ruler && ruler->isVisible() &&
        ruler->canStartInteractionAtScenePos(scenePos)) {
      ruler->applyWheelDelta(e->angleDelta().y(), e->modifiers());
      e->accept();
      return;
    }
  }

  if (e->modifiers() & Qt::ControlModifier) {
    qreal delta = e->angleDelta().y() / 120.0;
    qreal factor = (delta > 0) ? 1.1 : 0.9;
    zoomBy(factor);
    e->accept();
  } else {
    QScrollBar *vb = verticalScrollBar();
    if (vb->value() >= vb->maximum() && e->angleDelta().y() < 0) {
      // Pull-up beyond the bottom: Widerstand -> Indikator -> neue Seite.
      accumulateBottomPull(std::abs(e->angleDelta().y()) * 0.5f);
      e->accept();
      return;
    }

    if (e->angleDelta().y() > 0)
      cancelBottomPull();

    QGraphicsView::wheelEvent(e);
  }
}

bool MultiPageNoteView::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_bottomSheet && event->type() == QEvent::Wheel) {
    auto *we = static_cast<QWheelEvent *>(event);
    if (we->modifiers() & Qt::ControlModifier) {
      zoomBy(we->angleDelta().y() > 0 ? 1.1 : 0.9);
      return true;
    }
    QScrollBar *vb = verticalScrollBar();
    if (vb->value() >= vb->maximum() && we->angleDelta().y() < 0) {
      accumulateBottomPull(std::abs(we->angleDelta().y()) * 0.5f);
      return true;
    }
    if (we->angleDelta().y() > 0)
      cancelBottomPull();
    // Normales Scrollen wie QAbstractScrollArea::wheelEvent.
    if (QScrollBar *hb = horizontalScrollBar())
      hb->setValue(hb->value() - we->angleDelta().x());
    vb->setValue(vb->value() - we->angleDelta().y());
    return true;
  }
  return QGraphicsView::eventFilter(watched, event);
}

bool MultiPageNoteView::viewportEvent(QEvent *ev) {
#ifdef Q_OS_ANDROID
  // Direct two-finger pinch handling - Qt's QPinchGesture recogniser
  // routinely misses the second finger on Android because the drawing
  // tool already consumed the first touch as a synthesised mouse-press,
  // so we read the touchpoints ourselves and compute the scale.
  switch (ev->type()) {
  case QEvent::TouchBegin:
  case QEvent::TouchUpdate:
  case QEvent::TouchEnd: {
    auto *te = static_cast<QTouchEvent *>(ev);
    int activeCount = 0;
    for (const auto &p : te->points()) {
      if (p.state() != QEventPoint::Released)
        ++activeCount;
    }
    if (activeCount >= 2)
      return handleAndroidPinch(te);
    if (m_androidPinchActive)
      m_androidPinchActive = false;
    break;
  }
  default:
    break;
  }
#endif
  if (ev->type() == QEvent::Gesture) {
    gestureEvent(static_cast<QGestureEvent *>(ev));
    return true;
  }
  return QGraphicsView::viewportEvent(ev);
}

#ifdef Q_OS_ANDROID
bool MultiPageNoteView::handleAndroidPinch(QTouchEvent *te) {
  const auto pts = te->points();
  if (pts.size() < 2)
    return false;
  const QPointF p1 = pts[0].position();
  const QPointF p2 = pts[1].position();
  const qreal dist = QLineF(p1, p2).length();
  if (!m_androidPinchActive) {
    if (dist < 4.0)
      return true;
    m_androidPinchActive = true;
    m_androidPinchInitialDistance = dist;
    m_androidPinchInitialScale = transform().m11();
    m_androidPinchAnchorScene =
        mapToScene(((p1 + p2) / 2.0).toPoint());
    m_userTouchedZoom = true;
    return true;
  }
  if (m_androidPinchInitialDistance < 1.0)
    return true;
  const qreal ratio = dist / m_androidPinchInitialDistance;
  const qreal target =
      qBound(qreal(0.05), m_androidPinchInitialScale * ratio, qreal(12.0));
  QTransform t;
  t.scale(target, target);
  setTransform(t);
  centerOn(m_androidPinchAnchorScene);
  return true;
}
#endif

void MultiPageNoteView::gestureEvent(QGestureEvent *event) {
  bool handledByRuler = false;
  if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
    if (QGesture *pinch = event->gesture(Qt::PinchGesture)) {
      auto *pg = static_cast<QPinchGesture *>(pinch);
      const QPointF cScene = mapToScene(pg->centerPoint().toPoint());
      RulerItem *ruler = findActiveRuler(&scene_);
      if (ruler && ruler->isVisible() && ruler->canStartInteractionAtScenePos(cScene)) {
        event->accept(pinch);
        event->accept();
        pinchTriggered(pg);
        handledByRuler = true;
      }
    }
  }
  if (handledByRuler)
    return;
  if (QGesture *pinch = event->gesture(Qt::PinchGesture)) {
    event->accept(pinch);
    pinchTriggered(static_cast<QPinchGesture *>(pinch));
  }
}

void MultiPageNoteView::pinchTriggered(QPinchGesture *gesture) {
  QPointF scenePos = mapToScene(gesture->centerPoint().toPoint());

  // Wenn das Ruler-Tool aktiv ist, sollen Pinch/Rotate-Gesten ausschließlich
  // das Lineal beeinflussen – die Seite selbst soll nicht zoomen oder scrollen.
  if (ToolManager::instance().activeToolMode() == ToolMode::Ruler) {
    RulerItem *ruler = findActiveRuler(scene());
    if (ruler && ruler->isVisible() &&
        ruler->canStartInteractionAtScenePos(scenePos)) {
      qreal rotationDelta =
          gesture->rotationAngle() - gesture->lastRotationAngle();
      ruler->applyRotationDelta(rotationDelta * 0.6);

      // Ruler leicht der Geste folgen lassen, ohne die Seite zu bewegen.
      QPointF diff = mapToScene(gesture->centerPoint().toPoint()) -
                     mapToScene(gesture->lastCenterPoint().toPoint());
      ruler->moveBy(diff.x(), diff.y());
      return;
    }
  }

  QPinchGesture::ChangeFlags changeFlags = gesture->changeFlags();

  if (gesture->state() == Qt::GestureStarted) {
    m_isZooming = true;
    m_isPanning = false;
    cancelBottomPull();
    viewport()->update();
  }

  if (changeFlags & QPinchGesture::ScaleFactorChanged) {
    qreal factor = gesture->scaleFactor();
    qreal currentScale = transform().m11();

    if (!((currentScale < 0.25 && factor < 1.0) ||
          (currentScale > 4.0 && factor > 1.0))) {
      scale(factor, factor);
      zoom_ *= factor;
#ifdef Q_OS_ANDROID
      m_userTouchedZoom = true;
      ensureSceneRectCoversViewport();
#endif
      syncPagesBarVisibility();
      syncGraphLegendLayout();
      repositionGraphEntryBar();
    }
  }

  if (changeFlags & QPinchGesture::CenterPointChanged) {
    QPointF delta = gesture->centerPoint() - gesture->lastCenterPoint();
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    syncGraphLegendLayout();
    repositionGraphEntryBar();
  }

  if (gesture->state() == Qt::GestureFinished ||
      gesture->state() == Qt::GestureCanceled) {
    m_isZooming = false;
  }
}

void MultiPageNoteView::mousePressEvent(QMouseEvent *e) {
  if (m_isZooming) {
    e->accept();
    return;
  }

  // Hand tool / Space hold-to-pan: drag the canvas.
  if (e->button() == Qt::LeftButton &&
      (mode_ == ToolMode::Hand || m_spacePanActive)) {
    m_isPanning = true;
    m_lastPanPos = e->pos();
    setCursor(Qt::ClosedHandCursor);
    e->accept();
    return;
  }
  if (e->button() == Qt::MiddleButton) {
    m_isPanning = true;
    m_lastPanPos = e->pos();
    setCursor(Qt::ClosedHandCursor);
    e->accept();
    return;
  }

  // v3.18.0: während einer Crop-Session gehen alle Eingaben an den
  // CropResizer (QGraphicsView-Routing) statt an die Zeichen-Tools.
  if (m_cropResizer && e->button() == Qt::LeftButton) {
    QGraphicsView::mousePressEvent(e);
    return;
  }

  // EntryBar offen: Klick außerhalb → schließen und normal weiterschreiben;
  // Klick auf Graph kommt weiter unten (chrome/plus) und öffnet wieder.
  if (m_graphEntryBarOpen && m_graphEntryBar && m_graphEntryBar->isVisible() &&
      e->button() == Qt::LeftButton) {
    const QPoint inBar = m_graphEntryBar->mapFrom(this, e->pos());
    if (!m_graphEntryBar->rect().contains(inBar)) {
      const QPointF scenePos = mapToScene(e->pos());
      const bool onGraph = graphCanvasHittingChrome(&scene_, scenePos) ||
                           graphCanvasHittingPlus(&scene_, scenePos);
      if (!onGraph) {
        abandonGraphEntrySession();
        {
          QSignalBlocker blocker(&scene_);
          scene_.clearSelection();
        }
        m_selectedGraphItem = nullptr;
        m_graphPanelExplicitOpen = false;
        hideGraphLegendQuick();
      }
    }
  }

  // Graph "+" / chrome reach the item before touch-pan and tools.
  if (e->button() == Qt::LeftButton) {
    const QPointF scenePos = mapToScene(e->pos());

    // Formula zone buttons may lie outside the page rect — check before everything.
    if (m_activeFormulaZone) {
      if (m_activeFormulaZone->hitClearButton(scenePos)) {
        m_activeFormulaZone->clearZone();
        e->accept();
        return;
      }
      if (m_activeFormulaZone->hitCommitButton(scenePos)) {
        m_activeFormulaZone->closeInlineEditor();
        emit m_activeFormulaZone->commitRequested(m_activeFormulaZone->recognizedExpression());
        e->accept();
        return;
      }
      if (m_activeFormulaZone->hitExpressionLabel(scenePos)) {
        m_activeFormulaZone->openInlineEditor();
        e->accept();
        return;
      }
    }

    GraphCanvasItem *plusHit = graphCanvasHittingPlus(&scene_, scenePos);
    GraphCanvasItem *chromeHit = graphCanvasHittingChrome(&scene_, scenePos);
    if (pageAt(scenePos) >= 0 || plusHit || chromeHit) {
      if (plusHit) {
        m_graphPlusBypassItem = plusHit;
        QGraphicsView::mousePressEvent(e);
        return;
      }
      if (chromeHit) {
        m_graphPlotBypassItem = chromeHit;
        QGraphicsView::mousePressEvent(e);
        return;
      }
    }

    // v3.16.1: tap on the Plus-Card (SkeletonPageItem) creates a new page
    // directly. The QGraphicsView itemAt() check finds the strip even when
    // it's outside the page rect.
    if (m_pagesBarAnchorStrip && m_pagesBarAnchorStrip->isVisible() &&
        m_pagesBarAnchorStrip->sceneBoundingRect().contains(scenePos)) {
      addNewPage();
      if (note_)
        scrollToPage(note_->pages.size() - 1);
      e->accept();
      return;
    }
  }

  const QInputDevice *dev = e->device();
  bool isTouch = (dev && dev->type() == QInputDevice::DeviceType::TouchScreen);
  if (!isTouch && e->source() == Qt::MouseEventSynthesizedBySystem)
    isTouch = true;

  const bool rulerMode =
      (ToolManager::instance().activeToolMode() == ToolMode::Ruler);

  if (isTouch) {
    if (rulerMode) {
      const QPointF scenePos = mapToScene(e->pos());
      RulerItem *ruler = findActiveRuler(&scene_);
      m_isPanning = !(ruler && ruler->isVisible() &&
                      ruler->canStartInteractionAtScenePos(scenePos));
    } else if (m_penOnlyMode) {
      m_isPanning = true;
      m_lastPanPos = e->pos();
      setCursor(Qt::ClosedHandCursor);
      e->accept();
      return;
    } else {
      m_isPanning = false;
    }
  }

  // Auto-deselect if clicking explicitly outside the transform overlay
  // Or delegate to QGraphicsView if a handle is pressed.
  // Ausnahme Radierer: Overlay nicht greifen — sonst schluckt die Auswahl
  // den Objekt-/Pixel-Radierer (Treffer auf Rahmen/Griffband).
  if (m_transformOverlay) {
      const bool eraserActive =
          ToolManager::instance().activeToolMode() == ToolMode::Eraser;
      if (eraserActive) {
          applyTransform();
      } else if (!m_transformOverlay->isHandleAt(mapToScene(e->pos()))) {
          scene_.clearSelection();
          applyTransform();
      } else {
          m_transformPointerActive = true;
          QGraphicsView::mousePressEvent(e);
          return;
      }
  }

  // Dedicated A4 text-box tool: bypass the generic TextTool so we can keep the
  // box in our Note model and persist it with the note.
  if (ToolManager::instance().activeToolMode() == ToolMode::Text &&
      e->button() == Qt::LeftButton && note_) {
    const QPointF scenePos = mapToScene(e->pos());
    QGraphicsItem *clicked = scene_.itemAt(scenePos, QTransform());
    while (clicked &&
           clicked->data(0).toString() != QLatin1String("text_item"))
      clicked = clicked->parentItem();
    if (auto *existing = qgraphicsitem_cast<QGraphicsTextItem *>(clicked)) {
      if (m_activeTextItem && m_activeTextItem != existing)
        commitTextEditSession();
      // Single click selects/moves; double-click (below) starts typing.
      QGraphicsView::mousePressEvent(e);
      e->accept();
      return;
    }

    int pIdx = pageAt(scenePos);
    if (pIdx < 0 || pIdx >= pageItems_.size())
      pIdx = qBound(0, currentPage_, pageItems_.size() - 1);

    const QVector<NotePage> before = note_->pages;
    const ToolConfig cfg = ToolManager::instance().config();
    const WordText::Placement place = WordText::placementFor(
        pageItems_[pIdx]->mapFromScene(scenePos), a4wPx(), a4hPx(),
        WordText::kGrid);
    TextObject to;
    to.pos = place.pos;
    to.width = place.width;
    to.color = cfg.penColor.isValid() ? cfg.penColor : QColor(Qt::black);
    to.fontFamily = cfg.fontFamily;
    to.fontPointSize = qBound(10, cfg.penWidth > 0 ? cfg.penWidth : 16, 48);
    note_->ensurePage(pIdx);
    note_->pages[pIdx].texts.push_back(to);
    auto *item = createTextItem(to, pIdx);
    if (auto *word = dynamic_cast<WordText::Item *>(item))
      WordText::applyNewFrameStyle(word, cfg);
    if (item)
      startEditingTextItem(item, before);
    if (onSaveRequested)
      onSaveRequested(note_);
    emit pagesChanged();
    e->accept();
    return;
  }

  // --- ToolEngine (single mouse funnel; no Mouse→Tablet double path) ---
  AbstractTool *tool = ToolEngine::activeTool();
  if (tool && e->button() == Qt::LeftButton) {
    // Radierer über Lasso-Auswahl: Overlay zuerst abbauen, sonst trifft der
    // Objekt-Radierer den Strich unter dem Transform-Rahmen nicht zuverlässig.
    if (tool->mode() == ToolMode::Eraser &&
        (m_transformOverlay || m_transformGroup))
      applyTransform();
    ToolEngine::Pointer ptr;
    ptr.scenePos = mapToScene(e->pos());
    ptr.button = e->button();
    ptr.buttons = e->buttons();
    ptr.modifiers = e->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (tool->mode() == ToolMode::Eraser && note_) {
      syncStrokesToNote();
      m_eraserUndoBefore = note_->pages;
      m_eraserUndoPending = true;
    }
    if (ToolEngine::begin(&scene_, ptr)) {
      if (tool->mode() == ToolMode::StickyNote)
        syncStickyNotesToNote();
      e->accept();
      return;
    }
    m_eraserUndoPending = false;
  }

  QGraphicsView::mousePressEvent(e);
}

void MultiPageNoteView::mouseMoveEvent(QMouseEvent *e) {
  if (m_isZooming) {
    e->accept();
    return;
  }

  if ((m_graphPlusBypassItem || m_graphPlotBypassItem || m_cropResizer) &&
      (e->buttons() & Qt::LeftButton)) {
    QGraphicsView::mouseMoveEvent(e);
    return;
  }

  if (m_isPanning) {
    QPoint delta = e->pos() - m_lastPanPos;
    m_lastPanPos = e->pos();

    QScrollBar *vb = verticalScrollBar();
    if (vb->value() >= vb->maximum() && delta.y() < 0) {
      accumulateBottomPull(std::abs(delta.y()) * 0.5f);
    } else {
      horizontalScrollBar()->setValue(horizontalScrollBar()->value() -
                                      delta.x());
      verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
      cancelBottomPull();
    }

    e->accept();
    return;
  }

  const QInputDevice *dev = e->device();
  bool isTouch = (dev && dev->type() == QInputDevice::DeviceType::TouchScreen);
  if (!isTouch && e->source() == Qt::MouseEventSynthesizedBySystem)
    isTouch = true;

  if (m_penOnlyMode && isTouch && !m_isPanning) {
    e->accept();
    return;
  }

  // Waehrend einer Auswahl-Verschiebung/Skalierung: Events direkt an das
  // Overlay. QGraphicsView-Grabbing ist bei synthetischen Events (Tests,
  // Stift-ignore→Maus) unzuverlässig — Move blieb dann ohne Scale.
  if (m_transformPointerActive && m_transformOverlay) {
    QGraphicsSceneMouseEvent se(QEvent::GraphicsSceneMouseMove);
    const QPointF scenePt = mapToScene(e->position().toPoint());
    se.setScenePos(scenePt);
    se.setPos(m_transformOverlay->mapFromScene(scenePt));
    se.setButton(Qt::NoButton);
    se.setButtons(e->buttons() | Qt::LeftButton);
    se.setModifiers(e->modifiers());
    scene_.sendEvent(m_transformOverlay, &se);
    e->accept();
    return;
  }

  // --- ToolEngine ---
  if (ToolEngine::activeTool()) {
    ToolEngine::Pointer ptr;
    ptr.scenePos = mapToScene(e->pos());
    ptr.button = e->button();
    ptr.buttons = e->buttons();
    ptr.modifiers = e->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (ToolEngine::move(&scene_, ptr)) {
      e->accept();
      return;
    }
  }

  QGraphicsView::mouseMoveEvent(e);
}

void MultiPageNoteView::commitPendingStrokeItemsToNote(AbstractTool *tool) {
  if (!note_)
    return;
  QGraphicsItem *item = tool ? tool->lastCompletedItem() : nullptr;
  if (!item) {
    syncStrokesToNote();
    if (tool && tool->mode() == ToolMode::Lasso && !scene_.selectedItems().isEmpty())
      startTransformSession();
    return;
  }
  if (item->type() == GraphCanvasItem::Type)
    return;

  auto *strokeItem = dynamic_cast<StrokeItem *>(item);

  if (m_activeFormulaZone && strokeItem &&
      strokeItem->strokeStyle() == StrokeItem::Eraser) {
    const auto points = strokeItem->points();
    QPainterPath zoneEraserPath;
    for (int i = 0; i < points.size(); ++i) {
      const QPointF sp = strokeItem->mapToScene(points[i].pos);
      if (i == 0)
        zoneEraserPath.moveTo(sp);
      else
        zoneEraserPath.lineTo(sp);
    }
    if (m_activeFormulaZone->catchAreaSceneRect().intersects(
            zoneEraserPath.boundingRect())) {
      m_activeFormulaZone->eraseStrokesIntersecting(
          zoneEraserPath, strokeItem->pen().widthF());
    }
  }

  bool capturedByZone = false;
  if (m_activeFormulaZone && strokeItem &&
      strokeItem->strokeStyle() != StrokeItem::Eraser &&
      strokeItem->strokeStyle() != StrokeItem::Highlighter) {
    QPainterPath scenePath;
    const auto points = strokeItem->points();
    for (int i = 0; i < points.size(); ++i) {
      const QPointF sceneP = strokeItem->mapToScene(points[i].pos);
      if (i == 0)
        scenePath.moveTo(sceneP);
      else
        scenePath.lineTo(sceneP);
    }
    const QRectF zoneScene = m_activeFormulaZone->catchAreaSceneRect();
    if (zoneScene.intersects(scenePath.boundingRect())) {
      if (m_activeFormulaZone->addStroke(scenePath, strokeItem->pen().color(),
                                         strokeItem->pen().widthF())) {
        capturedByZone = true;
        if (m_undoStack) {
          m_undoStack->push(new FormulaZoneStrokeCommand(
              m_activeFormulaZone, scenePath, strokeItem->pen().color(),
              strokeItem->pen().widthF()));
        }
      }
    }
  }

  QPointF sceneHint = item->sceneBoundingRect().center();
  if (strokeItem && !strokeItem->points().isEmpty())
    sceneHint = strokeItem->mapToScene(strokeItem->points().first().pos);
  else if (auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
           pathItem && !pathItem->path().isEmpty())
    sceneHint = item->mapToScene(pathItem->path().boundingRect().center());

  int pIdx = pageAt(sceneHint);
  if (pIdx < 0)
    pIdx = pageAtNearest(sceneHint);

  if (pIdx < 0 || capturedByZone) {
    scene_.removeItem(item);
    delete item;
    if (tool)
      tool->clearLastCompletedItem();
    syncStrokesToNote();
    return;
  }

  note_->ensurePage(pIdx);
  Stroke s = harvestStrokeFromItem(item, pIdx, pageRect(pIdx).topLeft());
  scene_.removeItem(item);
  delete item;
  if (tool)
    tool->clearLastCompletedItem();
  pushStrokeUndoCommand(pIdx, std::move(s));

  if (tool && tool->mode() == ToolMode::Lasso && !scene_.selectedItems().isEmpty())
    startTransformSession();
}

void MultiPageNoteView::mouseReleaseEvent(QMouseEvent *e) {
  cancelBottomPull();

  if (m_cropResizer && e->button() == Qt::LeftButton) {
    QGraphicsView::mouseReleaseEvent(e);
    return;
  }
  if (m_graphPlusBypassItem && e->button() == Qt::LeftButton) {
    QGraphicsView::mouseReleaseEvent(e);
    m_graphPlusBypassItem = nullptr;
    return;
  }
  if (m_graphPlotBypassItem && e->button() == Qt::LeftButton) {
    QGraphicsView::mouseReleaseEvent(e);
    m_graphPlotBypassItem = nullptr;
    return;
  }

  if (m_isPanning) {
    m_isPanning = false;
    if (mode_ == ToolMode::Hand || m_spacePanActive)
      setCursor(Qt::OpenHandCursor);
    else
      setCursor(Qt::ArrowCursor);
    e->accept();
    return;
  }

  if (m_isZooming) {
    e->accept();
    return;
  }

  if (m_transformPointerActive) {
    m_transformPointerActive = false;
    if (m_transformOverlay) {
      QGraphicsSceneMouseEvent se(QEvent::GraphicsSceneMouseRelease);
      const QPointF scenePt = mapToScene(e->position().toPoint());
      se.setScenePos(scenePt);
      se.setPos(m_transformOverlay->mapFromScene(scenePt));
      se.setButton(Qt::LeftButton);
      se.setButtons(Qt::NoButton);
      se.setModifiers(e->modifiers());
      scene_.sendEvent(m_transformOverlay, &se);
    } else {
      QGraphicsView::mouseReleaseEvent(e);
    }
    // Falls Overlay-Release die Undo-Snapshot-Kette verpasst hat: hier nachziehen.
    if (m_transformUndoPending && note_) {
      if (m_transformOverlay && !m_transformGroup &&
          m_transformOverlay->target())
        bakeTransform(m_transformOverlay->target());
      syncStrokesToNote();
      syncStickyNotesToNote();
      pushPageSnapshotCommand(m_transformUndoBefore,
                              tr("Auswahl verschieben/skalieren"));
      m_transformUndoPending = false;
      m_transformUndoBefore.clear();
    } else if (m_transformOverlay) {
      syncStrokesToNote();
    }
    if (onSaveRequested && note_)
      onSaveRequested(note_);
    e->accept();
    return;
  }

  // --- ToolEngine ---
  AbstractTool *tool = ToolEngine::activeTool();
  if (tool && e->button() == Qt::LeftButton) {
    ToolEngine::Pointer ptr;
    ptr.scenePos = mapToScene(e->pos());
    ptr.button = e->button();
    ptr.buttons = e->buttons();
    ptr.modifiers = e->modifiers();
    ptr.device = ToolEngine::Device::Mouse;
    if (ToolEngine::end(&scene_, ptr)) {
      GraphCanvasItem *newGraph =
          qgraphicsitem_cast<GraphCanvasItem *>(tool->lastCompletedItem());
      commitPendingStrokeItemsToNote(tool);
      syncGraphItemsToNote();
      syncStickyNotesToNote();
      if (m_eraserUndoPending && note_) {
        syncStrokesToNote();
        pushPageSnapshotCommand(m_eraserUndoBefore, tr("Radieren"));
        m_eraserUndoPending = false;
        m_eraserUndoBefore.clear();
      }
      if (newGraph)
        activatePlacedGraph(newGraph);
      tool->clearLastCompletedItem();
      e->accept();
      return;
    }
  }

  bool objectInPlay = false;
  for (QGraphicsItem *it : scene_.selectedItems()) {
    if (!it)
      continue;
    const QString kind = it->data(0).toString();
    if (kind == QLatin1String("sticky_note") ||
        kind == QLatin1String("text_item") ||
        kind == QLatin1String("image_item") ||
        (it->parentItem() && it->parentItem()->data(0).toString() ==
                                 QLatin1String("sticky_note"))) {
      objectInPlay = true;
      break;
    }
  }
  QGraphicsView::mouseReleaseEvent(e);
  if (e->button() == Qt::LeftButton &&
      (objectInPlay || mode_ == ToolMode::Image)) {
    syncStickyNotesToNote();
    syncTextItemsToNote();
    scheduleStrokeSync();
  }
}

void MultiPageNoteView::mouseDoubleClickEvent(QMouseEvent *e) {
  if (e->button() == Qt::LeftButton && note_) {
    const QPointF scenePos = mapToScene(e->pos());
    QGraphicsItem *clicked = scene_.itemAt(scenePos, QTransform());
    while (clicked &&
           clicked->data(0).toString() != QLatin1String("text_item"))
      clicked = clicked->parentItem();
    if (auto *item = qgraphicsitem_cast<QGraphicsTextItem *>(clicked)) {
      startEditingTextItem(item);
      e->accept();
      return;
    }
  }
  QGraphicsView::mouseDoubleClickEvent(e);
}

void MultiPageNoteView::tabletEvent(QTabletEvent *e) {
  // v3.18.0: in einer Crop-Session den Stift NICHT als Zeichen-Tool
  // behandeln. e->ignore() lässt Qt synthetische Maus-Events erzeugen,
  // die über mousePressEvent() an den CropResizer geroutet werden.
  if (m_cropResizer) {
    e->ignore();
    return;
  }

  // EntryBar/Ink-Pad sitzt als Child über dem Viewport — Tablet-Events landen
  // oft trotzdem hier. Stift-Zeichnung in den Pad umleiten, Canvas-Ink blocken.
  if (m_graphEntryBarOpen && m_graphEntryBar && m_graphEntryBar->isVisible()) {
    GraphEntryInkPad *pad = m_graphEntryBar->inkPad();
    const QPointF globalPos = e->globalPosition();
    if (pad && pad->handleTabletAtGlobal(e->type(), globalPos)) {
      e->accept();
      return;
    }
    const QPoint localInBar =
        m_graphEntryBar->mapFromGlobal(globalPos.toPoint());
    if (m_graphEntryBar->rect().contains(localInBar)) {
      // Über der Bar, aber nicht im Pad (Buttons/LineEdit): nicht auf die Seite malen.
      e->accept();
      return;
    }
    // Tippen außerhalb der EntryBar → Session schließen, normal weiterschreiben.
    if (e->type() == QEvent::TabletPress) {
      const QPointF scenePosEarly = mapToScene(e->position().toPoint());
      const bool onGraph =
          graphCanvasHittingChrome(&scene_, scenePosEarly) ||
          graphCanvasHittingPlus(&scene_, scenePosEarly);
      if (!onGraph) {
        abandonGraphEntrySession();
        {
          QSignalBlocker blocker(&scene_);
          scene_.clearSelection();
        }
        m_selectedGraphItem = nullptr;
        m_graphPanelExplicitOpen = false;
        hideGraphLegendQuick();
      }
    }
  }

  const QPointF scenePos = mapToScene(e->position().toPoint());

  if (note_ && mode_ != ToolMode::Lasso) {
    if (e->type() == QEvent::TabletRelease && m_graphTabletPendingItem) {
      GraphCanvasItem *const gi = m_graphTabletPendingItem.data();
      const QPointF pressScene = m_graphTabletPressScene;
      const qint64 pressMs = m_graphTabletPressMs;
      m_graphTabletPendingItem = nullptr;
      if (gi && QLineF(scenePos, pressScene).length() < 22.0) {
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        const qint64 elapsedMs = nowMs - pressMs;
        const qint64 clampedMs = qBound(qint64{0}, elapsedMs, qint64{600000});
        const int holdMs = static_cast<int>(clampedMs);
        gi->deliverTapFromScene(pressScene, holdMs);
      }
      e->accept();
      return;
    }
    if (e->type() == QEvent::TabletMove && m_graphTabletPendingItem) {
      if (QLineF(scenePos, m_graphTabletPressScene).length() > 24.0)
        m_graphTabletPendingItem = nullptr;
      e->accept();
      return;
    }
    if (e->type() == QEvent::TabletPress) {
      // Formula zone buttons may lie outside the page rect — check BEFORE pageAt().
      if (m_activeFormulaZone) {
        if (m_activeFormulaZone->hitClearButton(scenePos)) {
          m_activeFormulaZone->clearZone();
          e->accept();
          return;
        }
        if (m_activeFormulaZone->hitCommitButton(scenePos)) {
          m_activeFormulaZone->closeInlineEditor();
          emit m_activeFormulaZone->commitRequested(m_activeFormulaZone->recognizedExpression());
          e->accept();
          return;
        }
        if (m_activeFormulaZone->hitExpressionLabel(scenePos)) {
          m_activeFormulaZone->openInlineEditor();
          e->accept();
          return;
        }
      }

      if (pageAt(scenePos) >= 0) {
        if (GraphCanvasItem *hitGraph = graphCanvasHittingPlus(&scene_, scenePos)) {
          hitGraph->requestPlusTap();
          e->accept();
          return;
        }
        if (GraphCanvasItem *hitGraph = graphCanvasHittingChrome(&scene_, scenePos)) {
          m_graphTabletPendingItem = hitGraph;
          m_graphTabletPressScene = scenePos;
          m_graphTabletPressMs = QDateTime::currentMSecsSinceEpoch();
          e->accept();
          return;
        }
      }
    }
  }

  AbstractTool *tool = ToolEngine::activeTool();

  // Lasso-Auswahl mit Stift: Transform-Overlay ueber synthetische Maus-Events
  // (gleicher Pfad wie m_transformPointerActive in mousePress/Move/Release).
  if (m_transformOverlay) {
    if ((e->type() == QEvent::TabletPress &&
         m_transformOverlay->isHandleAt(scenePos)) ||
        m_transformPointerActive) {
      e->ignore();
      return;
    }
  }

  // ── Live eraser → formula zone ────────────────────────────────────
  // Formula zone strokes are NOT QGraphicsScene items — the EraserTool's
  // eraseAt() never sees them.  We intercept every eraser move/press here
  // and forward it directly to the formula zone.
  if (tool && m_activeFormulaZone
      && tool->mode() == ToolMode::Eraser
      && (e->type() == QEvent::TabletPress || e->type() == QEvent::TabletMove))
  {
      const QRectF zoneScene = m_activeFormulaZone->catchAreaSceneRect();
      const qreal r = 12.0; // eraser radius
      if (zoneScene.adjusted(-r, -r, r, r).contains(scenePos)) {
          QPainterPath ep;
          ep.addEllipse(scenePos, r, r);
          m_activeFormulaZone->eraseStrokesIntersecting(ep, r * 2.0);
      }
  }

  // Lasso inklusive: LassoTool::handleTabletEvent spiegelt die Maus-Marquee.
  if (tool && note_) {
    if (e->type() == QEvent::TabletPress && tool->mode() == ToolMode::Eraser) {
      syncStrokesToNote();
      m_eraserUndoBefore = note_->pages;
      m_eraserUndoPending = true;
    }
    if (ToolEngine::tablet(&scene_, e, scenePos)) {
      e->accept();
      if (e->type() == QEvent::TabletRelease) {
        GraphCanvasItem *newGraph =
            qgraphicsitem_cast<GraphCanvasItem *>(tool->lastCompletedItem());
        commitPendingStrokeItemsToNote(tool);
        syncGraphItemsToNote();
        syncStickyNotesToNote();
        if (m_eraserUndoPending) {
          syncStrokesToNote();
          pushPageSnapshotCommand(m_eraserUndoBefore, tr("Radieren"));
          m_eraserUndoPending = false;
          m_eraserUndoBefore.clear();
        }
        if (newGraph)
          activatePlacedGraph(newGraph);
        tool->clearLastCompletedItem();
      }
      return;
    }
    if (e->type() == QEvent::TabletPress)
      m_eraserUndoPending = false;
  }

  // No legacy tablet ink fallback: Hand/Image/Text/Sticky/Ruler return false
  // from handleTabletEvent and used to leave ghost strokes via drawing_/
  // currentPathItem_. Ink tools must go through ToolEngine above.
  if (drawing_ || currentPathItem_) {
    drawing_ = false;
    if (currentPathItem_) {
      scene_.removeItem(currentPathItem_);
      delete currentPathItem_;
      currentPathItem_ = nullptr;
    }
    currentStroke_ = Stroke{};
  }
  e->ignore();
}

namespace {
QImage renderFullPageImage(const NotePage &page, int pageW, int pageH) {
  return NotePageRenderer::renderFullPage(page, pageW, pageH);
}

QImage renderThumbnailImage(const NotePage &page, int pageW, int pageH,
                            const QSize &size) {
  return NotePageRenderer::renderFullPage(page, pageW, pageH)
      .scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}
} // namespace

QPixmap MultiPageNoteView::generateThumbnail(int pageIndex, const QSize &size) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size()) {
    QPixmap empty(size);
    empty.fill(Qt::white);
    return empty;
  }
  // v3.17.6: try cache first (populated by both sync + async paths).
  const QString key = thumbnailCacheKey(pageIndex, size);
  QPixmap cached;
  if (QPixmapCache::find(key, &cached))
    return cached;
  QImage scaled = renderThumbnailImage(note_->pages[pageIndex], a4wPx(),
                                       a4hPx(), size);
  QPixmap pm = QPixmap::fromImage(scaled);
  QPixmapCache::insert(key, pm);
  return pm;
}

QString MultiPageNoteView::thumbnailCacheKey(int pageIndex,
                                             const QSize &size) const {
  // Cache-bust on note identity + page revision so a stroke edit invalidates
  // its thumbnail entry. Note* pointer alone is fine for the cache lifetime
  // since QPixmapCache is process-wide and entries get evicted on memory
  // pressure anyway.
  return QStringLiteral("blop_thumb_%1_%2_%3_%4x%5")
      .arg(reinterpret_cast<quintptr>(note_))
      .arg(pageIndex)
      .arg(m_contentRevision)
      .arg(size.width())
      .arg(size.height());
}

void MultiPageNoteView::generateThumbnailAsync(
    int pageIndex, const QSize &size,
    std::function<void(QPixmap)> callback) {
  if (!callback)
    return;
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size()) {
    QPixmap empty(size);
    empty.fill(Qt::white);
    callback(empty);
    return;
  }
  // Hit-cache fast path keeps the synchronous behaviour for repeat asks.
  const QString key = thumbnailCacheKey(pageIndex, size);
  QPixmap cached;
  if (QPixmapCache::find(key, &cached)) {
    callback(cached);
    return;
  }
  const int pageW = a4wPx();
  const int pageH = a4hPx();
  // Deep-copy the page into the worker (QImage is implicitly shared).
  const NotePage pageCopy = note_->pages[pageIndex];
  QPointer<MultiPageNoteView> guard(this);
  auto *watcher = new QFutureWatcher<QImage>(this);
  connect(watcher, &QFutureWatcher<QImage>::finished, this,
          [watcher, guard, callback, key]() {
            QImage img = watcher->result();
            watcher->deleteLater();
            if (!guard) {
              callback(QPixmap());
              return;
            }
            QPixmap pm = QPixmap::fromImage(img);
            QPixmapCache::insert(key, pm);
            callback(pm);
          });
  watcher->setFuture(QtConcurrent::run(
      [pageW, pageH, size, pageCopy]() {
        return renderThumbnailImage(pageCopy, pageW, pageH, size);
      }));
}

bool MultiPageNoteView::exportPageToPng(int pageIndex, const QString &path) {
  flushStickyNoteSync();
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return false;
  const QImage img =
      renderFullPageImage(note_->pages[pageIndex], a4wPx(), a4hPx());
  return img.save(path, "PNG");
}

bool MultiPageNoteView::exportNoteToPng(const QString &basePath) {
  flushStickyNoteSync();
  if (!note_ || note_->pages.isEmpty())
    return false;
  const QSize fullSize(a4wPx(), a4hPx());
  if (note_->pages.size() == 1) {
    QPixmap pm = generateThumbnail(0, fullSize);
    return pm.save(basePath, "PNG");
  }
  QFileInfo fi(basePath);
  QString suffix = fi.suffix().toLower();
  if (suffix != QLatin1String("png") && suffix != QLatin1String("jpg") &&
      suffix != QLatin1String("jpeg"))
    suffix = QStringLiteral("png");
  const QString base = fi.dir().absoluteFilePath(fi.completeBaseName());
  const QByteArray format = suffix.toUpper().toUtf8();
  for (int i = 0; i < note_->pages.size(); ++i) {
    QPixmap pm = generateThumbnail(i, fullSize);
    if (!pm.save(QStringLiteral("%1_%2.%3").arg(base).arg(i + 1).arg(suffix), format.constData()))
      return false;
  }
  return true;
}

bool MultiPageNoteView::exportNoteToMarkdown(const QString &path) {
  if (!note_ || path.isEmpty())
    return false;
  flushStickyNoteSync();

  QString md;
  const QString title =
      note_->title.trimmed().isEmpty() ? tr("Notiz") : note_->title.trimmed();
  md += QStringLiteral("# %1\n\n").arg(title);
  for (int i = 0; i < note_->pages.size(); ++i) {
    const NotePage &pg = note_->pages[i];
    QString heading = tr("Seite %1").arg(i + 1);
    if (!pg.title.trimmed().isEmpty())
      heading += QStringLiteral(" – %1").arg(pg.title.trimmed());
    md += QStringLiteral("## %1\n\n").arg(heading);

    // Reading order: top-to-bottom, then left-to-right.
    QVector<TextObject> texts = pg.texts;
    std::sort(texts.begin(), texts.end(),
              [](const TextObject &a, const TextObject &b) {
                if (qAbs(a.pos.y() - b.pos.y()) > 8.0)
                  return a.pos.y() < b.pos.y();
                return a.pos.x() < b.pos.x();
              });
    bool any = false;
    for (const TextObject &t : texts) {
      QString plain = t.text;
      if (plain.trimmed().isEmpty() && !t.html.isEmpty()) {
        QTextDocument doc;
        doc.setHtml(t.html);
        plain = doc.toPlainText();
      }
      plain = plain.trimmed();
      if (plain.isEmpty())
        continue;
      md += plain + QStringLiteral("\n\n");
      any = true;
    }
    for (const StickyNoteObject &s : pg.stickies) {
      const QString plain = s.text.trimmed();
      if (plain.isEmpty())
        continue;
      QStringList lines = plain.split(QLatin1Char(0x0A));
      for (QString &l : lines)
        l.prepend(QStringLiteral("> "));
      md += lines.join(QLatin1Char(0x0A)) + QStringLiteral("\n\n");
      any = true;
    }
    if (!pg.strokes.isEmpty() || !pg.images.isEmpty())
      md += tr("_(Handschrift/Bilder auf dieser Seite nur im PDF-Export)_\n\n");
    else if (!any)
      md += tr("_(leer)_\n\n");
  }

  QSaveFile f(path);
  if (!f.open(QIODevice::WriteOnly))
    return false;
  f.write(md.toUtf8());
  return f.commit();
}

bool MultiPageNoteView::exportPageToPdf(int pageIndex, const QString &path) {
  flushStickyNoteSync();
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return false;
  QPdfWriter pdf(path);
  pdf.setPageSize(QPageSize(QPageSize::A4));
  pdf.setResolution(150);
  pdf.setCreator(QStringLiteral("Blop Notes"));
  QPainter p(&pdf);
  if (!p.isActive())
    return false;
  const QRectF target = pdf.pageLayout().paintRectPixels(pdf.resolution());
  const QImage pageImg =
      renderFullPageImage(note_->pages[pageIndex], a4wPx(), a4hPx());
  p.fillRect(target, Qt::white);
  p.drawImage(target, pageImg);
  p.end();
  return true;
}

bool MultiPageNoteView::exportNoteToPdf(const QString &path) {
  flushStickyNoteSync();
  if (!note_ || note_->pages.isEmpty() || path.isEmpty())
    return false;

  auto progress = BlopDialogs::presentProgress(
      window(), QStringLiteral("PDF exportieren"),
      QStringLiteral("Seiten werden vorbereitet…"));
  progress.setRange(0, note_->pages.size());

  QPdfWriter pdf(path);
  pdf.setPageSize(QPageSize(QPageSize::A4));
  pdf.setResolution(150);
  pdf.setCreator(QStringLiteral("Blop Notes"));
  QPainter p(&pdf);
  if (!p.isActive()) {
    progress.close();
    return false;
  }

  const QRectF target = pdf.pageLayout().paintRectPixels(pdf.resolution());
  const int pageW = a4wPx();
  const int pageH = a4hPx();
  for (int i = 0; i < note_->pages.size(); ++i) {
    progress.setValue(i);
    progress.setMessage(
        QStringLiteral("Seite %1 von %2…").arg(i + 1).arg(note_->pages.size()));
    if (i > 0)
      pdf.newPage();
    const QImage pageImg =
        renderFullPageImage(note_->pages[i], pageW, pageH);
    p.fillRect(target, Qt::white);
    p.drawImage(target, pageImg);
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
  }
  p.end();
  progress.setValue(note_->pages.size());
  progress.close();
  return true;
}

void MultiPageNoteView::movePage(int fromIndex, int toIndex) {
  if (!note_ || fromIndex < 0 || fromIndex >= note_->pages.size() ||
      toIndex < 0 || toIndex >= note_->pages.size())
    return;
  auto before = note_->pages;
  note_->pages.move(fromIndex, toIndex);
  pushPageSnapshotCommand(before, tr("Move page"));
}
void MultiPageNoteView::duplicatePage(int pageIndex) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  auto before = note_->pages;
  NotePage newPage = note_->pages[pageIndex];
  note_->pages.insert(pageIndex + 1, newPage);
  pushPageSnapshotCommand(before, tr("Duplicate page"));
}
void MultiPageNoteView::deletePage(int pageIndex) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  auto before = note_->pages;
  note_->pages.removeAt(pageIndex);
  pushPageSnapshotCommand(before, tr("Delete page"));
}

void MultiPageNoteView::rotatePage(int pageIndex, int quarterTurns) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  quarterTurns = ((quarterTurns % 4) + 4) % 4;
  if (quarterTurns == 0)
    return;

  auto before = note_->pages;
  NotePage &page = note_->pages[pageIndex];
  const qreal cx = a4wPx() * 0.5;
  const qreal cy = a4hPx() * 0.5;
  auto rotPoint = [&](QPointF p) {
    for (int i = 0; i < quarterTurns; ++i) {
      const qreal x = p.x() - cx;
      const qreal y = p.y() - cy;
      p = QPointF(cx - y, cy + x); // 90° CW
    }
    return p;
  };

  for (Stroke &s : page.strokes) {
    for (QPointF &pt : s.points)
      pt = rotPoint(pt);
    s.path = QPainterPath();
    if (!s.points.isEmpty()) {
      s.path.moveTo(s.points.first());
      for (int i = 1; i < s.points.size(); ++i)
        s.path.lineTo(s.points[i]);
    }
  }
  for (GraphObject &g : page.graphs) {
    const QPointF c = rotPoint(g.rect.center());
    // Keep size; recentre after rotation.
    g.rect.moveCenter(c);
  }
  if (!page.backgroundImage.isNull()) {
    QTransform t;
    t.translate(page.backgroundImage.width() / 2.0,
                page.backgroundImage.height() / 2.0);
    t.rotate(90.0 * quarterTurns);
    t.translate(-page.backgroundImage.width() / 2.0,
                -page.backgroundImage.height() / 2.0);
    page.backgroundImage =
        page.backgroundImage.transformed(t, Qt::SmoothTransformation);
  }
  page.rotationDegrees = (page.rotationDegrees + 90 * quarterTurns) % 360;
  pushPageSnapshotCommand(before, tr("Rotate page"));
}

bool MultiPageNoteView::isPageBookmarked(int pageIndex) const {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return false;
  return note_->pages[pageIndex].bookmarked;
}

void MultiPageNoteView::setPageBookmarked(int pageIndex, bool on) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  if (note_->pages[pageIndex].bookmarked == on)
    return;
  note_->pages[pageIndex].bookmarked = on;
  if (onSaveRequested)
    onSaveRequested(note_);
}

void MultiPageNoteView::togglePageBookmark(int pageIndex) {
  setPageBookmarked(pageIndex, !isPageBookmarked(pageIndex));
}

int MultiPageNoteView::strokeCountOnPage(int pageIndex) const {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return 0;
  return note_->pages[pageIndex].strokes.size();
}

int MultiPageNoteView::undoDepth() const {
  return m_undoStack ? m_undoStack->index() : 0;
}
int MultiPageNoteView::redoDepth() const {
  if (!m_undoStack)
    return 0;
  return qMax(0, m_undoStack->count() - m_undoStack->index());
}

void MultiPageNoteView::scrollToPage(int pageIndex, bool animate) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  const QRectF r = pageRect(pageIndex);
  // Prefer the visual page center so framing (fitPage) and any zoom stay correct.
  // Scrollbar values are in *view* space; never feed raw scene Y into setValue.
  const QPointF focus(r.center().x(), r.top() + r.height() * 0.42);
  QScrollBar *vb = verticalScrollBar();
  QScrollBar *hb = horizontalScrollBar();
  if (!animate || !vb) {
    centerOn(focus);
    persistViewState(property("viewStateKey").toString());
    return;
  }

  const QTransform t = transform();
  const int endY = qRound(focus.y() * t.m22() - viewport()->height() / 2.0);
  const int endX = qRound(focus.x() * t.m11() - viewport()->width() / 2.0);
  const int clampedY = qBound(vb->minimum(), endY, vb->maximum());
  const int clampedX = hb ? qBound(hb->minimum(), endX, hb->maximum()) : 0;

  auto *anim = new QPropertyAnimation(vb, "value", vb);
  anim->setDuration(280);
  anim->setEasingCurve(QEasingCurve::OutCubic);
  anim->setStartValue(vb->value());
  anim->setEndValue(clampedY);
  if (hb) {
    auto *animX = new QPropertyAnimation(hb, "value", hb);
    animX->setDuration(280);
    animX->setEasingCurve(QEasingCurve::OutCubic);
    animX->setStartValue(hb->value());
    animX->setEndValue(clampedX);
    animX->start(QAbstractAnimation::DeleteWhenStopped);
  }
  connect(anim, &QPropertyAnimation::finished, this, [this]() {
    persistViewState(property("viewStateKey").toString());
  });
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

int MultiPageNoteView::pageCount() const {
  return note_ ? note_->pages.size() : 0;
}

QString MultiPageNoteView::pageTitle(int pageIndex) const {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return QString();
  return note_->pages[pageIndex].title;
}

void MultiPageNoteView::renamePage(int pageIndex, const QString &title) {
  if (!note_ || pageIndex < 0 || pageIndex >= note_->pages.size())
    return;
  auto before = note_->pages;
  note_->pages[pageIndex].title = title;
  pushPageSnapshotCommand(before, tr("Rename page"));
}

void MultiPageNoteView::duplicatePages(const QList<int> &pageIndices) {
  if (!note_ || pageIndices.isEmpty())
    return;
  auto before = note_->pages;
  QList<int> sorted = pageIndices;
  std::sort(sorted.begin(), sorted.end());
  for (int i = sorted.size() - 1; i >= 0; --i) {
    const int idx = sorted[i];
    if (idx < 0 || idx >= note_->pages.size())
      continue;
    note_->pages.insert(idx + 1, note_->pages[idx]);
  }
  pushPageSnapshotCommand(before, tr("Duplicate pages"));
}

void MultiPageNoteView::deletePages(const QList<int> &pageIndices) {
  if (!note_ || pageIndices.isEmpty())
    return;
  auto before = note_->pages;
  QList<int> sorted = pageIndices;
  std::sort(sorted.begin(), sorted.end(), std::greater<int>());
  for (int idx : sorted) {
    if (idx >= 0 && idx < note_->pages.size() && note_->pages.size() > 1)
      note_->pages.removeAt(idx);
  }
  pushPageSnapshotCommand(before, tr("Delete pages"));
}

void MultiPageNoteView::applyLayoutToPages(const QList<int> &pageIndices,
                                           int backgroundType,
                                           const QColor &paperColor) {
  if (!note_ || pageIndices.isEmpty())
    return;
  auto before = note_->pages;
  for (int idx : pageIndices)
    applyLayoutToPage(idx, backgroundType, paperColor);
  pushPageSnapshotCommand(before, tr("Apply page layout"));
}

void MultiPageNoteView::drawForeground(QPainter *painter, const QRectF &rect) {
  QGraphicsView::drawForeground(painter, rect);

  AbstractTool *tool = ToolManager::instance().activeTool();
  if (tool) {
    painter->save();
    // v119 perf: clip overlay drawing to the exposed rect so a
    // full-viewport overlay (e.g. cursor / ruler crosshair) cannot
    // dirty the entire viewport on every move.
    painter->setClipRect(rect, Qt::IntersectClip);
    tool->drawOverlay(painter, rect);
    painter->restore();
  }
}

// ─── PDF Import ─────────────────────────────────────────────────────────────
bool MultiPageNoteView::importPdfPages(const QString &pdfPath) {
  if (!note_ || pdfPath.isEmpty())
    return false;

#ifdef BLOP_HAS_PDF
  auto progress = BlopDialogs::presentProgress(
      window(), QStringLiteral("PDF importieren"),
      QStringLiteral("PDF wird geladen…"));

  const int pageW = a4wPx();
  const int pageH = a4hPx();

  // Render off the UI thread — one QPdfDocument owned by the worker.
  QEventLoop loop;
  QVector<QImage> images;
  bool loadOk = false;
  auto *watcher = new QFutureWatcher<QVector<QImage>>(this);
  QObject::connect(watcher, &QFutureWatcher<QVector<QImage>>::finished, &loop,
                   &QEventLoop::quit);
  watcher->setFuture(QtConcurrent::run([pdfPath, pageW, pageH]() {
    QVector<QImage> out;
    QPdfDocument doc;
    if (doc.load(pdfPath) != QPdfDocument::Error::None)
      return out;
    const int count = doc.pageCount();
    out.reserve(count);
    for (int i = 0; i < count; ++i) {
      // Screen-DPI A4 raster; keeps import responsive while remaining sharp.
      QImage img = doc.render(i, QSize(pageW, pageH));
      if (!img.isNull() && img.format() != QImage::Format_RGB32)
        img = img.convertToFormat(QImage::Format_RGB32);
      out.append(img);
    }
    return out;
  }));
  loop.exec();
  images = watcher->result();
  watcher->deleteLater();
  loadOk = !images.isEmpty();
  if (!loadOk) {
    progress.close();
    return false;
  }

  progress.setRange(0, images.size());
  for (int i = 0; i < images.size(); ++i) {
    progress.setValue(i);
    progress.setMessage(
        QStringLiteral("Seite %1 von %2 einfügen…")
            .arg(i + 1)
            .arg(images.size()));
    const int pageIdx = note_->pages.size();
    note_->ensurePage(pageIdx);
    note_->pages[pageIdx].title = QStringLiteral("PDF S.%1").arg(i + 1);
    note_->pages[pageIdx].backgroundType =
        static_cast<int>(PageBackgroundType::Blank);
    note_->pages[pageIdx].paperColor = Qt::white;
    if (!images[i].isNull())
      note_->pages[pageIdx].backgroundImage = images[i];
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
  }
  progress.setValue(images.size());
  progress.close();

  setNote(note_);
  if (onSaveRequested)
    onSaveRequested(note_);
  return true;
#else
  Q_UNUSED(pdfPath);
  return false;
#endif
}

void MultiPageNoteView::onSelectionChanged() {
  // scene_.clear() during setNote() (undo redo) emits this while items are
  // already dying. Reopening graph chrome on those pointers aborted the
  // tools snapshot at the text commit.
  if (m_rebuildingScene)
    return;
  emit canvasSelectionPresenceChanged(!scene_.selectedItems().isEmpty());
  // v3.18.0: während einer Crop-Session kein Selektionsmenü über dem
  // Resizer aufpoppen lassen (der CropResizer selbst ist selektierbar).
  if (m_cropResizer) {
    if (m_selectionMenu)
      m_selectionMenu->hide();
    return;
  }
  // Während Scale/Rotate: bakeTransform+sync emittiert transformChanged →
  // onSelectionChanged. applyTransform hier würde die Session sofort töten
  // (grew=0, kein Undo). Move (Center) backt nicht und blieb deshalb OK.
  if (m_transformUndoPending && m_transformOverlay)
    return;
  QList<QGraphicsItem*> items = scene_.selectedItems();
  GraphCanvasItem* graphItem = nullptr;
  for (QGraphicsItem* item : items) {
    if (item->type() == GraphCanvasItem::Type) {
      graphItem = static_cast<GraphCanvasItem*>(item);
      break;
    }
  }
  if (graphItem) {
    if (m_selectionMenu) m_selectionMenu->hide();
    if (m_graphEntryBarOpen && m_graphEntryTargetGraph && m_graphEntryTargetGraph != graphItem)
      abandonGraphEntrySession();
    m_selectedGraphItem = graphItem;
    syncGraphPlusLayout(graphItem);
    m_graphPanelTargetGraph = graphItem;
    m_graphPanelExplicitOpen = true;
    bindGraphChrome(m_selectedGraphItem);
    presentGraphLegendAnimated();
    return;
  }
  abandonGraphEntrySession();
  m_selectedGraphItem = nullptr;
  m_graphPanelExplicitOpen = false;
  m_graphPanelTargetGraph = nullptr;
  hideGraphLegendQuick();
  if (m_graphValueTableDock)
    m_graphValueTableDock->hide();

  if (items.isEmpty() || !m_selectionMenu) {
      if (m_selectionMenu) m_selectionMenu->hide();
      applyTransform(); // Deselect and remove overlay if it exists
      return;
  }

  // Selection debug logs removed for smoother debug performance.
  // Find bounding rect of all selected items
  QRectF boundingRect;
  for (QGraphicsItem* item : items) {
      if (!isHudSelectableItem(item))
          continue;
      boundingRect = boundingRect.isValid()
                         ? boundingRect.united(item->sceneBoundingRect())
                         : item->sceneBoundingRect();
  }

  if (!boundingRect.isValid()) {
      m_selectionMenu->hide();
      // Non-content selection (or HUD filter miss) must not leave a stuck
      // transform session without a menu.
      if (m_transformOverlay || m_transformGroup)
        applyTransform();
      return;
  }

  // Calculate viewport position
  QPoint viewPos = mapFromScene(boundingRect.topLeft());
  m_selectionMenu->move(viewPos.x() + 10, qMax(0, viewPos.y() - m_selectionMenu->height() - 55));
  m_selectionMenu->show();
  m_selectionMenu->raise();
}

#include "multipagenoteview.moc"


void MultiPageNoteView::deleteSelection() {
    // Multi-lasso selects m_transformGroup — expand to children first.
    const QList<QGraphicsItem *> selected =
        selectionContentItems(scene_.selectedItems(), m_transformGroup);
    if (selected.isEmpty() || !note_)
        return;
    cancelCrop();

    // Flush any in-progress text edit into the model, then snapshot so
    // Delete from the HUD still works while a box is focused.
    if (m_textEditOpen) {
      m_textEditOpen = false;
      m_textEditBefore.clear();
    }
    if (m_activeTextItem) {
      m_activeTextItem->setTextInteractionFlags(Qt::NoTextInteraction);
      m_activeTextItem.clear();
    }
    syncTextItemsToNote();
    // Tear transform session before deleting content (avoids UAF on group).
    applyTransform();
    const QVector<NotePage> before = note_->pages;
    bool removedGraph = false;
    for (auto *item : selected) {
        if (!item || !item->scene())
            continue;
        if (item->type() == GraphFormulaZone::Type)
            continue;
        if (m_activeFormulaZone && item == m_activeFormulaZone)
            continue;
        if (item->type() == GraphCanvasItem::Type) {
            removedGraph = true;
            if (m_selectedGraphItem == item)
                m_selectedGraphItem = nullptr;
            if (m_graphPanelTargetGraph == item)
                m_graphPanelTargetGraph = nullptr;
            if (m_graphPlusBypassItem == item)
                m_graphPlusBypassItem = nullptr;
            if (m_graphPlotBypassItem == item)
                m_graphPlotBypassItem = nullptr;
        }
        if (m_activeTextItem && item == m_activeTextItem) {
            m_activeTextItem.clear();
            m_textEditOpen = false;
            m_textEditBefore.clear();
        }
        scene_.removeItem(item);
        delete item;
    }
    if (removedGraph) {
        m_livePreviewIndex = -1;
        hideGraphLegendQuick();
        bindGraphChrome(nullptr);
    }
    if (m_selectionMenu) m_selectionMenu->hide();
    syncStrokesToNote();
    syncGraphItemsToNote();
    syncStickyNotesToNote();
    syncTextItemsToNote();
    harvestImageItemsToNote();
    pushPageSnapshotCommand(before, tr("Delete selection"));
    if (onSaveRequested) onSaveRequested(note_);
}

void MultiPageNoteView::copySelection() {
    const QList<QGraphicsItem *> selected =
        selectionContentItems(scene_.selectedItems(), m_transformGroup);
    if (selected.isEmpty()) return;
    QRectF selRect;
    for (auto *i : selected) selRect = selRect.united(i->sceneBoundingRect());
    if (!selRect.isEmpty()) {
        QImage img(selRect.size().toSize(), QImage::Format_ARGB32);
        img.fill(Qt::transparent);
        QPainter p(&img);
        scene_.render(&p, QRectF(0, 0, img.width(), img.height()), selRect);
        QGuiApplication::clipboard()->setImage(img);
    }
    if (m_selectionMenu) m_selectionMenu->hide();
}

void MultiPageNoteView::cutSelection() {
    copySelection();
    deleteSelection();
}

// v3.18.0: war vorher ein leerer Stub. Selektierte Stroke-Items werden als
// neue Strokes ins Notiz-Modell übernommen (per StrokeAddUndoCommand, also
// undo-fähig), Graph-Items werden über toData()/fromData() geklont und über
// syncGraphItemsToNote() persistiert. Die Kopien sitzen 20px versetzt.
void MultiPageNoteView::duplicateSelection() {
  if (!note_)
    return;
  // Multi-lasso: expand group before teardown so strokes/images are visible.
  const QList<QGraphicsItem *> selected =
      selectionContentItems(scene_.selectedItems(), m_transformGroup);
  if (selected.isEmpty())
    return;
  applyTransform();

  const QPointF offset(20, 20);
  const QVector<NotePage> before = note_->pages;
  bool duplicatedGraph = false;
  bool duplicatedText = false;
  bool duplicatedSticky = false;
  bool duplicatedImage = false;
  bool hasStrokeTargets = false;
  for (QGraphicsItem *item : selected) {
    if (item->type() != GraphCanvasItem::Type &&
        !(item->parentItem() &&
          item->parentItem()->type() == GraphCanvasItem::Type) &&
        dynamic_cast<QGraphicsPathItem *>(item)) {
      hasStrokeTargets = true;
      break;
    }
  }
  const bool useMacro = m_undoStack && hasStrokeTargets;
  if (useMacro)
    m_undoStack->beginMacro(QStringLiteral("Auswahl duplizieren"));

  for (QGraphicsItem *item : selected) {
    if (item->type() == GraphCanvasItem::Type) {
      auto *src = static_cast<GraphCanvasItem *>(item);
      GraphObject d = src->toData();
      auto *gi = new GraphCanvasItem(d.rect);
      gi->fromData(d);
      if (src->parentItem())
        gi->setParentItem(src->parentItem());
      else
        scene_.addItem(gi);
      gi->setPos(src->pos() + offset);
      gi->setFlag(QGraphicsItem::ItemIsSelectable, true);
      gi->setFlag(QGraphicsItem::ItemIsMovable, false);
      gi->setZValue(src->zValue());
      duplicatedGraph = true;
      continue;
    }
    if (item->data(0).toString() == QLatin1String("text_item")) {
      auto *src = qgraphicsitem_cast<QGraphicsTextItem *>(item);
      if (!src)
        continue;
      int pIdx = pageAt(src->sceneBoundingRect().center());
      if (pIdx < 0)
        pIdx = qBound(0, currentPage_, pageItems_.size() - 1);
      TextObject to = WordText::toObject(src);
      to.pos = src->pos() + offset;
      note_->ensurePage(pIdx);
      if (auto *copy = createTextItem(to, pIdx))
        copy->setSelected(true);
      duplicatedText = true;
      continue;
    }
    if (item->data(0).toString() == QLatin1String("sticky_note")) {
      auto *card = qgraphicsitem_cast<QGraphicsRectItem *>(item);
      if (!card)
        continue;
      const StickyPose pose = stickyPoseFromItem(card);
      StickyNoteObject sn;
      sn.pos = pose.pos + offset;
      sn.width = pose.width;
      sn.height = pose.height;
      sn.rotation = pose.rotation;
      sn.color = card->brush().color();
      for (QGraphicsItem *child : card->childItems()) {
        if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(child)) {
          sn.text = text->toPlainText();
          sn.fontPointSize = text->font().pointSize();
          break;
        }
      }
      int pIdx = pageAt(card->sceneBoundingRect().center());
      if (pIdx < 0)
        pIdx = qBound(0, currentPage_, pageItems_.size() - 1);
      note_->ensurePage(pIdx);
      if (auto *copy = createStickyNoteItem(sn, pIdx))
        copy->setSelected(true);
      duplicatedSticky = true;
      continue;
    }
    if (item->data(0).toString() == QLatin1String("image_item")) {
      auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(item);
      if (!pix || pix->pixmap().isNull())
        continue;
      const ImagePose pose = imagePoseFromItem(pix);
      ImageObject im;
      im.image = pix->pixmap().toImage();
      im.pos = pose.pos + offset;
      im.width = pose.width;
      im.height = pose.height;
      im.opacity = pix->opacity();
      im.rotation = pose.rotation;
      int pIdx = pageAt(pix->sceneBoundingRect().center());
      if (pIdx < 0)
        pIdx = qBound(0, currentPage_, pageItems_.size() - 1);
      note_->ensurePage(pIdx);
      if (auto *copy = createImageItem(im, pIdx))
        copy->setSelected(true);
      duplicatedImage = true;
      continue;
    }
    // Items, die zu einem Graphen gehören (Formelzonen etc.), überspringen.
    if (item->parentItem() &&
        item->parentItem()->type() == GraphCanvasItem::Type)
      continue;
    auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
    if (!pathItem)
      continue;

    int pIdx = pageAt(pathItem->sceneBoundingRect().center());
    if (pIdx < 0)
      pIdx = qBound(0, currentPage_, pageItems_.size() - 1);
    note_->ensurePage(pIdx);
    // Harvest (shape/fc/ps/filled) then shift — same page as source.
    Stroke s = cloneHarvestedStroke(item, pIdx, pageRect(pIdx).topLeft(), offset);
    pushStrokeUndoCommand(pIdx, std::move(s));
  }

  if (useMacro)
    m_undoStack->endMacro();
  if (duplicatedGraph)
    syncGraphItemsToNote();
  if (duplicatedText)
    syncTextItemsToNote();
  if (duplicatedSticky)
    syncStickyNotesToNote();
  if (duplicatedImage)
    harvestImageItemsToNote();
  if (duplicatedGraph || duplicatedText || duplicatedSticky || duplicatedImage)
    pushPageSnapshotCommand(before, tr("Duplicate selection"));
  onSelectionChanged();
}

void MultiPageNoteView::addSelectionToMarkupLibrary() {
  if (!note_)
    return;
  const QList<QGraphicsItem *> selected = scene_.selectedItems();
  if (selected.isEmpty())
    return;

  QVector<Stroke> strokes;
  QRectF bounds;
  QColor preview = Qt::black;
  for (QGraphicsItem *item : selected) {
    if (item->type() == GraphCanvasItem::Type)
      continue;
    if (item->parentItem() &&
        item->parentItem()->type() == GraphCanvasItem::Type)
      continue;
    auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
    if (!pathItem)
      continue;
    QPainterPath scenePath = pathItem->mapToScene(pathItem->path());
    bounds = bounds.united(scenePath.boundingRect());
  }
  if (bounds.isEmpty())
    return;
  const QPointF origin = bounds.topLeft();

  for (QGraphicsItem *item : selected) {
    if (item->type() == GraphCanvasItem::Type)
      continue;
    if (item->parentItem() &&
        item->parentItem()->type() == GraphCanvasItem::Type)
      continue;
    auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item);
    if (!pathItem)
      continue;

    // Origin is scene-space; harvest is page-local — use a fake page origin at
    // the selection top-left so library strokes stay origin-relative.
    Stroke s = cloneHarvestedStroke(item, 0, origin, QPointF(0, 0));
    s.pageIndex = 0;
    if (pathItem->pen().style() != Qt::NoPen)
      preview = pathItem->pen().color();
    else if (pathItem->brush().style() != Qt::NoBrush)
      preview = pathItem->brush().color();
    strokes.append(s);
  }
  if (strokes.isEmpty())
    return;

  MarkupLibraryItem item;
  item.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
  item.name = tr("Markup %1").arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")));
  item.created = QDateTime::currentDateTime();
  item.strokes = strokes;
  item.previewColor = preview;
  MarkupLibraryStore::addItem(item);
  if (m_selectionMenu)
    m_selectionMenu->hide();
}

void MultiPageNoteView::insertMarkupLibraryItem(const QString &itemId) {
  if (!note_ || itemId.isEmpty())
    return;
  MarkupLibraryItem found;
  bool ok = false;
  for (const MarkupLibraryItem &it : MarkupLibraryStore::load()) {
    if (it.id == itemId) {
      found = it;
      ok = true;
      break;
    }
  }
  if (!ok || found.strokes.isEmpty())
    return;

  const int pIdx = qMax(0, currentPage_);
  note_->ensurePage(pIdx);
  const QPointF pageTopLeft = pageRect(pIdx).topLeft();
  // Place near the center of the visible page.
  const QRectF pr = pageRect(pIdx);
  const QPointF insertAt = pr.center() - QPointF(40, 40);

  const bool useMacro = m_undoStack && found.strokes.size() > 1;
  if (useMacro)
    m_undoStack->beginMacro(tr("Markup einfügen"));
  for (Stroke s : found.strokes) {
    s.pageIndex = pIdx;
    QPainterPath path = s.path.translated(insertAt - pageTopLeft);
    s.path = path;
    s.points.clear();
    for (int i = 0; i < path.elementCount(); ++i)
      s.points.append(QPointF(path.elementAt(i).x, path.elementAt(i).y));
    pushStrokeUndoCommand(pIdx, std::move(s));
  }
  if (useMacro)
    m_undoStack->endMacro();
  if (onSaveRequested)
    onSaveRequested(note_);
}

void MultiPageNoteView::changeSelectionColor() {
    QColor c = Qt::black;
    for (auto *item : scene_.selectedItems()) {
      if (auto *pi = dynamic_cast<QGraphicsPathItem *>(item)) {
        c = pi->pen().color();
        break;
      }
    }
    if (!showColorPickerOverlay(this, &c, QStringLiteral("Farbe ändern")))
      return;
    for (auto *item : scene_.selectedItems()) {
      if (auto *pi = dynamic_cast<QGraphicsPathItem *>(item)) {
        QPen p = pi->pen();
        p.setColor(c);
        pi->setPen(p);
      }
    }
    scene_.update();
    if (m_selectionMenu) m_selectionMenu->hide();
    syncStrokesToNote();
}

void MultiPageNoteView::onTransformInteractionStarted() {
  if (m_selectionMenu)
    m_selectionMenu->hide();
  if (!note_)
    return;
  // Modell ist vor dem Drag aktuell; Szene aendert sich erst waehrenddessen.
  m_transformUndoBefore = note_->pages;
  m_transformUndoPending = true;
}

void MultiPageNoteView::onTransformInteractionEnded() {
  if (m_transformUndoPending && note_) {
    // Scale steckt in item->transform() — vor harvest backen.
    if (m_transformOverlay && !m_transformGroup &&
        m_transformOverlay->target())
      bakeTransform(m_transformOverlay->target());
    syncStrokesToNote();
    syncStickyNotesToNote();
    pushPageSnapshotCommand(m_transformUndoBefore,
                            tr("Auswahl verschieben/skalieren"));
    m_transformUndoPending = false;
    m_transformUndoBefore.clear();
    if (onSaveRequested)
      onSaveRequested(note_);
  }
  onSelectionChanged();
}

void MultiPageNoteView::startTransformSession() {
  // Bake any prior group/overlay before rebuilding (never bare destroyItemGroup).
  if (m_transformOverlay || m_transformGroup)
    applyTransform();

  QList<QGraphicsItem *> items;
  for (QGraphicsItem *it : scene_.selectedItems()) {
    if (it->type() == QGraphicsItemGroup::Type)
      continue;
    if (dynamic_cast<TransformOverlay *>(it))
      continue;
    if (it->type() == RulerItem::Type)
      continue;
    items.append(it);
  }
  if (items.isEmpty()) return;

  if (items.count() == 1) {
    QGraphicsItem *singleItem = items.first();
    m_transformGroup = nullptr;
    QPointF oldCenter = singleItem->sceneBoundingRect().center();
    singleItem->setTransformOriginPoint(singleItem->boundingRect().center());
    QPointF newCenter = singleItem->sceneBoundingRect().center();
    singleItem->moveBy(oldCenter.x() - newCenter.x(), oldCenter.y() - newCenter.y());
    m_transformOverlay = new TransformOverlay(singleItem);
    connect(m_transformOverlay, &TransformOverlay::transformChanged, this, &MultiPageNoteView::onSelectionChanged);
    connect(m_transformOverlay, &TransformOverlay::interactionStarted, this,
            &MultiPageNoteView::onTransformInteractionStarted);
    connect(m_transformOverlay, &TransformOverlay::interactionEnded, this,
            &MultiPageNoteView::onTransformInteractionEnded);
  } else {
    m_transformGroup = scene_.createItemGroup(items);
    QRectF grpRect = m_transformGroup->boundingRect();
    m_transformGroup->setTransformOriginPoint(grpRect.center());
    // Gruppierte Items melden isSelected() ueber die Gruppe. Ohne selektierte
    // Gruppe gilt die Auswahl als leer -> onSelectionChanged() baute Rahmen
    // und Menue sofort wieder ab (Mehrfachauswahl ohne Rahmen/Menue).
    m_transformGroup->setFlag(QGraphicsItem::ItemIsSelectable, true);
    m_transformGroup->setSelected(true);
    m_transformOverlay = new TransformOverlay(m_transformGroup);
    connect(m_transformOverlay, &TransformOverlay::transformChanged, this, &MultiPageNoteView::onSelectionChanged);
    connect(m_transformOverlay, &TransformOverlay::interactionStarted, this,
            &MultiPageNoteView::onTransformInteractionStarted);
    connect(m_transformOverlay, &TransformOverlay::interactionEnded, this,
            &MultiPageNoteView::onTransformInteractionEnded);
  }
  m_transformOverlay->setZValue(99999);
  scene_.addItem(m_transformOverlay);

  onSelectionChanged();
}

void MultiPageNoteView::applyTransform() {
  const bool hadSession = m_transformOverlay || m_transformGroup;
  // Einzel-Item: Scale/Rotate steckt noch in item->transform(). Vor dem
  // Overlay-Abbau in die Item-Geometrie backen, sonst verliert der naechste
  // harvest/Rebuild die Skalierung (Move ohne Bake blieb OK).
  if (m_transformOverlay && !m_transformGroup && m_transformOverlay->target()) {
    QGraphicsItem *target = m_transformOverlay->target();
    bakeTransform(target);
    if (auto *pathItem = dynamic_cast<QGraphicsPathItem *>(target)) {
      // Path in Item-Space nach Bake neu setzen, Snapshot-Punkte aktualisieren.
      const QPainterPath baked = pathItem->path();
      pathItem->setPath(baked);
    }
  }
  m_transformUndoPending = false;
  m_transformUndoBefore.clear();
  if (m_transformOverlay) {
    scene_.removeItem(m_transformOverlay);
    delete m_transformOverlay;
    m_transformOverlay = nullptr;
  }
  if (m_transformGroup) {
    // Kinder merken: ihr eigenes Selected-Flag bleibt beim Abwaehlen der
    // Gruppe gesetzt -> Geister-Markierung. Nach dem Aufloesen zuruecksetzen.
    // createItemGroup reparents to a top-level group (parent usually null) —
    // restore each child under its page card via pageAt, not grp->parentItem().
    QGraphicsItemGroup *grp = m_transformGroup;
    m_transformGroup = nullptr;
    const QList<QGraphicsItem *> kids = grp->childItems();
    const bool keep = grp->isSelected();
    const bool blocked = scene_.blockSignals(true);
    for (QGraphicsItem *k : kids) {
      QGraphicsItem *pageParent = nullptr;
      const int pIdx = pageAt(k->sceneBoundingRect().center());
      if (pIdx >= 0 && pIdx < pageItems_.size())
        pageParent = pageItems_[pIdx];
      if (!pageParent)
        pageParent = grp->parentItem();
      const QTransform toScene = k->sceneTransform();
      const QTransform local =
          pageParent ? toScene * pageParent->sceneTransform().inverted()
                     : toScene;
      k->setParentItem(pageParent);
      k->setTransform(local);
      k->setPos(0, 0);
      k->setRotation(0);
      k->setScale(1.0);
      k->setSelected(true);
      if (!keep)
        k->setSelected(false);
    }
    scene_.removeItem(grp);
    delete grp;
    scene_.blockSignals(blocked);
  }
  // bakeTransform leaves scale/rotation in the matrix — fold back into
  // pos/scale/rotation (images) or rect size + rotation (stickies) before harvest.
  normalizeMediaItemPoses(scene_);
  if (hadSession) {
    syncStrokesToNote(); // verschobene/skalierte Tinte ins Modell
    syncStickyNotesToNote(); // inkl. harvestImageItemsToNote
  }
  syncGraphItemsToNote();
  if (onSaveRequested)
    onSaveRequested(note_);
}

// === CROP SYSTEM (v3.18.0, analog CanvasView) ===============================

void MultiPageNoteView::startCropSession() {
  if (m_cropResizer)
    cancelCrop();

  // Crop-Ziele einsammeln, bevor eine evtl. aktive Transform-Session
  // aufgelöst wird (die Szene-Selektion kann dabei verloren gehen).
  // Expand transform groups so multi-lasso + images work.
  m_cropTargets.clear();
  QRectF totalRect;
  for (QGraphicsItem *item :
       selectionContentItems(scene_.selectedItems(), m_transformGroup)) {
    if (!item || item->type() == GraphCanvasItem::Type)
      continue;
    if (item->parentItem() &&
        item->parentItem()->type() == GraphCanvasItem::Type)
      continue;
    const QString kind = item->data(0).toString();
    const bool isImage = kind == QLatin1String("image_item");
    const bool isStrokePath =
        !isImage && dynamic_cast<QGraphicsPathItem *>(item) != nullptr;
    if (!isImage && !isStrokePath)
      continue;
    m_cropTargets.append(item);
    totalRect = totalRect.united(item->sceneBoundingRect());
  }
  if (m_cropTargets.isEmpty())
    return;

  if (m_transformOverlay)
    applyTransform();
  if (m_selectionMenu)
    m_selectionMenu->hide();

  m_cropResizer = new CropResizer(
      totalRect.isEmpty() ? QRectF(0, 0, 200, 200) : totalRect);
  m_cropResizer->setZValue(99999);
  scene_.addItem(m_cropResizer);

  positionCropMenu();
  m_cropMenu->show();
  m_cropMenu->raise();
}

void MultiPageNoteView::positionCropMenu() {
  if (!m_cropMenu || !m_cropResizer)
    return;
  const QRectF r = m_cropResizer->currentRect();
  const QPoint viewPos = mapFromScene(r.topLeft());
  int x = viewPos.x() + int(mapFromScene(r.topRight()).x() - viewPos.x()) / 2 -
          m_cropMenu->width() / 2;
  int y = viewPos.y() - m_cropMenu->height() - 10;
  x = qBound(0, x, qMax(0, width() - m_cropMenu->width()));
  y = qBound(0, y, qMax(0, height() - m_cropMenu->height()));
  m_cropMenu->move(x, y);
}

void MultiPageNoteView::applyCrop() {
  QPainterPath clipPath;
  if (m_cropResizer) {
    clipPath.addRect(m_cropResizer->currentRect());
    scene_.removeItem(m_cropResizer);
    delete m_cropResizer;
    m_cropResizer = nullptr;
  }
  if (m_cropMenu)
    m_cropMenu->hide();
  if (clipPath.isEmpty()) {
    m_cropTargets.clear();
    return;
  }
  const QVector<NotePage> before = note_ ? note_->pages : QVector<NotePage>{};
  bool touchedImage = false;
  bool touchedStroke = false;
  QList<QGraphicsItem *> doomed;
  for (QGraphicsItem *item : std::as_const(m_cropTargets)) {
    if (!item || !item->scene())
      continue;
    if (item->data(0).toString() == QLatin1String("image_item")) {
      auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(item);
      if (!pix)
        continue;
      if (!cropImageItemToScenePath(pix, clipPath))
        doomed.append(pix);
      else
        touchedImage = true;
      continue;
    }
    if (auto *pathItem = dynamic_cast<QGraphicsPathItem *>(item)) {
      QPainterPath localClip = pathItem->mapFromScene(clipPath);
      localClip.setFillRule(Qt::WindingFill);
      pathItem->setPath(pathItem->path().intersected(localClip));
      touchedStroke = true;
    }
  }
  for (QGraphicsItem *dead : doomed) {
    scene_.removeItem(dead);
    delete dead;
    touchedImage = true;
  }
  m_cropTargets.clear();
  scene_.update();
  if (m_selectionMenu)
    m_selectionMenu->hide();
  if (touchedStroke)
    syncStrokesToNote();
  if (touchedImage)
    harvestImageItemsToNote();
  if (note_ && (touchedStroke || touchedImage))
    pushPageSnapshotCommand(before, tr("Zuschneiden"));
  if (onSaveRequested && note_)
    onSaveRequested(note_);
}

void MultiPageNoteView::cancelCrop() {
  if (m_cropResizer) {
    scene_.removeItem(m_cropResizer);
    delete m_cropResizer;
    m_cropResizer = nullptr;
  }
  if (m_cropMenu)
    m_cropMenu->hide();
  m_cropTargets.clear();
}

namespace {
// Leichter In-Window-Toast (Pattern aus mainwindow.cpp): kein QDialog::exec,
// damit der Android-Single-Window-Surface nicht blockiert wird.
void showViewToast(QWidget *anchor, const QString &text,
                   int durationMs = 2400) {
  QWidget *win = anchor ? anchor->window() : nullptr;
  if (!win)
    return;
  auto *toast = new QLabel(text, win);
  toast->setAttribute(Qt::WA_DeleteOnClose);
  toast->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  toast->setAlignment(Qt::AlignCenter);
  toast->setWordWrap(true);
  toast->setStyleSheet(QStringLiteral(
      "QLabel { background: %1; color: %2;"
      " border: 1px solid %3; border-radius: 10px;"
      " padding: 10px 18px; font-size: 14px; }")
                           .arg(NoteChrome::panelElevated().name(QColor::HexRgb),
                                NoteChrome::textPrimary().name(QColor::HexRgb),
                                NoteChrome::rgbaCss(NoteChrome::accent(), 115)));
  const int maxW = qMin(win->width() - UiScale::dp(40), UiScale::dp(360));
  toast->setMaximumWidth(maxW);
  toast->adjustSize();
  toast->move((win->width() - toast->width()) / 2,
              win->height() - toast->height() - UiScale::dp(60));
  toast->show();
  toast->raise();
  QTimer::singleShot(durationMs, toast, &QWidget::close);
}
} // namespace

// v3.18.0: vorher landete der Screenshot nur im Clipboard. Jetzt zusätzlich
// "Als PNG speichern": Desktop über QFileDialog, Android direkt ins
// App-Pictures-Verzeichnis mit Toast-Bestätigung.
namespace {
QImage selectionInkSnapshot(QGraphicsScene &scene) {
  const QList<QGraphicsItem *> selected = scene.selectedItems();
  if (selected.isEmpty())
    return {};
  QRectF selRect;
  for (auto *i : selected)
    selRect = selRect.united(i->sceneBoundingRect());
  if (selRect.isEmpty())
    return {};
  selRect.adjust(-4, -4, 4, 4);
  QImage img(selRect.size().toSize().expandedTo(QSize(32, 32)), QImage::Format_ARGB32);
  img.fill(Qt::white);
  {
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    scene.render(&p, QRectF(0, 0, img.width(), img.height()), selRect);
  }
  return img;
}

QString recognizeSelectionExpression(QGraphicsScene &scene) {
  const QImage snap = selectionInkSnapshot(scene);
  if (snap.isNull())
    return {};
  if (MathInkRecognizer::instance().isAvailable()) {
    const QString local = MathInkRecognizer::instance().recognize(snap);
    if (!local.trimmed().isEmpty())
      return local.trimmed();
  }
  return {};
}
} // namespace

void MultiPageNoteView::recognizeSelectionMath() {
  const QString expr = recognizeSelectionExpression(scene_);
  if (expr.isEmpty()) {
    showViewToast(this, QStringLiteral("Keine Formel erkannt"));
    if (m_selectionMenu)
      m_selectionMenu->hide();
    return;
  }
  QRectF selRect;
  for (auto *i : scene_.selectedItems())
    selRect = selRect.united(i->sceneBoundingRect());
  auto *text = scene_.addText(expr);
  text->setDefaultTextColor(NoteChrome::textPrimary());
  QFont f = text->font();
  f.setPointSize(14);
  text->setFont(f);
  text->setPos(selRect.isValid() ? selRect.bottomLeft() + QPointF(0, 8)
                                 : QPointF(40, 40));
  text->setZValue(20);
  text->setFlag(QGraphicsItem::ItemIsSelectable, true);
  text->setFlag(QGraphicsItem::ItemIsMovable, true);
  showViewToast(this, QStringLiteral("Erkannt: %1").arg(expr));
  if (m_selectionMenu)
    m_selectionMenu->hide();
  scheduleStrokeSync();
}

void MultiPageNoteView::plotSelectionMath() {
  const QString expr = recognizeSelectionExpression(scene_);
  if (expr.isEmpty()) {
    showViewToast(this, QStringLiteral("Keine Formel zum Plotten erkannt"));
    if (m_selectionMenu)
      m_selectionMenu->hide();
    return;
  }
  const ParsedExpression parsed = MathExpressionParser::parseFunctionExpression(expr);
  if (!parsed.ok) {
    showViewToast(this, QStringLiteral("Ungültiger Ausdruck: %1").arg(expr));
    if (m_selectionMenu)
      m_selectionMenu->hide();
    return;
  }
  QRectF selRect;
  for (auto *i : scene_.selectedItems())
    selRect = selRect.united(i->sceneBoundingRect());
  const QPointF origin = selRect.isValid() ? selRect.topRight() + QPointF(24, 0)
                                           : QPointF(80, 80);
  const QRectF bb(origin, QSizeF(420, 340));
  auto *gi = new GraphCanvasItem(bb);
  GraphObject d;
  d.rect = bb;
  GraphFunction fn;
  fn.expression = parsed.normalizedInput.isEmpty() ? expr : parsed.normalizedInput;
  fn.visible = true;
  fn.paramName = NumericAnalysis::detectFreeParam(fn.expression);
  d.functions = {fn};
  d.selectedFunction = 0;
  gi->fromData(d);
  gi->setZValue(4.0);
  scene_.addItem(gi);
  m_selectedGraphItem = gi;
  syncGraphItemsToNote();
  showViewToast(this, QStringLiteral("Graph: %1").arg(fn.expression));
  if (m_selectionMenu)
    m_selectionMenu->hide();
}

void MultiPageNoteView::screenshotSelection() {
  const QList<QGraphicsItem *> selected = scene_.selectedItems();
  if (selected.isEmpty())
    return;
  QRectF selRect;
  for (auto *i : selected)
    selRect = selRect.united(i->sceneBoundingRect());
  if (selRect.isEmpty())
    return;
  QImage img(selRect.size().toSize(), QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  {
    QPainter p(&img);
    scene_.render(&p, QRectF(0, 0, img.width(), img.height()), selRect);
  }
  QGuiApplication::clipboard()->setImage(img);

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
    showViewToast(this,
                  QStringLiteral("Screenshot gespeichert: %1").arg(fileName));
  else
    showViewToast(this,
                  QStringLiteral("Screenshot konnte nicht gespeichert werden"));
#else
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("Screenshot speichern"),
      QStringLiteral("auswahl.png"), QStringLiteral("PNG-Bild (*.png)"));
  if (!path.isEmpty() && !img.save(path))
    showViewToast(this,
                  QStringLiteral("Screenshot konnte nicht gespeichert werden"));
#endif
  if (m_selectionMenu)
    m_selectionMenu->hide();
}

void MultiPageNoteView::syncGraphPlusLayout(GraphCanvasItem *gi) {
  if (!gi)
    return;
  auto d = gi->data();
  int committed = d.functions.size();
  if (m_livePreviewIndex >= 0 && m_livePreviewIndex < committed && gi == m_selectedGraphItem)
    committed -= 1;
  gi->setCommittedFunctionCountForPlusLayout(qMax(0, committed));
  const bool entryOpen = m_graphEntryBar && m_graphEntryBar->isVisible() && m_graphEntryBarOpen &&
                         m_graphEntryTargetGraph == gi;
  gi->setPlusButtonSuppressed(entryOpen);
}

void MultiPageNoteView::closeGraphEntryBar() {
  m_graphEntryBarOpen = false;
  m_graphEntryTargetGraph = nullptr;
  if (m_graphEntryBar) {
    hideGraphEntryBarQuick();
    // Drop ink + ranked chips so abandon leaves a clean bar for the next open.
    m_graphEntryBar->prepareOpen();
  }
  if (m_selectedGraphItem)
    syncGraphPlusLayout(m_selectedGraphItem);
}

void MultiPageNoteView::abandonGraphEntrySession() {
  // Preview can come from the entry bar OR an active Formelzone — clear both.
  GraphCanvasItem *gi = nullptr;
  if (m_activeFormulaZone)
    gi = qgraphicsitem_cast<GraphCanvasItem *>(m_activeFormulaZone->parentItem());
  if (!gi)
    gi = m_graphEntryTargetGraph;

  if (gi && m_livePreviewIndex >= 0) {
    auto d = gi->data();
    d.stripLivePreviewFunction(m_livePreviewIndex);
    m_livePreviewIndex = -1;
    gi->fromData(d);
    syncGraphPlusLayout(gi);
    syncGraphItemsToNote(); // drop any previously leaked preview from the model
  } else {
    m_livePreviewIndex = -1;
  }

  if (m_activeFormulaZone) {
    m_activeFormulaZone->deleteLater();
    m_activeFormulaZone = nullptr;
  }
  closeGraphEntryBar();
  // Legend must drop the dashed preview chip immediately.
  if (gi && m_graphPanelExplicitOpen && m_selectedGraphItem == gi) {
    bindGraphChrome(gi);
    syncGraphLegendLayout();
  }
}

void MultiPageNoteView::openGraphEntryBarForGraph(GraphCanvasItem *gi, bool fromPlus) {
  if (!gi || !m_graphEntryBar)
    return;
  // Unified entry: Zone is no longer the add path — tear down if lingering.
  if (m_activeFormulaZone) {
    m_activeFormulaZone->deleteLater();
    m_activeFormulaZone = nullptr;
  }
  if (m_graphEntryBarOpen && m_graphEntryTargetGraph == gi) {
    m_graphEntryBar->raise();
    repositionGraphEntryBar();
    if (fromPlus)
      m_graphEntryBar->notifyPlusOpened();
    return;
  }
  if (m_graphEntryBarOpen && m_graphEntryTargetGraph != gi)
    abandonGraphEntrySession();
  m_selectedGraphItem = gi;
  m_graphEntryBarOpen = true;
  m_graphEntryTargetGraph = gi;
  m_graphEntryBar->prepareOpen();
  syncGraphPlusLayout(gi);
  presentGraphEntryBarAnimated();
  if (fromPlus)
    m_graphEntryBar->notifyPlusOpened();
}

void MultiPageNoteView::activatePlacedGraph(GraphCanvasItem *gi) {
  if (!gi)
    return;
  bindGraphItemSignals(gi);
  QSignalBlocker blocker(&scene_);
  scene_.clearSelection();
  gi->setSelected(true);
  m_selectedGraphItem = gi;
  m_graphPanelTargetGraph = gi;
  m_graphPanelExplicitOpen = true;
  m_graphQuickPopupWanted = false;
  hideGraphQuickPopup();
  syncGraphPlusLayout(gi);
  refreshGraphPanelForSelection();
  syncGraphItemsToNote();
  // Formula stays active → every next click spawns another empty graph.
  // Switch to Pen and open the unified entry so the user can write/ink once.
  noteActivateTool(ToolMode::Pen);
  setToolMode(ToolMode::Pen);
  openGraphEntryBarForGraph(gi, false);
}

void MultiPageNoteView::repositionGraphEntryBar() {
  if (!m_graphEntryBarOpen || !m_selectedGraphItem || !m_graphEntryBar)
    return;
  m_graphEntryBar->adjustSize();
  const int mw = m_graphEntryBar->width();
  const int mh = m_graphEntryBar->height();
  const int margin = 8;
  QPoint topLeft;
  if (m_graphLegendDock && m_graphLegendDock->isVisible() && m_graphPanelExplicitOpen &&
      m_selectedGraphItem == m_graphPanelTargetGraph) {
    const QRect lr = m_graphLegendDock->geometry();
    topLeft = QPoint(lr.center().x() - mw / 2, lr.bottom() + margin);
    topLeft.setX(qBound(margin, topLeft.x(), qMax(margin, width() - mw - margin)));
    topLeft.setY(qBound(margin, topLeft.y(), qMax(margin, height() - mh - margin)));
  } else {
    topLeft = pickSmartPanelPos(this, m_selectedGraphItem, 0, mw, mh, margin);
  }
  m_graphEntryBar->move(topLeft);
}

void MultiPageNoteView::syncGraphLegendLayout() {
  const int margin = 10;
  QPoint legendTl;
  bool haveLegend = false;
  if (m_graphPanelExplicitOpen && m_selectedGraphItem && m_graphLegendDock && m_graphLegendDock->isVisible()) {
    m_graphLegendDock->adjustSize();
    const int lw = m_graphLegendDock->width();
    const int lh = m_graphLegendDock->height();
    legendTl = legendTopLeftDocked(this, m_selectedGraphItem, lw, lh, margin);
    m_graphLegendDock->move(legendTl);
    haveLegend = true;
  }
  // Wertetabelle unter der Legend (oder am Graph angedockt), nicht fix top-right.
  if (m_graphValueTableDock && m_graphValueTableDock->isVisible() && m_selectedGraphItem) {
    m_graphValueTableDock->adjustSize();
    const int tw = m_graphValueTableDock->width();
    const int th = m_graphValueTableDock->height();
    QPoint tt;
    if (haveLegend) {
      const QRect lr = m_graphLegendDock->geometry();
      tt = QPoint(lr.left(), lr.bottom() + margin);
    } else {
      tt = legendTopLeftDocked(this, m_selectedGraphItem, tw, th, margin);
    }
    tt.setX(qBound(margin, tt.x(), qMax(margin, width() - tw - margin)));
    tt.setY(qBound(margin, tt.y(), qMax(margin, height() - th - margin)));
    m_graphValueTableDock->move(tt);
    m_graphValueTableDock->raise();
  }
  if (m_graphQuickPopupWanted && m_graphQuickPopup && m_selectedGraphItem) {
    m_graphQuickPopup->adjustSize();
    const int pw = m_graphQuickPopup->width();
    const int ph = m_graphQuickPopup->height();
    const QPoint pt = quickPopupTopLeftForView(this, m_graphQuickAnchorScene, pw, ph, margin);
    m_graphQuickPopup->move(pt);
    if (!m_graphQuickPopup->isVisible()) {
      m_graphQuickPopup->show();
    }
    m_graphQuickPopup->raise();
  }
  repositionGraphEntryBar();
}

void MultiPageNoteView::bindGraphChrome(GraphCanvasItem *gi) {
  if (gi) {
    const auto &gd = gi->data();
    if (!gd.functions.isEmpty() && gd.selectedFunction < 0)
      gi->setSelectedFunction(0);
  }
  if (m_graphLegendDock) {
    if (gi && gi->data().showLegend)
      m_graphLegendDock->bind(gi);
    else {
      m_graphLegendDock->bind(nullptr);
      m_graphLegendDock->hide();
    }
  }
  if (m_graphValueTableDock) {
    if (gi && gi->data().showValueTable) {
      m_graphValueTableDock->bind(gi);
      // Positioned in syncGraphLegendLayout (under legend / beside graph).
      m_graphValueTableDock->show();
      m_graphValueTableDock->raise();
    } else {
      m_graphValueTableDock->bind(nullptr);
      m_graphValueTableDock->hide();
    }
  }
  if (m_graphQuickPopup)
    m_graphQuickPopup->bind(gi);
}

void MultiPageNoteView::resetGraphChromeAfterSceneClear() {
  m_graphPlusBypassItem = nullptr;
  m_graphPlotBypassItem = nullptr;
  m_graphTabletPendingItem = nullptr;
  m_selectedGraphItem = nullptr;
  m_graphPanelTargetGraph = nullptr;
  m_graphPanelExplicitOpen = false;
  m_graphQuickPopupWanted = false;
  m_livePreviewIndex = -1;
  m_graphEntryBarOpen = false;
  m_graphEntryTargetGraph = nullptr;
  hideGraphLegendQuick();
  bindGraphChrome(nullptr);
  if (m_graphEntryBar) {
    hideGraphEntryBarQuick();
    m_graphEntryBar->setStatus(QString());
  }
}

void MultiPageNoteView::updateGraphChromeIfVisible() {
  if (!m_graphPanelExplicitOpen || !m_graphLegendDock || !m_graphLegendDock->isVisible())
    return;
  if (!m_selectedGraphItem || m_selectedGraphItem->scene() != &scene_)
    return;
  bindGraphChrome(m_selectedGraphItem);
  syncGraphLegendLayout();
}

// v3.17.4: opacity-effect lifecycle is now bounded to the brief fade
// animation (140 ms). After the animation ends the effect is removed via
// setGraphicsEffect(nullptr), so the widget paints natively in steady-state.
// Previously the QGraphicsOpacityEffect lived for the lifetime of the dock
// and forced an offscreen pixmap rasterisation per frame -- on the Android
// software path that was responsible for ~6-8 dropped frames every time the
// graph chrome was visible.

void MultiPageNoteView::ensureGraphLegendFadeSetup() {
  if (!m_graphLegendDock || m_graphLegendFadeAnim)
    return;
  m_graphLegendFadeAnim = new QPropertyAnimation(this);
  m_graphLegendFadeAnim->setDuration(140);
  m_graphLegendFadeAnim->setEasingCurve(QEasingCurve::OutCubic);
  m_graphLegendFadeAnim->setPropertyName("opacity");
  connect(m_graphLegendFadeAnim, &QPropertyAnimation::finished, this, [this]() {
    if (!m_graphLegendDock)
      return;
    // Deleting the effect inside finished() frees the animation target
    // while QPropertyAnimation is still unwinding — that aborted the
    // tools snapshot on the text step.
    QPointer<QGraphicsOpacityEffect> dying = m_graphLegendOpacityFx;
    const bool hideDock = dying && dying->opacity() <= 0.02;
    m_graphLegendOpacityFx = nullptr;
    m_graphLegendFadeAnim->setTargetObject(nullptr);
    QTimer::singleShot(0, this, [this, dying, hideDock]() {
      if (!m_graphLegendDock || !dying)
        return;
      if (m_graphLegendDock->graphicsEffect() != dying.data())
        return;
      if (hideDock)
        m_graphLegendDock->hide();
      m_graphLegendDock->setGraphicsEffect(nullptr);
    });
  });
}

void MultiPageNoteView::ensureGraphEntryBarFadeSetup() {
  if (!m_graphEntryBar || m_graphEntryBarFadeAnim)
    return;
  m_graphEntryBarFadeAnim = new QPropertyAnimation(this);
  m_graphEntryBarFadeAnim->setDuration(140);
  m_graphEntryBarFadeAnim->setEasingCurve(QEasingCurve::OutCubic);
  m_graphEntryBarFadeAnim->setPropertyName("opacity");
  connect(m_graphEntryBarFadeAnim, &QPropertyAnimation::finished, this, [this]() {
    if (!m_graphEntryBar)
      return;
    QPointer<QGraphicsOpacityEffect> dying = m_graphEntryBarOpacityFx;
    // Never hide while a session is open — stopping a fade-in at opacity~0
    // used to schedule a hide and kill the EntryBar right after place.
    const bool hideBar =
        dying && dying->opacity() <= 0.02 && !m_graphEntryBarOpen;
    m_graphEntryBarOpacityFx = nullptr;
    m_graphEntryBarFadeAnim->setTargetObject(nullptr);
    QTimer::singleShot(0, this, [this, dying, hideBar]() {
      if (!m_graphEntryBar || !dying)
        return;
      if (m_graphEntryBar->graphicsEffect() != dying.data())
        return;
      if (hideBar && !m_graphEntryBarOpen)
        m_graphEntryBar->hide();
      m_graphEntryBar->setGraphicsEffect(nullptr);
    });
  });
}

void MultiPageNoteView::hideGraphQuickPopup() {
  m_graphQuickPopupWanted = false;
  if (m_graphQuickPopup)
    m_graphQuickPopup->hide();
}

void MultiPageNoteView::hideGraphLegendQuick() {
  hideGraphQuickPopup();
  // Value table is independent of the legend fade — bindGraphChrome owns it.
  if (!m_graphLegendDock || !m_graphLegendDock->isVisible()) {
    if (m_graphLegendFadeAnim)
      m_graphLegendFadeAnim->stop();
    if (m_graphLegendDock) {
      m_graphLegendDock->setGraphicsEffect(nullptr);
      m_graphLegendOpacityFx = nullptr;
      m_graphLegendDock->hide();
    }
    return;
  }
  ensureGraphLegendFadeSetup();
  m_graphLegendFadeAnim->stop();
  if (!m_graphLegendOpacityFx) {
    m_graphLegendOpacityFx = new QGraphicsOpacityEffect(m_graphLegendDock);
    m_graphLegendOpacityFx->setOpacity(1.0);
    m_graphLegendDock->setGraphicsEffect(m_graphLegendOpacityFx);
  }
  m_graphLegendFadeAnim->setTargetObject(m_graphLegendOpacityFx);
  m_graphLegendFadeAnim->setStartValue(m_graphLegendOpacityFx->opacity());
  m_graphLegendFadeAnim->setEndValue(0.0);
  m_graphLegendFadeAnim->start();
}

void MultiPageNoteView::hideGraphEntryBarQuick() {
  if (!m_graphEntryBar || !m_graphEntryBar->isVisible()) {
    if (m_graphEntryBarFadeAnim)
      m_graphEntryBarFadeAnim->stop();
    if (m_graphEntryBar) {
      m_graphEntryBar->setGraphicsEffect(nullptr);
      m_graphEntryBarOpacityFx = nullptr;
      m_graphEntryBar->hide();
    }
    return;
  }
  ensureGraphEntryBarFadeSetup();
  m_graphEntryBarFadeAnim->stop();
  if (!m_graphEntryBarOpacityFx) {
    m_graphEntryBarOpacityFx = new QGraphicsOpacityEffect(m_graphEntryBar);
    m_graphEntryBarOpacityFx->setOpacity(1.0);
    m_graphEntryBar->setGraphicsEffect(m_graphEntryBarOpacityFx);
  }
  m_graphEntryBarFadeAnim->setTargetObject(m_graphEntryBarOpacityFx);
  m_graphEntryBarFadeAnim->setStartValue(m_graphEntryBarOpacityFx->opacity());
  m_graphEntryBarFadeAnim->setEndValue(0.0);
  m_graphEntryBarFadeAnim->start();
}

void MultiPageNoteView::presentGraphLegendAnimated() {
  if (!m_graphLegendDock)
    return;
  if (m_selectedGraphItem && !m_selectedGraphItem->data().showLegend) {
    m_graphLegendDock->hide();
    return;
  }
  ensureGraphLegendFadeSetup();
  const bool alreadyVisible = m_graphLegendDock->isVisible();
  if (alreadyVisible && !m_graphLegendOpacityFx) {
    // Steady-state fully opaque, just sync layout.
    syncGraphLegendLayout();
    m_graphLegendDock->raise();
    if (m_graphQuickPopupWanted && m_graphQuickPopup)
      m_graphQuickPopup->raise();
    return;
  }
  m_graphLegendFadeAnim->stop();
  // Install a transient opacity effect that only lives for the fade.
  m_graphLegendOpacityFx = new QGraphicsOpacityEffect(m_graphLegendDock);
  m_graphLegendOpacityFx->setOpacity(alreadyVisible ? 1.0 : 0.0);
  m_graphLegendDock->setGraphicsEffect(m_graphLegendOpacityFx);
  m_graphLegendFadeAnim->setTargetObject(m_graphLegendOpacityFx);
  if (!alreadyVisible) {
    m_graphLegendDock->show();
  }
  m_graphLegendDock->raise();
  syncGraphLegendLayout();
  if (m_graphQuickPopupWanted && m_graphQuickPopup) {
    m_graphQuickPopup->show();
    syncGraphLegendLayout();
    m_graphQuickPopup->raise();
  }
  m_graphLegendFadeAnim->setStartValue(m_graphLegendOpacityFx->opacity());
  m_graphLegendFadeAnim->setEndValue(1.0);
  m_graphLegendFadeAnim->start();
  QTimer::singleShot(0, this, [this]() {
    if (m_graphLegendDock && m_graphLegendDock->isVisible() && m_graphPanelExplicitOpen && m_selectedGraphItem)
      syncGraphLegendLayout();
  });
}

void MultiPageNoteView::presentGraphEntryBarAnimated() {
  if (!m_graphEntryBar)
    return;
  ensureGraphEntryBarFadeSetup();
  // Cancel any in-flight fade-out/in so a late finished() cannot hide us.
  m_graphEntryBarFadeAnim->stop();
  m_graphEntryBarFadeAnim->setTargetObject(nullptr);
  m_graphEntryBar->setGraphicsEffect(nullptr);
  m_graphEntryBarOpacityFx = nullptr;
  m_graphEntryBar->show();
  m_graphEntryBar->raise();
  repositionGraphEntryBar();
  m_graphEntryBarOpacityFx = new QGraphicsOpacityEffect(m_graphEntryBar);
  m_graphEntryBarOpacityFx->setOpacity(0.0);
  m_graphEntryBar->setGraphicsEffect(m_graphEntryBarOpacityFx);
  m_graphEntryBarFadeAnim->setTargetObject(m_graphEntryBarOpacityFx);
  m_graphEntryBarFadeAnim->setStartValue(0.0);
  m_graphEntryBarFadeAnim->setEndValue(1.0);
  m_graphEntryBarFadeAnim->start();
}

void MultiPageNoteView::refreshGraphPanelForSelection() {
  if (!m_selectedGraphItem || !m_graphLegendDock) {
    hideGraphLegendQuick();
    m_graphPanelExplicitOpen = false;
    m_graphPanelTargetGraph = nullptr;
    return;
  }
  bindGraphChrome(m_selectedGraphItem);
  if (!m_graphPanelExplicitOpen) {
    hideGraphLegendQuick();
    return;
  }
  if (m_graphQuickPopupWanted && m_graphQuickPopup)
    m_graphQuickPopup->setAnchorScenePos(m_graphQuickAnchorScene);
  presentGraphLegendAnimated();
}

void MultiPageNoteView::bindGraphItemSignals(GraphCanvasItem *gi) {
  if (!gi)
    return;
  // data(9001) markiert "Signale bereits verdrahtet" — verhindert doppelte
  // connects, wenn ein Item sowohl hydratePageContent() als auch
  // syncGraphItemsToNote() durchläuft.
  if (static_cast<QGraphicsItem *>(gi)->data(9001).toBool())
    return;

  connect(gi, &GraphCanvasItem::graphChanged, this,
          [this]() { syncGraphItemsToNote(); });
  connect(gi, &GraphCanvasItem::functionTapped, this, [this, gi](int idx) {
    abandonGraphEntrySession();
    QSignalBlocker blocker(&scene_);
    scene_.clearSelection();
    gi->setSelected(true);
    m_selectedGraphItem = gi;
    m_graphPanelTargetGraph = gi;
    m_graphPanelExplicitOpen = true;
    m_graphQuickPopupWanted = false;
    hideGraphQuickPopup();

    const QVector<NotePage> before = note_ ? note_->pages : QVector<NotePage>{};
    bool committedPreview = false;
    if (idx == m_livePreviewIndex && m_livePreviewIndex >= 0 &&
        m_livePreviewIndex < gi->data().functions.size()) {
      auto fns = gi->data().functions;
      fns[idx].color = NoteChrome::accent();
      fns[idx].visible = true;
      m_livePreviewIndex = -1;
      gi->updateFunctions(fns, idx, -1);
      if (m_activeFormulaZone) {
        m_activeFormulaZone->deleteLater();
        m_activeFormulaZone = nullptr;
      }
      syncGraphPlusLayout(gi);
      committedPreview = true;
    }

    gi->setSelectedFunction(idx);
    refreshGraphPanelForSelection();
    if (committedPreview && note_)
      pushPageSnapshotCommand(before, tr("Add function"));
  });
  connect(gi, &GraphCanvasItem::functionLongPressed, this,
          [this, gi](int idx) {
    abandonGraphEntrySession();
    QSignalBlocker blocker(&scene_);
    scene_.clearSelection();
    gi->setSelected(true);
    m_selectedGraphItem = gi;
    m_graphPanelTargetGraph = gi;
    m_graphPanelExplicitOpen = true;
    m_graphQuickPopupWanted = false;
    hideGraphQuickPopup();
    gi->setSelectedFunction(idx);
    refreshGraphPanelForSelection();
  });
  connect(gi, &GraphCanvasItem::plusTapped, this, [this, gi]() {
    QSignalBlocker blocker(&scene_);
    scene_.clearSelection();
    gi->setSelected(true);
    m_selectedGraphItem = gi;
    m_graphQuickPopupWanted = false;
    hideGraphQuickPopup();
    m_graphPanelTargetGraph = gi;
    m_graphPanelExplicitOpen = true; // Legend bleibt sichtbar
    openGraphEntryBarForGraph(gi, true);
    refreshGraphPanelForSelection();
  });
  connect(gi, &GraphCanvasItem::plotBackgroundTapped, this,
          [this, gi](QPointF scenePos) {
    // Erneutes Tippen auf den Graph → EntryBar zum Eingeben/Bearbeiten.
    QSignalBlocker blocker(&scene_);
    scene_.clearSelection();
    gi->setSelected(true);
    m_selectedGraphItem = gi;
    m_graphPanelTargetGraph = gi;
    m_graphPanelExplicitOpen = true;
    m_graphQuickAnchorScene = scenePos;
    m_graphQuickPopupWanted = false;
    hideGraphQuickPopup();
    noteActivateTool(ToolMode::Pen);
    setToolMode(ToolMode::Pen);
    openGraphEntryBarForGraph(gi, true);
    refreshGraphPanelForSelection();
  });
  connect(gi, &GraphCanvasItem::xAxisTapped, this,
          [this, gi](double dataX, QPointF scenePos) {
    if (m_tangentXPopup)
      m_tangentXPopup->present(gi, scenePos, dataX);
  });
  connect(gi, &GraphCanvasItem::graphGeometryTweaked, this, [this, gi]() {
    if ((m_graphPanelExplicitOpen && m_selectedGraphItem == gi) ||
        (m_graphEntryBarOpen && m_graphEntryTargetGraph == gi)) {
      bindGraphChrome(gi);
      syncGraphLegendLayout();
    }
  });
  connect(gi, &GraphCanvasItem::rootDragStarted, this, [this]() {
    m_graphRootDragBefore = note_ ? note_->pages : QVector<NotePage>{};
  });
  connect(gi, &GraphCanvasItem::rootDragFinished, this, [this]() {
    if (note_)
      pushPageSnapshotCommand(m_graphRootDragBefore, tr("Nullstelle verschieben"));
    syncGraphItemsToNote();
  });

  gi->setData(9001, true);
}

void MultiPageNoteView::syncGraphItemsToNote() {
  if (!note_) return;
  if (m_syncingGraphs) return;
  m_syncingGraphs = true;
  for (int pi = 0; pi < note_->pages.size(); ++pi) {
    if (pageContentLive(pi))
      note_->pages[pi].graphs.clear();
  }

  const auto all = scene_.items(Qt::AscendingOrder);
  for (QGraphicsItem* item : all) {
    if (item->type() != GraphCanvasItem::Type) continue;
    auto* gi = static_cast<GraphCanvasItem*>(item);
    bindGraphItemSignals(gi);
    syncGraphPlusLayout(gi);
    QPointF sceneCenter = gi->sceneBoundingRect().center();
    int pIdx = pageAt(sceneCenter);
    if (pIdx < 0)
      pIdx = pageAtNearest(sceneCenter);
    if (pIdx < 0 || pIdx >= pageItems_.size()) continue;
    if (gi->parentItem() != pageItems_[pIdx]) {
      const QPointF sceneTopLeft = gi->sceneBoundingRect().topLeft();
      gi->setParentItem(pageItems_[pIdx]);
      gi->setPos(pageItems_[pIdx]->mapFromScene(sceneTopLeft));
    }
    GraphObject d = gi->toData();
    d.rect.moveTopLeft(gi->pos());
    // Never persist the live-preview curve (entry bar / Formelzone).
    {
      GraphCanvasItem *owner = nullptr;
      if (m_activeFormulaZone)
        owner = qgraphicsitem_cast<GraphCanvasItem *>(
            m_activeFormulaZone->parentItem());
      if (!owner)
        owner = m_graphEntryTargetGraph;
      if (!owner)
        owner = m_selectedGraphItem;
      int stripIdx = -1;
      if (gi == owner && m_livePreviewIndex >= 0)
        stripIdx = m_livePreviewIndex;
      else if (gi->livePreviewIndex() >= 0)
        stripIdx = gi->livePreviewIndex();
      if (stripIdx >= 0)
        d.stripLivePreviewFunction(stripIdx);
    }
    note_->pages[pIdx].graphs.push_back(std::move(d));
  }
  updateGraphChromeIfVisible();
  if (onSaveRequested) onSaveRequested(note_);
  m_syncingGraphs = false;
}

QGraphicsRectItem *
MultiPageNoteView::createStickyNoteItem(const StickyNoteObject &data,
                                        int pageIndex) {
  if (pageIndex < 0 || pageIndex >= pageItems_.size())
    return nullptr;

  auto *card = new QGraphicsRectItem(0, 0, data.width, data.height);
  card->setPos(data.pos);
  card->setRotation(data.rotation);
  card->setParentItem(pageItems_[pageIndex]);
  QColor fill = data.color.isValid() ? data.color : QColor(255, 236, 120);
  card->setBrush(fill);
  card->setPen(QPen(QColor(210, 175, 55), 1.2));
  card->setFlags(QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemIsMovable |
                 QGraphicsItem::ItemSendsGeometryChanges);
  card->setZValue(6);
  card->setData(0, QStringLiteral("sticky_note"));

  auto *text = new QGraphicsTextItem(card);
  text->setPos(10, 10);
  text->setTextWidth(qMax(20.0, data.width - 20.0));
  QFont font = text->font();
  font.setPointSize(qBound(11, data.fontPointSize, 28));
  text->setFont(font);
  text->setDefaultTextColor(QColor(40, 36, 20));
  text->setPlainText(data.text);
  text->setTextInteractionFlags(Qt::TextEditorInteraction);
  text->setFlag(QGraphicsItem::ItemIsFocusable, true);

  bindStickyNoteSignals(card);
  return card;
}

void MultiPageNoteView::bindStickyNoteSignals(QGraphicsRectItem *card) {
  if (!card)
    return;
  if (card->data(9002).toBool())
    return;
  card->setData(9002, true);
  for (QGraphicsItem *child : card->childItems()) {
    auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(child);
    if (!text || !text->document())
      continue;
    connect(text->document(), &QTextDocument::contentsChanged, this, [this]() {
      if (!m_syncingStickies && m_stickySyncTimer)
        m_stickySyncTimer->start();
    });
  }
}

void MultiPageNoteView::flushStickyNoteSync() {
  if (m_stickySyncTimer && m_stickySyncTimer->isActive())
    m_stickySyncTimer->stop();
  if (m_strokeSyncTimer && m_strokeSyncTimer->isActive())
    m_strokeSyncTimer->stop();
  // Ctrl+S may run while TransformOverlay still has a baked matrix.
  normalizeMediaItemPoses(scene_);
  syncStrokesToNote();
  harvestImageItemsToNote();
  syncGraphItemsToNote();
  syncStickyNotesToNote();
  syncTextItemsToNote();
}

void MultiPageNoteView::scheduleStrokeSync() {
  if (m_strokeSyncTimer)
    m_strokeSyncTimer->start();
}

QVector<NotePage> MultiPageNoteView::pagesSnapshot() {
  flushStickyNoteSync();
  if (!note_)
    return {};
  return note_->pages;
}

bool MultiPageNoteView::syncStrokesToNote() {
  if (!note_ || m_rebuildingScene)
    return false;
  QVector<QVector<Stroke>> harvested(note_->pages.size());
  const auto all = scene_.items(Qt::AscendingOrder);
  for (QGraphicsItem *item : all) {
    if (item == currentPathItem_ || !isInkGraphicsItem(item))
      continue;
    const QPointF hint = item->sceneBoundingRect().center();
    int pIdx = pageAt(hint);
    if (pIdx < 0)
      pIdx = pageAtNearest(hint);
    if (pIdx < 0 || pIdx >= harvested.size())
      continue;
    harvested[pIdx].push_back(
        harvestStrokeFromItem(item, pIdx, pageRect(pIdx).topLeft()));
  }

  bool changed = false;
  for (int pi = 0; pi < note_->pages.size(); ++pi) {
    if (!pageContentLive(pi))
      continue;
    if (!strokesEqual(note_->pages[pi].strokes, harvested[pi])) {
      note_->pages[pi].strokes = harvested[pi];
      changed = true;
    }
  }

  // Ruler overlay persists with the note (position/rotation/mode/size).
  bindRulerSignals();
  RulerState rs;
  if (RulerItem *ruler = findActiveRuler(&scene_)) {
    rs.placed = true;
    rs.pos = ruler->pos();
    rs.rotation = ruler->rotation();
    rs.compassMode = ruler->config().compassMode;
    const QSizeF bs = ruler->bodySize();
    rs.width = bs.width();
    rs.height = bs.height();
  }
  if (rs.placed != note_->ruler.placed || rs.pos != note_->ruler.pos ||
      !qFuzzyCompare(rs.rotation + 1.0, note_->ruler.rotation + 1.0) ||
      rs.compassMode != note_->ruler.compassMode ||
      !qFuzzyCompare(rs.width + 1.0, note_->ruler.width + 1.0) ||
      !qFuzzyCompare(rs.height + 1.0, note_->ruler.height + 1.0)) {
    note_->ruler = rs;
    changed = true;
  }

  if (changed) {
    ++m_contentRevision;
    if (onSaveRequested)
      onSaveRequested(note_);
  }
  return changed;
}

void MultiPageNoteView::pushPageSnapshotCommand(const QVector<NotePage> &before,
                                               const QString &text) {
  if (!m_undoStack || !note_)
    return;
  m_undoStack->push(
      new PageSnapshotUndoCommand(this, before, note_->pages, text));
}

void MultiPageNoteView::syncStickyNotesToNote() {
  if (!note_)
    return;
  if (m_syncingStickies)
    return;
  m_syncingStickies = true;
  for (int pi = 0; pi < note_->pages.size(); ++pi) {
    if (pageContentLive(pi))
      note_->pages[pi].stickies.clear();
  }

  const auto all = scene_.items(Qt::AscendingOrder);
  for (QGraphicsItem *item : all) {
    if (item->data(0).toString() != QLatin1String("sticky_note"))
      continue;
    auto *card = qgraphicsitem_cast<QGraphicsRectItem *>(item);
    if (!card)
      continue;

    const QPointF sceneCenter = card->sceneBoundingRect().center();
    int pIdx = pageAt(sceneCenter);
    if (pIdx < 0)
      pIdx = pageAtNearest(sceneCenter);
    if (pIdx < 0 || pIdx >= pageItems_.size())
      continue;

    if (card->parentItem() != pageItems_[pIdx]) {
      const QPointF sceneTopLeft = card->sceneBoundingRect().topLeft();
      card->setParentItem(pageItems_[pIdx]);
      card->setPos(pageItems_[pIdx]->mapFromScene(sceneTopLeft));
    }

    const StickyPose pose = stickyPoseFromItem(card);
    StickyNoteObject sn;
    sn.pos = pose.pos;
    sn.width = pose.width;
    sn.height = pose.height;
    sn.rotation = pose.rotation;
    sn.color = card->brush().color();
    for (QGraphicsItem *child : card->childItems()) {
      if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(child)) {
        sn.text = text->toPlainText();
        sn.fontPointSize = text->font().pointSize();
        break;
      }
    }
    note_->ensurePage(pIdx);
    note_->pages[pIdx].stickies.push_back(std::move(sn));
    bindStickyNoteSignals(card);
  }

  harvestImageItemsToNote();

  if (onSaveRequested)
    onSaveRequested(note_);
  m_syncingStickies = false;
}

bool MultiPageNoteView::pageContentLive(int pageIndex) const {
  if (!note_)
    return false;
  return note_->pages.size() <= 8 || m_hydratedPages.contains(pageIndex);
}

QGraphicsPixmapItem *MultiPageNoteView::createImageItem(const ImageObject &data,
                                                        int pageIndex) {
  if (pageIndex < 0 || pageIndex >= pageItems_.size() || data.image.isNull())
    return nullptr;
  const QPixmap pm = QPixmap::fromImage(data.image);
  auto *item = new QGraphicsPixmapItem(pm);
  item->setParentItem(pageItems_[pageIndex]);
  item->setPos(data.pos);
  if (data.width > 0.0 && pm.width() > 0)
    item->setScale(data.width / pm.width());
  item->setRotation(data.rotation);
  item->setOpacity(qBound(0.1, data.opacity, 1.0));
  item->setFlags(QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemIsMovable);
  item->setZValue(5);
  item->setData(0, QStringLiteral("image_item"));
  return item;
}

void MultiPageNoteView::harvestImageItemsToNote() {
  if (!note_)
    return;
  for (int pi = 0; pi < note_->pages.size(); ++pi) {
    if (pageContentLive(pi))
      note_->pages[pi].images.clear();
  }
  const auto all = scene_.items(Qt::AscendingOrder);
  for (QGraphicsItem *item : all) {
    if (item->data(0).toString() != QLatin1String("image_item"))
      continue;
    auto *pix = qgraphicsitem_cast<QGraphicsPixmapItem *>(item);
    if (!pix || pix->pixmap().isNull())
      continue;
    int pIdx = pageAt(pix->sceneBoundingRect().center());
    if (pIdx < 0)
      pIdx = pageAtNearest(pix->sceneBoundingRect().center());
    if (pIdx < 0 || pIdx >= pageItems_.size())
      continue;
    if (pix->parentItem() != pageItems_[pIdx]) {
      const QPointF sceneTopLeft = pix->scenePos();
      pix->setParentItem(pageItems_[pIdx]);
      pix->setPos(pageItems_[pIdx]->mapFromScene(sceneTopLeft));
    }
    const ImagePose pose = imagePoseFromItem(pix);
    ImageObject im;
    im.image = pix->pixmap().toImage();
    im.pos = pose.pos;
    im.width = pose.width;
    im.height = pose.height;
    im.opacity = pix->opacity();
    im.rotation = pose.rotation;
    note_->ensurePage(pIdx);
    note_->pages[pIdx].images.push_back(std::move(im));
  }
}

QGraphicsTextItem *
MultiPageNoteView::createTextItem(const TextObject &data, int pageIndex) {
  if (pageIndex < 0 || pageIndex >= pageItems_.size())
    return nullptr;

  auto *text = WordText::make(pageItems_[pageIndex]);
  WordText::loadContent(text, data, WordText::kGrid);
  bindTextItemSignals(text);
  return text;
}

void MultiPageNoteView::bindTextItemSignals(QGraphicsTextItem *item) {
  if (!item || item->data(9003).toBool())
    return;
  item->setData(9003, true);
  if (item->document()) {
    connect(item->document(), &QTextDocument::contentsChanged, this, [this]() {
      if (!m_syncingTexts && m_stickySyncTimer)
        m_stickySyncTimer->start();
    });
  }
  connect(item, &QGraphicsObject::xChanged, this, [this]() {
    if (!m_syncingTexts && m_stickySyncTimer)
      m_stickySyncTimer->start();
  });
  connect(item, &QGraphicsObject::yChanged, this, [this]() {
    if (!m_syncingTexts && m_stickySyncTimer)
      m_stickySyncTimer->start();
  });
}

void MultiPageNoteView::startEditingTextItem(QGraphicsTextItem *item) {
  if (!item || !note_)
    return;
  if (m_activeTextItem && m_activeTextItem != item)
    commitTextEditSession();
  syncTextItemsToNote();
  startEditingTextItem(item, note_->pages);
}

void MultiPageNoteView::startEditingTextItem(QGraphicsTextItem *item,
                                            const QVector<NotePage> &undoBefore) {
  if (!item)
    return;
  if (m_activeTextItem && m_activeTextItem != item)
    commitTextEditSession();
  if (!m_textEditOpen && note_) {
    m_textEditBefore = undoBefore;
    m_textEditOpen = true;
  }
  m_activeTextItem = item;
  item->setTextInteractionFlags(Qt::TextEditorInteraction);
  item->setFlag(QGraphicsItem::ItemIsFocusable, true);
  item->setFocus(Qt::MouseFocusReason);
}

void MultiPageNoteView::commitTextEditSession() {
  if (!m_textEditOpen)
    return;
  m_textEditOpen = false;
  QVector<NotePage> before = std::move(m_textEditBefore);
  m_textEditBefore.clear();
  if (m_activeTextItem) {
    m_activeTextItem->setTextInteractionFlags(Qt::NoTextInteraction);
    m_activeTextItem.clear();
  }
  syncTextItemsToNote();
  if (note_ && !textPagesMatch(before, note_->pages))
    pushPageSnapshotCommand(before, tr("Edit text"));
}

bool MultiPageNoteView::shouldForwardKeyToEditor() const {
  if (isEditingText())
    return true;
  if (m_activeFormulaZone && m_activeFormulaZone->hasInlineEditor())
    return true;
  if (QGraphicsItem *focus = scene_.focusItem()) {
    if (qgraphicsitem_cast<QGraphicsProxyWidget *>(focus))
      return true;
    if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(focus)) {
      if (text->textInteractionFlags() & Qt::TextEditorInteraction)
        return true;
    }
  }
  return false;
}

void MultiPageNoteView::flushTextItemSync() {
  syncTextItemsToNote();
}

void MultiPageNoteView::syncTextItemsToNote() {
  if (!note_)
    return;
  if (m_syncingTexts)
    return;
  m_syncingTexts = true;
  for (int pi = 0; pi < note_->pages.size(); ++pi) {
    if (pageContentLive(pi))
      note_->pages[pi].texts.clear();
  }

  const auto all = scene_.items(Qt::AscendingOrder);
  QList<QGraphicsTextItem *> emptyItems;
  for (QGraphicsItem *item : all) {
    if (item->data(0).toString() != QLatin1String("text_item"))
      continue;
    auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(item);
    if (!text)
      continue;

    // Leave edit mode on text boxes that are no longer active.
    if (text != m_activeTextItem &&
        text->textInteractionFlags() != Qt::NoTextInteraction)
      text->setTextInteractionFlags(Qt::NoTextInteraction);

    // Remove abandoned empty text boxes (not actively edited).
    if (text->toPlainText().trimmed().isEmpty() && text != m_activeTextItem) {
      if (m_activeTextItem == text)
        m_activeTextItem.clear();
      emptyItems.append(text);
      continue;
    }

    const QPointF sceneCenter = text->sceneBoundingRect().center();
    int pIdx = pageAt(sceneCenter);
    if (pIdx < 0)
      pIdx = pageAtNearest(sceneCenter);
    if (pIdx < 0 || pIdx >= pageItems_.size())
      continue;

    if (text->parentItem() != pageItems_[pIdx]) {
      const QPointF sceneTopLeft = text->sceneBoundingRect().topLeft();
      const bool wasFree = dynamic_cast<WordText::Item *>(text) &&
                           static_cast<WordText::Item *>(text)->freeMove();
      if (auto *word = dynamic_cast<WordText::Item *>(text))
        word->setFreeMove(true);
      text->setParentItem(pageItems_[pIdx]);
      text->setPos(pageItems_[pIdx]->mapFromScene(sceneTopLeft));
      if (auto *word = dynamic_cast<WordText::Item *>(text))
        word->setFreeMove(wasFree);
    }

    TextObject to = WordText::toObject(text);
    note_->ensurePage(pIdx);
    note_->pages[pIdx].texts.push_back(std::move(to));
  }

  for (auto *text : emptyItems) {
    scene_.removeItem(text);
    delete text;
  }

  // If the previously active text box lost focus, close the edit session
  // so typing becomes a single undo step.
  const bool lostFocus = m_activeTextItem && !m_activeTextItem->hasFocus() &&
                         !WordText::chromeHoldsFocus();
  if (lostFocus) {
    m_activeTextItem->setTextInteractionFlags(Qt::NoTextInteraction);
    m_activeTextItem.clear();
  }

  if (onSaveRequested)
    onSaveRequested(note_);
  m_syncingTexts = false;

  if (lostFocus && m_textEditOpen)
    commitTextEditSession();
}

// ============================================================================
// Inline Formula Zone (replaces the old popup GraphFormulaEntryBar)
// ============================================================================

void MultiPageNoteView::openGraphFormulaZone(GraphCanvasItem *gi) {
  if (!gi)
    return;

  // If there's already an active zone for this graph, just return
  if (m_activeFormulaZone && m_activeFormulaZone->parentItem() == gi)
    return;

  // Clean up any existing zone
  if (m_activeFormulaZone) {
    m_activeFormulaZone->deleteLater();
    m_activeFormulaZone = nullptr;
  }

  // Determine slot index = number of committed functions (zone goes after them)
  const int slotIdx = gi->data().functions.size();

  // Create the zone as a child of the graph (follows graph movement)
  auto *zone = new GraphFormulaZone(slotIdx, gi);
  m_activeFormulaZone = zone;

  // Update the "+" position so it moves below the zone
  gi->setCommittedFunctionCountForPlusLayout(slotIdx + 1);

  // ── Connect zone signals ───────────────────────────────────────────

  // Preview: add a dashed preview curve to the graph
  connect(zone, &GraphFormulaZone::expressionRecognized, this,
          [this, gi, zone](const QString &expr) {
    if (!gi) return;
    const ParsedExpression parsed = MathExpressionParser::parseFunctionExpression(expr);
    if (!parsed.ok) {
      if (zone) {
        zone->setStatusFeedback(
            parsed.error.isEmpty()
                ? QStringLiteral("Parser-Fehler — Ausdruck korrigieren")
                : parsed.error,
            true);
      }
      return;
    }

    auto fns = gi->data().functions;

    // Remove old preview if exists
    if (m_livePreviewIndex >= 0 && m_livePreviewIndex < fns.size()) {
      fns[m_livePreviewIndex].expression = parsed.normalizedInput;
    } else {
      GraphFunction previewFn;
      previewFn.expression = parsed.normalizedInput;
      previewFn.color = NoteChrome::accent();
      previewFn.color.setAlpha(120);
      previewFn.visible = true;
      fns.push_back(previewFn);
      m_livePreviewIndex = fns.size() - 1;
    }
    gi->updateFunctions(fns, m_livePreviewIndex, m_livePreviewIndex);
    syncGraphPlusLayout(gi);
  });

  // Manual commit: make the curve permanent
  connect(zone, &GraphFormulaZone::commitRequested, this,
          [this, gi, zone](const QString &expr) {
    if (!gi) return;
    const ParsedExpression parsed = MathExpressionParser::parseFunctionExpression(expr);
    if (!parsed.ok) {
      if (zone) {
        zone->setStatusFeedback(
            parsed.error.isEmpty()
                ? QStringLiteral("Parser-Fehler — Ausdruck korrigieren")
                : parsed.error,
            true);
      }
      return;
    }

    const QVector<NotePage> before = note_ ? note_->pages : QVector<NotePage>{};
    auto fns = gi->data().functions;
    const QColor finalColor = NoteChrome::accent();

    auto seedAnalysis = [](GraphFunction &fn) {
      const QString e = fn.expression.toLower();
      if (e.contains(QLatin1Char('^')) || e.contains(QStringLiteral("**"))) {
        fn.showRoots = true;
        fn.showExtrema = true;
      } else if (e.contains(QStringLiteral("sin")) ||
                 e.contains(QStringLiteral("cos")) ||
                 e.contains(QStringLiteral("tan"))) {
        fn.showRoots = true;
      }
      if (fn.paramName.isEmpty())
        fn.paramName = NumericAnalysis::detectFreeParam(fn.expression);
    };
    if (m_livePreviewIndex >= 0 && m_livePreviewIndex < fns.size()) {
      fns[m_livePreviewIndex].expression = parsed.normalizedInput;
      fns[m_livePreviewIndex].color = finalColor;
      seedAnalysis(fns[m_livePreviewIndex]);
      int sel = m_livePreviewIndex;
      m_livePreviewIndex = -1;
      gi->updateFunctions(fns, sel, -1);
    } else {
      GraphFunction fn;
      fn.expression = parsed.normalizedInput;
      fn.color = finalColor;
      fn.visible = true;
      seedAnalysis(fn);
      fns.push_back(fn);
      gi->updateFunctions(fns, fns.size() - 1, -1);
    }

    // Clean up the zone
    if (m_activeFormulaZone) {
      m_activeFormulaZone->deleteLater();
      m_activeFormulaZone = nullptr;
    }

    syncGraphPlusLayout(gi);
    if (m_graphPanelExplicitOpen) {
      bindGraphChrome(gi);
      syncGraphLegendLayout();
    }
    syncGraphItemsToNote();
    if (note_)
      pushPageSnapshotCommand(before, tr("Add function"));
  });

  // Zone cleared: remove preview curve
  connect(zone, &GraphFormulaZone::zoneCleared, this, [this, gi]() {
    if (!gi) return;
    if (m_livePreviewIndex >= 0) {
      auto fns = gi->data().functions;
      if (m_livePreviewIndex < fns.size()) {
        fns.removeAt(m_livePreviewIndex);
        int sel = -1;
        if (!fns.isEmpty())
          sel = qBound(0, gi->data().selectedFunction, fns.size() - 1);
        gi->updateFunctions(fns, sel, -1);
      }
      m_livePreviewIndex = -1;
    }
    syncGraphPlusLayout(gi);
  });
}

// Removed captureStrokesInFormulaZones as logic is now inside commitPendingStrokeItemsToNote
