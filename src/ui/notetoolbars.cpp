#include "notetoolbars.h"

#include "ToolSettings.h"
#include "blop_dialogs.h"
#include "blop_theme.h"
#include "blopstyle.h"
#include "moderntoolbar.h"
#include "notechrome.h"
#include "notesettingspopup.h"
#include "notetoolmenu.h"
#include "notetoolsettings.h"
#include "shapescatalogpopover.h"
#include "tools/RulerTool.h"
#include "tools/ToolManager.h"
#include "tools/ToolUIBridge.h"
#include "uiscale.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QConicalGradient>
#include <cmath>
#include <QCursor>
#include <QEasingCurve>
#include <QEnterEvent>
#include <QFont>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QGraphicsPathItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QTabletEvent>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QRadialGradient>
#include <QSettings>
#include <QShowEvent>
#include <QSlider>
#include <QTabWidget>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QtMath>

namespace {

const QColor kBg(34, 34, 34);          // neutral graphite plate
const QColor kBgSoft(48, 48, 48);      // ring tiles / separators
const QColor kActiveGray(62, 62, 62);  // pressed / active neutral
const QColor kGlyph(242, 244, 248);    // #F2F4F8
const QColor kLabel(201, 205, 214);    // #C9CDD6
QColor kAccent() { return NoteChrome::accent(); }
const QColor kHighlighter(245, 197, 24);

constexpr int kPenPresets = 4;
const QColor kPresetColors[kPenPresets] = {
    QColor(20, 22, 28), QColor(91, 157, 255), QColor(220, 38, 38),
    QColor(22, 163, 74)};
constexpr qreal kChromeDimOpacity = 0.42;
constexpr int kChromeIdleMs = 2800;

QPointF polar(const QPointF &c, qreal r, qreal deg) {
  const qreal rad = qDegreesToRadians(deg);
  return QPointF(c.x() + r * std::cos(rad), c.y() - r * std::sin(rad));
}

QPainterPath ringSegment(const QPointF &c, qreal r0, qreal r1, qreal a0,
                         qreal a1) {
  QPainterPath path;
  const QRectF outer(c.x() - r1, c.y() - r1, 2 * r1, 2 * r1);
  const QRectF inner(c.x() - r0, c.y() - r0, 2 * r0, 2 * r0);
  path.arcMoveTo(outer, a0);
  path.arcTo(outer, a0, a1 - a0);
  path.arcTo(inner, a1, -(a1 - a0));
  path.closeSubpath();
  return path;
}

// Annulus sector with all four corners rounded (radius rho). Falls back to a
// sharp segment when the radius does not fit.
QPainterPath roundedRingSegment(const QPointF &c, qreal r0, qreal r1, qreal a0,
                                qreal a1, qreal rho, qreal halfGap = 0) {
  const qreal span = a1 - a0;
  rho = qMin(rho, (r1 - r0) * 0.45);
  if (span <= 0.5 || rho < 0.5)
    return ringSegment(c, r0, r1, a0, a1);
  // Angular room each corner circle consumes on the outer (dO) and inner (dI)
  // arc; shrink rho until both arcs keep enough span between the corners.
  qreal dO = 0, dI = 0;
  for (;;) {
    // Corner centers sit halfGap + rho off the radial boundary line, so the
    // straight sides stay parallel and every gap has the same pixel width.
    dO = qRadiansToDegrees(
        std::asin(qBound(0.0, (halfGap + rho) / (r1 - rho), 0.95)));
    dI = qRadiansToDegrees(
        std::asin(qBound(0.0, (halfGap + rho) / (r0 + rho), 0.95)));
    if ((2 * dO <= span * 0.7 && 2 * dI <= span * 0.7) || rho < 1.0)
      break;
    rho *= 0.7;
  }
  const auto circ = [](const QPointF &ctr, qreal r) {
    return QRectF(ctr.x() - r, ctr.y() - r, 2 * r, 2 * r);
  };
  const QRectF outer(c.x() - r1, c.y() - r1, 2 * r1, 2 * r1);
  const QRectF inner(c.x() - r0, c.y() - r0, 2 * r0, 2 * r0);
  const QPointF ocL = polar(c, r1 - rho, a0 + dO);
  const QPointF ocR = polar(c, r1 - rho, a1 - dO);
  const QPointF icL = polar(c, r0 + rho, a0 + dI);
  const QPointF icR = polar(c, r0 + rho, a1 - dI);

  QPainterPath path;
  path.arcMoveTo(outer, a0 + dO);
  path.arcTo(outer, a0 + dO, span - 2 * dO);
  path.arcTo(circ(ocR, rho), a1 - dO, 90.0 + dO);
  path.arcTo(circ(icR, rho), a1 + 90.0, 90.0 - dI);
  path.arcTo(inner, a1 - dI, -(span - 2 * dI));
  path.arcTo(circ(icL, rho), a0 + dI + 180.0, 90.0 - dI);
  path.arcTo(circ(ocL, rho), a0 - 90.0, 90.0 + dO);
  path.closeSubpath();
  return path;
}

void drawDotsH(QPainter &p, const QPointF &c, qreal size, const QColor &col) {
  p.setPen(Qt::NoPen);
  p.setBrush(col);
  const qreal r = size * 0.085;
  const qreal gap = size * 0.3;
  p.drawEllipse(QPointF(c.x() - gap, c.y()), r, r);
  p.drawEllipse(c, r, r);
  p.drawEllipse(QPointF(c.x() + gap, c.y()), r, r);
}

void drawWheel(QPainter &p, const QRectF &r) {
  QConicalGradient g(r.center(), 90);
  for (int i = 0; i <= 12; ++i)
    g.setColorAt(i / 12.0, QColor::fromHsvF(std::fmod(i / 12.0, 1.0), 0.95, 0.98));
  p.setPen(Qt::NoPen);
  p.setBrush(g);
  p.drawEllipse(r);
  QRadialGradient white(r.center(), r.width() / 2);
  white.setColorAt(0.0, QColor(255, 255, 255, 230));
  white.setColorAt(0.55, QColor(255, 255, 255, 60));
  white.setColorAt(1.0, QColor(255, 255, 255, 0));
  p.setBrush(white);
  p.drawEllipse(r);
  p.setPen(QPen(QColor(18, 18, 18), 2.0));
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(r.adjusted(1, 1, -1, -1));
}

} // namespace

// ─── settings / tool helpers ────────────────────────────────────────────────

NoteToolbarStyle noteToolbarStyle() {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString v =
      s.value(QStringLiteral("ui/note_toolbar"), QStringLiteral("bar")).toString();
  if (v == QLatin1String("floating"))
    return NoteToolbarStyle::Floating;
  if (v == QLatin1String("radiant"))
    return NoteToolbarStyle::Radiant;
  if (v == QLatin1String("science"))
    return NoteToolbarStyle::Science;
  return NoteToolbarStyle::Bar;
}

void setNoteToolbarStyle(NoteToolbarStyle style) {
  QString v = QStringLiteral("bar");
  if (style == NoteToolbarStyle::Floating)
    v = QStringLiteral("floating");
  else if (style == NoteToolbarStyle::Radiant)
    v = QStringLiteral("radiant");
  else if (style == NoteToolbarStyle::Science)
    v = QStringLiteral("science");
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.setValue(QStringLiteral("ui/note_toolbar"), v);
}

QString noteToolbarStyleLabel(NoteToolbarStyle style) {
  switch (style) {
  case NoteToolbarStyle::Floating:
    return QStringLiteral("Floating");
  case NoteToolbarStyle::Radiant:
    return QStringLiteral("Radiant");
  case NoteToolbarStyle::Science:
    return QStringLiteral("Wissenschaftlich");
  case NoteToolbarStyle::Bar:
    break;
  }
  return QStringLiteral("Balken");
}

bool noteMintToolsVisible() {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  // First Release: Formel, Graph und Stromlauf bleiben aus, bis sie
  // ausdruecklich eingeschaltet werden.
  return s.value(QStringLiteral("ui/mintToolsVisible"), false).toBool();
}

void setNoteMintToolsVisible(bool on) {
  QSettings s(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  s.setValue(QStringLiteral("ui/mintToolsVisible"), on);
}

void noteActivateTool(ToolMode mode, int shapeKind) {
  auto &mgr = ToolManager::instance();
  if (shapeKind >= 0) {
    ToolConfig cfg = mgr.configFor(ToolMode::Shape);
    cfg.shapeToolKind =
        static_cast<ShapeToolKind>(qBound(0, shapeKind, 28));
    mgr.configFor(ToolMode::Shape) = cfg;
    mode = ToolMode::Shape;
  }
  // selectTool() is a no-op when the tool instance is unchanged; bounce via
  // Hand so Shape Line -> Shape Circle still re-applies the config, and so
  // a re-picked ruler tool fires toolChanged -> ensureRulerExists (the
  // scene ruler may have been cleared with the note).
  if (mgr.activeTool() && mgr.activeToolMode() == mode &&
      (mode == ToolMode::Shape || mode == ToolMode::Ruler))
    mgr.selectTool(ToolMode::Hand);
  mgr.selectTool(mode);
  if (mgr.activeTool())
    mgr.activeTool()->setConfig(mgr.configFor(mode));
}

void noteApplyPenColor(const QColor &color) {
  auto &mgr = ToolManager::instance();
  ToolMode mode = mgr.activeToolMode();
  if (mode != ToolMode::Pen && mode != ToolMode::Pencil &&
      mode != ToolMode::Highlighter)
    mode = ToolMode::Pen;
  ToolConfig cfg = mgr.configFor(mode);
  cfg.penColor = color;
  mgr.configFor(mode) = cfg;
  mgr.selectTool(mode);
  if (mgr.activeTool())
    mgr.activeTool()->setConfig(cfg);
  emit mgr.configChanged(cfg);
}

void noteApplyPenWidth(int width) {
  auto &mgr = ToolManager::instance();
  ToolMode mode = mgr.activeToolMode();
  if (mode != ToolMode::Pen && mode != ToolMode::Pencil &&
      mode != ToolMode::Highlighter)
    mode = ToolMode::Pen;
  ToolConfig cfg = mgr.configFor(mode);
  cfg.penWidth = qBound(1, width, 40);
  mgr.configFor(mode) = cfg;
  if (mgr.activeTool() && mgr.activeToolMode() == mode)
    mgr.activeTool()->setConfig(cfg);
}

namespace {
/// Wessen Config in Breiten-Chip, Puck und Swatches angezeigt wird: das
/// aktive Werkzeug, wenn es eigene Schnell-Einstellungen hat, sonst der
/// Stift als "letzte Tinte".
ToolMode displayConfigMode() {
  auto &mgr = ToolManager::instance();
  const ToolMode mode = mgr.activeToolMode();
  if (NoteToolSettings::quickModelFor(mode).empty)
    return ToolMode::Pen;
  return mode;
}

/// Bis zu 5 Farben der Farbgruppe des aktiven Werkzeugs (Fallback Stift).
QVector<QColor> displayPalette() {
  const NoteToolSettings::Model m =
      NoteToolSettings::quickModelFor(displayConfigMode());
  QVector<QColor> pal;
  for (const NoteToolSettings::Group &g : m.groups) {
    if (g.key != QLatin1String("color"))
      continue;
    for (const NoteToolSettings::Opt &o : g.opts)
      pal.append(o.swatch);
    break;
  }
  if (pal.isEmpty()) {
    pal = {QColor(0x1B, 0x1D, 0x23), QColor(0x25, 0x63, 0xEB),
           QColor(0xEF, 0x44, 0x44), QColor(0x10, 0xB9, 0x81),
           QColor(0xFA, 0xCC, 0x15)};
  }
  return pal;
}

/// Gemeinsame "Satin"-Materialsprache des Werkzeug-Rads fuer alle Skins:
/// matter Verlauf, Haarlinie, obere Fase, weicher Schatten.
struct SatinPal {
  QColor body0, body1, outline, bevel, hairline, ink, muted, hover;
};
const SatinPal &satinPal() {
  static const SatinPal light{
      QColor(0xFF, 0xFF, 0xFF), QColor(0xEC, 0xED, 0xF0), QColor(0, 0, 0, 46),
      QColor(255, 255, 255, 235), QColor(0, 0, 0, 26), QColor(0x26, 0x28, 0x2E),
      QColor(0x7C, 0x80, 0x8A), QColor(0, 0, 0, 12)};
  static const SatinPal dark{
      QColor(0x3A, 0x3B, 0x40), QColor(0x27, 0x28, 0x2C), QColor(0, 0, 0, 130),
      QColor(255, 255, 255, 44), QColor(255, 255, 255, 22),
      QColor(0xEC, 0xED, 0xF0), QColor(0x8E, 0x93, 0x9E),
      QColor(255, 255, 255, 16)};
  return NoteChrome::isDark() ? dark : light;
}

void paintSatinPlate(QPainter &p, const QRectF &plate, qreal rad) {
  const SatinPal &P = satinPal();
  // Mehrschichtiger weicher Schatten.
  p.setPen(Qt::NoPen);
  for (int i = 5; i >= 1; --i) {
    p.setBrush(QColor(0, 0, 0, NoteChrome::isDark() ? 10 : 5));
    p.drawRoundedRect(plate.translated(0, i * 0.9), rad + i * 0.5, rad + i * 0.5);
  }
  p.setBrush(QColor(0, 0, 0, NoteChrome::isDark() ? 70 : 34));
  p.drawRoundedRect(plate.translated(0, 2), rad, rad);
  QLinearGradient g(plate.topLeft(), plate.bottomLeft());
  g.setColorAt(0.0, P.body0);
  g.setColorAt(1.0, P.body1);
  p.setBrush(g);
  p.drawRoundedRect(plate, rad, rad);
  p.setPen(QPen(P.outline, 1));
  p.setBrush(Qt::NoBrush);
  p.drawRoundedRect(plate, rad, rad);
  p.setPen(QPen(P.bevel, 1));
  p.drawRoundedRect(plate.adjusted(1, 1, -1, -1.8), rad - 1, rad - 1);
}

/// Aktiv-Pille wie im Rad: Akzent-Verlauf mit zartem Halo.
void paintAccentPill(QPainter &p, const QRectF &r, qreal rad) {
  QColor halo = kAccent();
  halo.setAlpha(46);
  p.setPen(Qt::NoPen);
  p.setBrush(halo);
  p.drawRoundedRect(r.adjusted(-2.5, -2.5, 2.5, 2.5), rad + 2.5, rad + 2.5);
  QLinearGradient g(r.topLeft(), r.bottomLeft());
  g.setColorAt(0.0, kAccent().lighter(112));
  g.setColorAt(1.0, kAccent().darker(108));
  p.setBrush(g);
  p.drawRoundedRect(r, rad, rad);
}
} // namespace

// ─── NoteToolbarBase ────────────────────────────────────────────────────────

NoteToolbarBase::NoteToolbarBase(QWidget *parent) : QWidget(parent) {
  setMouseTracking(true);
  setCursor(Qt::PointingHandCursor);
  setAttribute(Qt::WA_Hover, true);
  // Every skin follows the light/dark mode, so repaint on theme switches.
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
  m_pressAnim = new QVariantAnimation(this);
  m_pressAnim->setDuration(BlopMotion::kFast);
  m_pressAnim->setEasingCurve(QEasingCurve(BlopMotion::kEaseStandard));
  connect(m_pressAnim, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_pressScale = v.toReal();
            update();
          });
  connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
          [this](AbstractTool *) {
            // Swatches/Ringe/Chips folgen dem aktiven Werkzeug.
            rebuildTiles();
            update();
          });
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &) { update(); });
}

void NoteToolbarBase::setUndoRedoAvailable(bool canUndo, bool canRedo) {
  if (m_canUndo == canUndo && m_canRedo == canRedo)
    return;
  m_canUndo = canUndo;
  m_canRedo = canRedo;
  update();
}

void NoteToolbarBase::refreshActive() { update(); }

QString NoteToolbarBase::debugTileInfo(int index) const {
  if (index < 0 || index >= m_tiles.size())
    return QString();
  static const char *names[] = {"Tool",   "Undo",   "Redo",  "More",
                                "Color",  "Wheel",  "Options", "Center",
                                "Swatch", "Width",  "Gap"};
  const NoteToolTile &t = m_tiles[index];
  return QStringLiteral(
             "%1 icon=%2 mode=%3 ring=%4 grp=%5 value=%6 tint=%7 hit=%8")
      .arg(QString::fromLatin1(names[int(t.action)]), t.icon)
      .arg(int(t.mode))
      .arg(t.ring)
      .arg(t.ring > 0 ? t.shapeKind : -1)
      .arg(t.value)
      .arg(t.tint.isValid() ? t.tint.name() : QStringLiteral("-"))
      .arg(t.hittable && t.action != NoteToolTile::Gap);
}

bool NoteToolbarBase::debugClickTile(int index) {
  if (index < 0 || index >= m_tiles.size())
    return false;
  const NoteToolTile &t = m_tiles[index];
  if (!t.hittable || t.action == NoteToolTile::Gap)
    return false;
  const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
  // Report whether a real click at that point would land on this tile.
  const bool hits = tileAt(c) == index;
  const QPointF g = mapToGlobal(c);
  QMouseEvent press(QEvent::MouseButtonPress, c, g, Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  QApplication::sendEvent(this, &press);
  QMouseEvent release(QEvent::MouseButtonRelease, c, g, Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  QApplication::sendEvent(this, &release);
  return hits;
}

bool NoteToolbarBase::debugClickTool(ToolMode mode) {
  for (const NoteToolTile &t : m_tiles) {
    if (t.action != NoteToolTile::Tool || t.mode != mode || !t.hittable)
      continue;
    const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
    const QPointF g = mapToGlobal(c);
    QMouseEvent press(QEvent::MouseButtonPress, c, g, Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(this, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, c, g, Qt::LeftButton,
                        Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(this, &release);
    return true;
  }
  return false;
}

QColor NoteToolbarBase::activeFill() const { return kAccent(); }
QColor NoteToolbarBase::activeGlyph() const { return QColor(255, 255, 255); }
QColor NoteToolbarBase::idleGlyph() const {
  return NoteChrome::isDark() ? kGlyph : NoteChrome::textPrimary();
}
QColor NoteToolbarBase::hoverFill() const {
  return NoteChrome::isDark() ? QColor(255, 255, 255, 16) : QColor(0, 0, 0, 12);
}

bool NoteToolbarBase::tileActive(const NoteToolTile &t) const {
  if (t.action != NoteToolTile::Tool)
    return false;
  auto &mgr = ToolManager::instance();
  if (!mgr.activeTool() || mgr.activeToolMode() != t.mode)
    return false;
  if (t.mode == ToolMode::Shape && t.shapeKind >= 0) {
    return static_cast<int>(mgr.configFor(ToolMode::Shape).shapeToolKind) ==
           t.shapeKind;
  }
  return true;
}

const NoteToolTile *NoteToolbarBase::tileAtPos(const QPointF &pos) const {
  const int i = tileAt(pos);
  if (i < 0 || i >= m_tiles.size())
    return nullptr;
  return &m_tiles[i];
}

int NoteToolbarBase::tileAt(const QPointF &pos) const {
  for (int i = 0; i < m_tiles.size(); ++i) {
    const NoteToolTile &t = m_tiles[i];
    if (!t.hittable || t.action == NoteToolTile::Gap)
      continue;
    if (!t.path.isEmpty()) {
      if (t.path.contains(pos))
        return i;
    } else if (t.rect.contains(pos)) {
      return i;
    }
  }
  return -1;
}

QColor NoteToolbarBase::currentPenColor() const {
  const ToolMode mode = displayConfigMode();
  return NoteToolSettings::currentColor(mode);
}

void NoteToolbarBase::activate(int index) {
  if (index < 0 || index >= m_tiles.size())
    return;
  const NoteToolTile &t = m_tiles[index];
  switch (t.action) {
  case NoteToolTile::Tool:
    if (tileActive(t)) {
      // Zweiter Klick aufs aktive Werkzeug: kontextabhaengige Einstellungen.
      // Formen/Lineal behalten ihre eigenen Popover (Float-Dock).
      if (!NoteToolSettings::modelFor(t.mode).empty &&
          t.mode != ToolMode::Shape && t.mode != ToolMode::Ruler) {
        const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
        emit settingsPopupRequested(mapToGlobal(c.toPoint()));
        break;
      }
      // Float dock handles second-click shapes/measure popovers itself.
      if (inherits("NoteFloatToolbar") &&
          (t.mode == ToolMode::Shape || t.mode == ToolMode::Ruler)) {
        break;
      }
    }
    noteActivateTool(t.mode, t.shapeKind);
    break;
  case NoteToolTile::Width: {
    // Groessen-Chip: kontext-Einstellungen des aktiven Werkzeugs oeffnen.
    const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
    openToolSettings(mapToGlobal(c.toPoint()));
    break;
  }
  case NoteToolTile::Swatch: {
    // Swatches schreiben in die Farbe des aktiven Werkzeugs, wenn es eine
    // Farbgruppe hat, sonst in den Stift.
    auto &mgr = ToolManager::instance();
    ToolMode mode = mgr.activeToolMode();
    if (NoteToolSettings::quickModelFor(mode).empty ||
        mode == ToolMode::Hand || mode == ToolMode::Image)
      mode = ToolMode::Pen;
    const NoteToolSettings::Model m = NoteToolSettings::quickModelFor(mode);
    bool applied = false;
    for (const NoteToolSettings::Group &g : m.groups) {
      if (g.key != QLatin1String("color"))
        continue;
      // Naechstliegende Option in der Palette des Werkzeugs suchen, sonst
      // den exakten Farbwert direkt schreiben.
      ToolConfig cfg = mgr.configFor(mode);
      if (mode == ToolMode::StickyNote) {
        cfg.stickyBgColor = t.tint;
        cfg.penColor = t.tint;
      } else {
        cfg.penColor = t.tint;
      }
      mgr.configFor(mode) = cfg;
      if (mgr.activeTool() && mgr.activeToolMode() == mode)
        mgr.activeTool()->setConfig(cfg);
      emit mgr.configChanged(cfg);
      applied = true;
      break;
    }
    if (!applied)
      noteApplyPenColor(t.tint);
    break;
  }
  case NoteToolTile::Gap:
    break;
  case NoteToolTile::Undo:
    emit undoRequested();
    break;
  case NoteToolTile::Redo:
    emit redoRequested();
    break;
  case NoteToolTile::More: {
    // ⋯ = "Mehr": Overflow-Werkzeuge + Stil-Menue, einheitlich in allen Skins.
    const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
    emit moreRequested(mapToGlobal(c.toPoint()));
    break;
  }
  case NoteToolTile::Color: {
    // Farb-Puck: oeffnet die kontext-Einstellungen (Farbauswahl des Werkzeugs).
    const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
    openToolSettings(mapToGlobal(c.toPoint()));
    break;
  }
  case NoteToolTile::Wheel:
    break; // handled in mousePressEvent (needs the click position)
  case NoteToolTile::Options: {
    // Zahnrad = kontext-Einstellungen des aktiven Werkzeugs.
    const QPointF c = t.path.isEmpty() ? t.rect.center() : t.iconCenter;
    openToolSettings(mapToGlobal(c.toPoint()));
    break;
  }
  case NoteToolTile::Center:
    emit toolOptionsRequested();
    break;
  }
  update();
}

void NoteToolbarBase::openToolSettings(const QPoint &globalPos) {
  // Werkzeuge ohne Einstellungs-Modell (Hand, Laser) springen direkt in
  // den Werkzeuge-Tab des "Seite & Notiz"-Overlays. Formen/Lineal ebenfalls —
  // ihre eigenen Popover oeffnen die Float-/Bar-Docks selbst.
  const ToolMode mode = ToolManager::instance().activeToolMode();
  if (NoteToolSettings::modelFor(mode).empty || mode == ToolMode::Shape ||
      mode == ToolMode::Ruler)
    emit toolSettingsOverlayRequested();
  else
    emit settingsPopupRequested(globalPos);
}

void NoteToolbarBase::paintGlyphAt(QPainter &p, const QString &icon,
                                   const QPointF &center, qreal size,
                                   const QColor &color) const {
  if (icon == QLatin1String("dots_h")) {
    drawDotsH(p, center, size, color);
    return;
  }
  // Glyphs are authored at 64px with ~4.8px strokes (~1.5px at 20px tiles).
  p.save();
  p.translate(center.x() - size / 2.0, center.y() - size / 2.0);
  p.scale(size / 64.0, size / 64.0);
  blopDrawToolbarGlyph64(&p, icon, color);
  p.restore();
}

void NoteToolbarBase::paintTileContent(QPainter &p, const NoteToolTile &t,
                                       const QColor &glyphColor) const {
  const QPointF c = t.iconCenter.isNull() ? t.rect.center() : t.iconCenter;
  if (t.action == NoteToolTile::Color) {
    const QColor col = currentPenColor();
    p.setPen(QPen(QColor(255, 255, 255, 200), 1.6));
    p.setBrush(col);
    const qreal r = t.iconSize * 0.42;
    p.drawEllipse(c, r, r);
    return;
  }
  if (t.action == NoteToolTile::Swatch) {
    const QColor col = t.tint.isValid() ? t.tint : currentPenColor();
    p.setPen(QPen(QColor(255, 255, 255, 210), 1.5));
    p.setBrush(col);
    const qreal r = t.iconSize * 0.38;
    p.drawEllipse(c, r, r);
    return;
  }
  if (t.action == NoteToolTile::Width) {
    QFont f = p.font();
    f.setPixelSize(qMax(9, int(t.iconSize * 0.42)));
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.setPen(glyphColor);
    const int w = int(NoteToolSettings::currentSize(displayConfigMode()) + 0.5);
    const QString label =
        w > 0 ? QStringLiteral("%1 pt").arg(w) : QStringLiteral("3 pt");
    const QRectF lr(c.x() - t.iconSize, c.y() - t.iconSize * 0.4,
                    t.iconSize * 2, t.iconSize * 0.8);
    p.drawText(lr, Qt::AlignCenter, label);
    return;
  }
  if (t.action == NoteToolTile::Wheel) {
    const qreal r = t.iconSize / 2.0;
    drawWheel(p, QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r));
    return;
  }
  QColor col = glyphColor;
  if (t.tint.isValid() && !tileActive(t))
    col = t.tint;
  if ((t.action == NoteToolTile::Undo && !m_canUndo) ||
      (t.action == NoteToolTile::Redo && !m_canRedo))
    col.setAlpha(95); // glyphs draw in a single pass now
  paintGlyphAt(p, t.icon, c, t.iconSize, col);
}

void NoteToolbarBase::paintTile(QPainter &p, const NoteToolTile &t, int index) {
  const bool active = tileActive(t);
  const bool hover = index == m_hover;
  const bool pressed = index == m_pressed;
  p.save();
  if (pressed && m_pressScale < 0.999) {
    const QPointF c = t.rect.center();
    p.translate(c);
    p.scale(m_pressScale, m_pressScale);
    p.translate(-c);
  }
  if (active)
    paintAccentPill(p, t.rect, t.radius);
  else if (hover) {
    p.setPen(Qt::NoPen);
    p.setBrush(hoverFill());
    p.drawRoundedRect(t.rect, t.radius, t.radius);
  }
  paintTileContent(p, t, active ? QColor(255, 255, 255) : idleGlyph());
  if (!t.label.isEmpty()) {
    QFont f = font();
    f.setPixelSize(UiScale::dp(10));
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(active ? QColor(255, 255, 255)
                    : (NoteChrome::isDark() ? kLabel : NoteChrome::textSecondary()));
    const QRectF lr(t.rect.left(), t.rect.bottom() - UiScale::dp(17),
                    t.rect.width(), UiScale::dp(14));
    p.drawText(lr, Qt::AlignHCenter | Qt::AlignTop, t.label);
  }
  p.restore();
}

void NoteToolbarBase::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  paintSkin(p);
  for (int i = 0; i < m_tiles.size(); ++i)
    paintTile(p, m_tiles[i], i);
}

void NoteToolbarBase::mousePressEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton)
    return;
  const int idx = tileAt(e->position());
  if (idx < 0)
    return;
  m_pressed = idx;
  m_pressAnim->stop();
  m_pressAnim->setStartValue(m_pressScale);
  m_pressAnim->setEndValue(0.94);
  m_pressAnim->start();
  if (m_tiles[idx].action == NoteToolTile::Wheel) {
    const QPointF c = m_tiles[idx].iconCenter.isNull()
                          ? m_tiles[idx].rect.center()
                          : m_tiles[idx].iconCenter;
    const QPointF d = e->position() - c;
    qreal deg = qRadiansToDegrees(std::atan2(-d.y(), d.x()));
    if (deg < 0)
      deg += 360.0;
    // Gradient starts at 90° (up) and runs clockwise in screen space.
    qreal hue = std::fmod((90.0 - deg) + 360.0, 360.0) / 360.0;
    const qreal dist = std::hypot(d.x(), d.y()) / (m_tiles[idx].iconSize / 2.0);
    const qreal sat = qBound(0.15, dist, 1.0);
    noteApplyPenColor(QColor::fromHsvF(hue, sat, 0.95));
  }
  update();
}

void NoteToolbarBase::mouseReleaseEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton)
    return;
  const int idx = tileAt(e->position());
  const int pressed = m_pressed;
  m_pressed = -1;
  m_pressAnim->stop();
  m_pressAnim->setStartValue(m_pressScale);
  m_pressAnim->setEndValue(1.0);
  m_pressAnim->start();
  if (pressed >= 0 && idx == pressed && m_tiles[idx].action != NoteToolTile::Wheel)
    activate(idx);
  update();
}

void NoteToolbarBase::mouseMoveEvent(QMouseEvent *e) {
  const int idx = tileAt(e->position());
  if (idx != m_hover) {
    m_hover = idx;
    update();
  }
}

void NoteToolbarBase::mouseDoubleClickEvent(QMouseEvent *e) {
  const int idx = tileAt(e->position());
  if (idx >= 0 && m_tiles[idx].action == NoteToolTile::Tool && tileActive(m_tiles[idx]))
    emit toolOptionsRequested();
}

void NoteToolbarBase::leaveEvent(QEvent *) {
  m_hover = -1;
  update();
}

void NoteToolbarBase::resizeEvent(QResizeEvent *) { rebuildTiles(); }

// ─── Bar ────────────────────────────────────────────────────────────────────

namespace {
constexpr int kBarH = 64;
constexpr int kBarTileW = 56;
constexpr int kBarTileH = 52;
constexpr int kBarSmallW = 40;
constexpr int kBarPad = 10;
constexpr int kBarSep = 18;
} // namespace

NoteBarToolbar::NoteBarToolbar(QWidget *parent) : NoteToolbarBase(parent) {
  setFixedHeight(UiScale::dp(kBarH));
  rebuildTiles();
  qreal right = UiScale::dp(kBarPad);
  for (const NoteToolTile &t : m_tiles)
    right = qMax(right, t.rect.right());
  setFixedSize(int(std::ceil(right + UiScale::dp(kBarPad))), UiScale::dp(kBarH));
}

QColor NoteBarToolbar::activeFill() const {
  return NoteChrome::isDark() ? kActiveGray : QColor(0, 0, 0, 22);
}
QColor NoteBarToolbar::activeGlyph() const {
  return NoteChrome::isDark() ? QColor(255, 255, 255) : NoteChrome::textPrimary();
}

void NoteBarToolbar::rebuildTiles() {
  m_tiles.clear();
  struct Spec {
    const char *icon;
    const char *label;
    ToolMode mode;
  };
  const Spec specs[] = {
      {"hand", "Hand", ToolMode::Hand},
      {"pen", "Stift", ToolMode::Pen},
      {"eraser", "Radierer", ToolMode::Eraser},
      {"lasso", "Auswahl", ToolMode::Lasso},
      {"text", "Text", ToolMode::Text},
      {"ruler", "Messen", ToolMode::Ruler},
      {"stickynote", "Notiz", ToolMode::StickyNote},
  };
  qreal x = UiScale::dp(kBarPad);
  const qreal y = (height() - UiScale::dp(kBarTileH)) / 2.0;
  for (const Spec &s : specs) {
    NoteToolTile t;
    t.icon = QLatin1String(s.icon);
    t.label = QString::fromUtf8(s.label);
    t.mode = s.mode;
    t.rect = QRectF(x, y, UiScale::dp(kBarTileW), UiScale::dp(kBarTileH));
    t.iconCenter = QPointF(t.rect.center().x(), t.rect.top() + UiScale::dp(17));
    t.iconSize = UiScale::dp(22);
    t.radius = UiScale::dp(9);
    m_tiles.append(t);
    x += UiScale::dp(kBarTileW) + UiScale::dp(2);
  }
  x += UiScale::dp(kBarSep) - UiScale::dp(2);
  // Kontext-Swatches des aktiven Werkzeugs + Groessen-Chip (oeffnet die
  // kontextabhaengigen Einstellungen), wie in der Schwebend-Leiste.
  {
    const QVector<QColor> pal = displayPalette();
    const qreal sw = UiScale::dp(BlopStyle::touchTargetMinDp());
    for (int i = 0; i < 5; ++i) {
      NoteToolTile t;
      t.action = NoteToolTile::Swatch;
      t.tint = pal[i % pal.size()];
      t.rect = QRectF(x, (height() - sw) / 2.0, sw, sw);
      t.iconSize = sw * 0.8;
      t.radius = UiScale::dp(9);
      m_tiles.append(t);
      x += sw + UiScale::dp(7);
    }
    NoteToolTile t;
    t.action = NoteToolTile::Width;
    const qreal ww = UiScale::dp(54);
    t.rect = QRectF(x, (height() - UiScale::dp(BlopStyle::touchTargetMinDp())) / 2.0,
                    ww, UiScale::dp(BlopStyle::touchTargetMinDp()));
    t.iconCenter = t.rect.center();
    t.iconSize = UiScale::dp(26);
    t.radius = UiScale::dp(9);
    m_tiles.append(t);
    x += ww + UiScale::dp(2);
  }
  x += UiScale::dp(kBarSep) - UiScale::dp(2);
  auto small = [&](const char *icon, NoteToolTile::Action a) {
    NoteToolTile t;
    t.icon = QLatin1String(icon);
    t.action = a;
    t.rect = QRectF(x, (height() - UiScale::dp(kBarSmallW)) / 2.0,
                    UiScale::dp(kBarSmallW), UiScale::dp(kBarSmallW));
    t.iconSize = UiScale::dp(21);
    t.radius = UiScale::dp(9);
    m_tiles.append(t);
    x += UiScale::dp(kBarSmallW) + UiScale::dp(2);
  };
  small("undo", NoteToolTile::Undo);
  small("redo", NoteToolTile::Redo);
  small("dots_h", NoteToolTile::More);
}

void NoteBarToolbar::paintSkin(QPainter &p) {
  p.setRenderHint(QPainter::Antialiasing, true);
  paintSatinPlate(p, QRectF(rect()).adjusted(1.5, 1.5, -1.5, -4.5),
                  UiScale::dp(14));
  // Thin separator between the last tool and the first swatch.
  int firstSwatch = -1;
  for (int i = 0; i < m_tiles.size(); ++i) {
    if (m_tiles[i].action == NoteToolTile::Swatch) {
      firstSwatch = i;
      break;
    }
  }
  if (firstSwatch > 0) {
    const qreal sx =
        (m_tiles[firstSwatch - 1].rect.right() + m_tiles[firstSwatch].rect.left()) /
        2.0;
    p.setPen(QPen(satinPal().hairline, 1));
    p.drawLine(QPointF(sx, UiScale::dp(16)), QPointF(sx, height() - UiScale::dp(16)));
  }
}

// ─── Floating pill ──────────────────────────────────────────────────────────

namespace {
constexpr int kPillH = 46;
constexpr int kPillTile = 36;
constexpr int kPillPad = 6;
constexpr int kPillGap = 2;
constexpr int kPillSep = 12;
} // namespace

NoteFloatToolbar::NoteFloatToolbar(QWidget *parent) : NoteToolbarBase(parent) {
  setAttribute(Qt::WA_TranslucentBackground, true);
  setMouseTracking(true);
  m_fade = new QGraphicsOpacityEffect(this);
  m_fade->setOpacity(1.0);
  setGraphicsEffect(m_fade);
  m_idleTimer = new QTimer(this);
  m_idleTimer->setSingleShot(true);
  connect(m_idleTimer, &QTimer::timeout, this, [this]() {
    if (!m_fade || underMouse())
      return;
    auto *anim = new QVariantAnimation(this);
    anim->setDuration(320);
    anim->setStartValue(m_fade->opacity());
    anim->setEndValue(kChromeDimOpacity);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) {
              if (m_fade)
                m_fade->setOpacity(v.toReal());
            });
    connect(anim, &QVariantAnimation::finished, anim, &QObject::deleteLater);
    anim->start();
  });
  rebuildTiles();
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &) {
            rebuildTiles();
            update();
          });
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this, [this]() {
    rebuildTiles();
    update();
  });
}

QColor NoteFloatToolbar::activeFill() const {
  QColor soft = NoteChrome::accentSoft();
  soft.setAlpha(NoteChrome::isDark() ? 72 : 56);
  return soft;
}
QColor NoteFloatToolbar::activeGlyph() const {
  return NoteChrome::isDark() ? QColor(0xF8, 0xFA, 0xFC)
                              : NoteChrome::textPrimary();
}
QColor NoteFloatToolbar::idleGlyph() const {
  return NoteChrome::isDark() ? kGlyph : NoteChrome::textSecondary();
}
QColor NoteFloatToolbar::hoverFill() const {
  return NoteChrome::isDark() ? QColor(255, 255, 255, 16)
                              : QColor(15, 23, 42, 14);
}

void NoteFloatToolbar::wakeChrome() {
  if (m_idleTimer)
    m_idleTimer->stop();
  if (m_fade && m_fade->opacity() < 0.99)
    m_fade->setOpacity(1.0);
  scheduleChromeIdle();
}

void NoteFloatToolbar::activateOverflowTool(ToolMode mode, int shapeKind) {
  wakeChrome();
  noteActivateTool(mode, shapeKind);
  refreshActive();
  const QPoint anchor = mapToGlobal(QPoint(width() / 2, height()));
  if (mode == ToolMode::Shape)
    showShapesPopover(anchor);
  else if (mode == ToolMode::Ruler)
    showMeasurePopover(anchor);
  else if (!NoteToolSettings::quickModelFor(mode).empty)
    emit settingsPopupRequested(anchor);
}

void NoteFloatToolbar::scheduleChromeIdle() {
  if (m_idleTimer)
    m_idleTimer->start(kChromeIdleMs);
}

void NoteFloatToolbar::enterEvent(QEnterEvent *event) {
  NoteToolbarBase::enterEvent(event);
  wakeChrome();
}

void NoteFloatToolbar::leaveEvent(QEvent *event) {
  NoteToolbarBase::leaveEvent(event);
  scheduleChromeIdle();
}

void NoteFloatToolbar::showEvent(QShowEvent *event) {
  NoteToolbarBase::showEvent(event);
  wakeChrome();
}

void NoteFloatToolbar::mouseMoveEvent(QMouseEvent *event) {
  wakeChrome();
  NoteToolbarBase::mouseMoveEvent(event);
}

QPoint NoteFloatToolbar::studioAnchorGlobal() const {
  // Anker = untere Kante der Toolbar-Pille (nicht Tile-Unterkante): die
  // Popover sollen mit ~6px Abstand UNTER der Toolbar schweben, nicht
  // die Pillenhoehe ueberlappen.
  auto mapTile = [this](const NoteToolTile &t) {
    return mapToGlobal(QPoint(t.rect.left(), height()));
  };
  // Unter dem aktiven Stift-Tile oeffnen — gleiche Stelle wie Radierer-,
  // Formen- und Messen-Popover unter ihren Tiles.
  for (const NoteToolTile &t : m_tiles) {
    if (t.action == NoteToolTile::Tool && tileActive(t) &&
        (t.mode == ToolMode::Pen || t.mode == ToolMode::Pencil ||
         t.mode == ToolMode::Highlighter))
      return mapTile(t);
  }
  for (const NoteToolTile &t : m_tiles) {
    if (t.action == NoteToolTile::Width)
      return mapTile(t);
  }
  for (const NoteToolTile &t : m_tiles) {
    if (t.action == NoteToolTile::Tool && t.icon == QLatin1String("pen"))
      return mapTile(t);
  }
  return mapToGlobal(QPoint(width() / 2, height()));
}

void NoteFloatToolbar::rebuildTiles() {
  m_tiles.clear();
  const qreal tool = UiScale::dp(36);
  const qreal swatch = UiScale::dp(22);
  const qreal widthBtn = UiScale::dp(96);
  const qreal shadow = UiScale::dp(6);
  const int surfaceW = parentWidget() ? parentWidget()->width() : 1600;
  const int hudReserve = UiScale::dp(220); // PageHud + margins
  const int maxDockW = qMax(UiScale::dp(280), surfaceW - hudReserve);

  // Idle dock: Hand, Lasso | Pen, Marker, Eraser | swatches/width | undo/redo/more
  // Shape/Text/Ruler/Laser/Formula live in the More overflow menu.
  qreal gap = UiScale::dp(3);
  qreal swatchGap = UiScale::dp(8);
  qreal sep = UiScale::dp(12);
  qreal padX = UiScale::dp(6);
  const qreal padY = UiScale::dp(6);

  auto estimate = [&](bool withSwatches, qreal g, qreal sg, qreal s,
                      qreal px) {
    qreal xx = px;
    auto add = [&](qreal ww) { xx += ww + g; };
    auto addSep = [&] { xx += s - g; };
    add(tool);
    add(tool);
    addSep();
    for (int i = 0; i < 3; ++i)
      add(tool);
    addSep();
    if (withSwatches) {
      for (int i = 0; i < 5; ++i)
        add(swatch + (sg - g));
    }
    add(widthBtn);
    addSep();
    add(tool);
    add(tool);
    add(tool);
    return int(std::ceil(xx + px - g + shadow));
  };

  bool showSwatches = true;
  for (int pass = 0; pass < 4; ++pass) {
    const int full = estimate(true, gap, swatchGap, sep, padX);
    if (full <= maxDockW)
      break;
    if (pass == 0) {
      showSwatches = estimate(false, gap, swatchGap, sep, padX) <= maxDockW;
      if (showSwatches)
        break;
      showSwatches = false;
    }
    gap = qMax(1.0, gap - 1.0);
    swatchGap = qMax(2.0, swatchGap - 2.0);
    sep = qMax(4.0, sep - 2.0);
    padX = qMax(4.0, padX - 2.0);
  }
  if (estimate(showSwatches, gap, swatchGap, sep, padX) > maxDockW)
    showSwatches = false;

  qreal x = padX;
  const qreal y = shadow + padY;

  auto push = [&](NoteToolTile t, qreal w, qreal h) {
    t.rect = QRectF(x, y + (tool - h) / 2.0, w, h);
    t.iconSize = qMin(w, h) * 0.55;
    t.radius = UiScale::dp(9);
    m_tiles.append(t);
    x += w + gap;
  };
  auto toolTile = [&](const char *icon, ToolMode mode, int shape = -1,
                      const QColor &tint = QColor()) {
    NoteToolTile t;
    t.icon = QLatin1String(icon);
    t.mode = mode;
    t.shapeKind = shape;
    t.tint = tint;
    push(t, tool, tool);
  };
  auto separator = [&]() {
    x += sep - gap;
    NoteToolTile t;
    t.action = NoteToolTile::Gap;
    t.hittable = false;
    t.rect = QRectF(x - sep / 2.0, y + (tool - UiScale::dp(24)) / 2.0, 1,
                    UiScale::dp(24));
    m_tiles.append(t);
  };

  toolTile("hand", ToolMode::Hand);
  toolTile("lasso", ToolMode::Lasso);
  separator();
  toolTile("pen", ToolMode::Pen);
  toolTile("highlighter", ToolMode::Highlighter, -1, kHighlighter);
  toolTile("eraser", ToolMode::Eraser);
  separator();

  if (showSwatches) {
    // Swatches folgen der Palette des aktiven Werkzeugs (Marker beim Marker,
    // Notiz-Farben beim Sticky, sonst Stift).
    const QVector<QColor> pal = displayPalette();
    for (int i = 0; i < 5; ++i) {
      NoteToolTile t;
      t.action = NoteToolTile::Swatch;
      t.tint = pal[i % pal.size()];
      push(t, swatch, swatch);
      x += (swatchGap - gap);
    }
  }
  {
    NoteToolTile t;
    t.action = NoteToolTile::Width;
    t.icon = QStringLiteral("pen");
    push(t, widthBtn, UiScale::dp(32));
  }
  separator();
  toolTile("undo", ToolMode::Pen);
  m_tiles.last().action = NoteToolTile::Undo;
  toolTile("redo", ToolMode::Pen);
  m_tiles.last().action = NoteToolTile::Redo;
  toolTile("dots_h", ToolMode::Pen);
  m_tiles.last().action = NoteToolTile::More;

  const int w = int(std::ceil(x + padX - gap + shadow));
  const int h = int(shadow + padY + tool + padY + shadow);
  if (width() != w || height() != h)
    setFixedSize(w, h);
  if (QWidget *p = parentWidget()) {
    const int maxX = qMax(0, p->width() - w);
    const int nx = qBound(0, (p->width() - w) / 2, maxX);
    if (QWidget::x() != nx)
      move(nx, QWidget::y());
  }
}

void NoteFloatToolbar::paintSkin(QPainter &p) {
  const QRectF plate = QRectF(rect()).adjusted(1, 1, -7, -7);
  paintSatinPlate(p, plate, UiScale::dp(15));
  p.setPen(QPen(satinPal().hairline, 1));
  for (const NoteToolTile &t : m_tiles) {
    if (t.action == NoteToolTile::Gap)
      p.drawLine(QPointF(t.rect.center().x(), plate.top() + 12),
                 QPointF(t.rect.center().x(), plate.bottom() - 12));
  }
}

void NoteFloatToolbar::paintTile(QPainter &p, const NoteToolTile &t, int index) {
  if (t.action == NoteToolTile::Gap)
    return;
  const bool hover = index == m_hover;
  if (t.action == NoteToolTile::Swatch) {
    const QColor cur = currentPenColor();
    const bool on =
        t.tint.isValid() && cur.isValid() && t.tint.rgb() == cur.rgb();
    QRectF r = t.rect;
    if (on)
      r = QRectF(r.center().x() - 12, r.center().y() - 12, 24, 24);
    p.setBrush(t.tint);
    if (on) {
      // Offset ring: plate gap then contrasting outer.
      const QColor gap =
          NoteChrome::isDark() ? QColor(28, 28, 30) : NoteChrome::panelElevated();
      const QColor ring =
          NoteChrome::isDark() ? QColor(255, 255, 255) : NoteChrome::textPrimary();
      p.setPen(QPen(gap, 2.0));
      p.drawEllipse(r.adjusted(-2, -2, 2, 2));
      p.setPen(QPen(ring, 2.0));
      p.drawEllipse(r.adjusted(-4, -4, 4, 4));
    } else if (t.tint.lightness() < 40) {
      p.setPen(QPen(NoteChrome::isDark() ? QColor(255, 255, 255, 76)
                                         : NoteChrome::border(),
                    1.0));
    } else {
      p.setPen(Qt::NoPen);
    }
    p.drawEllipse(r);
    if (hover && !on) {
      p.setPen(QPen(kAccent(), 1.5));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(r.adjusted(-1, -1, 1, 1));
    }
    return;
  }
  if (t.action == NoteToolTile::Width) {
    // Kontext-Chip: Punkt in der aktuellen Werkzeugfarbe, Groesse, Chevron —
    // oeffnet das Einstellungs-Panel des Werkzeugs.
    const ToolMode dm = displayConfigMode();
    const double sizeVal = NoteToolSettings::currentSize(dm);
    const int w = qBound(1, int(sizeVal + 0.5), 60);
    const QColor ink = NoteToolSettings::currentColor(dm);
    const bool dark = NoteChrome::isDark();
    const bool hoverW = index == m_hover;
    p.setPen(QPen(dark ? QColor(255, 255, 255, 30) : QColor(0, 0, 0, 30), 1));
    p.setBrush(hoverW ? (dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 16))
                      : (dark ? QColor(255, 255, 255, 14) : QColor(0, 0, 0, 7)));
    p.drawRoundedRect(t.rect, UiScale::dp(9), UiScale::dp(9));
    const QPointF dc(t.rect.left() + UiScale::dp(17), t.rect.center().y());
    const qreal dr = qMin<qreal>(3.0 + sizeVal * 0.35, 9.0);
    p.setPen(Qt::NoPen);
    p.setBrush(ink.isValid() ? ink : QColor(0x9A, 0x9E, 0xA8));
    p.drawEllipse(dc, dr / 2.0 + 2, dr / 2.0 + 2);
    p.setPen(QPen(dark ? QColor(0, 0, 0, 90) : QColor(255, 255, 255, 200), 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(dc, dr / 2.0 + 2, dr / 2.0 + 2);
    p.setPen(dark ? QColor(0xEC, 0xED, 0xF0) : NoteChrome::textPrimary());
    QFont f = p.font();
    f.setPixelSize(UiScale::dp(12));
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.drawText(t.rect.adjusted(UiScale::dp(30), 0, -UiScale::dp(18), 0),
               Qt::AlignVCenter | Qt::AlignLeft,
               QStringLiteral("%1 pt").arg(w));
    // Chevron.
    p.setPen(QPen(dark ? QColor(0x8E, 0x93, 0x9E) : QColor(0x7C, 0x80, 0x8A),
                  1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const qreal cx = t.rect.right() - UiScale::dp(13);
    const qreal cy = t.rect.center().y();
    p.drawLine(QPointF(cx - 3, cy - 2), QPointF(cx, cy + 2));
    p.drawLine(QPointF(cx, cy + 2), QPointF(cx + 3, cy - 2));
    return;
  }
  if (t.action == NoteToolTile::Tool || t.action == NoteToolTile::Undo ||
      t.action == NoteToolTile::Redo || t.action == NoteToolTile::More) {
    const bool active = t.action == NoteToolTile::Tool && tileActive(t);
    const bool pressed = index == m_pressed;
    p.save();
    if (pressed && m_pressScale < 0.999) {
      p.translate(t.rect.center());
      p.scale(m_pressScale, m_pressScale);
      p.translate(-t.rect.center());
    }
    if (active)
      paintAccentPill(p, t.rect, t.radius);
    else if (hover) {
      p.setPen(Qt::NoPen);
      p.setBrush(hoverFill());
      p.drawRoundedRect(t.rect, t.radius, t.radius);
    }
    QColor glyph = active ? QColor(255, 255, 255) : idleGlyph();
    if ((t.action == NoteToolTile::Undo && !m_canUndo) ||
        (t.action == NoteToolTile::Redo && !m_canRedo))
      glyph.setAlpha(95);
    paintTileContent(p, t, glyph);
    p.restore();
    return;
  }
  NoteToolbarBase::paintTile(p, t, index);
}

void NoteFloatToolbar::mousePressEvent(QMouseEvent *event) {
  wakeChrome();
  const int idx = tileAt(event->position());
  if (idx >= 0 && idx < m_tiles.size()) {
    const NoteToolTile &t = m_tiles[idx];
    if (t.action == NoteToolTile::Width) {
      // Der Groessen-Chip oeffnet das Kontext-Panel des aktiven Werkzeugs.
      openToolSettings(
          mapToGlobal(QPoint(t.rect.center().x(), height())));
      event->accept();
      return;
    }
    if (t.action == NoteToolTile::Tool && tileActive(t)) {
      if (t.mode == ToolMode::Shape) {
        showShapesPopover(
            mapToGlobal(QPoint(t.rect.left(), height())));
        event->accept();
        return;
      }
    }
    // Measure: first tap activates + opens popover; second tap reopens it.
    if (t.action == NoteToolTile::Tool && t.mode == ToolMode::Ruler) {
      if (!tileActive(t))
        noteActivateTool(ToolMode::Ruler);
      showMeasurePopover(
          mapToGlobal(QPoint(t.rect.left(), height())));
      event->accept();
      return;
    }
  }
  NoteToolbarBase::mousePressEvent(event);
}


void NoteFloatToolbar::showShapesPopover(const QPoint &globalAnchor) {
  QWidget *host = parentWidget() ? parentWidget() : window();
  auto *pop = new ShapesCatalogPopover(host);
  connect(pop, &ShapesCatalogPopover::shapeChosen, pop, [](int kind) {
    noteActivateTool(ToolMode::Shape, kind);
  });
  pop->present(globalAnchor, noteMintToolsVisible());
}

void NoteFloatToolbar::showMeasurePopover(const QPoint &globalAnchor) {
  QWidget *host = parentWidget() ? parentWidget() : window();
  auto *pop = new QFrame(host, Qt::Tool | Qt::FramelessWindowHint |
                                   Qt::NoDropShadowWindowHint);
  pop->setAttribute(Qt::WA_ShowWithoutActivating, true);
  pop->setAttribute(Qt::WA_DeleteOnClose);
  NoteChrome::prepareStudioPopup(pop, QStringLiteral("StudioMeasurePopover"));
  auto *lay = new QVBoxLayout(pop);
  lay->setContentsMargins(16, 16, 16, 16);
  lay->setSpacing(10);
  lay->addWidget(new QLabel(QStringLiteral("Werkzeug"), pop));

  const bool mintOn = noteMintToolsVisible();
  auto &mgr = ToolManager::instance();
  const ToolMode activeMode = mgr.activeToolMode();
  const ToolConfig rulerCfg = mgr.configFor(ToolMode::Ruler);
  const ToolConfig dimCfg = mgr.configFor(ToolMode::Dimension);

  auto *modeLay = new QVBoxLayout;
  modeLay->setSpacing(6);

  auto makeModeBtn = [&](const QString &label, bool checked) {
    auto *b = new QPushButton(label, pop);
    b->setCheckable(true);
    b->setChecked(checked);
    b->setMinimumHeight(UiScale::dp(34));
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    modeLay->addWidget(b);
    return b;
  };

  auto *rulerBtn = makeModeBtn(
      QStringLiteral("📏  Lineal"),
      activeMode == ToolMode::Ruler && !rulerCfg.compassMode);
  connect(rulerBtn, &QPushButton::clicked, pop, [pop]() {
    auto &m = ToolManager::instance();
    ToolConfig c = m.configFor(ToolMode::Ruler);
    c.compassMode = false;
    m.configFor(ToolMode::Ruler) = c;
    noteActivateTool(ToolMode::Ruler);
    if (m.activeTool())
      m.activeTool()->setConfig(c);
    pop->close();
  });

  if (mintOn) {
    auto *geoBtn = makeModeBtn(
        QStringLiteral("📐  Geodreieck"),
        activeMode == ToolMode::Ruler && rulerCfg.compassMode);
    connect(geoBtn, &QPushButton::clicked, pop, [pop]() {
      auto &m = ToolManager::instance();
      ToolConfig c = m.configFor(ToolMode::Ruler);
      c.compassMode = true;
      m.configFor(ToolMode::Ruler) = c;
      noteActivateTool(ToolMode::Ruler);
      if (m.activeTool())
        m.activeTool()->setConfig(c);
      pop->close();
    });

    auto *lenBtn = makeModeBtn(
        QStringLiteral("↔  Streckenbemaßung"),
        activeMode == ToolMode::Dimension &&
            dimCfg.dimensionKind == DimensionKind::Length);
    connect(lenBtn, &QPushButton::clicked, pop, [pop]() {
      auto &m = ToolManager::instance();
      ToolConfig c = m.configFor(ToolMode::Dimension);
      c.dimensionKind = DimensionKind::Length;
      m.configFor(ToolMode::Dimension) = c;
      noteActivateTool(ToolMode::Dimension);
      if (m.activeTool())
        m.activeTool()->setConfig(c);
      pop->close();
    });

    auto *angBtn = makeModeBtn(
        QStringLiteral("∠  Winkelmesser"),
        activeMode == ToolMode::Dimension &&
            dimCfg.dimensionKind == DimensionKind::Angle3Point);
    connect(angBtn, &QPushButton::clicked, pop, [pop]() {
      auto &m = ToolManager::instance();
      ToolConfig c = m.configFor(ToolMode::Dimension);
      c.dimensionKind = DimensionKind::Angle3Point;
      m.configFor(ToolMode::Dimension) = c;
      noteActivateTool(ToolMode::Dimension);
      if (m.activeTool())
        m.activeTool()->setConfig(c);
      pop->close();
    });

    auto *areaBtn = makeModeBtn(
        QStringLiteral("⬡  Flächenmesser"),
        activeMode == ToolMode::Dimension &&
            dimCfg.dimensionKind == DimensionKind::Area);
    connect(areaBtn, &QPushButton::clicked, pop, [pop]() {
      auto &m = ToolManager::instance();
      ToolConfig c = m.configFor(ToolMode::Dimension);
      c.dimensionKind = DimensionKind::Area;
      m.configFor(ToolMode::Dimension) = c;
      noteActivateTool(ToolMode::Dimension);
      if (m.activeTool())
        m.activeTool()->setConfig(c);
      pop->close();
    });
  }

  lay->addLayout(modeLay);

  auto *hideRulerBtn =
      makeModeBtn(QStringLiteral("✕  Lineal ausblenden"), false);
  connect(hideRulerBtn, &QPushButton::clicked, pop, [pop]() {
    // The ruler is a persistent drawing aid — hiding is an explicit action,
    // then fall back to the pen so no hidden tool stays "active".
    for (QWidget *tl : QApplication::topLevelWidgets()) {
      const auto views = tl->findChildren<QGraphicsView *>();
      for (QGraphicsView *view : views) {
        if (RulerItem *r = findActiveRuler(view->scene())) {
          r->setVisible(false);
          view->viewport()->update();
        }
      }
    }
    noteActivateTool(ToolMode::Pen);
    pop->close();
  });
  lay->addWidget(hideRulerBtn);

  auto *scaleLbl =
      new QLabel(QStringLiteral("Maßstab (Einheiten pro Kästchen)"), pop);
  lay->addWidget(scaleLbl);
  const ToolConfig cfg = ToolManager::instance().config();
  auto *scaleRow = new QHBoxLayout;
  auto *scaleSlider = new QSlider(Qt::Horizontal, pop);
  scaleSlider->setRange(1, 100); // 0.1 … 10.0 units
  scaleSlider->setValue(qBound(1, int(qRound(cfg.measureUnitsPerCell * 10.0)), 100));
  scaleSlider->setFocusPolicy(Qt::NoFocus);
  auto *scaleVal = new QLabel(
      QString::number(cfg.measureUnitsPerCell, 'g', 3), pop);
  scaleVal->setObjectName(QStringLiteral("StudioValue"));
  scaleVal->setFixedWidth(48);
  scaleVal->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  scaleRow->addWidget(scaleSlider, 1);
  scaleRow->addWidget(scaleVal);
  lay->addLayout(scaleRow);
  connect(scaleSlider, &QSlider::valueChanged, pop, [scaleVal](int v) {
    const double units = v / 10.0;
    ToolUIBridge::instance().setMeasureUnitsPerCell(units);
    scaleVal->setText(QString::number(units, 'g', 3));
  });
  auto *presets = new QHBoxLayout;
  presets->setSpacing(6);
  for (double u : {0.5, 1.0, 2.0, 5.0}) {
    auto *b = new QPushButton(QString::number(u), pop);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    connect(b, &QPushButton::clicked, pop, [scaleSlider, u]() {
      scaleSlider->setValue(qBound(1, int(qRound(u * 10.0)), 100));
    });
    presets->addWidget(b);
  }
  lay->addLayout(presets);
  pop->setFixedWidth(UiScale::dp(300));
  pop->adjustSize();
  NoteChrome::clampPopupToHost(pop, globalAnchor + QPoint(0, 6), host);
  pop->show();
}

// ─── Radiant bloom ──────────────────────────────────────────────────────────

namespace {
// Tool wheel (Concepts-style): a light, full disc. Upper half = tools,
// lower half = colors / width / Pen Studio, center = ink puck.
constexpr int kRadiantSize = 252;
constexpr int kRadiantInset = 126; // center offset from the bottom-right corner
constexpr qreal kWheelR = 110;     // disc edge
constexpr qreal kDiscR = 33;       // ink puck
constexpr qreal kInnerR0 = 44;     // hit band for tools and controls
constexpr qreal kInnerR1 = 110;
constexpr qreal kToolA0 = 14, kToolA1 = 166;   // upper half (tools)
constexpr qreal kCtrlA0 = 194, kCtrlA1 = 346;  // lower half (controls)
constexpr qreal kIconR = 80;                   // radius of icon centers

// Settings rings: capsule arcs that bloom around the upper-left of the wheel.
// Bis zu 3 kontextabhaengige Ringe (eine Einstellungsgruppe pro Ring).
constexpr int kRadiantSizeOpen = 376;
constexpr qreal kSetA0 = 52, kSetA1 = 196;
constexpr qreal kRingBandR0 = 118;   // innerster Ring beginnt hier
constexpr qreal kRingThick = 32;
constexpr qreal kRingGap = 6;
constexpr int kMaxRings = 3;
qreal ringR0(int ring) { // ring = 1..kMaxRings
  return kRingBandR0 + (ring - 1) * (kRingThick + kRingGap);
}
qreal ringR1(int ring) { return ringR0(ring) + kRingThick; }

// Wheel material per mode: satin off-white (light) / brushed graphite (dark).
struct WheelPal {
  QColor body0, body1, body2, trayA, trayB, trayEdge, outline, bevel0, bevel1,
      grooveDark, grooveLight, tickMajor, tickMinor, ink, muted, hover, collar;
};
const WheelPal &wheelPal() {
  static const WheelPal light{
      QColor(0xFA, 0xFA, 0xFB), QColor(0xEE, 0xEF, 0xF1), QColor(0xE0, 0xE2, 0xE6),
      QColor(0, 0, 0, 16),      QColor(0, 0, 0, 8),       QColor(0, 0, 0, 22),
      QColor(0, 0, 0, 55),      QColor(255, 255, 255, 255), QColor(255, 255, 255, 40),
      QColor(0, 0, 0, 26),      QColor(255, 255, 255, 200), QColor(0, 0, 0, 70),
      QColor(0, 0, 0, 34),      QColor(0x26, 0x28, 0x2E), QColor(0x7C, 0x80, 0x8A),
      QColor(0, 0, 0, 14),      QColor(255, 255, 255)};
  static const WheelPal dark{
      QColor(0x38, 0x39, 0x3E), QColor(0x2C, 0x2D, 0x31), QColor(0x22, 0x23, 0x26),
      QColor(0, 0, 0, 50),      QColor(0, 0, 0, 34),      QColor(255, 255, 255, 14),
      QColor(0, 0, 0, 140),     QColor(255, 255, 255, 64), QColor(255, 255, 255, 6),
      QColor(0, 0, 0, 90),      QColor(255, 255, 255, 22), QColor(255, 255, 255, 110),
      QColor(255, 255, 255, 46), QColor(0xEC, 0xED, 0xF0), QColor(0x8E, 0x93, 0x9E),
      QColor(255, 255, 255, 18), QColor(0x4A, 0x4C, 0x52)};
  return NoteChrome::isDark() ? dark : light;
}
} // namespace

NoteRadiantToolbar::NoteRadiantToolbar(QWidget *parent) : NoteToolbarBase(parent) {
  setAttribute(Qt::WA_TranslucentBackground, true);
  setFixedSize(UiScale::dp(kRadiantSize), UiScale::dp(kRadiantSize));
  m_ringAnim = new QVariantAnimation(this);
  connect(m_ringAnim, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_ringProgress = v.toReal();
            update();
          });
  connect(m_ringAnim, &QVariantAnimation::finished, this, [this]() {
    if (!m_settingsOpen)
      applyExpandedSize(false);
  });
  rebuildTiles();
}

qreal NoteRadiantToolbar::ringProgress(int ring) const {
  // Aussen liegende Ringe hinterherzoegern — die Bluete wirkt wie eine Welle.
  const qreal lag = qMin(0.44, (ring - 1) * 0.2);
  return (m_ringProgress - lag) / (1.0 - lag);
}

ToolMode NoteRadiantToolbar::ringTargetMode() const {
  return displayConfigMode();
}

void NoteRadiantToolbar::applyExpandedSize(bool big) {
  const int sz = UiScale::dp(big ? kRadiantSizeOpen : kRadiantSize);
  if (width() == sz)
    return;
  // Keep the bottom-right corner (and with it the wheel center) anchored.
  const QPoint br = geometry().bottomRight();
  setFixedSize(sz, sz);
  move(br.x() + 1 - sz, br.y() + 1 - sz);
  if (big)
    raise();
}

void NoteRadiantToolbar::setSettingsOpen(bool on) {
  if (on == m_settingsOpen)
    return;
  m_settingsOpen = on;
  if (on)
    applyExpandedSize(true);
  rebuildTiles();
  m_ringAnim->stop();
  const int ms = BlopMotion::duration(on ? BlopMotion::kEmphasis + 60
                                         : BlopMotion::kStandard);
  if (ms <= 0) {
    m_ringProgress = on ? 1.0 : 0.0;
    if (!on)
      applyExpandedSize(false);
    update();
    return;
  }
  m_ringAnim->setStartValue(m_ringProgress);
  m_ringAnim->setEndValue(on ? 1.0 : 0.0);
  m_ringAnim->setDuration(ms);
  m_ringAnim->setEasingCurve(on ? QEasingCurve(BlopMotion::kEaseOvershoot)
                                : QEasingCurve(QEasingCurve::InCubic));
  m_ringAnim->start();
}

void NoteRadiantToolbar::activate(int index) {
  if (index < 0 || index >= m_tiles.size())
    return;
  const NoteToolTile t = m_tiles[index];
  if (t.ring > 0) {
    // shapeKind = Gruppen-Index, value = Options-Index im Kontext-Modell.
    const ToolMode mode = ringTargetMode();
    const NoteToolSettings::Model m = NoteToolSettings::quickModelFor(mode);
    if (t.shapeKind >= 0 && t.shapeKind < m.groups.size())
      NoteToolSettings::apply(mode, m.groups[t.shapeKind], t.value);
    update();
    return;
  }
  const bool hasModel = !NoteToolSettings::quickModelFor(t.mode).empty;
  const bool activeQuickEmpty = t.action == NoteToolTile::Tool &&
                                tileActive(t) &&
                                NoteToolSettings::quickModelFor(
                                    ToolManager::instance().activeToolMode())
                                    .empty;
  // Width chip, die Mitte oder ein erneuter Tipp aufs aktive Werkzeug
  // oeffnet die Einstellungsringe — aber nur, wenn das Werkzeug welche hat.
  // Ohne Schnell-Modell geht es ins "Seite & Notiz"-Overlay.
  if (t.action == NoteToolTile::Width || t.action == NoteToolTile::Center) {
    if (NoteToolSettings::quickModelFor(
            ToolManager::instance().activeToolMode()).empty) {
      emit toolSettingsOverlayRequested();
      return;
    }
    setSettingsOpen(!m_settingsOpen);
    return;
  }
  if (t.action == NoteToolTile::Tool && tileActive(t) && activeQuickEmpty) {
    // Werkzeuge ohne Ringe, aber mit Modell (Auswahl, Bild, ...):
    // zweiter Tipp oeffnet das Kontext-Panel statt der Ringe.
    if (!NoteToolSettings::modelFor(t.mode).empty &&
        t.mode != ToolMode::Shape && t.mode != ToolMode::Ruler) {
      const QPointF c = t.rect.center();
      emit settingsPopupRequested(mapToGlobal(c.toPoint()));
    }
    return;
  }
  if (t.action == NoteToolTile::Tool && hasModel && tileActive(t)) {
    setSettingsOpen(!m_settingsOpen);
    return;
  }
  NoteToolbarBase::activate(index);
}

void NoteRadiantToolbar::rebuildTiles() {
  m_tiles.clear();
  const qreal s = UiScale::dp(1);
  m_center = QPointF(width() - kRadiantInset * s, height() - kRadiantInset * s);

  {
    NoteToolTile t;
    t.action = NoteToolTile::Center;
    t.icon = QStringLiteral("pen");
    t.path.addEllipse(m_center, (kDiscR + 4) * s, (kDiscR + 4) * s);
    t.iconCenter = m_center;
    t.iconSize = UiScale::dp(20);
    m_tiles.append(t);
  }

  struct Spec {
    const char *icon;
    ToolMode mode;
    int shape;
    NoteToolTile::Action action;
    QColor tint;
  };
  // Upper half, left -> right (angles run high -> low). 7 Staende: der
  // Radierer gehoert als Kern-Werkzeug ins Rad.
  const Spec tools[] = {
      {"hand", ToolMode::Hand, -1, NoteToolTile::Tool, QColor()},
      {"lasso", ToolMode::Lasso, -1, NoteToolTile::Tool, QColor()},
      {"eraser", ToolMode::Eraser, -1, NoteToolTile::Tool, QColor()},
      {"highlighter", ToolMode::Highlighter, -1, NoteToolTile::Tool, kHighlighter},
      {"pen", ToolMode::Pen, -1, NoteToolTile::Tool, QColor()},
      {"text", ToolMode::Text, -1, NoteToolTile::Tool, QColor()},
      {"stickynote", ToolMode::StickyNote, -1, NoteToolTile::Tool, QColor()},
  };
  // Lower half, left -> right (angles run low -> high).
  const Spec ctrls[] = {
      {"dots_h", ToolMode::Pen, -1, NoteToolTile::More, QColor()},
      {"", ToolMode::Pen, -1, NoteToolTile::Swatch, QColor(0x00, 0x00, 0x00)},
      {"", ToolMode::Pen, -1, NoteToolTile::Swatch, QColor(0x25, 0x63, 0xEB)},
      {"", ToolMode::Pen, -1, NoteToolTile::Swatch, QColor(0xEF, 0x44, 0x44)},
      {"", ToolMode::Pen, -1, NoteToolTile::Swatch, QColor(0x10, 0xB9, 0x81)},
      {"", ToolMode::Pen, -1, NoteToolTile::Width, QColor()},
  };

  auto ring = [&](const Spec *specs, int n, qreal start, qreal end, bool rev) {
    const qreal step = (end - start) / n;
    for (int i = 0; i < n; ++i) {
      const int k = rev ? n - 1 - i : i;
      const qreal a0 = start + k * step;
      const qreal a1 = a0 + step;
      NoteToolTile t;
      t.icon = QLatin1String(specs[i].icon);
      t.mode = specs[i].mode;
      t.shapeKind = specs[i].shape;
      t.action = specs[i].action;
      t.tint = specs[i].tint;
      t.path = ringSegment(m_center, kInnerR0 * s, kInnerR1 * s, a0, a1);
      t.iconCenter = polar(m_center, kIconR * s, (a0 + a1) / 2.0);
      t.iconSize = UiScale::dp(20);
      m_tiles.append(t);
    }
  };
  ring(tools, 7, kToolA0, kToolA1, true);
  ring(ctrls, 6, kCtrlA0, kCtrlA1, false);

  // Swatches unten folgen der Palette des aktiven Werkzeugs (Marker-Farben
  // beim Marker, Notiz-Farben beim Sticky usw.), sonst der Stift-Palette.
  {
    const NoteToolSettings::Model dm =
        NoteToolSettings::quickModelFor(ringTargetMode());
    QVector<QColor> pal;
    for (const NoteToolSettings::Group &g : dm.groups) {
      if (g.key == QLatin1String("color")) {
        for (const NoteToolSettings::Opt &o : g.opts)
          pal.append(o.swatch);
        break;
      }
    }
    const QColor fallback[4] = {QColor(0x1B, 0x1D, 0x23), QColor(0x25, 0x63, 0xEB),
                                QColor(0xEF, 0x44, 0x44), QColor(0x10, 0xB9, 0x81)};
    int si = 0;
    for (NoteToolTile &t : m_tiles) {
      if (t.action != NoteToolTile::Swatch || t.ring != 0)
        continue;
      t.tint = si < pal.size() ? pal[si] : fallback[si % 4];
      ++si;
    }
  }

  QPainterPath area;
  const qreal rm = (kWheelR + 16) * s;
  area.addEllipse(m_center, rm, rm);

  // Kontext-Ringe: eine Gruppe des aktiven Werkzeugs pro Ring. Tiles bleiben
  // waehrend der Schluss-Animation bestehen, damit sie mitfaden.
  if (m_settingsOpen || m_ringProgress > 0.01) {
    const NoteToolSettings::Model m =
        NoteToolSettings::quickModelFor(ringTargetMode());
    const int nRings = qMin(kMaxRings, m.groups.size());
    for (int gi = 0; gi < nRings; ++gi) {
      const NoteToolSettings::Group &grp = m.groups[gi];
      const int n = grp.opts.size();
      if (n <= 0)
        continue;
      const qreal r0 = ringR0(gi + 1), r1 = ringR1(gi + 1);
      // Wenige Optionen (z. B. Pixel/Objekt) zentriert komprimieren.
      const qreal fullSpan = kSetA1 - kSetA0;
      const qreal span = qMin(fullSpan, n * 26.0 + 10.0);
      const qreal mid = (kSetA0 + kSetA1) / 2.0;
      const qreal start = mid - span / 2.0;
      const qreal step = span / n;
      for (int i = 0; i < n; ++i) {
        const qreal a0 = start + i * step;
        NoteToolTile t;
        t.ring = gi + 1;
        t.shapeKind = gi;   // Gruppen-Index
        t.value = i;        // Options-Index
        t.action = grp.kind == NoteToolSettings::Kind::Color
                       ? NoteToolTile::Swatch
                       : NoteToolTile::Width;
        t.mode = ringTargetMode();
        t.tint = grp.opts[i].swatch;
        t.path = ringSegment(m_center, r0 * s, r1 * s, a0, a0 + step);
        t.iconCenter = polar(m_center, (r0 + r1) / 2.0 * s, a0 + step / 2.0);
        t.iconSize = UiScale::dp(16);
        m_tiles.append(t);
      }
    }
    if (nRings > 0) {
      QPainterPath fan;
      const qreal ro = (ringR1(nRings) + 14) * s;
      fan.moveTo(m_center);
      fan.arcTo(QRectF(m_center.x() - ro, m_center.y() - ro, 2 * ro, 2 * ro),
                kSetA0 - 8, kSetA1 - kSetA0 + 16);
      fan.closeSubpath();
      area = area.united(fan);
    }
  }
  setMask(QRegion(area.toFillPolygon().toPolygon()));
}

void NoteRadiantToolbar::paintSkin(QPainter &p) {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  const qreal s = UiScale::dp(1);
  const qreal R = kWheelR * s;
  const QPointF c = m_center;
  const WheelPal &P = wheelPal();

  // Settings rings (behind the wheel so its shadow overlaps them).
  if (m_ringProgress > 0.001) {
    auto ringBody = [&](int ring, qreal r0, qreal r1) {
      const qreal k = ringProgress(ring);
      if (k <= 0.0)
        return;
      p.save();
      const qreal sc = 0.84 + 0.16 * k;
      p.translate(c);
      p.scale(sc, sc);
      p.translate(-c);
      p.setOpacity(qBound(0.0, k, 1.0));
      const QPainterPath body = roundedRingSegment(
          c, r0 * s, r1 * s, kSetA0, kSetA1, (r1 - r0) * s / 2.0 - 0.5);
      p.setPen(Qt::NoPen);
      for (int i = 6; i >= 1; --i) {
        p.save();
        p.translate(0, (1 + i * 0.6) * s);
        p.setPen(QPen(QColor(0, 0, 0, 7), i * 1.6 * s, Qt::SolidLine,
                      Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(QColor(0, 0, 0, 7));
        p.drawPath(body);
        p.restore();
      }
      const QRectF br = body.boundingRect();
      QLinearGradient g(br.topLeft(), br.bottomLeft());
      g.setColorAt(0.0, P.body0);
      g.setColorAt(1.0, P.body2);
      p.setBrush(g);
      p.drawPath(body);
      p.setPen(QPen(P.outline, 1));
      p.setBrush(Qt::NoBrush);
      p.drawPath(body);
      p.restore();
    };
    // Vorhandene Ringe von aussen nach innen zeichnen (Ueberlappung).
    int maxRing = 0;
    for (const NoteToolTile &t : m_tiles)
      maxRing = qMax(maxRing, t.ring);
    for (int r = maxRing; r >= 1; --r)
      ringBody(r, ringR0(r), ringR1(r));
  }

  // Big soft ambient shadow, then a tight contact shadow.
  p.setPen(Qt::NoPen);
  for (int i = 12; i >= 1; --i) {
    p.setBrush(QColor(0, 0, 0, 5));
    p.drawEllipse(c + QPointF(0, (2 + i * 0.5) * s), R + i * s, R + i * s);
  }
  p.setBrush(QColor(0, 0, 0, 60));
  p.drawEllipse(c + QPointF(0, 1.5 * s), R + 0.5 * s, R + 0.5 * s);

  // Satin body: cool off-white, lit from the top.
  QLinearGradient body(c - QPointF(0, R), c + QPointF(0, R));
  body.setColorAt(0.0, P.body0);
  body.setColorAt(0.55, P.body1);
  body.setColorAt(1.0, P.body2);
  p.setBrush(body);
  p.drawEllipse(c, R, R);

  // Lower half sits a step deeper: a recessed control tray.
  QPainterPath tray = ringSegment(c, (kInnerR0 + 2) * s, (kWheelR - 9) * s,
                                  kCtrlA0 + 2, kCtrlA1 - 2);
  QLinearGradient tg(c, c + QPointF(0, R));
  tg.setColorAt(0.0, P.trayA);
  tg.setColorAt(1.0, P.trayB);
  p.setBrush(tg);
  p.drawPath(tray);
  p.setPen(QPen(P.trayEdge, 1));
  p.setBrush(Qt::NoBrush);
  p.drawPath(tray);

  // Machined edge: dark outline + bright inner bevel.
  p.setPen(QPen(P.outline, 1));
  p.drawEllipse(c, R, R);
  QLinearGradient bevel(c - QPointF(0, R), c + QPointF(0, R));
  bevel.setColorAt(0.0, P.bevel0);
  bevel.setColorAt(1.0, P.bevel1);
  p.setPen(QPen(QBrush(bevel), 1.4 * s));
  p.drawEllipse(c, R - 1.6 * s, R - 1.6 * s);

  // Groove around the puck.
  p.setPen(QPen(P.grooveDark, 1.2 * s));
  p.drawEllipse(c, (kInnerR0 - 2) * s, (kInnerR0 - 2) * s);
  p.setPen(QPen(P.grooveLight, 1));
  p.drawEllipse(c, (kInnerR0 - 0.6) * s, (kInnerR0 - 0.6) * s);

  // Outer scale ticks along the tool arc (precision-instrument feel).
  for (int i = 0; i <= 38; ++i) {
    const qreal a = kToolA0 + (kToolA1 - kToolA0) * i / 38.0;
    const bool major = i % 19 == 0;
    p.setPen(QPen(major ? P.tickMajor : P.tickMinor, 1));
    p.drawLine(polar(c, (kWheelR - 4.5) * s, a),
               polar(c, (kWheelR - (major ? 10 : 7.5)) * s, a));
  }
}

void NoteRadiantToolbar::paintTile(QPainter &p, const NoteToolTile &t, int index) {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  const qreal s = UiScale::dp(1);
  const bool active = tileActive(t);
  const bool hover = index == m_hover;
  const bool pressed = index == m_pressed;
  p.save();
  if (pressed && m_pressScale < 0.999) {
    p.translate(t.iconCenter);
    p.scale(m_pressScale, m_pressScale);
    p.translate(-t.iconCenter);
  }
  p.setPen(Qt::NoPen);
  const QPointF c = t.iconCenter;
  const WheelPal &P = wheelPal();

  if (t.ring) {
    const qreal k = ringProgress(t.ring);
    if (k <= 0.0) {
      p.restore();
      return;
    }
    const qreal sc = 0.84 + 0.16 * k;
    p.translate(m_center);
    p.scale(sc, sc);
    p.translate(-m_center);
    p.setOpacity(qBound(0.0, k, 1.0));
    // Kontext-Modell: Gruppe/Option des Tiles.
    const ToolMode mode = ringTargetMode();
    const NoteToolSettings::Model model = NoteToolSettings::quickModelFor(mode);
    if (t.shapeKind < 0 || t.shapeKind >= model.groups.size()) {
      p.restore();
      return;
    }
    const NoteToolSettings::Group &grp = model.groups[t.shapeKind];
    if (t.value < 0 || t.value >= grp.opts.size()) {
      p.restore();
      return;
    }
    const NoteToolSettings::Opt &opt = grp.opts[t.value];
    const ToolConfig cfg = ToolManager::instance().configFor(mode);
    const bool sel =
        NoteToolSettings::selectedIndex(grp, cfg) == t.value;
    if (hover && !sel) {
      p.setBrush(P.hover);
      p.drawEllipse(c, 13.5 * s, 13.5 * s);
    }
    if (sel) {
      QLinearGradient g(c - QPointF(0, 13 * s), c + QPointF(0, 13 * s));
      g.setColorAt(0.0, kAccent().lighter(110));
      g.setColorAt(1.0, kAccent().darker(110));
      p.setBrush(g);
      p.drawEllipse(c, 13 * s, 13 * s);
    }
    if (grp.kind == NoteToolSettings::Kind::Color) {
      const qreal r = 8.5 * s;
      if (sel) {
        p.setPen(QPen(QColor(255, 255, 255), 1.6 * s));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, r + 3.0 * s, r + 3.0 * s);
        p.setPen(Qt::NoPen);
      }
      p.setBrush(opt.swatch);
      p.drawEllipse(c, r, r);
      p.setPen(QPen(NoteChrome::isDark()
                        ? QColor(255, 255, 255, opt.swatch.lightness() < 40 ? 70 : 30)
                        : QColor(0, 0, 0, opt.swatch.lightness() > 230 ? 70 : 40),
                    1));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(c, r, r);
    } else if (grp.kind == NoteToolSettings::Kind::Size) {
      QColor ink = NoteToolSettings::currentColor(mode);
      if (!ink.isValid())
        ink = P.ink;
      // Keep the width dots readable against the ring material.
      if (NoteChrome::isDark() ? ink.lightness() < 60 : ink.lightness() > 215)
        ink = QColor(0x9A, 0x9E, 0xA8);
      const qreal dr = qMin<qreal>(1.2 + opt.num * 0.32, 8.5) * s;
      p.setBrush(sel ? QColor(255, 255, 255) : ink);
      p.drawEllipse(c, dr, dr);
    } else {
      // Auswahl-Chips (Pixel/Objekt, Rund/Keil, Freihand/Rechteck): kleine
      // horizontale Beschriftung im Ring.
      QFont f = font();
      f.setPixelSize(int(10 * s));
      f.setWeight(sel ? QFont::DemiBold : QFont::Medium);
      p.setFont(f);
      p.setPen(sel ? QColor(255, 255, 255) : P.ink);
      p.drawText(QRectF(c.x() - 34 * s, c.y() - 8 * s, 68 * s, 16 * s),
                 Qt::AlignCenter, opt.label);
    }
    p.restore();
    return;
  }

  if (t.action == NoteToolTile::Center) {
    // Ink puck: current color, white collar, soft drop.
    const qreal r = kDiscR * s;
    const QColor ink = currentPenColor();
    p.setBrush(QColor(0, 0, 0, 40));
    p.drawEllipse(m_center + QPointF(0, 2.5 * s), r + 1 * s, r + 1 * s);
    p.setBrush(P.collar);
    p.drawEllipse(m_center, r, r);
    const qreal ir = r - 4 * s;
    QLinearGradient puck(m_center - QPointF(0, ir), m_center + QPointF(0, ir));
    puck.setColorAt(0.0, ink.lighter(hover ? 125 : 112));
    puck.setColorAt(1.0, ink.darker(112));
    p.setBrush(puck);
    p.drawEllipse(m_center, ir, ir);
    p.setPen(QPen(QColor(0, 0, 0, 30), 1));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(m_center, r, r);
    QString icon = QStringLiteral("pen");
    switch (ToolManager::instance().activeToolMode()) {
    case ToolMode::Hand: icon = QStringLiteral("hand"); break;
    case ToolMode::Pencil: icon = QStringLiteral("pencil"); break;
    case ToolMode::Highlighter: icon = QStringLiteral("highlighter"); break;
    case ToolMode::Eraser: icon = QStringLiteral("eraser"); break;
    case ToolMode::Lasso: icon = QStringLiteral("lasso"); break;
    case ToolMode::Text: icon = QStringLiteral("text"); break;
    case ToolMode::Image: icon = QStringLiteral("image"); break;
    case ToolMode::Formula: icon = QStringLiteral("pi"); break;
    case ToolMode::Ruler: icon = QStringLiteral("ruler"); break;
    case ToolMode::Molecule: icon = QStringLiteral("molecule"); break;
    case ToolMode::Shape: icon = QStringLiteral("line"); break;
    case ToolMode::StickyNote: icon = QStringLiteral("stickynote"); break;
    default: break;
    }
    paintGlyphAt(p, icon, m_center, UiScale::dp(18),
                 ink.lightness() > 150 ? P.ink : QColor(255, 255, 255));
    p.restore();
    return;
  }

  if (t.action == NoteToolTile::Tool) {
    const qreal ang = QLineF(m_center, c).angle();
    if (active) {
      // Selected tool: accent pill + marker on the rim scale.
      QColor halo = kAccent();
      halo.setAlpha(50);
      p.setBrush(halo);
      p.drawEllipse(c, 19.5 * s, 19.5 * s);
      QLinearGradient g(c - QPointF(0, 17 * s), c + QPointF(0, 17 * s));
      g.setColorAt(0.0, kAccent().lighter(110));
      g.setColorAt(1.0, kAccent().darker(110));
      p.setBrush(g);
      p.drawEllipse(c, 16.5 * s, 16.5 * s);
      p.setBrush(kAccent());
      p.drawEllipse(polar(m_center, (kWheelR - 7) * s, ang), 2.6 * s, 2.6 * s);
    } else if (hover) {
      p.setBrush(P.hover);
      p.drawEllipse(c, 16.5 * s, 16.5 * s);
    }
    QColor glyph = active ? QColor(255, 255, 255) : P.ink;
    if (t.tint.isValid() && !active)
      glyph = t.tint.darker(115);
    paintGlyphAt(p, t.icon, c - QPointF(0, 0.5 * s), UiScale::dp(19), glyph);
    p.restore();
    return;
  }

  if (hover) {
    p.setBrush(P.hover);
    p.drawEllipse(c, 15 * s, 15 * s);
  }
  if (t.action == NoteToolTile::Swatch) {
    const bool sel = currentPenColor().rgb() == t.tint.rgb();
    const qreal r = 8.5 * s;
    if (sel) {
      p.setPen(QPen(P.ink, 1.6 * s));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(c, r + 3.6 * s, r + 3.6 * s);
      p.setPen(Qt::NoPen);
    }
    p.setBrush(t.tint);
    p.drawEllipse(c, r, r);
    p.setPen(QPen(NoteChrome::isDark()
                      ? QColor(255, 255, 255, t.tint.lightness() < 40 ? 70 : 30)
                      : QColor(0, 0, 0, 40),
                  1));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, r, r);
  } else if (t.action == NoteToolTile::Width) {
    const int w =
        qBound(1, int(NoteToolSettings::currentSize(displayConfigMode()) + 0.5), 60);
    if (m_settingsOpen) {
      QColor halo = kAccent();
      halo.setAlpha(40);
      p.setBrush(halo);
      p.drawEllipse(c, 16 * s, 16 * s);
    }
    QFont f = font();
    f.setPixelSize(int(14 * s));
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.setPen(m_settingsOpen ? kAccent() : P.ink);
    p.drawText(QRectF(c.x() - 14 * s, c.y() - 11 * s, 28 * s, 15 * s),
               Qt::AlignCenter, QString::number(w));
    f.setPixelSize(int(7.5 * s));
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(P.muted);
    p.drawText(QRectF(c.x() - 14 * s, c.y() + 3 * s, 28 * s, 9 * s),
               Qt::AlignCenter, QStringLiteral("PT"));
  } else {
    paintGlyphAt(p, t.icon, c, t.iconSize, P.ink);
  }
  p.restore();
}

// ─── Science rail ───────────────────────────────────────────────────────────

namespace {
constexpr int kRailW = 100;
constexpr int kRailPad = 10;
constexpr int kRailTile = 40;
constexpr int kRailWheel = 72;
constexpr int kRailRows = 8;
} // namespace

NoteScienceToolbar::NoteScienceToolbar(QWidget *parent) : NoteToolbarBase(parent) {
  const int h = UiScale::dp(kRailPad) * 2 + UiScale::dp(kRailTile) * kRailRows +
                UiScale::dp(10) + UiScale::dp(kRailWheel) + UiScale::dp(4);
  setFixedSize(UiScale::dp(kRailW), h);
  rebuildTiles();
}

QColor NoteScienceToolbar::activeFill() const {
  return NoteChrome::isDark() ? QColor(255, 255, 255) : NoteChrome::textPrimary();
}
QColor NoteScienceToolbar::activeGlyph() const {
  return NoteChrome::isDark() ? kBg : QColor(255, 255, 255);
}

void NoteScienceToolbar::rebuildTiles() {
  m_tiles.clear();
  struct Spec {
    const char *icon;
    ToolMode mode;
    int shape;
    NoteToolTile::Action action;
    QColor tint;
  };
  const Spec grid[kRailRows][2] = {
      {{"pen", ToolMode::Pen, -1, NoteToolTile::Tool, QColor()},
       {"", ToolMode::Pen, -1, NoteToolTile::Color, QColor()}},
      {{"highlighter", ToolMode::Highlighter, -1, NoteToolTile::Tool, kHighlighter},
       {"settings", ToolMode::Pen, -1, NoteToolTile::Options, QColor()}},
      {{"pencil", ToolMode::Pencil, -1, NoteToolTile::Tool, QColor()},
       {"eraser", ToolMode::Eraser, -1, NoteToolTile::Tool, QColor()}},
      {{"lasso", ToolMode::Lasso, -1, NoteToolTile::Tool, QColor()},
       {"text", ToolMode::Text, -1, NoteToolTile::Tool, QColor()}},
      {{"stickynote", ToolMode::StickyNote, -1, NoteToolTile::Tool, QColor()},
       {"ruler", ToolMode::Ruler, -1, NoteToolTile::Tool, QColor()}},
      {{"hand", ToolMode::Hand, -1, NoteToolTile::Tool, QColor()},
       {"image", ToolMode::Image, -1, NoteToolTile::Tool, QColor()}},
      {{"line", ToolMode::Shape, static_cast<int>(ShapeToolKind::Line),
        NoteToolTile::Tool, QColor()},
       {"circle", ToolMode::Shape, static_cast<int>(ShapeToolKind::Circle),
        NoteToolTile::Tool, QColor()}},
      {{"undo", ToolMode::Pen, -1, NoteToolTile::Undo, QColor()},
       {"dots_h", ToolMode::Pen, -1, NoteToolTile::More, QColor()}},
  };
  const qreal tile = UiScale::dp(kRailTile);
  const qreal x0 = UiScale::dp(kRailPad);
  const qreal y0 = UiScale::dp(kRailPad);
  for (int r = 0; r < kRailRows; ++r) {
    for (int c = 0; c < 2; ++c) {
      const Spec &sp = grid[r][c];
      NoteToolTile t;
      t.icon = QLatin1String(sp.icon);
      t.mode = sp.mode;
      t.shapeKind = sp.shape;
      t.action = sp.action;
      t.tint = sp.tint;
      t.rect = QRectF(x0 + c * tile, y0 + r * tile, tile, tile).adjusted(1, 1, -1, -1);
      t.iconSize = UiScale::dp(21);
      t.radius = UiScale::dp(9);
      m_tiles.append(t);
    }
  }
  NoteToolTile wheel;
  wheel.action = NoteToolTile::Wheel;
  const qreal wr = UiScale::dp(kRailWheel);
  wheel.rect = QRectF((width() - wr) / 2.0, y0 + kRailRows * tile + UiScale::dp(10),
                      wr, wr);
  wheel.iconCenter = wheel.rect.center();
  wheel.iconSize = wr;
  m_tiles.append(wheel);
}

void NoteScienceToolbar::paintSkin(QPainter &p) {
  p.setRenderHint(QPainter::Antialiasing, true);
  paintSatinPlate(p, QRectF(rect()).adjusted(1.5, 1.5, -1.5, -4.5),
                  UiScale::dp(16));
}

void NoteScienceToolbar::paintTile(QPainter &p, const NoteToolTile &t, int index) {
  if (t.action == NoteToolTile::Wheel) {
    p.save();
    if (index == m_pressed && m_pressScale < 0.999) {
      p.translate(t.rect.center());
      p.scale(m_pressScale, m_pressScale);
      p.translate(-t.rect.center());
    }
    drawWheel(p, t.rect);
    p.restore();
    return;
  }
  NoteToolbarBase::paintTile(p, t, index);
}

// ─── Pen width chip ─────────────────────────────────────────────────────────

NotePenWidthChip::NotePenWidthChip(QWidget *parent) : QWidget(parent) {
  setFixedSize(UiScale::dp(150), UiScale::dp(36));
  auto *lay = new QHBoxLayout(this);
  lay->setContentsMargins(UiScale::dp(34), 0, UiScale::dp(12), 0);
  lay->setSpacing(0);
  m_slider = new QSlider(Qt::Horizontal, this);
  m_slider->setRange(1, 24);
  m_slider->setCursor(Qt::PointingHandCursor);
  m_slider->setStyleSheet(QStringLiteral(
      "QSlider::groove:horizontal { height: 3px; background: #D5D9E2; border-radius: 1px; }"
      "QSlider::sub-page:horizontal { background: %1; border-radius: 1px; }"
      "QSlider::handle:horizontal { width: 12px; height: 12px; margin: -5px 0;"
      "  background: %1; border-radius: 6px; }")
                              .arg(kAccent().name(QColor::HexRgb)));
  lay->addWidget(m_slider, 1);
  connect(m_slider, &QSlider::valueChanged, this, [this](int v) {
    if (!m_syncing)
      noteApplyPenWidth(v);
    update();
  });
  connect(&ToolManager::instance(), &ToolManager::toolChanged, this,
          [this](AbstractTool *) { syncFromToolManager(); });
  connect(&ToolManager::instance(), &ToolManager::configChanged, this,
          [this](const ToolConfig &) { syncFromToolManager(); });
  syncFromToolManager();
}

void NotePenWidthChip::syncFromToolManager() {
  auto &mgr = ToolManager::instance();
  ToolMode mode = mgr.activeToolMode();
  if (mode != ToolMode::Pen && mode != ToolMode::Pencil &&
      mode != ToolMode::Highlighter)
    mode = ToolMode::Pen;
  m_syncing = true;
  m_slider->setValue(qBound(1, mgr.configFor(mode).penWidth, 24));
  m_syncing = false;
  update();
}

void NotePenWidthChip::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(QColor(0, 0, 0, 26), 1));
  p.setBrush(QColor(255, 255, 255));
  p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), UiScale::dp(10),
                    UiScale::dp(10));
  p.save();
  const qreal size = UiScale::dp(18);
  p.translate(UiScale::dp(10), (height() - size) / 2.0);
  p.scale(size / 64.0, size / 64.0);
  blopDrawToolbarGlyph64(&p, QStringLiteral("pen"), QColor(34, 34, 34));
  p.restore();
}

// ─── Host ───────────────────────────────────────────────────────────────────

NoteToolbarHost::NoteToolbarHost(QWidget *surface)
    : QObject(surface), m_surface(surface) {
  m_bar = new NoteBarToolbar(surface);
  m_float = new NoteFloatToolbar(surface);
  m_radiant = new NoteRadiantToolbar(surface);
  m_science = new NoteScienceToolbar(surface);
  m_chip = new NotePenWidthChip(surface);
  for (NoteToolbarBase *tb :
       {static_cast<NoteToolbarBase *>(m_bar), static_cast<NoteToolbarBase *>(m_float),
        static_cast<NoteToolbarBase *>(m_radiant),
        static_cast<NoteToolbarBase *>(m_science)}) {
    tb->hide();
    connect(tb, &NoteToolbarBase::undoRequested, this, &NoteToolbarHost::undoRequested);
    connect(tb, &NoteToolbarBase::redoRequested, this, &NoteToolbarHost::redoRequested);
    connect(tb, &NoteToolbarBase::toolOptionsRequested, this,
            &NoteToolbarHost::toolOptionsRequested);
    connect(tb, &NoteToolbarBase::penStudioRequested, this,
            &NoteToolbarHost::penStudioRequested);
    connect(tb, &NoteToolbarBase::moreRequested, this,
            [this](const QPoint &g) { showToolMenu(g); });
    connect(tb, &NoteToolbarBase::toolSettingsOverlayRequested, this,
            &NoteToolbarHost::toolSettingsOverlayRequested);
    connect(tb, &NoteToolbarBase::settingsPopupRequested, this,
            [this](const QPoint &g) {
              if (!m_settingsPopup)
                return;
              auto &mgr = ToolManager::instance();
              ToolMode mode = mgr.activeToolMode();
              if (NoteToolSettings::modelFor(mode).empty)
                mode = ToolMode::Pen;
              if (m_settingsPopup->open() && m_settingsPopup->mode() == mode) {
                m_settingsPopup->closePopup();
                return;
              }
              m_settingsPopup->openFor(mode, g);
            });
  }
  m_settingsPopup = new NoteSettingsPopup(surface);
  connect(m_settingsPopup, &NoteSettingsPopup::fullEditorRequested, this,
          [this]() {
            if (!m_settingsPopup)
              return;
            m_settingsPopup->closePopup();
            emit penStudioRequested();
          });
  connect(m_settingsPopup, &NoteSettingsPopup::settingsOverlayRequested, this,
          [this]() {
            if (m_settingsPopup)
              m_settingsPopup->closePopup();
            emit toolSettingsOverlayRequested();
          });
  m_toolMenu = new NoteToolMenuPopup(surface);
  connect(m_toolMenu, &NoteToolMenuPopup::toolActivated, this,
          [this](ToolMode mode, int shapeKind) {
            if (m_float && m_float->isVisible())
              m_float->activateOverflowTool(mode, shapeKind);
            else
              noteActivateTool(mode, shapeKind);
          });
  connect(m_toolMenu, &NoteToolMenuPopup::settingsOverlayRequested, this,
          &NoteToolbarHost::toolSettingsOverlayRequested);
  m_chip->hide();
  qApp->installEventFilter(this);
}

QWidget *NoteToolbarHost::settingsPopup() const { return m_settingsPopup; }

QWidget *NoteToolbarHost::toolMenuPopup() const { return m_toolMenu; }

void NoteToolbarHost::setMintToolsVisible(bool on) {
  setNoteMintToolsVisible(on);
  if (m_float)
    m_float->refreshTiles();
  applyStyle();
  emit styleChanged();
}

NoteToolbarStyle NoteToolbarHost::style() const { return noteToolbarStyle(); }

QWidget *NoteToolbarHost::activeWidget() const {
  switch (noteToolbarStyle()) {
  case NoteToolbarStyle::Radiant:
    return m_radiant;
  case NoteToolbarStyle::Science:
    return m_science;
  case NoteToolbarStyle::Bar:
    return m_bar;
  case NoteToolbarStyle::Floating:
    break;
  }
  return m_float;
}

NoteToolbarBase *NoteToolbarHost::activeToolbar() const {
  return qobject_cast<NoteToolbarBase *>(activeWidget());
}

void NoteToolbarHost::setVisible(bool on) {
  m_visible = on;
  applyStyle();
}

void NoteToolbarHost::applyStyle() {
  QWidget *active = activeWidget();
  for (QWidget *w : {static_cast<QWidget *>(m_bar), static_cast<QWidget *>(m_float),
                     static_cast<QWidget *>(m_radiant),
                     static_cast<QWidget *>(m_science)})
    w->setVisible(m_visible && w == active);
  m_chip->setVisible(false);
  relayout(m_topInset);
}

void NoteToolbarHost::relayout(int topInset) {
  m_topInset = topInset;
  if (!m_surface)
    return;
  const int W = m_surface->width();
  const int H = m_surface->height();
  const int m = UiScale::dp(12);
  auto clampCenteredX = [W](int dockW) {
    const int maxX = qMax(0, W - dockW);
    return qBound(0, (W - dockW) / 2, maxX);
  };
  m_bar->move(clampCenteredX(m_bar->width()), topInset + m);
  m_float->move(clampCenteredX(m_float->width()), topInset + m);
  m_radiant->move(W - m_radiant->width(), H - m_radiant->height());
  m_science->move(W - m_science->width() - m, topInset + m);
  m_chip->move(W - m_chip->width() - m, H - m_chip->height() - m);
  raiseAll();
}

void NoteToolbarHost::raiseAll() {
  if (QWidget *w = activeWidget())
    w->raise();
  if (m_chip->isVisible())
    m_chip->raise();
}

void NoteToolbarHost::setUndoRedoAvailable(bool canUndo, bool canRedo) {
  m_bar->setUndoRedoAvailable(canUndo, canRedo);
  m_float->setUndoRedoAvailable(canUndo, canRedo);
  m_radiant->setUndoRedoAvailable(canUndo, canRedo);
  m_science->setUndoRedoAvailable(canUndo, canRedo);
}

QRect NoteToolbarHost::activeRect() const {
  QWidget *w = activeWidget();
  return w && w->isVisible() ? w->geometry() : QRect();
}

QPoint NoteToolbarHost::studioAnchorGlobal() const {
  if (m_float && m_float->isVisible())
    return m_float->studioAnchorGlobal();
  if (m_radiant && m_radiant->isVisible())
    // Top-left of the Radiant square → PenStudio sits left/above the fan.
    return m_radiant->mapToGlobal(QPoint(0, UiScale::dp(24)));
  if (QWidget *w = activeWidget())
    return w->mapToGlobal(QPoint(w->width() / 2, w->height()));
  return QCursor::pos();
}

bool NoteToolbarHost::studioOpensBelow() const {
  return m_float && m_float->isVisible();
}

void NoteToolbarHost::dismissOpenMenus() {
  closeNotePopups(false, false);
}

bool NoteToolbarHost::popupContains(QWidget *popup, const QPoint &global) const {
  if (!popup || !popup->isVisible())
    return false;
  return QRect(popup->mapToGlobal(QPoint(0, 0)), popup->size()).contains(global);
}

bool NoteToolbarHost::toolbarKeepsSettings(const QPoint &global) const {
  NoteToolbarBase *tb = activeToolbar();
  if (!tb || !tb->isVisible())
    return false;
  if (!QRect(tb->mapToGlobal(QPoint(0, 0)), tb->size()).contains(global))
    return false;
  const NoteToolTile *t = tb->tileAtPos(tb->mapFromGlobal(global));
  if (!t)
    return false;
  if (t->action == NoteToolTile::Width || t->action == NoteToolTile::Color ||
      t->action == NoteToolTile::Options)
    return true;
  return t->action == NoteToolTile::Tool && tb->tileActive(*t);
}

bool NoteToolbarHost::toolbarKeepsMenu(const QPoint &global) const {
  NoteToolbarBase *tb = activeToolbar();
  if (!tb || !tb->isVisible())
    return false;
  if (!QRect(tb->mapToGlobal(QPoint(0, 0)), tb->size()).contains(global))
    return false;
  const NoteToolTile *t = tb->tileAtPos(tb->mapFromGlobal(global));
  return t && t->action == NoteToolTile::More;
}

void NoteToolbarHost::closeNotePopups(bool keepSettings, bool keepMenu) {
  if (!keepSettings && m_settingsPopup && m_settingsPopup->open())
    m_settingsPopup->closePopup();
  if (!keepMenu && m_toolMenu && m_toolMenu->open())
    m_toolMenu->closePopup();
  if (!m_surface)
    return;
  const auto kids = m_surface->findChildren<QWidget *>();
  for (QWidget *w : kids) {
    if (!w || !w->isVisible())
      continue;
    const QLatin1String cn(w->metaObject()->className());
    if (cn == QLatin1String("PenStudioPopover") ||
        cn == QLatin1String("ShapesCatalogPopover"))
      w->hide();
  }
  for (QWidget *w : QApplication::topLevelWidgets()) {
    if (w && w->isVisible() &&
        w->objectName() == QLatin1String("StudioMeasurePopover"))
      w->close();
  }
}

void NoteToolbarHost::replayPress(const QPoint &global, Qt::MouseButton button,
                                  Qt::KeyboardModifiers mods) {
  QWidget *under = QApplication::widgetAt(global);
  if (!under)
    return;
  const QPointF local = under->mapFromGlobal(global);
  QMouseEvent press(QEvent::MouseButtonPress, local, QPointF(global), button,
                    button, mods);
  m_dismissing = true;
  QApplication::sendEvent(under, &press);
  m_dismissing = false;
}

bool NoteToolbarHost::handleOutsidePress(QObject *receiver, const QPoint &global,
                                         Qt::MouseButton button,
                                         Qt::KeyboardModifiers mods) {
  const bool settingsOpen = m_settingsPopup && m_settingsPopup->open() &&
                            m_settingsPopup->isVisible();
  const bool menuOpen =
      m_toolMenu && m_toolMenu->open() && m_toolMenu->isVisible();
  bool studioOpen = false;
  QWidget *studio = nullptr;
  if (m_surface) {
    const auto kids = m_surface->findChildren<QWidget *>();
    for (QWidget *w : kids) {
      if (!w || !w->isVisible())
        continue;
      const QLatin1String cn(w->metaObject()->className());
      if (cn == QLatin1String("PenStudioPopover") ||
          cn == QLatin1String("ShapesCatalogPopover")) {
        studioOpen = true;
        studio = w;
        break;
      }
    }
  }
  QWidget *measure = nullptr;
  for (QWidget *w : QApplication::topLevelWidgets()) {
    if (w && w->isVisible() &&
        w->objectName() == QLatin1String("StudioMeasurePopover")) {
      measure = w;
      break;
    }
  }
  if (!settingsOpen && !menuOpen && !studioOpen && !measure)
    return false;

  if (settingsOpen && popupContains(m_settingsPopup, global))
    return false;
  if (menuOpen && popupContains(m_toolMenu, global))
    return false;
  if (studio && popupContains(studio, global))
    return false;
  if (measure && popupContains(measure, global))
    return false;

  auto redirectedFrom = [&](QWidget *popup) {
    if (!popup || !receiver)
      return false;
    auto *w = qobject_cast<QWidget *>(receiver);
    return w && (w == popup || popup->isAncestorOf(w)) &&
           !popupContains(popup, global);
  };
  const bool redirected =
      redirectedFrom(m_settingsPopup) || redirectedFrom(m_toolMenu) ||
      redirectedFrom(studio) || redirectedFrom(measure);

  const bool keepSettings = settingsOpen && toolbarKeepsSettings(global);
  const bool keepMenu = menuOpen && toolbarKeepsMenu(global);
  if ((keepSettings || keepMenu) && !redirected)
    return false;

  closeNotePopups(keepSettings && !redirected, keepMenu && !redirected);

  if (redirected) {
    const bool toggleOnly =
        (keepSettings || keepMenu) && !studioOpen && !measure;
    if (!toggleOnly)
      replayPress(global, button, mods);
    else
      m_eatNextRelease = true;
    return true;
  }
  return false;
}

bool NoteToolbarHost::eventFilter(QObject *watched, QEvent *event) {
  if (m_dismissing)
    return QObject::eventFilter(watched, event);

  if (event->type() == QEvent::MouseButtonRelease && m_eatNextRelease) {
    m_eatNextRelease = false;
    return true;
  }

  if (event->type() == QEvent::KeyPress) {
    auto *ke = static_cast<QKeyEvent *>(event);
    if (ke->key() == Qt::Key_Escape) {
      const bool any =
          (m_settingsPopup && m_settingsPopup->open()) ||
          (m_toolMenu && m_toolMenu->open());
      bool studio = false;
      if (m_surface) {
        for (QWidget *w : m_surface->findChildren<QWidget *>()) {
          if (!w->isVisible())
            continue;
          const QLatin1String cn(w->metaObject()->className());
          if (cn == QLatin1String("PenStudioPopover") ||
              cn == QLatin1String("ShapesCatalogPopover"))
            studio = true;
        }
      }
      if (any || studio) {
        dismissOpenMenus();
        return true;
      }
    }
  }

  if (event->type() == QEvent::MouseButtonPress ||
      event->type() == QEvent::TabletPress) {
    m_eatNextRelease = false;
    QPoint global;
    Qt::MouseButton button = Qt::LeftButton;
    Qt::KeyboardModifiers mods = Qt::NoModifier;
    if (event->type() == QEvent::MouseButtonPress) {
      auto *me = static_cast<QMouseEvent *>(event);
      if (me->button() != Qt::LeftButton && me->button() != Qt::RightButton)
        return QObject::eventFilter(watched, event);
      global = me->globalPosition().toPoint();
      button = me->button();
      mods = me->modifiers();
    } else {
      auto *te = static_cast<QTabletEvent *>(event);
      global = te->globalPosition().toPoint();
      mods = te->modifiers();
    }
    if (handleOutsidePress(watched, global, button, mods))
      return true;
  }
  return QObject::eventFilter(watched, event);
}

void NoteToolbarHost::showToolMenu(const QPoint &globalPos) {
  QWidget *anchor = activeWidget();
  if (!anchor || !m_toolMenu)
    return;
  if (m_float)
    m_float->wakeChrome();
  if (m_toolMenu->open()) {
    m_toolMenu->closePopup();
    return;
  }
  m_toolMenu->openFor(globalPos);
}
