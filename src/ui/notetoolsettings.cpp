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
      {"Weiß", QColor(0xFF, 0xFF, 0xFF)},    {"Blau", QColor(0x25, 0x63, 0xEB)},
      {"Hellblau", QColor(0x0E, 0xA5, 0xE9)}, {"Grün", QColor(0x10, 0xB9, 0x81)},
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
      {"Gelb", QColor(0xFD, 0xE0, 0x47)},  {"Grün", QColor(0x86, 0xEF, 0xAC)},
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
      {"Grün", QColor(0xC3, 0xEF, 0xCB)},  {"Blau", QColor(0xBB, 0xDD, 0xFB)},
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

Group group(const char *key, const char *title, Kind kind,
            const QVector<Opt> &opts) {
  Group g;
  g.key = QLatin1String(key);
  g.title = QString::fromUtf8(title);
  g.kind = kind;
  g.opts = opts;
  return g;
}

Group sliderGroup(const char *key, const char *title, double minV,
                  double maxV, double step, const char *suffix) {
  Group g = group(key, title, Kind::Slider, {});
  g.minV = minV;
  g.maxV = maxV;
  g.step = step;
  g.suffix = QString::fromUtf8(suffix);
  return g;
}

Group toggleGroup(const char *key, const char *title,
                  std::initializer_list<const char *> labels,
                  std::initializer_list<const char *> keys) {
  Group g = group(key, title, Kind::Toggle, {});
  auto lk = keys.begin();
  for (const char *l : labels) {
    Opt o;
    o.label = QString::fromUtf8(l);
    if (lk != keys.end())
      o.key = QString::fromUtf8(*lk++);
    g.opts.append(o);
  }
  return g;
}

/// "Halten -> Form"-Block: gilt fuer alle AbstractStrokeTool-Werkzeuge
/// (Stift, Bleistift, Marker, Radierer).
QVector<Group> holdShapeGroups() {
  return {toggleGroup("holdShapes", "Halten -> Form", {"Linie", "Kreis", "Ecke"},
                      {"holdLine", "holdCircle", "holdTriangle"}),
          sliderGroup("holdSens", "Empfindlichkeit", 0, 100, 5, "%"),
          sliderGroup("holdDelay", "Verzögerung", 200, 900, 50, "ms")};
}

} // namespace

Model modelFor(ToolMode mode) {
  Model m;
  switch (mode) {
  case ToolMode::Pen:
    m.title = QStringLiteral("Stift");
    m.groups = {
        group("color", "Farbe", Kind::Color, inkPalette()),
        group("size", "Stärke", Kind::Size, sizes({1, 2, 3, 5, 8, 12, 20})),
        group("strokeStyle", "Stil", Kind::Choice,
              choices({"Füller", "Fineliner", "Bleistift", "Kalligrafie",
                       "Gestrichelt", "Punkte"})),
        sliderGroup("opacity", "Deckkraft", 20, 100, 5, "%"),
        sliderGroup("smoothing", "Glättung", 0, 100, 5, "%"),
        toggleGroup("pressure", "Druck", {"Druckauswertung"}, {"pressure"})};
    m.groups += holdShapeGroups();
    break;
  case ToolMode::Pencil:
    m.title = QStringLiteral("Bleistift");
    m.groups = {
        group("color", "Farbe", Kind::Color, inkPalette()),
        group("size", "Stärke", Kind::Size, sizes({1, 2, 3, 5, 8, 12})),
        sliderGroup("hardness", "Härte", 0, 100, 5, "%"),
        toggleGroup("tilt", "Neigung", {"Schraffur"}, {"tilt"}),
        group("texture", "Textur", Kind::Choice,
              choices({"Fein", "Grob", "Kohle"})),
        sliderGroup("smoothing", "Glättung", 0, 100, 5, "%")};
    m.groups += holdShapeGroups();
    break;
  case ToolMode::Highlighter:
    m.title = QStringLiteral("Marker");
    m.groups = {
        group("color", "Farbe", Kind::Color, markerPalette()),
        group("size", "Stärke", Kind::Size, sizes({8, 14, 20, 28, 36})),
        group("tip", "Spitze", Kind::Choice, choices({"Rund", "Keil"})),
        toggleGroup("behaviour", "Verhalten", {"Gerade", "Hinter Text"},
                    {"smartLine", "drawBehind"}),
        sliderGroup("opacity", "Deckkraft", 20, 100, 5, "%")};
    m.groups += holdShapeGroups();
    break;
  case ToolMode::Eraser:
    m.title = QStringLiteral("Radierer");
    m.groups = {
        group("size", "Größe", Kind::Size, sizes({5, 10, 20, 30, 45})),
        group("eraserMode", "Modus", Kind::Choice, choices({"Pixel", "Objekt"})),
        group("eraserTarget", "Radiert", Kind::Choice,
              choices({"Alles", "Nur Marker"}))};
    m.groups += holdShapeGroups();
    break;
  case ToolMode::Lasso:
    m.title = QStringLiteral("Auswahl");
    m.groups = {group("lassoMode", "Form", Kind::Choice,
                      choices({"Freihand", "Rechteck"})),
                group("aspectLock", "Proportion", Kind::Choice,
                      choices({"Fixiert", "Frei"}))};
    break;
  case ToolMode::Text:
    m.title = QStringLiteral("Text");
    m.groups = {
        group("color", "Farbe", Kind::Color, inkPalette()),
        group("size", "Größe", Kind::Size, sizes({12, 16, 20, 26, 32, 40})),
        group("font", "Schrift", Kind::Choice,
              choices({"Standard", "Serifen", "Mono", "Hand"})),
        group("align", "Ausricht.", Kind::Choice,
              choices({"Links", "Mitte", "Rechts"})),
        toggleGroup("style", "Stil", {"Fett", "Kursiv", "Linie"},
                    {"bold", "italic", "underline"}),
        group("list", "Liste", Kind::Choice,
              choices({"Keine", "Punkte", "Zahlen"}))};
    break;
  case ToolMode::StickyNote:
    m.title = QStringLiteral("Notiz");
    m.groups = {
        group("color", "Farbe", Kind::Color, stickyPalette()),
        group("size", "Schrift", Kind::Size, sizes({12, 16, 20, 24, 28})),
        group("font", "Schrift", Kind::Choice,
              choices({"Standard", "Serifen", "Mono", "Hand"}))};
    break;
  case ToolMode::Image:
    m.title = QStringLiteral("Bild");
    m.groups = {sliderGroup("imageOpacity", "Deckkraft", 20, 100, 5, "%")};
    break;
  case ToolMode::Ruler:
    m.title = QStringLiteral("Lineal");
    m.groups = {
        group("rulerUnit", "Einheit", Kind::Choice,
              choices({"px", "cm", "Zoll"})),
        toggleGroup("rulerFlags", "Funktionen",
                    {"Einrasten", "Geodreieck", "Endlos"},
                    {"rulerSnap", "compass", "rulerInfinite"})};
    break;
  case ToolMode::Shape:
    m.title = QStringLiteral("Formen");
    m.groups = {
        group("fill", "Fuellung", Kind::Color,
              {Opt{QStringLiteral("Keine"), QString(), QColor(), 0},
               Opt{QStringLiteral("Weiß"), QString(), QColor(0xFF, 0xFF, 0xFF), 1},
               Opt{QStringLiteral("Grau"), QString(), QColor(0x94, 0xA3, 0xB8), 2},
               Opt{QStringLiteral("Blau"), QString(), QColor(0x93, 0xC5, 0xFD), 3},
               Opt{QStringLiteral("Gelb"), QString(), QColor(0xFD, 0xE0, 0x47), 4}}),
        toggleGroup("shapeFlags", "Extras", {"Achsraster"},
                    {"shapeGrid"})};
    for (Group &g : m.groups)
      g.overlayOnly = true;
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
    if ((g.kind == Kind::Color || g.kind == Kind::Size) && !g.overlayOnly)
      m.groups.append(g);
  m.empty = m.groups.isEmpty();
  return m;
}

Model panelModelFor(ToolMode mode) {
  Model full = modelFor(mode);
  Model m;
  m.title = full.title;
  for (const Group &g : full.groups) {
    if (g.overlayOnly)
      continue;
    if (g.key == QLatin1String("holdShapes") ||
        g.key == QLatin1String("holdSens") ||
        g.key == QLatin1String("holdDelay"))
      continue;
    if (g.kind == Kind::Color || g.kind == Kind::Size || g.kind == Kind::Choice)
      m.groups.append(g);
  }
  m.empty = m.groups.isEmpty();
  return m;
}

Model panelMoreModelFor(ToolMode mode) {
  Model full = modelFor(mode);
  Model shown = panelModelFor(mode);
  Model m;
  m.title = full.title;
  for (const Group &g : full.groups) {
    if (g.overlayOnly)
      continue;
    bool already = false;
    for (const Group &s : shown.groups) {
      if (s.key == g.key) {
        already = true;
        break;
      }
    }
    if (!already) {
      // Dieselbe Chip-Sprache wie Stärke. Die dünnen Regler des alten
      // Stift-Studios bleiben aus dem Notiz-Panel heraus.
      if (g.kind == Kind::Slider) {
        Group chip = g;
        chip.kind = Kind::Choice;
        chip.opts.clear();
        auto add = [&](double v, const QString &label) {
          Opt o;
          o.num = v;
          o.label = label;
          chip.opts.append(o);
        };
        if (g.key == QLatin1String("opacity") ||
            g.key == QLatin1String("imageOpacity")) {
          add(40, QStringLiteral("40%"));
          add(70, QStringLiteral("70%"));
          add(100, QStringLiteral("100%"));
        } else if (g.key == QLatin1String("smoothing") ||
                   g.key == QLatin1String("hardness") ||
                   g.key == QLatin1String("holdSens")) {
          add(0, QStringLiteral("Aus"));
          add(40, QStringLiteral("Mittel"));
          add(80, QStringLiteral("Stark"));
        } else if (g.key == QLatin1String("holdDelay")) {
          add(300, QStringLiteral("Kurz"));
          add(550, QStringLiteral("Mittel"));
          add(800, QStringLiteral("Lang"));
        } else {
          add(g.minV, QString::number(int(g.minV)));
          add((g.minV + g.maxV) / 2.0, QStringLiteral("Mitte"));
          add(g.maxV, QString::number(int(g.maxV)));
        }
        m.groups.append(chip);
      } else {
        m.groups.append(g);
      }
    }
  }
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

namespace {

const char *kFontFamilies[] = {"", "Georgia", "Consolas", "Segoe Print"};
const char *kTextures[] = {"Fein", "Grob", "Kohle"};

int fontIndex(const QString &family) {
  for (int i = 0; i < 4; ++i)
    if (family == QLatin1String(kFontFamilies[i]))
      return i;
  return family.isEmpty() ? 0 : -1;
}

bool boolFor(const QString &key, const ToolConfig &cfg) {
  if (key == QLatin1String("pressure"))
    return cfg.pressureSensitivity;
  if (key == QLatin1String("tilt"))
    return cfg.tiltShading;
  if (key == QLatin1String("smartLine"))
    return cfg.smartLine;
  if (key == QLatin1String("drawBehind"))
    return cfg.drawBehind;
  if (key == QLatin1String("bold"))
    return cfg.textBold;
  if (key == QLatin1String("italic"))
    return cfg.textItalic;
  if (key == QLatin1String("underline"))
    return cfg.textUnderline;
  if (key == QLatin1String("holdLine"))
    return cfg.holdEnableLine;
  if (key == QLatin1String("holdCircle"))
    return cfg.holdEnableCircle;
  if (key == QLatin1String("holdTriangle"))
    return cfg.holdEnableTriangle;
  if (key == QLatin1String("rulerSnap"))
    return cfg.rulerSnap;
  if (key == QLatin1String("compass"))
    return cfg.compassMode;
  if (key == QLatin1String("rulerInfinite"))
    return cfg.infiniteRuler;
  if (key == QLatin1String("shapeGrid"))
    return cfg.showGrid;
  return false;
}

void setBool(const QString &key, bool on, ToolConfig &cfg) {
  if (key == QLatin1String("pressure"))
    cfg.pressureSensitivity = on;
  else if (key == QLatin1String("tilt"))
    cfg.tiltShading = on;
  else if (key == QLatin1String("smartLine"))
    cfg.smartLine = on;
  else if (key == QLatin1String("drawBehind"))
    cfg.drawBehind = on;
  else if (key == QLatin1String("bold"))
    cfg.textBold = on;
  else if (key == QLatin1String("italic"))
    cfg.textItalic = on;
  else if (key == QLatin1String("underline"))
    cfg.textUnderline = on;
  else if (key == QLatin1String("holdLine"))
    cfg.holdEnableLine = on;
  else if (key == QLatin1String("holdCircle"))
    cfg.holdEnableCircle = on;
  else if (key == QLatin1String("holdTriangle"))
    cfg.holdEnableTriangle = on;
  else if (key == QLatin1String("rulerSnap"))
    cfg.rulerSnap = on;
  else if (key == QLatin1String("compass"))
    cfg.compassMode = on;
  else if (key == QLatin1String("rulerInfinite"))
    cfg.infiniteRuler = on;
  else if (key == QLatin1String("shapeGrid"))
    cfg.showGrid = on;
}

double numFor(const QString &key, const ToolConfig &cfg) {
  if (key == QLatin1String("opacity"))
    return cfg.opacity * 100.0;
  if (key == QLatin1String("imageOpacity"))
    return cfg.imageOpacity * 100.0;
  if (key == QLatin1String("smoothing"))
    return cfg.smoothing;
  if (key == QLatin1String("hardness"))
    return cfg.hardness;
  if (key == QLatin1String("holdSens"))
    return cfg.holdShapeSensitivity;
  if (key == QLatin1String("holdDelay"))
    return cfg.holdStillDelayMs;
  return 0.0;
}

void setNum(const QString &key, double v, ToolConfig &cfg) {
  if (key == QLatin1String("opacity"))
    cfg.opacity = v / 100.0;
  else if (key == QLatin1String("imageOpacity"))
    cfg.imageOpacity = v / 100.0;
  else if (key == QLatin1String("smoothing"))
    cfg.smoothing = int(v + 0.5);
  else if (key == QLatin1String("hardness"))
    cfg.hardness = int(v + 0.5);
  else if (key == QLatin1String("holdSens"))
    cfg.holdShapeSensitivity = int(v + 0.5);
  else if (key == QLatin1String("holdDelay"))
    cfg.holdStillDelayMs = int(v + 0.5);
}

void commit(ToolMode mode, const ToolConfig &cfg) {
  auto &mgr = ToolManager::instance();
  mgr.configFor(mode) = cfg;
  if (mgr.activeTool() && mgr.activeToolMode() == mode)
    mgr.activeTool()->setConfig(cfg);
  emit mgr.configChanged(cfg);
}

} // namespace

int selectedIndex(const Group &g, const ToolConfig &cfg) {
  for (int i = 0; i < g.opts.size(); ++i) {
    const Opt &o = g.opts[i];
    if (g.key == QLatin1String("color")) {
      if (cfg.penColor.rgb() == o.swatch.rgb() ||
          cfg.stickyBgColor.rgb() == o.swatch.rgb())
        return i;
    } else if (g.key == QLatin1String("fill")) {
      const bool cfgEmpty = !cfg.fillColor.isValid() ||
                            cfg.fillColor.alpha() == 0;
      if (o.swatch.isValid()) {
        if (!cfgEmpty && cfg.fillColor.rgb() == o.swatch.rgb())
          return i;
      } else if (cfgEmpty)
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
    } else if (g.key == QLatin1String("strokeStyle")) {
      if (int(cfg.penStrokeStyle) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("texture")) {
      if (int(o.num) < 3 &&
          cfg.texture == QLatin1String(kTextures[int(o.num)]))
        return i;
    } else if (g.key == QLatin1String("font")) {
      if (fontIndex(cfg.fontFamily) == int(o.num))
        return i;
    } else if (g.key == QLatin1String("align")) {
      if (cfg.textAlign == int(o.num))
        return i;
    } else if (g.key == QLatin1String("list")) {
      if (cfg.textListKind == int(o.num))
        return i;
    } else if (g.key == QLatin1String("rulerUnit")) {
      if (int(cfg.rulerUnit) == int(o.num))
        return i;
    }
  }
  if (g.key == QLatin1String("opacity") ||
      g.key == QLatin1String("imageOpacity") ||
      g.key == QLatin1String("smoothing") ||
      g.key == QLatin1String("hardness") ||
      g.key == QLatin1String("holdSens") ||
      g.key == QLatin1String("holdDelay")) {
    const double cur = numFor(g.key, cfg);
    int best = -1;
    double bestD = 1e9;
    for (int i = 0; i < g.opts.size(); ++i) {
      const double d = qAbs(cur - g.opts[i].num);
      if (d < bestD) {
        bestD = d;
        best = i;
      }
    }
    return best;
  }
  return -1;
}

int optState(const Group &g, int opt, const ToolConfig &cfg) {
  if (opt < 0 || opt >= g.opts.size())
    return 0;
  if (g.kind == Kind::Toggle) {
    const QString key =
        g.opts[opt].key.isEmpty() ? g.key : g.opts[opt].key;
    return boolFor(key, cfg) ? 1 : 0;
  }
  return selectedIndex(g, cfg) == opt ? 1 : 0;
}

double valueOf(const Group &g, const ToolConfig &cfg) {
  if (g.kind == Kind::Slider)
    return numFor(g.key, cfg);
  return 0.0;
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
  } else if (g.key == QLatin1String("fill")) {
    cfg.fillColor = o.swatch.isValid() ? o.swatch : QColor(Qt::transparent);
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
  } else if (g.key == QLatin1String("strokeStyle")) {
    cfg.penStrokeStyle = static_cast<PenStrokeStyle>(int(o.num));
  } else if (g.key == QLatin1String("texture")) {
    if (int(o.num) < 3)
      cfg.texture = QLatin1String(kTextures[int(o.num)]);
  } else if (g.key == QLatin1String("font")) {
    if (int(o.num) < 4)
      cfg.fontFamily = QLatin1String(kFontFamilies[int(o.num)]);
  } else if (g.key == QLatin1String("align")) {
    cfg.textAlign = qBound(0, int(o.num), 2);
  } else if (g.key == QLatin1String("list")) {
    cfg.textListKind = qBound(0, int(o.num), 2);
  } else if (g.key == QLatin1String("rulerUnit")) {
    cfg.rulerUnit = static_cast<RulerUnit>(int(o.num));
  } else if (g.key == QLatin1String("opacity")) {
    cfg.opacity = o.num / 100.0;
  } else if (g.key == QLatin1String("imageOpacity")) {
    cfg.imageOpacity = o.num / 100.0;
  } else if (g.key == QLatin1String("smoothing")) {
    cfg.smoothing = int(o.num + 0.5);
  } else if (g.key == QLatin1String("hardness")) {
    cfg.hardness = int(o.num + 0.5);
  } else if (g.key == QLatin1String("holdSens")) {
    cfg.holdShapeSensitivity = int(o.num + 0.5);
  } else if (g.key == QLatin1String("holdDelay")) {
    cfg.holdStillDelayMs = int(o.num + 0.5);
  }
  commit(mode, cfg);
}

void applyValue(ToolMode mode, const Group &g, double value) {
  if (g.kind != Kind::Slider)
    return;
  const double stepped =
      qRound((qBound(g.minV, value, g.maxV) - g.minV) / g.step) * g.step +
      g.minV;
  ToolConfig cfg = ToolManager::instance().configFor(mode);
  setNum(g.key, stepped, cfg);
  commit(mode, cfg);
}

void toggleOpt(ToolMode mode, const Group &g, int optIndex) {
  if (g.kind != Kind::Toggle || optIndex < 0 || optIndex >= g.opts.size())
    return;
  ToolConfig cfg = ToolManager::instance().configFor(mode);
  const QString key =
      g.opts[optIndex].key.isEmpty() ? g.key : g.opts[optIndex].key;
  setBool(key, !boolFor(key, cfg), cfg);
  commit(mode, cfg);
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
