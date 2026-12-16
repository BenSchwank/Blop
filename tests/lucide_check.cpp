// lucide_check: renders every embedded Lucide/custom icon twice —
// once with Qt's own QSvgRenderer (reference) and once through
// blopDrawLucideGlyph64 — and reports the per-icon pixel diff.
// Gate: every icon must differ in < 2% of pixels (alpha diff > 64).
// Usage: lucide_check [outDir]   (writes lucide_check.png + prints table)

#include "../src/ui/lucideicons.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QTextStream>

namespace {

constexpr int kSize = 96;

QImage renderRef(const QString &name) {
  const QString svg =
      QStringLiteral(
          "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\" "
          "fill=\"none\" stroke=\"#000\" stroke-width=\"2\" "
          "stroke-linecap=\"round\" stroke-linejoin=\"round\">\n") +
      blopLucideSvgMarkup(name) + QStringLiteral("</svg>");
  QSvgRenderer r(svg.toUtf8());
  QImage img(kSize, kSize, QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  QPainter p(&img);
  r.render(&p, QRectF(0, 0, kSize, kSize));
  return img;
}

QImage renderOurs(const QString &name) {
  QImage img(kSize, kSize, QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  QPainter p(&img);
  p.setRenderHint(QPainter::Antialiasing);
  p.scale(kSize / 64.0, kSize / 64.0); // glyph API draws on the 64px grid
  blopDrawLucideGlyph64(&p, name, QColor(0, 0, 0));
  return img;
}

int diffPixels(const QImage &a, const QImage &b) {
  int diff = 0;
  for (int y = 0; y < kSize; ++y)
    for (int x = 0; x < kSize; ++x)
      if (qAbs(qAlpha(a.pixel(x, y)) - qAlpha(b.pixel(x, y))) > 64)
        ++diff;
  return diff;
}

} // namespace

int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  const QString outDir =
      app.arguments().size() > 1 ? app.arguments().at(1)
                                 : QStringLiteral("C:/dev/blop-shots/glyphs");
  QDir().mkpath(outDir);

  QStringList names = blopLucideGlyphNames();
  names.sort();

  QTextStream ts(stdout);
  int fails = 0;
  QList<QPair<QString, QPair<QImage, QImage>>> rows;
  for (const QString &name : names) {
    const QImage ref = renderRef(name);
    const QImage ours = renderOurs(name);
    const int diff = diffPixels(ref, ours);
    const double pct = 100.0 * diff / (kSize * kSize);
    rows.append({name, {ref, ours}});
    ts << name.leftJustified(20) << QStringLiteral("%1/%2 px  %3%")
              .arg(diff)
              .arg(kSize * kSize)
              .arg(pct, 0, 'f', 2);
    if (pct >= 2.0) {
      ++fails;
      ts << "   FAIL";
    }
    ts << '\n';
  }

  // Side-by-side sheet: name | reference | ours
  const int labelW = 160, cellW = kSize + 12, rowH = kSize + 8;
  QImage sheet(labelW + 2 * cellW, names.size() * rowH,
               QImage::Format_ARGB32);
  sheet.fill(QColor(255, 255, 255));
  QPainter sp(&sheet);
  sp.setFont(QFont(QStringLiteral("Consolas"), 10));
  for (int i = 0; i < rows.size(); ++i) {
    const int y = i * rowH;
    sp.setPen(QColor(30, 30, 30));
    sp.drawText(QRect(8, y, labelW - 12, rowH),
                Qt::AlignVCenter | Qt::AlignLeft, rows[i].first);
    sp.drawImage(labelW + 6, y + 4, rows[i].second.first);
    sp.drawImage(labelW + cellW + 6, y + 4, rows[i].second.second);
    sp.setPen(QPen(QColor(210, 210, 210)));
    sp.drawLine(0, y + rowH - 1, sheet.width(), y + rowH - 1);
  }
  const QString sheetPath = outDir + QLatin1String("/lucide_check.png");
  sp.end();
  if (!sheet.save(sheetPath))
    ts << "ERROR: could not save " << sheetPath << '\n';

  ts << "lucide_check: " << (names.size() - fails) << '/' << names.size()
     << " icons under 2% diff -> " << (fails ? "FAIL" : "PASS") << '\n';
  return fails ? 1 : 0;
}
