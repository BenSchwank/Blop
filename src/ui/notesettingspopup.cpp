#include "notesettingspopup.h"

#include "blopstyle.h"
#include "notechrome.h"
#include "tools/ToolManager.h"
#include "uiscale.h"

#include <QApplication>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QVariantAnimation>

using namespace NoteToolSettings;

namespace {
constexpr qreal kShadowPad = 10;
}

NoteSettingsPopup::NoteSettingsPopup(QWidget *parent)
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
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &) {
            if (m_open)
              update();
          });
  connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
          [this](AbstractTool *) {
            if (!m_open)
              return;
            const ToolMode mode = ToolManager::instance().activeToolMode();
            if (mode == m_mode)
              return;
            // Dem Werkzeugwechsel folgen; leere Modelle schliessen das Panel.
            if (NoteToolSettings::modelFor(mode).empty) {
              closePopup();
              return;
            }
            m_mode = mode;
            m_model = NoteToolSettings::modelFor(mode);
            rebuild();
            update();
          });
}

void NoteSettingsPopup::openFor(ToolMode mode, const QPoint &globalAnchor) {
  m_mode = mode;
  m_model = NoteToolSettings::modelFor(mode);
  rebuild();
  m_open = true;
  // Horizontal auf den Anker zentrieren, darunter aufklappen, im Bildschirm
  // halten.
  QPoint pos(globalAnchor.x() - width() / 2, globalAnchor.y() + UiScale::dp(10));
  if (QScreen *scr = QApplication::screenAt(globalAnchor)) {
    const QRect avail = scr->availableGeometry();
    pos.setX(qBound(avail.left() + 4, pos.x(), avail.right() - width() - 4));
    if (pos.y() + height() > avail.bottom() - 4)
      pos.setY(qMax(avail.top() + 4,
                    globalAnchor.y() - height() - UiScale::dp(18)));
  }
  m_anchor = pos;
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

void NoteSettingsPopup::closePopup() {
  m_open = false;
  close();
}

void NoteSettingsPopup::hideEvent(QHideEvent *event) {
  // Qt::Popup schliesst bei Klick daneben von aussen — m_open muss dem
  // folgen, sonst kippt der Toggle im Host (ein Klick "zu" statt "auf").
  m_open = false;
  QWidget::hideEvent(event);
}

void NoteSettingsPopup::rebuild() {
  m_chips.clear();
  const qreal s = UiScale::dp(1);
  const qreal pad = 10 * s;
  const qreal rowH = 34 * s;
  const qreal labelW = 62 * s;
  const qreal chipH = 26 * s;
  const qreal chipGap = 6 * s;
  const qreal headerH = 30 * s;

  QFont small(font());
  small.setPixelSize(int(10.5 * s));
  QFontMetrics fmSmall(small);
  QFont chipF(font());
  chipF.setPixelSize(int(11.5 * s));
  chipF.setWeight(QFont::Medium);
  QFontMetrics fmChip(chipF);

  qreal maxRowW = 0;
  QVector<qreal> rowWidths;
  for (const Group &g : m_model.groups) {
    qreal w = 0;
    for (int i = 0; i < g.opts.size(); ++i) {
      const Opt &o = g.opts[i];
      qreal cw = 30 * s;
      if (g.kind == Kind::Choice)
        cw = fmChip.horizontalAdvance(o.label) + 18 * s;
      else if (g.kind == Kind::Size)
        cw = 34 * s;
      w += cw + chipGap;
    }
    rowWidths.append(w - chipGap);
    maxRowW = qMax(maxRowW, w - chipGap);
  }

  const bool editor = NoteToolSettings::hasFullEditor(m_mode);
  const qreal contentW = labelW + qMax(maxRowW, qreal(90 * s));
  const qreal w = pad * 2 + contentW;
  qreal h = pad + headerH + m_model.groups.size() * (rowH + 4 * s) +
            (editor ? 30 * s : 0) + pad;
  setFixedSize(int(w + 2 * kShadowPad * s), int(h + 2 * kShadowPad * s));

  qreal y = kShadowPad * s + pad + headerH;
  for (int gi = 0; gi < m_model.groups.size(); ++gi) {
    const Group &g = m_model.groups[gi];
    qreal x = kShadowPad * s + pad + labelW;
    for (int oi = 0; oi < g.opts.size(); ++oi) {
      const Opt &o = g.opts[oi];
      qreal cw = 30 * s;
      if (g.kind == Kind::Choice)
        cw = fmChip.horizontalAdvance(o.label) + 18 * s;
      else if (g.kind == Kind::Size)
        cw = 34 * s;
      Chip c;
      c.rect = QRectF(x, y + (rowH - chipH) / 2.0, cw, chipH);
      c.group = gi;
      c.opt = oi;
      m_chips.append(c);
      x += cw + chipGap;
    }
    y += rowH + 4 * s;
  }
  if (editor) {
    Chip c;
    c.rect = QRectF(kShadowPad * s + pad, y + 2 * s, contentW, 26 * s);
    c.editor = true;
    m_chips.append(c);
  }
  // Close-X oben rechts.
  Chip x;
  x.rect = QRectF(kShadowPad * s + w - 26 * s, kShadowPad * s + 6 * s, 20 * s,
                  20 * s);
  x.close = true;
  m_chips.append(x);
  update();
}

int NoteSettingsPopup::chipAt(const QPointF &pos) const {
  for (int i = 0; i < m_chips.size(); ++i)
    if (m_chips[i].rect.contains(pos))
      return i;
  return -1;
}

int NoteSettingsPopup::debugChipCount() const { return m_chips.size(); }

QString NoteSettingsPopup::debugChipInfo(int index) const {
  if (index < 0 || index >= m_chips.size())
    return QString();
  const Chip &c = m_chips[index];
  if (c.close)
    return QStringLiteral("close");
  if (c.editor)
    return QStringLiteral("editor");
  const Group &g = m_model.groups[c.group];
  const Opt &o = g.opts[c.opt];
  auto &mgr = ToolManager::instance();
  const int sel = NoteToolSettings::selectedIndex(
      g, mgr.configFor(m_mode));
  return QStringLiteral("g=%1(%2) opt=%3(%4) sel=%5")
      .arg(c.group)
      .arg(g.key)
      .arg(c.opt)
      .arg(o.label)
      .arg(sel == c.opt);
}

bool NoteSettingsPopup::debugClickChip(int index) {
  if (index < 0 || index >= m_chips.size())
    return false;
  const QPointF c = m_chips[index].rect.center();
  const QPointF g = mapToGlobal(c.toPoint());
  QMouseEvent press(QEvent::MouseButtonPress, c, g, Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  mousePressEvent(&press);
  QMouseEvent release(QEvent::MouseButtonRelease, c, g, Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  mouseReleaseEvent(&release);
  return true;
}

void NoteSettingsPopup::paintEvent(QPaintEvent *) {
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

  // Weicher Schatten.
  p.setPen(Qt::NoPen);
  for (int i = 6; i >= 1; --i) {
    p.setBrush(QColor(0, 0, 0, dark ? 9 : 6));
    p.drawRoundedRect(card.translated(0, i * 0.8 * s), rad + i * 0.4,
                      rad + i * 0.4);
  }
  // Satin-Karte wie das Rad: Verlauf, Kante, obere Fase.
  QLinearGradient g(card.topLeft(), card.bottomLeft());
  if (dark) {
    g.setColorAt(0.0, QColor(0x38, 0x39, 0x3E));
    g.setColorAt(1.0, QColor(0x26, 0x27, 0x2B));
  } else {
    g.setColorAt(0.0, QColor(0xFF, 0xFF, 0xFF));
    g.setColorAt(1.0, QColor(0xEC, 0xED, 0xF0));
  }
  p.setBrush(g);
  p.drawRoundedRect(card, rad, rad);
  p.setPen(QPen(dark ? QColor(0, 0, 0, 120) : QColor(0, 0, 0, 40), 1));
  p.setBrush(Qt::NoBrush);
  p.drawRoundedRect(card, rad, rad);
  p.setPen(QPen(dark ? QColor(255, 255, 255, 40) : QColor(255, 255, 255, 230),
                1));
  p.drawRoundedRect(card.adjusted(1, 1, -1, -1.6 * s), rad - 1, rad - 1);

  const QColor ink = dark ? QColor(0xEC, 0xED, 0xF0) : QColor(0x26, 0x28, 0x2E);
  const QColor muted = dark ? QColor(0x8E, 0x93, 0x9E) : QColor(0x7C, 0x80, 0x8A);

  // Header.
  const qreal pad = 10 * s;
  QFont titleF(font());
  titleF.setPixelSize(int(12.5 * s));
  titleF.setWeight(QFont::DemiBold);
  p.setFont(titleF);
  p.setPen(ink);
  p.drawText(QRectF(card.left() + pad, card.top() + 4 * s,
                    card.width() - 2 * pad, 24 * s),
             Qt::AlignVCenter | Qt::AlignLeft, m_model.title);

  auto &mgr = ToolManager::instance();
  const ToolConfig cfg = mgr.configFor(m_mode);

  // Gruppen-Zeilen.
  const qreal rowH = 34 * s;
  const qreal labelW = 62 * s;
  QFont small(font());
  small.setPixelSize(int(10.5 * s));
  qreal y = card.top() + pad + 30 * s;
  for (int gi = 0; gi < m_model.groups.size(); ++gi) {
    p.setFont(small);
    p.setPen(muted);
    p.drawText(QRectF(card.left() + pad, y, labelW - 6 * s, rowH),
               Qt::AlignVCenter | Qt::AlignLeft, m_model.groups[gi].title);
    y += rowH + 4 * s;
  }

  // Chips.
  QFont chipF(font());
  chipF.setPixelSize(int(11.5 * s));
  chipF.setWeight(QFont::Medium);
  for (int i = 0; i < m_chips.size(); ++i) {
    const Chip &c = m_chips[i];
    const bool hover = i == m_hover;
    const bool pressed = i == m_pressed;
    if (c.close) {
      if (hover) {
        p.setPen(Qt::NoPen);
        p.setBrush(dark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 12));
        p.drawEllipse(c.rect);
      }
      p.setPen(QPen(muted, 1.6 * s, Qt::SolidLine, Qt::RoundCap));
      const QPointF ctr = c.rect.center();
      const qreal r = c.rect.width() * 0.22;
      p.drawLine(ctr - QPointF(r, r), ctr + QPointF(r, r));
      p.drawLine(ctr - QPointF(r, -r), ctr + QPointF(r, -r));
      continue;
    }
    if (c.editor) {
      if (hover) {
        p.setPen(Qt::NoPen);
        p.setBrush(NoteChrome::accentSoft());
        p.drawRoundedRect(c.rect, 8 * s, 8 * s);
      }
      p.setFont(chipF);
      p.setPen(NoteChrome::accent());
      p.drawText(c.rect, Qt::AlignCenter,
                 QStringLiteral("Alle Einstellungen …"));
      continue;
    }
    const Group &grp = m_model.groups[c.group];
    const Opt &o = grp.opts[c.opt];
    const int sel = NoteToolSettings::selectedIndex(grp, cfg);
    const bool isSel = sel == c.opt;
    p.save();
    if (pressed) {
      p.translate(c.rect.center());
      p.scale(0.94, 0.94);
      p.translate(-c.rect.center());
    }
    if (isSel) {
      QLinearGradient sg(c.rect.topLeft(), c.rect.bottomLeft());
      sg.setColorAt(0.0, NoteChrome::accent().lighter(112));
      sg.setColorAt(1.0, NoteChrome::accent().darker(108));
      p.setPen(Qt::NoPen);
      p.setBrush(sg);
      p.drawRoundedRect(c.rect, c.rect.height() / 2.0, c.rect.height() / 2.0);
    } else if (hover) {
      p.setPen(Qt::NoPen);
      p.setBrush(dark ? QColor(255, 255, 255, 16) : QColor(0, 0, 0, 10));
      p.drawRoundedRect(c.rect, c.rect.height() / 2.0, c.rect.height() / 2.0);
    } else {
      p.setPen(QPen(dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 22), 1));
      p.setBrush(dark ? QColor(255, 255, 255, 8) : QColor(255, 255, 255, 130));
      p.drawRoundedRect(c.rect, c.rect.height() / 2.0, c.rect.height() / 2.0);
    }
    const QPointF ctr = c.rect.center();
    if (grp.kind == Kind::Color) {
      const qreal r = 8 * s;
      p.setPen(Qt::NoPen);
      p.setBrush(o.swatch);
      p.drawEllipse(ctr, r, r);
      p.setPen(QPen(o.swatch.lightness() > 225 ? QColor(0, 0, 0, 70)
                                               : QColor(0, 0, 0, 40),
                    1));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(ctr, r, r);
    } else if (grp.kind == Kind::Size) {
      const qreal dr = qMin<qreal>(1.2 + o.num * 0.30, 8.5) * s;
      p.setPen(Qt::NoPen);
      p.setBrush(isSel ? QColor(255, 255, 255) : ink);
      p.drawEllipse(QPointF(ctr.x(), ctr.y() - 3 * s), dr, dr);
      QFont tiny(font());
      tiny.setPixelSize(int(8 * s));
      p.setFont(tiny);
      p.setPen(isSel ? QColor(255, 255, 255, 220) : muted);
      p.drawText(QRectF(c.rect.left(), c.rect.bottom() - 10 * s,
                        c.rect.width(), 10 * s),
                 Qt::AlignHCenter | Qt::AlignTop, o.label);
    } else {
      p.setFont(chipF);
      p.setPen(isSel ? QColor(255, 255, 255) : ink);
      p.drawText(c.rect, Qt::AlignCenter, o.label);
    }
    p.restore();
  }
  p.restore();
}

void NoteSettingsPopup::mousePressEvent(QMouseEvent *e) {
  m_pressed = chipAt(e->position());
  update();
}

void NoteSettingsPopup::mouseReleaseEvent(QMouseEvent *e) {
  const int idx = chipAt(e->position());
  const int pressed = m_pressed;
  m_pressed = -1;
  if (pressed >= 0 && idx == pressed) {
    const Chip &c = m_chips[idx];
    if (c.close) {
      closePopup();
    } else if (c.editor) {
      emit fullEditorRequested();
    } else {
      NoteToolSettings::apply(m_mode, m_model.groups[c.group], c.opt);
    }
  }
  update();
}

void NoteSettingsPopup::mouseMoveEvent(QMouseEvent *e) {
  const int idx = chipAt(e->position());
  if (idx != m_hover) {
    m_hover = idx;
    update();
  }
}

void NoteSettingsPopup::leaveEvent(QEvent *) {
  m_hover = -1;
  update();
}
