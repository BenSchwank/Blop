#include "blopshell.h"

#include "blop_theme.h"
#include "blopstyle.h"
#include "uiscale.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>

namespace BlopShell {

QColor frameColor() { return BlopStyle::libraryTitleBar(); }
QColor navCardColor() { return BlopStyle::librarySidebar(); }
QColor railCardColor() {
  return BlopTheme::instance().isDark() ? BlopStyle::librarySidebar()
                                      : QColor(0x26, 0x29, 0x2E);
}
int sheetGapDp() { return 8; }
int sheetRadiusDp() { return 14; }

/// One fillet: paints frameColor() in the square area outside the quarter
/// circle that forms the sheet's rounded corner. `quadrant` is Qt corner
/// order: 0 = top-left, 1 = top-right, 2 = bottom-left, 3 = bottom-right.
class SheetCorners::Corner : public QWidget {
public:
  Corner(int quadrant, QWidget *parent) : QWidget(parent), m_quadrant(quadrant) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    const int r = UiScale::dp(sheetRadiusDp());
    setFixedSize(r, r);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const int r = width();
    // Circle center sits at the inner diagonal corner of this square.
    QPointF c;
    switch (m_quadrant) {
    case 0: c = QPointF(r, r); break;
    case 1: c = QPointF(0, r); break;
    case 2: c = QPointF(r, 0); break;
    default: c = QPointF(0, 0); break;
    }
    QPainterPath square;
    square.addRect(rect());
    QPainterPath circle;
    circle.addEllipse(c, r, r);
    p.fillPath(square.subtracted(circle), frameColor());
  }

private:
  int m_quadrant;
};

SheetCorners *SheetCorners::install(QWidget *sheet) {
  if (!sheet || !sheet->parentWidget())
    return nullptr;
  return new SheetCorners(sheet);
}

SheetCorners::SheetCorners(QWidget *sheet)
    : QObject(sheet), m_sheet(sheet) {
  QWidget *host = sheet->parentWidget();
  for (int i = 0; i < 4; ++i)
    m_corners[i] = new Corner(i, host);
  sheet->installEventFilter(this);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this] { refresh(); });
  refresh();
}

void SheetCorners::refresh() {
  if (!m_sheet)
    return;
  const QRect g = m_sheet->geometry();
  const int r = m_corners[0]->width();
  const QPoint pos[4] = {g.topLeft(),
                         g.topRight() + QPoint(1 - r, 0),
                         g.bottomLeft() + QPoint(0, 1 - r),
                         g.bottomRight() + QPoint(1 - r, 1 - r)};
  const bool vis = m_sheet->isVisible();
  for (int i = 0; i < 4; ++i) {
    Corner *c = m_corners[i];
    c->move(pos[i]);
    c->setVisible(vis);
    c->raise();
    c->update();
  }
}

bool SheetCorners::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_sheet) {
    switch (event->type()) {
    case QEvent::Resize:
    case QEvent::Move:
    case QEvent::Show:
    case QEvent::Hide:
      refresh();
      break;
    default:
      break;
    }
  }
  return QObject::eventFilter(watched, event);
}

} // namespace BlopShell
