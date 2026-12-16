#pragma once

#include <QColor>
#include <QString>

class QPainter;

/// Draws a Lucide icon on the shared 64px toolbar design grid.
/// Glyphs come from the lucide repo pinned at tag 1.89.0 (ISC license,
/// third_party/lucide/LICENSE) plus a few custom icons authored in the
/// same style. Returns false for unknown names so callers can fall back
/// to the legacy glyph set.
bool blopDrawLucideGlyph64(QPainter *p, const QString &name,
                           const QColor &ink);

/// All toolbar glyph names handled by blopDrawLucideGlyph64 (dev tooling,
/// e.g. the BLOP_GLYPH_SHEET dump in main()).
QStringList blopLucideGlyphNames();

/// The raw SVG element markup for a toolbar glyph name (dev tooling:
/// lucide_check wraps this in an <svg> root to diff against QSvgRenderer).
QString blopLucideSvgMarkup(const QString &name);
