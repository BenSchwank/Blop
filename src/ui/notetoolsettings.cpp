#include "notetoolsettings.h"

#include "tools/ToolManager.h"
#include "tools/AbstractTool.h"

namespace NoteToolSettings {

namespace {

QVector<Opt> inkPalette() {
  const struct {
    const char *name;
    QColor c;
  } cols[] = {
      {"Schwarz", QColor(0x1B, 0x1D, 0x23)}, {"Grau", QColor(0x6B, 0x72, 0x80)},
      {"Weiss", QColor(0xFF, 0xFF, 0xFF)},   {"Blau", QColor(0x25, 0x63, 0xEB)},
      {"Hellblau", QColor(0x0E, 0xA5, 0xE9)}, {"Gruen", QColor(0x10, 0xB9, 0x81)},
      {"Gelb", QColor(0xFA, 0xCC, 0x15)},    {"Orange", QColor(0xF9, 0x73, 0x16)},
      {"Rot", QColor(0xEF, 0x44, 0x44)},     {"Lila", QColor(0xA8, 0x55, 0xF7)},
  };
  QVector<Opt> out;
  for (const auto &e : cols) {
    Opt o;
    o.label = QString::fromUtf8(e.name);
    o.swatch = e.c;
    out.append(o);
  }
  return out;
}

QVector<Opt> markerPalette() {
  const struct {
    const char *name;
    QColor c;
  } cols[] = {
      {"Gelb", QColor(0xFD, 0xE0, 0x47)},  {"Gruen", QColor(0x86, 0xEF, 0xAC)},
      {"Pink", QColor(0xF9, 0xA8, 0xD4)},  {"Orange", QColor(0xFD, 0xB4, 0x74)},
      {"Blau", QColor(0x93, 0xC5, 0xFD)},  {"Lila", QColor(0xC4, 0xB5, 0xFD)},
  };
  QVector<Opt> out;
  for (const auto &e : cols) {
    Opt o;
    o.label = QString::fromUtf8(e.name);
    o.swatch = e.c;
    out.append(o);
  }
  return out;
}

QVector<Opt> stickyPalette() {
  const struct {
    const char *name;
    QColor c;
  } cols[] = {
      {"Gelb", QColor(0xFE, 0xF3, 0x9E)},  {"Pink", QColor(0xFB, 0xC5, 0xD5)},
      {"Gruen", QColor(0xC3, 0xEF, 0xCB)}, {"Blau", QColor(0xBB, 0xDD, 0xFB)},
      {"Orange", QColor(0xFD, 0xD9, 0xA8)},
  };
  QVector<Opt> out;
  for (const auto &e : cols) {
    Opt o;
    o.label = QString::fromUtf8(e.name);
    o.swatch = e.c;
    out.append(o);
  }
  return out;
}

QVector<Opt> sizes(std::initializer_list<double> pts) {
  QVector<Opt> out;
  for (double pt : pts) {
    Opt o;
    o.num = pt;
    o.label = QStringLiteral("%1").arg(pt == int(pt) ? QString::number(int(pt))
                                                     : QString::number(pt));
    out.append(o);
  }
  return out;
}

QVector<Opt> choices(std::initializer_list<const char *> labels) {
  QVector<Opt> out;
  int i = 0;
  for (const char *l : labels) {
    Opt o;
    o.num = i++;
    o.label = QString::fromUtf8(l);
    out.append(o);
  }
  return out;
}

Group group(const char *key, const char *title, Kind kind, const QVector<Opt> &opts) {
  Group g;
  g.key = QLatin1String(key);
  g.title = QString::fromUtf8(title);
  g.kind = kind;
  g.opts = opts;
  return g;
}

} // namespace

Model modelFor(ToolMode mode) {
  Model m;
  switch (mode) {
  case ToolMode::Pen:
    m.title = QStringLiteral("Stift");
    m.groups = {group("color", "Farbe", Kind::Color, inkPalette()),
                group("size", "Staerke", Kind::Size, sizes({1, 2, 3, 5, 8, 12, 20}))};
    break;
  case ToolMode::Pencil:
    m.title = QStringLiteral("Bleistift");
    m.groups = {group("color", "Farbe", Kind::Color, inkPalette()),
                group("size", "Staerke", Kind::Size, sizes({1, 2, 3, 5, 8, 12}))};
    break;
  case ToolMode::Highlighter:
    m.title = QStringLiteral("Marker");
    m.groups = {group("color", "Farbe", Kind::Color, markerPalette()),
                group("size", "Staerke", Kind::Size, sizes({8, 14, 20, 28, 36})),
                group("tip", "Spitze", Kind::Choice, choices({"Rund", "Keil"}))};
    break;
  case ToolMode::Eraser:
    m.title = QStringLiteral("Radierer");
    m.groups = {group("size", "Groesse", Kind::Size, sizes({5, 10, 20, 30, 45})),
                group("eraserMode", "Modus", Kind::Choice, choices({"Pixel", "Objekt"})),
                group("eraserTarget", "Radiert", Kind::Choice, choices({"Alles", "Nur Marker"}))};
    break;
  case ToolMode::Lasso:
    m.title = QStringLiteral("Auswahl");
    m.groups = {group("lassoMode", "Form", Kind::Choice, choices({"Freihand", "Rechteck"})),
                group("aspectLock", "Proportion", Kind::Choice, choices({"Fixiert", "Frei"}))};
    break;
  case ToolMode::Text:
    m.title = QStringLiteral("Text");
    m.groups = {group("color", "Farbe", Kind::Color, inkPalette()),
                group("size", "Groesse", Kind::Size, sizes({12, 16, 20, 26, 32, 40}))};
    break;
  case ToolMode::StickyNote:
    m.title = QStringLiteral("Notiz");
    m.groups = {group("color", "Farbe", Kind::Color, stickyPalette()),
                group("size", "Schrift", Kind::Size, sizes({12, 16, 20, 24, 28}))};
    break;
  default:
    break;
  }
  m.empty = m.groups.isEmpty();
  return m;
}

Model quickModelFor(ToolMode mode) {
  Model full = modelFor(mode);
  Model m;
  m.title = full.title;
  for (const Group &g : full.groups)
    if (g.kind == Kind::Color || g.kind == Kind::Size)
      m.groups.append(g);
  m.empty = m.groups.isEmpty();
  return m;
}

QVector<Group> overlayGroupsFor(ToolMode mode) {
  QVector<Group> out;
  for (const Group &g : modelFor(mode).groups)
    if (g.kind != Kind::Color && g.kind != Kind::Size)
      out.append(g);
  return out;
}

int selectedIndex(const Group &g, const ToolConfig &cfg) {
  for (int i = 0; i < g.opts.size(); ++i) {
    const Opt &o = g.opts[i];
    if (g.key == QLatin1String("color")) {
      if (cfg.penColor.rgb() == o.swatch.rgb() ||
          cfg.stickyBgColor.rgb() == o.swatch.rgb())
        return i;
    } else if (g.key == QLatin1String("size")) {
      if (qAbs(cfg.penWidth - o.num) < 0.5)
        return i;
    } else if (g.key == QLatin1String("eraserMode")) {
      if (int(cfg.eraserMode) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("eraserTarget")) {
      if (int(cfg.eraserKeepInk ? 1 : 0) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("lassoMode")) {
      if (int(cfg.lassoMode) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("aspectLock")) {
      if (int(cfg.aspectLock ? 0 : 1) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("tip")) {
      if (int(cfg.tipType) == int(o.num))
        return i;
    }
  }
  return -1;
}

void apply(ToolMode mode, const Group &g, int optIndex) {
  if (optIndex < 0 || optIndex >= g.opts.size())
    return;
  auto &mgr = ToolManager::instance();
  ToolConfig cfg = mgr.configFor(mode);
  const Opt &o = g.opts[optIndex];
  if (g.key == QLatin1String("color")) {
    if (mode == ToolMode::StickyNote) {
      cfg.stickyBgColor = o.swatch;
      cfg.penColor = o.swatch;
    } else {
      cfg.penColor = o.swatch;
    }
  } else if (g.key == QLatin1String("size")) {
    cfg.penWidth = qBound(1, int(o.num + 0.5), 60);
  } else if (g.key == QLatin1String("eraserMode")) {
    cfg.eraserMode = static_cast<EraserMode>(int(o.num));
  } else if (g.key == QLatin1String("eraserTarget")) {
    cfg.eraserKeepInk = int(o.num) == 1;
  } else if (g.key == QLatin1String("lassoMode")) {
    cfg.lassoMode = static_cast<LassoMode>(int(o.num));
  } else if (g.key == QLatin1String("aspectLock")) {
    cfg.aspectLock = int(o.num) == 0;
  } else if (g.key == QLatin1String("tip")) {
    cfg.tipType = static_cast<HighlighterTip>(int(o.num));
  }
  mgr.configFor(mode) = cfg;
  if (mgr.activeTool() && mgr.activeToolMode() == mode)
    mgr.activeTool()->setConfig(cfg);
  emit mgr.configChanged(cfg);
}

double currentSize(ToolMode mode) {
  return ToolManager::instance().configFor(mode).penWidth;
}

QColor currentColor(ToolMode mode) {
  const ToolConfig cfg = ToolManager::instance().configFor(mode);
  if (mode == ToolMode::StickyNote && cfg.stickyBgColor.isValid())
    return cfg.stickyBgColor;
  return cfg.penColor;
}

bool hasFullEditor(ToolMode mode) {
  return mode == ToolMode::Pen || mode == ToolMode::Pencil ||
         mode == ToolMode::Highlighter;
}

} // namespace NoteToolSettings
