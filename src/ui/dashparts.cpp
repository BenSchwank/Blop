#include "dashparts.h"

#include "blop_theme.h"
#include "blopstyle.h"
#include "libraryorgstore.h"
#include "moderntoolbar.h"
#include "notemanager.h"
#include "notepagerenderer.h"
#include "notepreviewicon.h"
#include "storageprefs.h"
#include "todostore.h"
#include "uiscale.h"

#include <QCryptographicHash>
#include <QDate>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QQueue>
#include <QSettings>
#include <QShowEvent>
#include <QStandardPaths>
#include <QTime>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <algorithm>

namespace DashParts {

QColor cardFill() {
  return BlopTheme::instance().isDark() ? QColor(0x26, 0x26, 0x26)
                                        : QColor(0xFF, 0xFF, 0xFF);
}
QString cardFillCss() { return cardFill().name(QColor::HexRgb); }
QString cardBorderCss() {
  return BlopTheme::instance().isDark()
             ? QStringLiteral("rgba(255,255,255,0.06)")
             : QStringLiteral("rgba(15,23,42,0.08)");
}
QString cardBorderHoverCss() {
  return BlopTheme::instance().isDark()
             ? QStringLiteral("rgba(255,255,255,0.12)")
             : QStringLiteral("rgba(15,23,42,0.14)");
}
QColor ink() {
  return BlopTheme::instance().isDark() ? QColor(255, 255, 255, 230)
                                        : BlopStyle::paperInk();
}
QString inkCss() { return ink().name(QColor::HexArgb); }
QColor muted() {
  return BlopTheme::instance().isDark() ? QColor(255, 255, 255, 120)
                                        : QColor(55, 53, 47, 140);
}
QString mutedCss() { return muted().name(QColor::HexArgb); }
QColor accent() { return BlopTheme::accentPrimary(); }
QString accentCss() { return accent().name(QColor::HexRgb); }
QColor trackFill() {
  return BlopTheme::instance().isDark() ? QColor(255, 255, 255, 22)
                                        : QColor(15, 23, 42, 18);
}

QString cardQss(const QString &objectName, int radiusPx) {
  return QStringLiteral(
             "QFrame#%1 {"
             "  background: %2;"
             "  border: 1px solid %3;"
             "  border-radius: %4px;"
             "}"
             "QFrame#%1:hover { border-color: %5; }")
      .arg(objectName, cardFillCss(), cardBorderCss())
      .arg(radiusPx)
      .arg(cardBorderHoverCss());
}

QPixmap glyphPixmap(const QString &name, int px, const QColor &color) {
  const qreal dpr = 2.0;
  QPixmap pm(px * dpr, px * dpr);
  pm.setDevicePixelRatio(dpr);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.scale(px / 64.0, px / 64.0);
  blopDrawToolbarGlyph64(&p, name, color);
  return pm;
}

QColor blockColor(const QString &id) {
  if (id == QLatin1String("today"))
    return accent();
  if (id == QLatin1String("recent"))
    return QColor(0x5B, 0x9D, 0xFF);
  if (id == QLatin1String("focus"))
    return QColor(0xF5, 0x9E, 0x0B);
  if (id == QLatin1String("study"))
    return QColor(0x10, 0xB9, 0x81);
  if (id == QLatin1String("calendar"))
    return QColor(0x14, 0xB8, 0xA6);
  if (id == QLatin1String("todos"))
    return QColor(0xEC, 0x48, 0x99);
  if (id == QLatin1String("stats"))
    return accent();
  return QColor();
}

QString blockGlyph(const QString &id) {
  if (id == QLatin1String("today"))
    return QStringLiteral("clock");
  if (id == QLatin1String("recent"))
    return QStringLiteral("note");
  if (id == QLatin1String("focus"))
    return QStringLiteral("history");
  if (id == QLatin1String("study"))
    return QStringLiteral("bookmarks");
  if (id == QLatin1String("calendar"))
    return QStringLiteral("calendar");
  if (id == QLatin1String("todos"))
    return QStringLiteral("list_lines");
  if (id == QLatin1String("stats"))
    return QStringLiteral("overview");
  return QString();
}

QPixmap blockBadgePixmap(const QString &id, int px) {
  const QColor c = blockColor(id);
  const QString glyph = blockGlyph(id);
  if (!c.isValid() || glyph.isEmpty() || px <= 0)
    return QPixmap();
  const qreal dpr = 2.0;
  QPixmap pm(px * dpr, px * dpr);
  pm.setDevicePixelRatio(dpr);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  QColor fill = c;
  fill.setAlphaF(BlopTheme::instance().isDark() ? 0.16 : 0.12);
  p.setPen(Qt::NoPen);
  p.setBrush(fill);
  const qreal r = px * 7.0 / 22.0; // 7dp radius at 22dp badge
  p.drawRoundedRect(QRectF(0, 0, px, px), r, r);
  const qreal g = px * 14.0 / 22.0; // 14dp glyph at 22dp badge
  p.save();
  p.translate((px - g) / 2.0, (px - g) / 2.0);
  p.scale(g / 64.0, g / 64.0);
  blopDrawToolbarGlyph64(&p, glyph, c);
  p.restore();
  return pm;
}

namespace {

/// Mirrors MainWindow::folderEntryCount (the "Alle Notizen" badge): shallow
/// scan of the library root — non-hidden dirs count as one entry each, files
/// only when they end .bnote/.blop/.struct.
void countLibraryNotes(int *total, int *thisWeek) {
  *total = 0;
  *thisWeek = 0;
  QDir dir(StoragePrefs::ensureLocalLibraryRoot());
  if (!dir.exists())
    return;
  const QDateTime weekAgo = QDateTime::currentDateTime().addDays(-7);
  const QFileInfoList entries =
      dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
  for (const QFileInfo &fi : entries) {
    const QString name = fi.fileName();
    if (name.startsWith(QLatin1Char('.')))
      continue;
    if (fi.isDir()) {
      ++*total;
      continue;
    }
    const bool isNote =
        name.endsWith(QLatin1String(".bnote"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".blop"), Qt::CaseInsensitive) ||
        name.endsWith(QLatin1String(".struct"), Qt::CaseInsensitive);
    if (!isNote)
      continue;
    ++*total;
    if (fi.lastModified() >= weekAgo)
      ++*thisWeek;
  }
}

} // namespace

BoardStats boardStats() {
  BoardStats s;
  const QDate today = QDate::currentDate();
  const QDateTime now = QDateTime::currentDateTime();
  for (const auto &t : TodoStore::load()) {
    ++s.totalTodos;
    if (t.done) {
      ++s.doneTodos;
      continue;
    }
    ++s.openTodos;
    if (t.due.isValid() && t.due.date() < today)
      ++s.overdueTodos;
  }
  QTime best;
  for (const auto &e : CalendarService::instance().eventsForDay(today)) {
    ++s.eventsToday;
    if (!e.allDay && e.end.isValid() && e.end <= now)
      ++s.eventsPassedToday;
    if (!e.allDay && e.start.isValid() && e.start > now &&
        (!s.hasNextEvent || e.start.time() < best)) {
      best = e.start.time();
      s.hasNextEvent = true;
    }
  }
  s.nextEvent = best;
  s.favorites = LibraryOrgStore::favoritePaths().size();
  countLibraryNotes(&s.notes, &s.notesThisWeek);
  return s;
}

namespace {
QString focusKey(const QDate &date) {
  return QStringLiteral("dashboard/focusMinutes/%1")
      .arg(date.toString(QStringLiteral("yyyy-MM-dd")));
}
} // namespace

int focusMinutes(const QDate &date) {
  return QSettings(QStringLiteral("Blop"), QStringLiteral("BlopApp"))
      .value(focusKey(date), 0)
      .toInt();
}
void addFocusMinutes(int minutes, const QDate &date) {
  if (minutes <= 0)
    return;
  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  st.setValue(focusKey(date), focusMinutes(date) + minutes);
}

} // namespace DashParts

// ---------------------------------------------------------------- KpiTile ---

KpiTile::KpiTile(QWidget *parent) : QFrame(parent) {
  setObjectName(QStringLiteral("DashKpiTile"));
  setAttribute(Qt::WA_StyledBackground, true);
  setCursor(Qt::PointingHandCursor);
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  setStyleSheet(DashParts::cardQss(objectName(), UiScale::dp(16)));

  auto *lay = new QHBoxLayout(this);
  lay->setContentsMargins(UiScale::dp(16), UiScale::dp(14), UiScale::dp(16),
                          UiScale::dp(14));
  lay->setSpacing(UiScale::dp(8));

  auto *col = new QWidget(this);
  auto *colLay = new QVBoxLayout(col);
  colLay->setContentsMargins(0, 0, 0, 0);
  colLay->setSpacing(UiScale::dp(2));

  m_value = new QLabel(col);
  m_value->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 26px; font-weight: 700;"
      "letter-spacing: -0.8px; background: transparent;")
                             .arg(DashParts::inkCss()));
  colLay->addWidget(m_value);

  m_label = new QLabel(col);
  m_label->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 13px; font-weight: 550;"
      "background: transparent;")
                             .arg(DashParts::inkCss()));
  colLay->addWidget(m_label);

  m_sub = new QLabel(col);
  m_sub->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 11px; background: transparent;")
                         .arg(DashParts::mutedCss()));
  colLay->addWidget(m_sub);
  lay->addWidget(col, 1);

  m_glyph = new QLabel(this);
  m_glyph->setFixedSize(UiScale::dp(22), UiScale::dp(22));
  m_glyph->setStyleSheet(QStringLiteral("background: transparent;"));
  lay->addWidget(m_glyph, 0, Qt::AlignTop | Qt::AlignRight);

  refreshGlyph();
}

void KpiTile::setData(const QString &label, const QString &value,
                      const QString &sub, const QString &glyphName) {
  m_label->setText(label);
  m_value->setText(value);
  m_sub->setText(sub);
  m_glyphName = glyphName;
  refreshGlyph();
}

void KpiTile::refreshGlyph() {
  if (m_glyphName.isEmpty())
    return;
  m_glyph->setPixmap(DashParts::glyphPixmap(
      m_glyphName, UiScale::dp(20), DashParts::muted()));
}

void KpiTile::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
    emit activated();
  QFrame::mouseReleaseEvent(event);
}

void KpiTile::changeEvent(QEvent *event) {
  QFrame::changeEvent(event);
  if (event->type() == QEvent::StyleChange)
    refreshGlyph();
}

// -------------------------------------------------------------- NoteThumb ---

NoteThumb::NoteThumb(const QString &path, QWidget *parent)
    : QWidget(parent), m_path(path) {
  setFixedSize(UiScale::dp(92), UiScale::dp(112));
}

void NoteThumb::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const int r = UiScale::dp(12);
  QPainterPath clip;
  clip.addRoundedRect(QRectF(rect()), r, r);
  p.setClipPath(clip);
  NotePreviewIcon::paintHero(
      &p, rect(), NotePreviewIcon::specForPath(m_path, false));
  p.setClipping(false);
  p.setPen(QPen(DashParts::trackFill(), 1));
  p.setBrush(Qt::NoBrush);
  p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
}

// ------------------------------------------------------------ RecentCard ---

RecentCard::RecentCard(const QString &path, QWidget *parent)
    : QFrame(parent), m_path(path) {
  setObjectName(QStringLiteral("DashRecentCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  setCursor(Qt::PointingHandCursor);
  setStyleSheet(DashParts::cardQss(objectName(), UiScale::dp(16)));

  const QFileInfo fi(path);
  auto *lay = new QHBoxLayout(this);
  lay->setContentsMargins(UiScale::dp(14), UiScale::dp(14), UiScale::dp(14),
                          UiScale::dp(14));
  lay->setSpacing(UiScale::dp(14));

  lay->addWidget(new NoteThumb(path, this), 0, Qt::AlignTop);

  auto *col = new QWidget(this);
  auto *colLay = new QVBoxLayout(col);
  colLay->setContentsMargins(0, 0, 0, 0);
  colLay->setSpacing(UiScale::dp(3));

  auto *title = new QLabel(fi.completeBaseName(), col);
  QFont tf = title->font();
  tf.setPixelSize(14);
  tf.setWeight(QFont::DemiBold);
  title->setFont(tf);
  title->setStyleSheet(
      QStringLiteral("color: %1; background: transparent;")
          .arg(DashParts::inkCss()));
  colLay->addWidget(title);

  QString folder = fi.dir().dirName();
  if (folder.isEmpty())
    folder = QStringLiteral("Bibliothek");
  const QDate today = QDate::currentDate();
  const QDate lm = fi.lastModified().date();
  QString when;
  if (lm == today)
    when = QStringLiteral("heute %1")
               .arg(fi.lastModified().time().toString(QStringLiteral("HH:mm")));
  else if (lm == today.addDays(-1))
    when = QStringLiteral("gestern");
  else
    when = lm.toString(QStringLiteral("d.M."));
  auto *meta =
      new QLabel(QStringLiteral("%1 · bearbeitet %2").arg(folder, when), col);
  meta->setStyleSheet(
      QStringLiteral("color: %1; font-size: 12px; background: transparent;")
          .arg(DashParts::mutedCss()));
  colLay->addWidget(meta);
  colLay->addStretch(1);

  auto *open = new QPushButton(QStringLiteral("Öffnen"), col);
  open->setCursor(Qt::PointingHandCursor);
  const bool dark = BlopTheme::instance().isDark();
  open->setStyleSheet(QStringLiteral(
      "QPushButton {"
      "  color: %1; background: %2;"
      "  border: 1px solid %3; border-radius: 8px;"
      "  padding: 5px 12px; font-size: 12px; font-weight: 600;"
      "}"
      "QPushButton:hover { background: %4; }")
                          .arg(DashParts::inkCss(),
                               dark ? QStringLiteral("rgba(255,255,255,0.06)")
                                    : QStringLiteral("rgba(15,23,42,0.05)"),
                               DashParts::cardBorderCss(),
                               dark ? QStringLiteral("rgba(255,255,255,0.10)")
                                    : QStringLiteral("rgba(15,23,42,0.08)")));
  connect(open, &QPushButton::clicked, this,
          [this]() { emit openRequested(m_path); });
  colLay->addWidget(open, 0, Qt::AlignLeft);
  lay->addWidget(col, 1);
}

void RecentCard::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
    emit openRequested(m_path);
  QFrame::mouseReleaseEvent(event);
}

// -------------------------------------------------------------- NoteCard ---

namespace {

QString thumbCacheDir() {
  const QString dir = QStandardPaths::writableLocation(
                          QStandardPaths::CacheLocation) +
                      QStringLiteral("/dash-thumbs");
  QDir().mkpath(dir);
  return dir;
}

QString thumbCacheFile(const QString &path) {
  const QFileInfo fi(path);
  const QString key =
      QString::fromLatin1(
          QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha1)
              .toHex()) +
      QStringLiteral("_") +
      QString::number(fi.lastModified().toMSecsSinceEpoch()) +
      QStringLiteral("_") + QString::number(fi.size()) +
      QStringLiteral(".png");
  return thumbCacheDir() + QLatin1Char('/') + key;
}

struct ThumbJob {
  QString path;
  QString cacheFile;
  QPointer<NoteHero> target;
};

QQueue<ThumbJob> s_thumbJobs;
bool s_thumbPumping = false;

void pumpThumbs() {
  if (s_thumbJobs.isEmpty()) {
    s_thumbPumping = false;
    return;
  }
  const ThumbJob job = s_thumbJobs.dequeue();
  QImage img(job.cacheFile); // another job may have written it meanwhile
  if (img.isNull()) {
    Note note;
    if (NoteManager::loadNote(job.path, note) && !note.pages.isEmpty()) {
      // Render ~2x the hero for HiDPI; cover-crop happens at paint time.
      img = NotePageRenderer::renderPreview(note.pages[0],
                                            QSize(560, 800));
      if (!img.isNull())
        img.save(job.cacheFile, "PNG");
    }
  }
  if (NoteHero *t = job.target.data()) {
    if (!img.isNull())
      t->applyThumb(img);
  }
  QTimer::singleShot(0, &pumpThumbs); // one note per tick — keep UI fluid
}

} // namespace

NoteHero::NoteHero(const QString &path, QWidget *parent)
    : QWidget(parent), m_path(path) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setFixedHeight(UiScale::dp(86));
  requestThumb();
}

void NoteHero::requestThumb() {
  if (m_requested)
    return;
  m_requested = true;
  const QString cacheFile = thumbCacheFile(m_path);
  QImage cached(cacheFile);
  if (!cached.isNull()) {
    m_img = cached;
    return;
  }
  s_thumbJobs.enqueue({m_path, cacheFile, this});
  if (!s_thumbPumping) {
    s_thumbPumping = true;
    QTimer::singleShot(0, &pumpThumbs);
  }
}

void NoteHero::applyThumb(const QImage &img) {
  m_img = img;
  update();
}

void NoteHero::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const int r = UiScale::dp(12);
  QPainterPath clip;
  clip.addRoundedRect(QRectF(rect()), r, r);
  p.setClipPath(clip);
  if (!m_img.isNull()) {
    // Cover-crop: fill the hero, keep the top of the page, crop horizontally.
    const QSize cover =
        m_img.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
    const QImage scaled =
        m_img.scaled(cover, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const int x = qMax(0, (scaled.width() - width()) / 2);
    p.drawImage(QPoint(0, 0), scaled, QRect(x, 0, width(), height()));
  } else {
    NotePreviewIcon::paintHero(
        &p, rect(), NotePreviewIcon::specForPath(m_path, false));
  }
  p.setClipping(false);
  p.setPen(QPen(DashParts::trackFill(), 1));
  p.setBrush(Qt::NoBrush);
  p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
}

NoteCard::NoteCard(const QString &path, QWidget *parent)
    : QFrame(parent), m_path(path) {
  setObjectName(QStringLiteral("DashNoteCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  setCursor(Qt::PointingHandCursor);
  // Bare cell inside the "Zuletzt geöffnet" tile — the hero clip is the card.
  setStyleSheet(QStringLiteral(
      "QFrame#DashNoteCard { background: transparent; border: none; }"));

  const QFileInfo fi(path);
  auto *lay = new QVBoxLayout(this);
  const int m = UiScale::dp(8);
  lay->setContentsMargins(m, m, m, m);
  lay->setSpacing(UiScale::dp(5));

  lay->addWidget(new NoteHero(path, this), 1);

  auto *title = new QLabel(fi.completeBaseName(), this);
  QFont tf = title->font();
  tf.setPixelSize(12);
  tf.setWeight(QFont::DemiBold);
  title->setFont(tf);
  title->setStyleSheet(QStringLiteral(
      "color: %1; background: transparent;").arg(DashParts::inkCss()));
  lay->addWidget(title, 0);

  const QDate today = QDate::currentDate();
  const QDate lm = fi.lastModified().date();
  QString when;
  if (lm == today)
    when = QStringLiteral("heute %1")
               .arg(fi.lastModified().time().toString(QStringLiteral("HH:mm")));
  else if (lm == today.addDays(-1))
    when = QStringLiteral("gestern");
  else
    when = lm.toString(QStringLiteral("d.M."));
  auto *meta = new QLabel(when, this);
  meta->setStyleSheet(
      QStringLiteral("color: %1; font-size: 11px; background: transparent;")
          .arg(DashParts::mutedCss()));
  lay->addWidget(meta, 0);
  lay->addStretch(1);
}

void NoteCard::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
    emit openRequested(m_path);
  QFrame::mouseReleaseEvent(event);
}

// ------------------------------------------------------------- WeekStrip ---

WeekStrip::WeekStrip(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setCursor(Qt::PointingHandCursor);
  setMinimumHeight(UiScale::dp(72));
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

QDate WeekStrip::monday() const {
  return m_selected.addDays(-(m_selected.dayOfWeek() - 1));
}

void WeekStrip::setSelected(const QDate &date) {
  if (m_selected == date)
    return;
  m_selected = date;
  update();
}

void WeekStrip::setEventDays(const QSet<QDate> &days) {
  m_eventDays = days;
  update();
}

QSize WeekStrip::sizeHint() const {
  return QSize(UiScale::dp(400), UiScale::dp(76));
}
QSize WeekStrip::minimumSizeHint() const {
  return QSize(UiScale::dp(240), UiScale::dp(72));
}

void WeekStrip::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const QDate mon = monday();
  const QDate today = QDate::currentDate();
  static const char *kNames[7] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  const qreal cellW = width() / 7.0;
  const int circleD = UiScale::dp(34);
  const QColor accent = DashParts::accent();
  const QColor onAccent =
      BlopTheme::instance().isDark() ? QColor(0x13, 0x13, 0x13) : Qt::white;

  QFont dayFont = font();
  dayFont.setPixelSize(11);
  dayFont.setWeight(QFont::Medium);
  QFont numFont = font();
  numFont.setPixelSize(14);
  numFont.setWeight(QFont::DemiBold);

  for (int i = 0; i < 7; ++i) {
    const QDate day = mon.addDays(i);
    const QRectF cell(i * cellW, 0, cellW, height());
    const bool marked = (day == today) || (day == m_selected);

    p.setFont(dayFont);
    p.setPen(marked ? accent : DashParts::muted());
    p.drawText(QRectF(cell.left(), 0, cellW, UiScale::dp(16)),
               Qt::AlignHCenter | Qt::AlignVCenter,
               QString::fromUtf8(kNames[i]));

    const qreal cx = cell.center().x();
    const QRectF circ(cx - circleD / 2.0, UiScale::dp(20), circleD, circleD);
    if (marked) {
      p.setPen(Qt::NoPen);
      p.setBrush(accent);
      p.drawEllipse(circ);
    }
    p.setFont(numFont);
    p.setPen(marked ? onAccent : DashParts::ink());
    p.drawText(circ, Qt::AlignCenter, QString::number(day.day()));

    if (m_eventDays.contains(day)) {
      const int count =
          qMin(3, CalendarService::instance().eventsForDay(day).size());
      const qreal d = UiScale::dp(4);
      const qreal total = count * d + (count - 1) * UiScale::dp(4);
      qreal x = cx - total / 2.0;
      const qreal y = UiScale::dp(20) + circleD + UiScale::dp(6);
      p.setPen(Qt::NoPen);
      p.setBrush(marked ? accent : DashParts::muted());
      for (int k = 0; k < count; ++k) {
        p.drawEllipse(QRectF(x, y, d, d));
        x += d + UiScale::dp(4);
      }
    }
  }
}

void WeekStrip::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() != Qt::LeftButton)
    return;
  const int i = qBound(0, int(event->pos().x() / (width() / 7.0)), 6);
  emit dayPicked(monday().addDays(i));
}

// ---------------------------------------------------------- TimelineList ---

namespace {
class TimelineRow : public QFrame {
public:
  TimelineRow(const CalendarEvent &ev, QWidget *parent) : QFrame(parent) {
    setCursor(Qt::PointingHandCursor);
    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, UiScale::dp(5), 0, UiScale::dp(5));
    lay->setSpacing(UiScale::dp(10));

    auto *time = new QLabel(
        ev.allDay ? QStringLiteral("Ganztägig")
                  : ev.start.time().toString(QStringLiteral("HH:mm")),
        this);
    time->setFixedWidth(UiScale::dp(56));
    time->setStyleSheet(
        QStringLiteral("color: %1; font-size: 11px; font-weight: 550;"
                       "background: transparent;")
            .arg(DashParts::mutedCss()));
    lay->addWidget(time, 0, Qt::AlignTop);

    auto *bar = new QFrame(this);
    bar->setFixedWidth(UiScale::dp(3));
    bar->setMinimumHeight(UiScale::dp(30));
    const QColor c =
        ev.color.isEmpty() ? DashParts::accent() : QColor(ev.color);
    bar->setStyleSheet(
        QStringLiteral("background: %1; border: none; border-radius: 2px;")
            .arg(c.name(QColor::HexRgb)));
    lay->addWidget(bar, 0);

    auto *col = new QWidget(this);
    auto *colLay = new QVBoxLayout(col);
    colLay->setContentsMargins(0, 0, 0, 0);
    colLay->setSpacing(UiScale::dp(1));
    auto *title = new QLabel(
        ev.title.isEmpty() ? QStringLiteral("Termin") : ev.title, col);
    title->setWordWrap(false);
    title->setStyleSheet(
        QStringLiteral("color: %1; font-size: 13px; font-weight: 550;"
                       "background: transparent;")
            .arg(DashParts::inkCss()));
    colLay->addWidget(title);
    if (!ev.allDay && ev.end.isValid()) {
      auto *range = new QLabel(
          QStringLiteral("%1 – %2")
              .arg(ev.start.time().toString(QStringLiteral("HH:mm")),
                   ev.end.time().toString(QStringLiteral("HH:mm"))),
          col);
      range->setStyleSheet(
          QStringLiteral("color: %1; font-size: 11px; background: transparent;")
              .arg(DashParts::mutedCss()));
      colLay->addWidget(range);
    }
    lay->addWidget(col, 1);
  }
};
} // namespace

TimelineList::TimelineList(QWidget *parent) : QWidget(parent) {
  auto *lay = new QVBoxLayout(this);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);
}

void TimelineList::setEvents(const QVector<CalendarEvent> &events) {
  auto *lay = qobject_cast<QVBoxLayout *>(layout());
  while (QLayoutItem *it = lay->takeAt(0)) {
    if (it->widget())
      delete it->widget();
    delete it;
  }
  if (events.isEmpty()) {
    auto *empty =
        new QLabel(QStringLiteral("Keine Termine an diesem Tag."), this);
    empty->setStyleSheet(
        QStringLiteral("color: %1; font-size: 13px; background: transparent;")
            .arg(DashParts::mutedCss()));
    lay->addWidget(empty);
    return;
  }
  QVector<CalendarEvent> allDay, timed;
  for (const auto &e : events)
    (e.allDay ? allDay : timed).append(e);
  std::sort(timed.begin(), timed.end(),
            [](const CalendarEvent &a, const CalendarEvent &b) {
              return a.start < b.start;
            });
  for (const auto &e : allDay + timed) {
    const QString id = e.id;
    auto *row = new TimelineRow(e, this);
    row->installEventFilter(this);
    row->setProperty("dashEventId", id);
    lay->addWidget(row);
  }
  lay->addStretch(1);
}

bool TimelineList::eventFilter(QObject *watched, QEvent *event) {
  if (event->type() == QEvent::MouseButtonRelease) {
    const auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      const QString id = watched->property("dashEventId").toString();
      if (!id.isEmpty()) {
        emit eventPicked(id);
        return true;
      }
    }
  }
  return QWidget::eventFilter(watched, event);
}

// ----------------------------------------------------------- ProgressRing ---

ProgressRing::ProgressRing(QWidget *parent) : QWidget(parent) {
  setFixedSize(UiScale::dp(96), UiScale::dp(96));
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

void ProgressRing::setFraction(double fraction) {
  m_fraction = fraction;
  update();
}

QSize ProgressRing::sizeHint() const {
  return QSize(UiScale::dp(96), UiScale::dp(96));
}
QSize ProgressRing::minimumSizeHint() const { return sizeHint(); }

void ProgressRing::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal pen = UiScale::dp(10);
  const QRectF arc = QRectF(rect()).adjusted(pen / 2, pen / 2, -pen / 2,
                                             -pen / 2);
  p.setPen(QPen(DashParts::trackFill(), pen, Qt::SolidLine, Qt::RoundCap));
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(arc);
  if (m_fraction >= 0.0) {
    p.setPen(QPen(DashParts::accent(), pen, Qt::SolidLine, Qt::RoundCap));
    const int span = int(qBound(0.0, m_fraction, 1.0) * 360.0 * 16.0);
    p.drawArc(arc, 90 * 16, -span);
  }
  QFont f = font();
  f.setPixelSize(20);
  f.setWeight(QFont::Bold);
  p.setFont(f);
  p.setPen(DashParts::ink());
  p.drawText(rect(), Qt::AlignCenter,
             m_fraction < 0.0 ? QStringLiteral("–")
                              : QStringLiteral("%1%").arg(
                                    qRound(m_fraction * 100.0)));
}

// --------------------------------------------------------- ProgressBarRow ---

ProgressBarRow::ProgressBarRow(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setMinimumHeight(UiScale::dp(34));
  m_labelFont = font();
  m_labelFont.setPixelSize(12);
  m_labelFont.setWeight(QFont::Medium);
  m_valueFont = font();
  m_valueFont.setPixelSize(12);
  m_valueFont.setWeight(QFont::DemiBold);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

void ProgressBarRow::setData(const QString &label, const QString &valueText,
                             double fraction) {
  m_label = label;
  m_value = valueText;
  m_fraction = fraction;
  update();
}

QSize ProgressBarRow::sizeHint() const {
  return QSize(UiScale::dp(180), UiScale::dp(34));
}
QSize ProgressBarRow::minimumSizeHint() const { return sizeHint(); }

void ProgressBarRow::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const int labelH = UiScale::dp(18);
  p.setFont(m_labelFont);
  p.setPen(DashParts::muted());
  p.drawText(QRect(0, 0, width(), labelH), Qt::AlignVCenter | Qt::AlignLeft,
             m_label);
  p.setFont(m_valueFont);
  p.setPen(DashParts::ink());
  p.drawText(QRect(0, 0, width(), labelH), Qt::AlignVCenter | Qt::AlignRight,
             m_value);
  const qreal h = UiScale::dp(6);
  const QRectF track(0, labelH + UiScale::dp(4), width(), h);
  p.setPen(Qt::NoPen);
  p.setBrush(DashParts::trackFill());
  p.drawRoundedRect(track, h / 2, h / 2);
  if (m_fraction > 0.0) {
    p.setBrush(DashParts::accent());
    p.drawRoundedRect(
        QRectF(0, track.top(), width() * qBound(0.0, m_fraction, 1.0), h),
        h / 2, h / 2);
  }
}

void ProgressBarRow::changeEvent(QEvent *event) { QWidget::changeEvent(event); }

// ---------------------------------------------------------- CountUpLabel ---

CountUpLabel::CountUpLabel(std::function<QString(double)> fmt, QWidget *parent)
    : QLabel(parent), m_fmt(std::move(fmt)) {}

void CountUpLabel::showEvent(QShowEvent *event) {
  QLabel::showEvent(event);
  if (m_done || !m_fmt)
    return;
  m_done = true;
  if (BlopMotion::reduceMotion()) {
    setText(m_fmt(1.0));
    return;
  }
  auto *anim = new QVariantAnimation(this);
  anim->setStartValue(0.0);
  anim->setEndValue(1.0);
  anim->setDuration(BlopMotion::duration(500));
  anim->setEasingCurve(QEasingCurve::OutCubic);
  connect(anim, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) { setText(m_fmt(v.toDouble())); });
  connect(anim, &QVariantAnimation::finished, this,
          [this]() { setText(m_fmt(1.0)); });
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

// --------------------------------------------------------- DayTimelineBar ---

DayTimelineBar::DayTimelineBar(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setFixedHeight(UiScale::dp(40));
  m_timer = new QTimer(this);
  m_timer->setInterval(60000);
  connect(m_timer, &QTimer::timeout, this, [this]() {
    if (isVisible())
      update();
  });
}

void DayTimelineBar::setEvents(const QVector<CalendarEvent> &events) {
  m_events = events;
  update();
}

void DayTimelineBar::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  if (m_timer && !m_timer->isActive())
    m_timer->start();
}

void DayTimelineBar::hideEvent(QHideEvent *event) {
  QWidget::hideEvent(event);
  if (m_timer)
    m_timer->stop();
}

void DayTimelineBar::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const int startMin = 7 * 60;
  const int endMin = 22 * 60;
  const int span = endMin - startMin;
  const qreal barH = UiScale::dp(16);
  const QRectF track(0, 0, width(), barH);
  auto xAt = [&](int minuteOfDay) {
    return track.left() +
           track.width() * qBound(0.0, double(minuteOfDay - startMin) / span,
                                1.0);
  };
  p.setPen(Qt::NoPen);
  p.setBrush(DashParts::trackFill());
  p.drawRoundedRect(track, barH / 2, barH / 2);

  const QDateTime now = QDateTime::currentDateTime();
  const QColor acc = DashParts::accent();
  for (const auto &ev : m_events) {
    if (ev.allDay || !ev.start.isValid() || !ev.end.isValid())
      continue;
    const int s = ev.start.time().msecsSinceStartOfDay() / 60000;
    const int e = qMax(s + 15, ev.end.time().msecsSinceStartOfDay() / 60000);
    const qreal x0 = xAt(s);
    const qreal x1 = xAt(e);
    const bool current = ev.start <= now && now < ev.end;
    QColor c = acc;
    c.setAlphaF(current ? 1.0 : 0.35);
    p.setBrush(c);
    const QRectF block(x0, UiScale::dp(1),
                       qMax<qreal>(UiScale::dp(4), x1 - x0),
                     barH - UiScale::dp(2));
    p.drawRoundedRect(block, UiScale::dp(4), UiScale::dp(4));
  }

  // Hour ticks every 3 h with tiny muted labels.
  QFont f = font();
  f.setPixelSize(9);
  p.setFont(f);
  p.setPen(QPen(DashParts::muted(), 1));
  for (int h = 7; h <= 22; h += 3) {
    const qreal x = xAt(h * 60);
    p.drawLine(QPointF(x, barH + UiScale::dp(2)),
               QPointF(x, barH + UiScale::dp(5)));
    p.drawText(QRectF(x - UiScale::dp(14), barH + UiScale::dp(6),
                      UiScale::dp(28), UiScale::dp(12)),
               Qt::AlignHCenter | Qt::AlignTop,
               QStringLiteral("%1:00").arg(h));
  }

  // "Jetzt" marker: 2dp accent line + 6dp dot.
  const int nowMin = now.time().msecsSinceStartOfDay() / 60000;
  if (nowMin >= startMin && nowMin <= endMin) {
    const qreal x = xAt(nowMin);
    p.setPen(Qt::NoPen);
    p.setBrush(acc);
    const qreal d = UiScale::dp(6);
    p.drawEllipse(QPointF(x, barH / 2), d / 2, d / 2);
    p.setPen(QPen(acc, UiScale::dp(2)));
    p.drawLine(QPointF(x, UiScale::dp(2)), QPointF(x, barH - UiScale::dp(2)));
  }
}

// ------------------------------------------------------------ PomodoroRing ---

PomodoroRing::PomodoroRing(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  setFixedSize(UiScale::dp(84), UiScale::dp(84));
}

void PomodoroRing::setState(double fraction, const QString &text) {
  m_fraction = qBound(0.0, fraction, 1.0);
  if (!text.isEmpty())
    m_text = text;
  update();
}

QSize PomodoroRing::sizeHint() const { return size(); }
QSize PomodoroRing::minimumSizeHint() const { return size(); }

void PomodoroRing::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const int sw = UiScale::dp(6);
  const QRectF r = QRectF(rect()).adjusted(sw / 2.0 + 1, sw / 2.0 + 1,
                                          -sw / 2.0 - 1, -sw / 2.0 - 1);
  QColor track = DashParts::trackFill();
  track.setAlpha(qMax(track.alpha(), 40));
  p.setPen(QPen(track, sw, Qt::SolidLine, Qt::FlatCap));
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(r);
  if (m_fraction > 0.001) {
    p.setPen(QPen(DashParts::accent(), sw, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(r, 90 * 16, -qRound(m_fraction * 360 * 16));
  }
  QFont f = font();
  f.setPixelSize(22);
  f.setWeight(QFont::Bold);
  f.setLetterSpacing(QFont::AbsoluteSpacing, -0.6);
  p.setFont(f);
  p.setPen(QPen(DashParts::ink(), 1));
  p.drawText(rect(), Qt::AlignCenter, m_text);
}
