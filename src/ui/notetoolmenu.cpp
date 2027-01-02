#include "notetoolmenu.h"

#include "blopstyle.h"
#include "moderntoolbar.h"
#include "notechrome.h"
#include "notetoolbars.h"
#include "tools/ShapeTool.h"
#include "tools/ToolManager.h"
#include "uiscale.h"

#include <QApplication>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QVariantAnimation>

namespace {
constexpr qreal kShadowPad = 10;
constexpr int kCols = 3;
}

NoteToolMenuPopup::NoteToolMenuPopup(QWidget *parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint |
                          Qt::NoDropShadowWindowHint) {
  setAttribute(Qt::WA_TranslucentBackground, true);
  setMouseTracking(true);
  setCursor(Qt::PointingHandCursor);
  m_anim = new QVariantAnimation(this);
  m_anim->setDuration(BlopMotion::kFast);
  connect(m_anim, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_progress = v.toReal();
            update();
          });
  connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
          [this](AbstractTool *) {
            if (m_open)
              update();
          });
}

void NoteToolMenuPopup::openFor(const QPoint &globalAnchor) {
  rebuild();
  m_open = true;
  QPoint pos(globalAnchor.x() - width() / 2, globalAnchor.y() + UiScale::dp(10));
  if (QScreen *scr = QApplication::screenAt(globalAnchor)) {
    const QRect avail = scr->availableGeometry();
    pos.setX(qBound(avail.left() + 4, pos.x(), avail.right() - width() - 4));
    if (pos.y() + height() > avail.bottom() - 4)
      pos.setY(qMax(avail.top() + 4,
                    globalAnchor.y() - height() - UiScale::dp(18)));
  }
  move(pos);
  show();
  raise();
  const int ms = BlopMotion::duration(BlopMotion::kStandard);
  if (ms <= 0) {
    m_progress = 1.0;
    update();
    return;
  }
  m_anim->stop();
  m_progress = 0.0;
  m_anim->setStartValue(0.0);
  m_anim->setEndValue(1.0);
  m_anim->setDuration(ms);
  m_anim->setEasingCurve(QEasingCurve(BlopMotion::kEaseStandard));
  m_anim->start();
}

void NoteToolMenuPopup::closePopup() {
  m_open = false;
  close();
}

void NoteToolMenuPopup::hideEvent(QHideEvent *event) {
  m_open = false;
  QWidget::hideEvent(event);
}

void NoteToolMenuPopup::rebuild() {
  m_tiles.clear();
  const qreal s = UiScale::dp(1);
  const qreal pad = 10 * s;
  const qreal headerH = 30 * s;
  const qreal tileW = 76 * s;
  const qreal tileH = 64 * s;
  const qreal tileGap = 4 * s;
  const qreal footerH = 34 * s;

  struct Spec {
    const char *icon;
    const char *label;
    ToolMode mode;
    int shape;
  };
  QVector<Spec> specs = {
      {"shape", "Formen", ToolMode::Shape,
       static_cast<int>(ShapeToolKind::Line)},
      {"text", "Text", ToolMode::Text, -1},
      {"ruler", "Lineal", ToolMode::Ruler, -1},
      {"laser", "Laser", ToolMode::Laser, -1},
  };
  if (noteMintToolsVisible())
    specs.append({"formula", "Formel", ToolMode::Formula, -1});

  const int rows = (specs.size() + kCols - 1) / kCols;
  const qreal contentW = kCols * tileW + (kCols - 1) * tileGap;
  const qreal w = pad * 2 + contentW;
  const qreal h = pad + headerH + rows * tileH + (rows - 1) * tileGap +
                  6 * s + footerH + 4 * s + footerH + pad;
  setFixedSize(int(w + 2 * kShadowPad * s), int(h + 2 * kShadowPad * s));

  qreal y = kShadowPad * s + pad + headerH;
  for (int i = 0; i < specs.size(); ++i) {
    const int r = i / kCols, c = i % kCols;
    Tile t;
    t.rect = QRectF(kShadowPad * s + pad + c * (tileW + tileGap),
                    y + r * (tileH + tileGap), tileW, tileH);
    t.icon = QLatin1String(specs[i].icon);
    t.label = QString::fromUtf8(specs[i].label);
    t.mode = specs[i].mode;
    t.shapeKind = specs[i].shape;
    m_tiles.append(t);
  }
  Tile f;
  f.rect = QRectF(kShadowPad * s + pad,
                  y + rows * tileH + (rows - 1) * tileGap + 6 * s,
                  contentW, footerH);
  f.footer = true;
  m_tiles.append(f);
  Tile pdf;
  pdf.rect = f.rect.translated(0, footerH + 4 * s);
  pdf.icon = QStringLiteral("pdf");
  pdf.label = QStringLiteral("Als PDF exportieren");
  pdf.pdfExport = true;
  m_tiles.append(pdf);
  update();
}

int NoteToolMenuPopup::tileAt(const QPointF &pos) const {
  for (int i = 0; i < m_tiles.size(); ++i)
    if (m_tiles[i].rect.contains(pos))
      return i;
  return -1;
}

int NoteToolMenuPopup::debugTileCount() const { return m_tiles.size(); }

QString NoteToolMenuPopup::debugTileInfo(int index) const {
  if (index < 0 || index >= m_tiles.size())
    return QString();
  const Tile &t = m_tiles[index];
  if (t.footer)
    return QStringLiteral("footer");
  const bool on = ToolManager::instance().activeToolMode() == t.mode;
  return QStringLiteral("%1 icon=%2 shape=%3 active=%4")
      .arg(t.label, t.icon)
      .arg(t.shapeKind)
      .arg(on);
}

bool NoteToolMenuPopup::debugClickTile(int index) {
  if (index < 0 || index >= m_tiles.size())
    return false;
  const QPointF c = m_tiles[index].rect.center();
  const QPointF g = mapToGlobal(c.toPoint());
  QMouseEvent press(QEvent::MouseButtonPress, c, g, Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  mousePressEvent(&press);
  QMouseEvent release(QEvent::MouseButtonRelease, c, g, Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  mouseReleaseEvent(&release);
  return true;
}

void NoteToolMenuPopup::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal s = UiScale::dp(1);
  const bool dark = NoteChrome::isDark();
  const QRectF card = QRectF(rect()).adjusted(kShadowPad * s, kShadowPad * s,
                                              -kShadowPad * s, -kShadowPad * s);
  const qreal rad = 14 * s;

  p.save();
  const qreal k = qBound(0.0, m_progress, 1.0);
  if (k < 0.999) {
    const QPointF origin(card.center().x(), card.top());
    p.translate(origin);
    p.scale(0.92 + 0.08 * k, 0.92 + 0.08 * k);
    p.translate(-origin);
    p.setOpacity(k);
  }

  NoteChrome::paintSatinPopupCard(p, card, rad, s);

  const QColor ink = dark ? QColor(0xEC, 0xED, 0xF0) : QColor(0x26, 0x28, 0x2E);
  const QColor muted = dark ? QColor(0x8E, 0x93, 0x9E) : QColor(0x7C, 0x80, 0x8A);
  const QColor labelInk =
      dark ? QColor(201, 205, 214) : NoteChrome::textSecondary();
  const ToolMode active = ToolManager::instance().activeToolMode();

  // Titel.
  const qreal pad = 10 * s;
  QFont titleF(font());
  titleF.setPixelSize(int(12.5 * s));
  titleF.setWeight(QFont::DemiBold);
  p.setFont(titleF);
  p.setPen(muted);
  p.drawText(QRectF(card.left() + pad, card.top() + 4 * s,
                    card.width() - 2 * pad, 24 * s),
             Qt::AlignVCenter | Qt::AlignLeft,
             QStringLiteral("Weitere Werkzeuge"));

  for (int i = 0; i < m_tiles.size(); ++i) {
    const Tile &t = m_tiles[i];
    const bool hover = i == m_hover;
    const bool pressed = i == m_pressed;
    p.save();
    if (pressed) {
      p.translate(t.rect.center());
      p.scale(0.94, 0.94);
      p.translate(-t.rect.center());
    }
    if (t.footer || t.pdfExport) {
      if (hover) {
        p.setPen(Qt::NoPen);
        p.setBrush(NoteChrome::accentSoft());
        p.drawRoundedRect(t.rect, 8 * s, 8 * s);
      }
      const qreal glyph = 18 * s;
      const QPointF gc(t.rect.left() + 10 * s, t.rect.center().y());
      p.save();
      p.translate(gc.x() - glyph / 2.0, gc.y() - glyph / 2.0);
      p.scale(glyph / 64.0, glyph / 64.0);
      blopDrawToolbarGlyph64(&p,
                             t.pdfExport ? QStringLiteral("save")
                                         : QStringLiteral("settings"),
                             hover ? NoteChrome::accent() : muted);
      p.restore();
      QFont f(font());
      f.setPixelSize(int(11.5 * s));
      f.setWeight(QFont::Medium);
      p.setFont(f);
      p.setPen(hover ? NoteChrome::accent() : ink);
      p.drawText(t.rect.adjusted(30 * s, 0, 0, 0),
                 Qt::AlignVCenter | Qt::AlignLeft,
                 t.pdfExport ? QStringLiteral("Als PDF exportieren")
                             : QStringLiteral("Werkzeug-Einstellungen …"));
      p.restore();
      continue;
    }
    const bool on = t.mode == active;
    if (on) {
      // Aktiv-Pille wie in den Leisten.
      QColor halo = NoteChrome::accent();
      halo.setAlpha(46);
      p.setPen(Qt::NoPen);
      p.setBrush(halo);
      p.drawRoundedRect(t.rect.adjusted(-2.5, -2.5, 2.5, 2.5), 13 * s,
                        13 * s);
      QLinearGradient g(t.rect.topLeft(), t.rect.bottomLeft());
      g.setColorAt(0.0, NoteChrome::accent().lighter(112));
      g.setColorAt(1.0, NoteChrome::accent().darker(108));
      p.setBrush(g);
      p.drawRoundedRect(t.rect, 11 * s, 11 * s);
    } else if (hover) {
      p.setPen(Qt::NoPen);
      p.setBrush(dark ? QColor(255, 255, 255, 16) : QColor(0, 0, 0, 10));
      p.drawRoundedRect(t.rect, 11 * s, 11 * s);
    }
    // Glyph 22dp + Label 11px darunter.
    const qreal glyph = 22 * s;
    const QPointF gc(t.rect.center().x(),
                     t.rect.top() + 8 * s + glyph / 2.0);
    p.save();
    p.translate(gc.x() - glyph / 2.0, gc.y() - glyph / 2.0);
    p.scale(glyph / 64.0, glyph / 64.0);
    blopDrawToolbarGlyph64(&p, t.icon, on ? QColor(255, 255, 255) : ink);
    p.restore();
    QFont lf(font());
    lf.setPixelSize(int(11 * s));
    p.setFont(lf);
    p.setPen(on ? QColor(255, 255, 255, 230) : labelInk);
    p.drawText(QRectF(t.rect.left(), t.rect.bottom() - 18 * s, t.rect.width(),
                      14 * s),
               Qt::AlignHCenter | Qt::AlignVCenter, t.label);
    p.restore();
  }
  p.restore();
}

void NoteToolMenuPopup::mousePressEvent(QMouseEvent *e) {
  m_pressed = tileAt(e->position());
  update();
}

void NoteToolMenuPopup::mouseReleaseEvent(QMouseEvent *e) {
  const int idx = tileAt(e->position());
  const int pressed = m_pressed;
  m_pressed = -1;
  if (pressed >= 0 && idx == pressed) {
    const Tile &t = m_tiles[idx];
    if (t.pdfExport) {
      closePopup();
      emit pdfExportRequested();
    } else if (t.footer) {
      closePopup();
      emit settingsOverlayRequested();
    } else {
      closePopup();
      emit toolActivated(t.mode, t.shapeKind);
    }
  }
  update();
}

void NoteToolMenuPopup::mouseMoveEvent(QMouseEvent *e) {
  const int idx = tileAt(e->position());
  if (idx != m_hover) {
    m_hover = idx;
    update();
  }
}

void NoteToolMenuPopup::leaveEvent(QEvent *) {
  m_hover = -1;
  update();
}
