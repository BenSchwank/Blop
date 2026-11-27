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
#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QSoundEffect>
#include <QWheelEvent>
#include <cmath>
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
#include <QtMath>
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
  const qreal labelW = UiScale::dp(28);
  for (int h = 7; h <= 22; h += 3) {
    const qreal x = xAt(h * 60);
    p.drawLine(QPointF(x, barH + UiScale::dp(2)),
               QPointF(x, barH + UiScale::dp(5)));
    qreal lx = x - labelW / 2.0;
    int flags = Qt::AlignHCenter | Qt::AlignTop;
    if (h == 7) {
      lx = 0;
      flags = Qt::AlignLeft | Qt::AlignTop;
    } else if (h == 22) {
      lx = width() - labelW;
      flags = Qt::AlignRight | Qt::AlignTop;
    }
    p.drawText(QRectF(lx, barH + UiScale::dp(6), labelW, UiScale::dp(12)),
               flags, QStringLiteral("%1:00").arg(h));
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

// -------------------------------------------------------------- FocusDial ---

namespace {
// Short soft detent click (~12 ms sine burst with fast fade) written once to
// the cache dir; played via QSoundEffect while the dial turns.
QString focusTickWavPath() {
  const QString dir = QStandardPaths::writableLocation(
                          QStandardPaths::CacheLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/focus-tick.wav");
}

void writeFocusTickWav(const QString &path) {
  const int rate = 22050;
  const int samples = int(rate * 0.012);
  QByteArray data;
  data.resize(samples * 2);
  auto *pcm = reinterpret_cast<qint16 *>(data.data());
  for (int i = 0; i < samples; ++i) {
    const double t = double(i) / rate;
    const double env = qExp(-t * 260.0); // quick decay
    pcm[i] = qint16(20000.0 * env * qSin(2.0 * M_PI * 2400.0 * t));
  }
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly))
    return;
  auto writeStr = [&f](const char *s) { f.write(s, 4); };
  auto writeU32 = [&f](quint32 v) { f.write(reinterpret_cast<const char *>(&v), 4); };
  auto writeU16 = [&f](quint16 v) { f.write(reinterpret_cast<const char *>(&v), 2); };
  writeStr("RIFF");
  writeU32(quint32(36 + data.size()));
  writeStr("WAVE");
  writeStr("fmt ");
  writeU32(16);
  writeU16(1);             // PCM
  writeU16(1);             // mono
  writeU32(rate);
  writeU32(rate * 2);      // byte rate
  writeU16(2);             // block align
  writeU16(16);            // bits
  writeStr("data");
  writeU32(quint32(data.size()));
  f.write(data);
}
} // namespace

FocusDial::FocusDial(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  setFixedSize(UiScale::dp(150), UiScale::dp(150));
  setFocusPolicy(Qt::StrongFocus);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

void FocusDial::setState(double valueMin, const QString &timeText,
                         const QString &phaseText, const QColor &arcColor) {
  m_valueMin = qBound(0.0, valueMin, 90.0);
  if (!timeText.isEmpty())
    m_time = timeText;
  m_phase = phaseText;
  m_arc = arcColor;
  update();
}

void FocusDial::setAdjustable(bool on) {
  if (m_adjustable == on)
    return;
  m_adjustable = on;
  setCursor(on ? Qt::OpenHandCursor : Qt::ArrowCursor);
  update();
}

qreal FocusDial::labelRadius() const {
  // Outermost band: the cardinal minute labels sit 4dp inside the widget
  // edge, so their boxes never clip (horizontal labels need the half-width).
  QFont f = font();
  f.setPixelSize(10);
  const QFontMetrics fm(f);
  const qreal half =
      qMax(fm.height(), fm.horizontalAdvance(QStringLiteral("45"))) / 2.0;
  return width() / 2.0 - UiScale::dp(4) - half;
}

qreal FocusDial::arcRadius() const {
  // Outer → inner: label band, 4dp gap, tick band (10dp), 4dp gap, arc.
  QFont f = font();
  f.setPixelSize(10);
  const QFontMetrics fm(f);
  const qreal half =
      qMax(fm.height(), fm.horizontalAdvance(QStringLiteral("45"))) / 2.0;
  return labelRadius() - half - UiScale::dp(4) - UiScale::dp(10)
         - UiScale::dp(4);
}

QSize FocusDial::sizeHint() const { return size(); }
QSize FocusDial::minimumSizeHint() const {
  return QSize(UiScale::dp(96), UiScale::dp(96));
}

void FocusDial::pickAt(const QPoint &pos) {
  const QPointF c = rect().center();
  double deg = qRadiansToDegrees(
      qAtan2(pos.x() - c.x(), -(pos.y() - c.y())));
  if (deg < 0)
    deg += 360.0;
  double mins = deg / 6.0; // 60 min per revolution
  if (QGuiApplication::keyboardModifiers() & Qt::ShiftModifier)
    mins = qRound(mins / 5.0) * 5.0;
  // Kitchen-timer clamp: crossing 12 o'clock never wraps — a jump of more
  // than half the scale means we hit the end stop.
  if (qAbs(mins - m_valueMin) > 30.0)
    mins = (m_valueMin > 30.0) ? 60.0 : 1.0;
  emitMinutes(qBound(1, qRound(mins), 60));
}

void FocusDial::emitMinutes(int minutes) {
  minutes = qBound(1, minutes, 60);
  if (minutes == qRound(m_valueMin)) {
    m_valueMin = minutes;
    update();
    return;
  }
  m_valueMin = minutes;
  playTick();
  update();
  emit minutesPicked(minutes);
}

void FocusDial::ensureTickFile() {
  const QString path = focusTickWavPath();
  if (!QFileInfo::exists(path))
    writeFocusTickWav(path);
  if (!m_tick) {
    m_tick = new QSoundEffect(this);
    m_tick->setSource(QUrl::fromLocalFile(path));
    m_tick->setVolume(0.25);
  }
}

void FocusDial::playTick() {
  if (!m_tickEnabled)
    return;
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  if (now - m_lastTickMs < 25)
    return;
  m_lastTickMs = now;
  ensureTickFile();
  m_tick->play();
}

void FocusDial::mousePressEvent(QMouseEvent *event) {
  if (m_adjustable && event->button() == Qt::LeftButton) {
    const QPointF c = rect().center();
    const QPointF d = event->pos() - c;
    const qreal r = qSqrt(d.x() * d.x() + d.y() * d.y());
    // Ring area: from just inside the arc out to the tick band.
    if (r >= arcRadius() - UiScale::dp(12) && r <= width() / 2.0) {
      m_dragging = true;
      setCursor(Qt::ClosedHandCursor);
      pickAt(event->pos());
      event->accept();
      return;
    }
  }
  QWidget::mousePressEvent(event);
}

void FocusDial::mouseMoveEvent(QMouseEvent *event) {
  if (m_dragging) {
    pickAt(event->pos());
    event->accept();
    return;
  }
  QWidget::mouseMoveEvent(event);
}

void FocusDial::mouseReleaseEvent(QMouseEvent *event) {
  if (m_dragging && event->button() == Qt::LeftButton) {
    m_dragging = false;
    setCursor(m_adjustable ? Qt::OpenHandCursor : Qt::ArrowCursor);
    event->accept();
    return;
  }
  QWidget::mouseReleaseEvent(event);
}

void FocusDial::wheelEvent(QWheelEvent *event) {
  if (!m_adjustable) {
    QWidget::wheelEvent(event);
    return;
  }
  const int step =
      (event->modifiers() & Qt::ShiftModifier) ? 5 : 1;
  emitMinutes(qRound(m_valueMin) +
              (event->angleDelta().y() > 0 ? step : -step));
  event->accept();
}

void FocusDial::keyPressEvent(QKeyEvent *event) {
  if (!m_adjustable) {
    QWidget::keyPressEvent(event);
    return;
  }
  const int cur = qRound(m_valueMin);
  switch (event->key()) {
  case Qt::Key_Left:
  case Qt::Key_Down:
    emitMinutes(cur - 1);
    break;
  case Qt::Key_Right:
  case Qt::Key_Up:
    emitMinutes(cur + 1);
    break;
  case Qt::Key_PageUp:
    emitMinutes(cur + 5);
    break;
  case Qt::Key_PageDown:
    emitMinutes(cur - 5);
    break;
  default:
    QWidget::keyPressEvent(event);
    return;
  }
  event->accept();
}

void FocusDial::enterEvent(QEnterEvent *event) {
  QWidget::enterEvent(event);
  if (BlopMotion::reduceMotion()) {
    m_handleScale = 1.125; // 16dp → 18dp
    update();
    return;
  }
  auto *a = new QVariantAnimation(this);
  a->setStartValue(m_handleScale);
  a->setEndValue(1.125);
  a->setDuration(120);
  connect(a, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_handleScale = v.toDouble();
            update();
          });
  a->start(QAbstractAnimation::DeleteWhenStopped);
}

void FocusDial::leaveEvent(QEvent *event) {
  QWidget::leaveEvent(event);
  if (BlopMotion::reduceMotion()) {
    m_handleScale = 1.0;
    update();
    return;
  }
  auto *a = new QVariantAnimation(this);
  a->setStartValue(m_handleScale);
  a->setEndValue(1.0);
  a->setDuration(120);
  connect(a, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_handleScale = v.toDouble();
            update();
          });
  a->start(QAbstractAnimation::DeleteWhenStopped);
}

void FocusDial::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const QPointF c = rect().center();
  const qreal rLabel = labelRadius();               // label centers
  QFont lf = font();
  lf.setPixelSize(10);
  const QFontMetrics lfm(lf);
  const qreal labHalf =
      qMax(lfm.height(), lfm.horizontalAdvance(QStringLiteral("45"))) / 2.0;
  const qreal rTick = rLabel - labHalf - UiScale::dp(4); // outer tick edge
  const qreal rArc = arcRadius();
  const QColor acc = m_arc.isValid() ? m_arc : DashParts::accent();
  QColor tickCol = DashParts::muted();
  tickCol.setAlphaF(0.35);

  // --- outer 0/15/30/45 labels -------------------------------------------
  p.setFont(lf);
  p.setPen(DashParts::muted());
  const QPair<qreal, QString> labels[] = {
      {0.0, QStringLiteral("0")}, {90.0, QStringLiteral("15")},
      {180.0, QStringLiteral("30")}, {270.0, QStringLiteral("45")}};
  for (const auto &[deg, txt] : labels) {
    const qreal rad = qDegreesToRadians(deg);
    const QPointF pt(c.x() + rLabel * qSin(rad),
                     c.y() - rLabel * qCos(rad));
    const qreal hw = lfm.horizontalAdvance(txt) / 2.0 + 2;
    p.drawText(QRectF(pt.x() - hw, pt.y() - lfm.height() / 2.0, hw * 2,
                      lfm.height()),
               Qt::AlignCenter, txt);
  }

  // --- tick marks: 1-min short/thin, 5-min longer --------------------------
  for (int i = 0; i < 60; ++i) {
    const bool major = (i % 5 == 0);
    const qreal rad = qDegreesToRadians(i * 6.0);
    const qreal len = major ? UiScale::dp(8) : UiScale::dp(4);
    const QPointF outer(c.x() + rTick * qSin(rad), c.y() - rTick * qCos(rad));
    const QPointF inner(c.x() + (rTick - len) * qSin(rad),
                        c.y() - (rTick - len) * qCos(rad));
    p.setPen(QPen(tickCol, major ? UiScale::dp(1.4) : UiScale::dp(1),
                  Qt::SolidLine, Qt::RoundCap));
    p.drawLine(outer, inner);
  }

  // --- track + value arc ---------------------------------------------------
  const int sw = UiScale::dp(6);
  const QRectF arcRect(c.x() - rArc, c.y() - rArc, 2 * rArc, 2 * rArc);
  QColor track = DashParts::trackFill();
  track.setAlpha(qMax(track.alpha(), 40));
  p.setPen(QPen(track, sw, Qt::SolidLine, Qt::FlatCap));
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(arcRect);
  const double frac = qBound(0.0, m_valueMin / 60.0, 1.0);
  if (frac > 0.001) {
    p.setPen(QPen(acc, sw, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(arcRect, 90 * 16, -qRound(frac * 360 * 16));
  }

  // --- knob handle at the arc end ------------------------------------------
  const qreal ang = qDegreesToRadians(frac * 360.0);
  const QPointF hp(c.x() + rArc * qSin(ang), c.y() - rArc * qCos(ang));
  const qreal hr = UiScale::dp(8) * m_handleScale;
  QColor hFill = BlopTheme::instance().isDark() ? QColor(0x26, 0x26, 0x26)
                                              : QColor(Qt::white);
  p.setPen(QPen(acc, UiScale::dp(2)));
  p.setBrush(hFill);
  p.drawEllipse(hp, hr, hr);
  p.setPen(Qt::NoPen);
  p.setBrush(acc);
  p.drawEllipse(hp, UiScale::dp(2), UiScale::dp(2));

  // --- center: phase label above, time centered -----------------------------
  QFont tf = font();
  tf.setPixelSize(26);
  tf.setWeight(QFont::Bold);
  tf.setLetterSpacing(QFont::AbsoluteSpacing, -0.6);
  const QFontMetrics tm(tf);
  const qreal tTop = c.y() - tm.height() / 2.0;
  if (!m_phase.isEmpty()) {
    QFont pf = font();
    pf.setPixelSize(10);
    pf.setWeight(QFont::Medium);
    pf.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
    const QFontMetrics pm(pf);
    p.setFont(pf);
    p.setPen(DashParts::muted());
    p.drawText(QRectF(0, tTop - pm.height() - UiScale::dp(2), width(),
                      pm.height()),
               Qt::AlignHCenter, m_phase.toUpper());
  }
  p.setFont(tf);
  p.setPen(DashParts::ink());
  p.drawText(QRectF(0, tTop, width(), tm.height()), Qt::AlignHCenter, m_time);
}

// -------------------------------------------------------------- MonthGrid ---

MonthGrid::MonthGrid(QWidget *parent) : QWidget(parent) {
  // Preferred height: exactly header + 6 rows — the caller gives extra space
  // to the event list (stacked) or stretches us (side-by-side).
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  setMinimumHeight(minimumSizeHint().height());
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

QSize MonthGrid::sizeHint() const {
  // Mo–So header (22dp) + 6 week rows at ~24dp each.
  return QSize(UiScale::dp(7 * 36), UiScale::dp(22) + 6 * UiScale::dp(24));
}

QSize MonthGrid::minimumSizeHint() const { return sizeHint(); }

void MonthGrid::setMonth(const QDate &anyDayInMonth) {
  m_month = QDate(anyDayInMonth.year(), anyDayInMonth.month(), 1);
  update();
}

void MonthGrid::setSelected(const QDate &d) {
  m_selected = d;
  update();
}

void MonthGrid::setEventDots(const QHash<QDate, QVector<QColor>> &dots) {
  m_dots = dots;
  update();
}

void MonthGrid::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  static const char *kDays[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  const int headerH = UiScale::dp(22);
  const qreal cellW = width() / 7.0;
  const qreal cellH = (height() - headerH) / 6.0;
  if (cellW <= 0 || cellH <= 0)
    return;

  QFont wf = font();
  wf.setPixelSize(9);
  wf.setWeight(QFont::DemiBold);
  p.setFont(wf);
  p.setPen(DashParts::muted());
  for (int i = 0; i < 7; ++i) {
    p.drawText(QRectF(i * cellW, 0, cellW, headerH), Qt::AlignCenter,
               QString::fromLatin1(kDays[i]));
  }

  const QDate today = QDate::currentDate();
  // First grid day = Monday of the week containing the 1st.
  const QDate first = m_month.addDays(1 - m_month.dayOfWeek());
  const QColor acc = DashParts::accent();
  QFont nf = font();
  nf.setPixelSize(11);
  for (int row = 0; row < 6; ++row) {
    for (int col = 0; col < 7; ++col) {
      const QDate d = first.addDays(row * 7 + col);
      const QRectF cell(col * cellW, headerH + row * cellH, cellW, cellH);
      // Circle must leave room for the dots row below it in compact cells.
      const qreal d2 = qMin<qreal>(
          qMin<qreal>(cellW, UiScale::dp(24)),
          cellH - UiScale::dp(9));
      const QRectF circ(cell.center().x() - d2 / 2,
                        cell.top() + UiScale::dp(1), d2, d2);
      const bool isToday = (d == today);
      const bool isSel = (d == m_selected);
      const bool inMonth = (d.month() == m_month.month());
      p.setFont(nf);
      if (isToday) {
        p.setPen(Qt::NoPen);
        p.setBrush(acc);
        p.drawEllipse(circ);
        p.setPen(QColor(0x13, 0x13, 0x13));
      } else {
        if (isSel) {
          p.setPen(QPen(acc, UiScale::dp(2)));
          p.setBrush(Qt::NoBrush);
          p.drawEllipse(circ);
        }
        p.setPen(inMonth ? QPen(DashParts::ink()) : QPen(DashParts::muted()));
      }
      p.drawText(circ, Qt::AlignCenter, QString::number(d.day()));
      // Dots under the number.
      const auto dots = m_dots.value(d);
      if (!dots.isEmpty()) {
        const qreal dd = UiScale::dp(4);
        const int n = qMin(3, dots.size());
        const qreal total = n * dd + (n - 1) * UiScale::dp(2);
        qreal x = cell.center().x() - total / 2;
        const qreal y = circ.bottom() + UiScale::dp(3);
        for (int i = 0; i < n; ++i) {
          p.setPen(Qt::NoPen);
          p.setBrush(dots[i]);
          p.drawEllipse(QRectF(x, y, dd, dd));
          x += dd + UiScale::dp(2);
        }
      }
    }
  }
}

void MonthGrid::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() != Qt::LeftButton) {
    QWidget::mouseReleaseEvent(event);
    return;
  }
  const int headerH = UiScale::dp(22);
  const qreal cellW = width() / 7.0;
  const qreal cellH = (height() - headerH) / 6.0;
  if (event->pos().y() < headerH || cellW <= 0 || cellH <= 0)
    return;
  const int col = int(event->pos().x() / cellW);
  const int row = int((event->pos().y() - headerH) / cellH);
  if (col < 0 || col > 6 || row < 0 || row > 5)
    return;
  const QDate first = m_month.addDays(1 - m_month.dayOfWeek());
  emit dayPicked(first.addDays(row * 7 + col));
}

// --------------------------------------------------------------- WeekGrid ---

namespace {
constexpr int kWeekStartHour = 7;
constexpr int kWeekEndHour = 22;
}

WeekGrid::WeekGrid(QWidget *parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_timer = new QTimer(this);
  m_timer->setInterval(60000);
  connect(m_timer, &QTimer::timeout, this, [this]() {
    if (isVisible())
      update();
  });
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { update(); });
}

int WeekGrid::headerH() const { return UiScale::dp(24); }
int WeekGrid::allDayH() const {
  int n = 0;
  for (const auto &e : m_events)
    if (e.allDay)
      ++n;
  return n > 0 ? UiScale::dp(20) * qMin(n, 3) + UiScale::dp(4) : 0;
}

void WeekGrid::setWeek(const QDate &monday) {
  m_monday = monday;
  update();
}

void WeekGrid::setEvents(const QVector<CalendarEvent> &events) {
  m_events = events;
  const int hourH = UiScale::dp(44);
  setFixedHeight(headerH() + allDayH() +
                 (kWeekEndHour - kWeekStartHour) * hourH);
  update();
}

int WeekGrid::nowLineY() const {
  const QDate today = QDate::currentDate();
  int col = -1;
  for (int i = 0; i < 7; ++i)
    if (m_monday.addDays(i) == today)
      col = i;
  if (col < 0)
    return -1;
  const int min = QTime::currentTime().hour() * 60 +
                  QTime::currentTime().minute();
  const int rel = min - kWeekStartHour * 60;
  const int hourH = UiScale::dp(44);
  return headerH() + allDayH() + qBound(0, rel * hourH / 60,
                                        (kWeekEndHour - kWeekStartHour) * hourH);
}

void WeekGrid::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  m_hit.clear();
  const int axisW = UiScale::dp(40);
  const qreal colW = (width() - axisW) / 7.0;
  if (colW <= 0)
    return;
  const int hh = headerH();
  const int ah = allDayH();
  const int hourH = UiScale::dp(44);
  const QDate today = QDate::currentDate();
  const QColor acc = DashParts::accent();

  // Day headers (weekday letter + date, today highlighted).
  QFont hf = font();
  hf.setPixelSize(10);
  hf.setWeight(QFont::DemiBold);
  for (int i = 0; i < 7; ++i) {
    const QDate d = m_monday.addDays(i);
    const QRectF hd(axisW + i * colW, 0, colW, hh);
    const bool isToday = d == today;
    p.setFont(hf);
    p.setPen(isToday ? acc : DashParts::muted());
    p.drawText(hd, Qt::AlignCenter,
               QLocale().toString(d, QStringLiteral("ddd d.")));
    if (isToday) {
      p.setPen(QPen(acc, 1));
      p.drawLine(QPointF(hd.left() + UiScale::dp(6), hd.bottom() - 1),
                 QPointF(hd.right() - UiScale::dp(6), hd.bottom() - 1));
    }
  }

  // All-day strip.
  int adY = hh;
  if (ah > 0) {
    int row = 0;
    for (const auto &e : m_events) {
      if (!e.allDay || row >= 3)
        continue;
      const int c = int(m_monday.daysTo(e.start.date()));
      if (c < 0 || c > 6)
        continue;
      QColor c2 = e.color.isEmpty() ? acc : QColor(e.color);
      c2.setAlphaF(0.85);
      const QRectF r(axisW + c * colW + 1, adY + row * UiScale::dp(20),
                     colW - 2, UiScale::dp(18));
      p.setPen(Qt::NoPen);
      p.setBrush(c2);
      p.drawRoundedRect(r, UiScale::dp(4), UiScale::dp(4));
      QFont ef = font();
      ef.setPixelSize(10);
      p.setFont(ef);
      p.setPen(Qt::white);
      p.drawText(r.adjusted(UiScale::dp(5), 0, -UiScale::dp(2), 0),
                 Qt::AlignVCenter | Qt::AlignLeft,
                 fontMetrics().elidedText(
                     e.title.isEmpty() ? QStringLiteral("Termin") : e.title,
                     Qt::ElideRight, int(r.width()) - UiScale::dp(7)));
      m_hit.append({r.toRect(), e.id});
      ++row;
    }
    adY += ah;
  }

  // Hour grid.
  QFont hf2 = font();
  hf2.setPixelSize(9);
  p.setFont(hf2);
  for (int h = kWeekStartHour; h <= kWeekEndHour; ++h) {
    const qreal y = adY + (h - kWeekStartHour) * hourH;
    p.setPen(QPen(DashParts::trackFill(), 1));
    p.drawLine(QPointF(axisW, y), QPointF(width(), y));
    if (h < kWeekEndHour) {
      p.setPen(DashParts::muted());
      p.drawText(QRectF(0, y - UiScale::dp(6), axisW - UiScale::dp(6),
                        UiScale::dp(12)),
                 Qt::AlignRight | Qt::AlignVCenter,
                 QStringLiteral("%1:00").arg(h));
    }
  }
  // Column separators.
  p.setPen(QPen(DashParts::trackFill(), 1));
  for (int i = 0; i <= 7; ++i) {
    const qreal x = axisW + i * colW;
    p.drawLine(QPointF(x, adY), QPointF(x, height()));
  }

  // Timed events.
  QFont ef = font();
  ef.setPixelSize(10);
  QFont tf = font();
  tf.setPixelSize(9);
  for (const auto &e : m_events) {
    if (e.allDay || !e.start.isValid())
      continue;
    const int c = int(m_monday.daysTo(e.start.date()));
    if (c < 0 || c > 6)
      continue;
    const int sMin = e.start.time().hour() * 60 + e.start.time().minute();
    int eMin = sMin + 30;
    if (e.end.isValid() && e.end.date() == e.start.date())
      eMin = e.end.time().hour() * 60 + e.end.time().minute();
    const qreal y0 = adY + (sMin - kWeekStartHour * 60) * hourH / 60.0;
    const qreal y1 =
        qMax(y0 + UiScale::dp(16),
             adY + qreal(eMin - kWeekStartHour * 60) * hourH / 60.0);
    QColor c2 = e.color.isEmpty() ? acc : QColor(e.color);
    c2.setAlphaF(0.85);
    const QRectF r(axisW + c * colW + 1, y0, colW - 2, y1 - y0);
    p.setPen(Qt::NoPen);
    p.setBrush(c2);
    p.drawRoundedRect(r, UiScale::dp(4), UiScale::dp(4));
    const QRectF textR = r.adjusted(UiScale::dp(4), UiScale::dp(2),
                                  -UiScale::dp(3), -UiScale::dp(2));
    p.setFont(ef);
    p.setPen(Qt::white);
    p.drawText(textR, Qt::AlignTop | Qt::AlignLeft,
               fontMetrics().elidedText(
                   e.title.isEmpty() ? QStringLiteral("Termin") : e.title,
                   Qt::ElideRight, int(textR.width())));
    if (r.height() > UiScale::dp(26)) {
      p.setFont(tf);
      QColor wt(255, 255, 255, 210);
      p.setPen(wt);
      p.drawText(
          textR.adjusted(0, UiScale::dp(13), 0, 0),
          Qt::AlignTop | Qt::AlignLeft,
          QStringLiteral("%1 – %2")
              .arg(e.start.time().toString(QStringLiteral("HH:mm")),
                   e.end.isValid()
                       ? e.end.time().toString(QStringLiteral("HH:mm"))
                       : QString()));
    }
    m_hit.append({r.toRect(), e.id});
  }

  // Now-line on today.
  const int ny = nowLineY();
  if (ny >= 0) {
    int col = 0;
    for (int i = 0; i < 7; ++i)
      if (m_monday.addDays(i) == today)
        col = i;
    const qreal x0 = axisW + col * colW;
    p.setPen(QPen(acc, UiScale::dp(2)));
    p.drawLine(QPointF(x0, ny), QPointF(x0 + colW, ny));
    p.setPen(Qt::NoPen);
    p.setBrush(acc);
    p.drawEllipse(QPointF(x0, ny), UiScale::dp(3), UiScale::dp(3));
  }
}

void WeekGrid::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    for (const auto &h : m_hit) {
      if (h.first.contains(event->pos())) {
        emit eventPicked(h.second);
        return;
      }
    }
  }
  QWidget::mouseReleaseEvent(event);
}

void WeekGrid::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  if (m_timer && !m_timer->isActive())
    m_timer->start();
}

void WeekGrid::hideEvent(QHideEvent *event) {
  QWidget::hideEvent(event);
  if (m_timer)
    m_timer->stop();
}

// -------------------------------------------------------------- AgendaList ---

namespace {

/// One agenda row: time · colored bar · title · muted location.
class AgendaRow : public QWidget {
public:
  explicit AgendaRow(const CalendarEvent &ev, QWidget *parent = nullptr)
      : QWidget(parent) {
    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, UiScale::dp(5), 0, UiScale::dp(5));
    lay->setSpacing(UiScale::dp(8));
    setCursor(Qt::PointingHandCursor);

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
    bar->setMinimumHeight(UiScale::dp(26));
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
    title->setStyleSheet(
        QStringLiteral("color: %1; font-size: 12px; font-weight: 550;"
                       "background: transparent;")
            .arg(DashParts::inkCss()));
    colLay->addWidget(title);
    if (!ev.location.isEmpty()) {
      auto *loc = new QLabel(ev.location, col);
      loc->setStyleSheet(
          QStringLiteral("color: %1; font-size: 11px; background: transparent;")
              .arg(DashParts::mutedCss()));
      colLay->addWidget(loc);
    } else if (!ev.allDay && ev.end.isValid()) {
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

AgendaList::AgendaList(QWidget *parent) : QWidget(parent) {
  auto *lay = new QVBoxLayout(this);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);
}

void AgendaList::setStart(const QDate &start, int days) {
  auto *lay = qobject_cast<QVBoxLayout *>(layout());
  while (QLayoutItem *it = lay->takeAt(0)) {
    if (it->widget())
      delete it->widget();
    delete it;
  }
  const QDate today = QDate::currentDate();
  int shownDays = 0;
  for (int i = 0; i < days; ++i) {
    const QDate d = start.addDays(i);
    auto events = CalendarService::instance().eventsForDay(d);
    if (events.isEmpty())
      continue;
    ++shownDays;
    QString head;
    if (d == today)
      head = QStringLiteral("Heute");
    else if (d == today.addDays(1))
      head = QStringLiteral("Morgen");
    else
      head = QLocale().toString(d, QStringLiteral("ddd, d. MMM"));
    auto *hdr = new QLabel(head, this);
    hdr->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 11px; font-weight: 700; letter-spacing: 0.5px;"
        "background: transparent; padding-top: %2px;")
                           .arg(DashParts::mutedCss())
                           .arg(UiScale::dp(shownDays > 1 ? 8 : 2)));
    lay->addWidget(hdr);
    QVector<CalendarEvent> allDay, timed;
    for (const auto &e : events)
      (e.allDay ? allDay : timed).append(e);
    std::sort(timed.begin(), timed.end(),
              [](const CalendarEvent &a, const CalendarEvent &b) {
                return a.start < b.start;
              });
    for (const auto &e : allDay + timed) {
      auto *row = new AgendaRow(e, this);
      row->installEventFilter(this);
      row->setProperty("dashEventId", e.id);
      lay->addWidget(row);
    }
  }
  if (shownDays == 0) {
    auto *empty = new QLabel(
        QStringLiteral("Keine Termine in den nächsten 7 Tagen."), this);
    empty->setStyleSheet(
        QStringLiteral("color: %1; font-size: 13px; background: transparent;")
            .arg(DashParts::mutedCss()));
    lay->addWidget(empty);
  }
  lay->addStretch(1);
}

bool AgendaList::eventFilter(QObject *watched, QEvent *event) {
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
