#include "notesettingspopup.h"

#include "blopstyle.h"
#include "notechrome.h"
#include "tools/ToolManager.h"
#include "uiscale.h"

#include <QApplication>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QWheelEvent>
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
  m_scrollY = 0.0;
  // Hoehenkappe vom Zielbildschirm: groessere Modelle scrollen statt ueber
  // den Fensterrand zu laufen.
  QScreen *scr = QApplication::screenAt(globalAnchor);
  m_maxH = scr ? qreal(scr->availableGeometry().height() - UiScale::dp(64))
               : 0.0;
  if (QWidget *host = parentWidget() ? parentWidget()->window() : nullptr) {
    const qreal hostH = host->height() - UiScale::dp(24);
    if (m_maxH <= 0.0 || hostH < m_maxH)
      m_maxH = hostH;
  }
  rebuild();
  m_open = true;
  // Horizontal auf den Anker zentrieren, darunter aufklappen, im Bildschirm
  // halten.
  QPoint pos(globalAnchor.x() - width() / 2, globalAnchor.y() + UiScale::dp(10));
  if (scr) {
    const QRect avail = scr->availableGeometry();
    pos.setX(qBound(avail.left() + 4, pos.x(), avail.right() - width() - 4));
    if (pos.y() + height() > avail.bottom() - 4)
      pos.setY(qMax(avail.top() + 4,
                    globalAnchor.y() - height() - UiScale::dp(18)));
    // Nicht ueber die Fensterkanten hinaus: das Panel gehoert optisch
    // zum Notiz-Fenster, nicht in den Desktop-Bereich daneben.
    if (QWidget *host = parentWidget() ? parentWidget()->window() : nullptr) {
      const QPoint hostTL = host->mapToGlobal(QPoint(0, 0));
      pos.setY(qMax(hostTL.y() + 4, pos.y()));
      pos.setX(qBound(hostTL.x() + 4, pos.x(),
                      hostTL.x() + host->width() - width() - 4));
    }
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

qreal NoteSettingsPopup::chipWidth(const Group &g, const Opt &o,
                                   const QFontMetrics &fmChip,
                                   qreal s) const {
  switch (g.kind) {
  case Kind::Color:
    return 30 * s;
  case Kind::Size:
    return 34 * s;
  case Kind::Choice:
    return fmChip.horizontalAdvance(o.label) + 18 * s;
  case Kind::Toggle:
    return fmChip.horizontalAdvance(o.label) + 48 * s;
  case Kind::Slider:
    return 0;
  }
  return 0;
}

void NoteSettingsPopup::rebuild() {
  m_chips.clear();
  const qreal s = UiScale::dp(1);
  const qreal pad = 10 * s;
  const qreal rowH = 34 * s;
  const qreal labelW = 68 * s;
  const qreal chipH = 26 * s;
  const qreal chipGap = 6 * s;
  const qreal headerH = 30 * s;
  const qreal contentW = 236 * s;  // Chips umbrechen ab hier.

  QFont chipF(font());
  chipF.setPixelSize(int(11.5 * s));
  chipF.setWeight(QFont::Medium);
  QFontMetrics fmChip(chipF);

  const qreal w = pad * 2 + labelW + contentW;
  qreal y = kShadowPad * s + pad + headerH;
  const qreal rowLeft = kShadowPad * s + pad + labelW;
  const qreal rowRight = kShadowPad * s + w - pad;

  for (int gi = 0; gi < m_model.groups.size(); ++gi) {
    const Group &g = m_model.groups[gi];
    if (g.kind == Kind::Slider) {
      Chip c;
      c.rect = QRectF(rowLeft, y + 2 * s, rowRight - rowLeft, 30 * s);
      c.group = gi;
      c.opt = 0;
      m_chips.append(c);
      y += 36 * s;
      continue;
    }
    qreal x = rowLeft;
    for (int oi = 0; oi < g.opts.size(); ++oi) {
      const qreal cw = chipWidth(g, g.opts[oi], fmChip, s);
      if (x > rowLeft && x + cw > rowRight + 0.5) {
        x = rowLeft;
        y += rowH + 4 * s;
      }
      Chip c;
      c.rect = QRectF(x, y + (rowH - chipH) / 2.0, cw, chipH);
      c.group = gi;
      c.opt = oi;
      m_chips.append(c);
      x += cw + chipGap;
    }
    y += rowH + 6 * s;
  }
  {
    Chip c;
    c.rect = QRectF(kShadowPad * s + pad, y + 2 * s,
                    labelW + contentW, 26 * s);
    c.editor = true;
    m_chips.append(c);
    y += 30 * s;
  }
  m_contentH = y + pad; // natuerliche Hoehe (fuer Scroll-Bereich)
  const qreal h = (m_maxH > 0.0) ? qMin(m_contentH, m_maxH) : m_contentH;
  setFixedSize(int(w + 2 * kShadowPad * s), int(h + kShadowPad * s));
  // Close-X oben rechts.
  Chip x;
  x.rect = QRectF(kShadowPad * s + w - 26 * s, kShadowPad * s + 6 * s, 20 * s,
                  20 * s);
  x.close = true;
  m_chips.append(x);
  update();
}

int NoteSettingsPopup::chipAt(const QPointF &pos) const {
  for (int i = 0; i < m_chips.size(); ++i) {
    // Close sitzt fix im Header; alle anderen Chips scrollen mit dem Inhalt.
    const QPointF p =
        m_chips[i].close ? pos : pos + QPointF(0, m_scrollY);
    if (m_chips[i].rect.contains(p))
      return i;
  }
  return -1;
}

qreal NoteSettingsPopup::maxScroll() const {
  const qreal s = UiScale::dp(1);
  const qreal pad = 10 * s;
  const qreal headerH = 30 * s;
  const qreal viewTop = kShadowPad * s + pad + headerH;
  const qreal viewBottom = height() - kShadowPad * s - pad;
  const qreal contentH = m_contentH - viewTop;
  return qMax<qreal>(0.0, contentH - (viewBottom - viewTop));
}

void NoteSettingsPopup::ensureChipVisible(int index) {
  if (index < 0 || index >= m_chips.size() || m_chips[index].close)
    return;
  const qreal s = UiScale::dp(1);
  const qreal pad = 10 * s;
  const qreal headerH = 30 * s;
  const qreal viewTop = kShadowPad * s + pad + headerH;
  const qreal viewBottom = height() - kShadowPad * s - pad;
  const QRectF &r = m_chips[index].rect;
  if (r.top() - m_scrollY < viewTop)
    m_scrollY = r.top() - viewTop - 4 * s;
  else if (r.bottom() - m_scrollY > viewBottom)
    m_scrollY = r.bottom() - viewBottom + 4 * s;
  m_scrollY = qBound<qreal>(0.0, m_scrollY, maxScroll());
  update();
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
  const Opt &o = g.opts.value(c.opt);
  auto &mgr = ToolManager::instance();
  const ToolConfig cfg = mgr.configFor(m_mode);
  const char *kind = "choice";
  if (g.kind == Kind::Color)
    kind = "color";
  else if (g.kind == Kind::Size)
    kind = "size";
  else if (g.kind == Kind::Toggle)
    kind = "toggle";
  else if (g.kind == Kind::Slider)
    kind = "slider";
  return QStringLiteral("g=%1(%2) kind=%3 opt=%4(%5) sel=%6 val=%7")
      .arg(c.group)
      .arg(g.key)
      .arg(QLatin1String(kind))
      .arg(c.opt)
      .arg(o.label)
      .arg(NoteToolSettings::optState(g, c.opt, cfg))
      .arg(NoteToolSettings::valueOf(g, cfg));
}

bool NoteSettingsPopup::debugClickChip(int index) {
  if (index < 0 || index >= m_chips.size())
    return false;
  ensureChipVisible(index);
  QRectF r = m_chips[index].rect;
  if (!m_chips[index].close)
    r.translate(0, -m_scrollY); // sichtbare Position des Chips
  const Group &g = m_model.groups.value(m_chips[index].group);
  // Slider: bei 70 % klicken -> deterministischer Zielwert fuer den Harness.
  const QPointF c = g.kind == Kind::Slider
                        ? QPointF(r.left() + r.width() * 0.7, r.center().y())
                        : r.center();
  const QPointF gpos = mapToGlobal(c.toPoint());
  QMouseEvent press(QEvent::MouseButtonPress, c, gpos, Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  mousePressEvent(&press);
  QMouseEvent release(QEvent::MouseButtonRelease, c, gpos, Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  mouseReleaseEvent(&release);
  return true;
}

double NoteSettingsPopup::sliderFrac(const Chip &c, const QPointF &pos) const {
  const Group &g = m_model.groups[c.group];
  const qreal pad = 14 * UiScale::dp(1);
  const qreal trackW = c.rect.width() - pad * 2;
  const qreal rel = qBound(0.0, (pos.x() - c.rect.left() - pad) / trackW, 1.0);
  return rel * (g.maxV - g.minV) + g.minV;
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

  NoteChrome::paintSatinPopupCard(p, card, rad, s);

  const QColor ink = dark ? QColor(0xEC, 0xED, 0xF0) : QColor(0x26, 0x28, 0x2E);
  const QColor muted = dark ? QColor(0x8E, 0x93, 0x9E) : QColor(0x7C, 0x80, 0x8A);
  const QColor accent = NoteChrome::accent();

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

  // Inhaltsbereich scrollt: Labels/Trennlinien/Chips clip-translatieren,
  // Header + Close-X bleiben fix.
  const qreal headerH = 30 * s;
  const qreal contentTop = kShadowPad * s + pad + headerH;
  const QRectF contentClip(card.left(), contentTop - 2 * s, card.width(),
                           card.bottom() - pad - contentTop + 2 * s);
  p.save();
  p.setClipRect(contentClip);
  p.translate(0, -m_scrollY);

  // Gruppen-Labels + Trennlinien.
  const qreal labelW = 68 * s;
  QFont small(font());
  small.setPixelSize(int(11 * s));
  QVector<qreal> groupTops;
  QVector<qreal> groupBottoms;
  for (int i = 0; i < m_chips.size(); ++i) {
    const Chip &c = m_chips[i];
    if (c.group < 0)
      continue;
    while (groupTops.size() <= c.group)
      groupTops.append(1e9);
    while (groupBottoms.size() <= c.group)
      groupBottoms.append(0);
    groupTops[c.group] = qMin(groupTops[c.group], c.rect.top() - 4 * s);
    groupBottoms[c.group] = qMax(groupBottoms[c.group], c.rect.bottom());
  }
  for (int gi = 0; gi < groupTops.size(); ++gi) {
    if (groupTops[gi] > groupBottoms[gi])
      continue;
    const qreal midY = (groupTops[gi] + groupBottoms[gi]) / 2.0;
    p.setFont(small);
    p.setPen(NoteChrome::textSecondary());
    p.drawText(QRectF(card.left() + pad, midY - 11 * s, labelW - 6 * s, 22 * s),
               Qt::AlignVCenter | Qt::AlignLeft,
               fmElide(small, m_model.groups[gi].title, labelW - 8 * s));
    // Hairline ueber jeder Gruppe ausser der ersten.
    if (gi > 0) {
      p.setPen(QPen(dark ? QColor(255, 255, 255, 14) : QColor(0, 0, 0, 12), 1));
      p.drawLine(QPointF(card.left() + pad, groupTops[gi]),
                 QPointF(card.right() - pad, groupTops[gi]));
    }
  }

  // Chips.
  QFont chipF(font());
  chipF.setPixelSize(int(11.5 * s));
  chipF.setWeight(QFont::Medium);
  for (int i = 0; i < m_chips.size(); ++i) {
    const Chip &c = m_chips[i];
    const bool hover = i == m_hover;
    const bool pressed = i == m_pressed;
    if (c.close)
      continue; // wird fix im Header gezeichnet (nach dem Clip-Restore)
    if (c.editor) {
      if (hover) {
        p.setPen(Qt::NoPen);
        p.setBrush(NoteChrome::accentSoft());
        p.drawRoundedRect(c.rect, 8 * s, 8 * s);
      }
      p.setFont(chipF);
      p.setPen(accent);
      p.drawText(c.rect, Qt::AlignCenter,
                 QStringLiteral("Weitere Einstellungen …"));
      continue;
    }
    const Group &grp = m_model.groups[c.group];
    const Opt &o = grp.opts.value(c.opt);

    if (grp.kind == Kind::Slider) {
      // Track + Fortschritt + Knob + Wert rechts.
      const qreal pad2 = 14 * s;
      const QRectF track(c.rect.left() + pad2,
                         c.rect.center().y() - 2 * s,
                         c.rect.width() - pad2 * 2, 4 * s);
      const double v = NoteToolSettings::valueOf(grp, cfg);
      const qreal frac =
          (v - grp.minV) / qMax(0.001, grp.maxV - grp.minV);
      p.setPen(Qt::NoPen);
      p.setBrush(dark ? QColor(255, 255, 255, 22) : QColor(0, 0, 0, 18));
      p.drawRoundedRect(track, 2 * s, 2 * s);
      QRectF fill = track;
      fill.setWidth(track.width() * frac);
      p.setBrush(accent);
      p.drawRoundedRect(fill, 2 * s, 2 * s);
      const QPointF knob(track.left() + track.width() * frac,
                         track.center().y());
      p.setBrush(dark ? QColor(0xF4, 0xF5, 0xF7) : QColor(0xFF, 0xFF, 0xFF));
      p.setPen(QPen(accent, 1.6 * s));
      p.drawEllipse(knob, 6.5 * s, 6.5 * s);
      p.setFont(small);
      p.setPen(muted);
      p.drawText(QRectF(c.rect.right() - pad2, c.rect.top() - 2 * s,
                        c.rect.right() - c.rect.left() - pad2, 12 * s),
                 Qt::AlignRight | Qt::AlignTop,
                 QStringLiteral("%1%2").arg(int(v)).arg(grp.suffix));
      continue;
    }

    if (grp.kind == Kind::Toggle) {
      // Schalter-Pille + Label.
      const bool on = NoteToolSettings::optState(grp, c.opt, cfg) == 1;
      const qreal sw = 30 * s, sh = 17 * s;
      const QRectF swR(c.rect.left(), c.rect.center().y() - sh / 2, sw, sh);
      p.setPen(Qt::NoPen);
      p.setBrush(on ? accent
                    : (dark ? QColor(255, 255, 255, 30) : QColor(0, 0, 0, 40)));
      p.drawRoundedRect(swR, sh / 2, sh / 2);
      const qreal knobR = (sh - 4 * s) / 2;
      const qreal kx = on ? swR.right() - 2 * s - knobR
                          : swR.left() + 2 * s + knobR;
      p.setBrush(QColor(0xFF, 0xFF, 0xFF));
      p.drawEllipse(QPointF(kx, swR.center().y()), knobR, knobR);
      p.setFont(chipF);
      p.setPen(on ? ink : muted);
      p.drawText(c.rect.adjusted(sw + 6 * s, 0, 0, 0),
                 Qt::AlignVCenter | Qt::AlignLeft, o.label);
      continue;
    }

    const bool isSel = NoteToolSettings::optState(grp, c.opt, cfg) == 1;
    p.save();
    if (pressed) {
      p.translate(c.rect.center());
      p.scale(0.94, 0.94);
      p.translate(-c.rect.center());
    }
    if (isSel) {
      QLinearGradient sg(c.rect.topLeft(), c.rect.bottomLeft());
      sg.setColorAt(0.0, accent.lighter(112));
      sg.setColorAt(1.0, accent.darker(108));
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
      if (o.swatch.isValid()) {
        p.setPen(Qt::NoPen);
        p.setBrush(o.swatch);
        p.drawEllipse(ctr, r, r);
        p.setPen(QPen(o.swatch.lightness() > 225 ? QColor(0, 0, 0, 70)
                                                 : QColor(0, 0, 0, 40),
                      1));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(ctr, r, r);
      } else {
        // "Keine" – durchgestrichener Kreis.
        p.setPen(QPen(isSel ? QColor(255, 255, 255) : muted, 1.6 * s));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(ctr, r, r);
        p.drawLine(ctr - QPointF(r * 0.72, r * 0.72),
                   ctr + QPointF(r * 0.72, r * 0.72));
      }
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
  p.restore(); // Inhalts-Clip + Translate

  // Fixe Elemente: Close-X im Header und ein schmaler Scroll-Indikator.
  for (int i = 0; i < m_chips.size(); ++i) {
    const Chip &c = m_chips[i];
    if (!c.close)
      continue;
    if (i == m_hover) {
      p.setPen(Qt::NoPen);
      p.setBrush(dark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 12));
      p.drawEllipse(c.rect);
    }
    p.setPen(QPen(muted, 1.6 * s, Qt::SolidLine, Qt::RoundCap));
    const QPointF ctr = c.rect.center();
    const qreal r = c.rect.width() * 0.22;
    p.drawLine(ctr - QPointF(r, r), ctr + QPointF(r, r));
    p.drawLine(ctr - QPointF(r, -r), ctr + QPointF(r, -r));
  }
  const qreal range = maxScroll();
  if (range > 1.0) {
    const qreal viewTop = contentTop;
    const qreal viewH = card.bottom() - pad - viewTop;
    const qreal contentH = m_contentH - viewTop;
    const qreal barH = qMax(24 * s, viewH * (viewH / contentH));
    const qreal barY =
        viewTop + (viewH - barH) * (m_scrollY / range);
    p.setPen(Qt::NoPen);
    p.setBrush(dark ? QColor(255, 255, 255, 34) : QColor(0, 0, 0, 34));
    p.drawRoundedRect(QRectF(card.right() - 6 * s, barY, 2.5 * s, barH),
                      1.25 * s, 1.25 * s);
  }
  p.restore();
}

QString NoteSettingsPopup::fmElide(const QFont &f, const QString &text,
                                   qreal width) const {
  return QFontMetrics(f).elidedText(text, Qt::ElideRight, int(width));
}

void NoteSettingsPopup::mousePressEvent(QMouseEvent *e) {
  m_pressed = chipAt(e->position());
  // Slider sofort auf die Klickposition setzen.
  if (m_pressed >= 0) {
    const Chip &c = m_chips[m_pressed];
    if (c.group >= 0 &&
        m_model.groups[c.group].kind == Kind::Slider)
      NoteToolSettings::applyValue(m_mode, m_model.groups[c.group],
                                   sliderFrac(c, e->position()));
  }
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
      if (NoteToolSettings::hasFullEditor(m_mode))
        emit fullEditorRequested();
      else
        emit settingsOverlayRequested();
    } else {
      const Group &g = m_model.groups[c.group];
      if (g.kind == Kind::Toggle)
        NoteToolSettings::toggleOpt(m_mode, g, c.opt);
      else if (g.kind != Kind::Slider)  // Slider wurde schon bei Press gesetzt
        NoteToolSettings::apply(m_mode, g, c.opt);
    }
  }
  update();
}

void NoteSettingsPopup::mouseMoveEvent(QMouseEvent *e) {
  // Gedraggter Slider folgt dem Zeiger.
  if (m_pressed >= 0) {
    const Chip &c = m_chips[m_pressed];
    if (c.group >= 0 &&
        m_model.groups[c.group].kind == Kind::Slider) {
      NoteToolSettings::applyValue(m_mode, m_model.groups[c.group],
                                   sliderFrac(c, e->position()));
      update();
      return;
    }
  }
  const int idx = chipAt(e->position());
  if (idx != m_hover) {
    m_hover = idx;
    update();
  }
}

void NoteSettingsPopup::wheelEvent(QWheelEvent *e) {
  const qreal range = maxScroll();
  if (range <= 0.0) {
    e->ignore();
    return;
  }
  const qreal s = UiScale::dp(1);
  const qreal step = e->angleDelta().y() / 120.0 * 3 * 30 * s;
  const qreal next = qBound<qreal>(0.0, m_scrollY - step, range);
  if (next != m_scrollY) {
    m_scrollY = next;
    update();
  }
  e->accept();
}

void NoteSettingsPopup::leaveEvent(QEvent *) {
  m_hover = -1;
  update();
}
