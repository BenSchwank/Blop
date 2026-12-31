#include "calendardayview.h"

#include "blop_modal.h"
#include "blop_dialogs.h"
#include "blop_inwindow_menu.h"
#include "blop_theme.h"
#include "blopmotionfx.h"
#include "bloplocale.h"
#include "blopoverlaystyle.h"
#include "blopstyle.h"
#include "calendareventeditor.h"
#include "uiscale.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCalendarWidget>
#include <QColor>
#include <QCoreApplication>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace {
constexpr int kDayStartHour = 6;
constexpr int kDayEndHour = 22;
constexpr int kHourPxCompact = 36;
constexpr int kHourPxFull = 52;

QString ink() { return BlopTheme::textPrimary().name(); }
QString muted() { return BlopTheme::textSecondary().name(); }
QString accent() { return BlopStyle::accent().name(); }
QString accentHover() { return BlopTheme::accentHover().name(QColor::HexRgb); }
QString cardBg() {
  const QColor c = BlopTheme::accentPrimary();
  return QStringLiteral("rgba(%1,%2,%3,%4)")
      .arg(c.red())
      .arg(c.green())
      .arg(c.blue())
      .arg(BlopTheme::instance().isDark() ? QStringLiteral("0.18")
                                          : QStringLiteral("0.10"));
}
QString hairline() {
  return BlopTheme::instance().isDark()
             ? QStringLiteral("rgba(255,255,255,0.10)")
             : QStringLiteral("rgba(55,53,47,0.09)");
}

QString sheetFill() { return BlopOverlay::css(BlopOverlay::cardColor()); }

QString slimScrollQss() {
  const QString handle = BlopTheme::instance().isDark()
                             ? QStringLiteral("rgba(255,255,255,0.2)")
                             : QStringLiteral("rgba(0,0,0,0.2)");
  const QString hover = BlopTheme::instance().isDark()
                            ? QStringLiteral("rgba(255,255,255,0.35)")
                            : QStringLiteral("rgba(0,0,0,0.35)");
  return QStringLiteral(
             "QScrollBar:vertical { background: transparent; width: 6px; margin: 0px; }"
             "QScrollBar::handle:vertical { background: %1; min-height: 30px; border-radius: 3px; }"
             "QScrollBar::handle:vertical:hover { background: %2; }"
             "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
             "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }")
      .arg(handle, hover);
}

QString formatWhen(const CalendarEvent &e) {
  if (e.allDay)
    return QStringLiteral("Ganztägig");
  const QString a = e.start.toString(QStringLiteral("HH:mm"));
  if (!e.end.isValid())
    return a;
  if (e.end.date() != e.start.date())
    return QStringLiteral("%1 → %2")
        .arg(e.start.toString(QStringLiteral("dd.MM. HH:mm")),
             e.end.toString(QStringLiteral("dd.MM. HH:mm")));
  return QStringLiteral("%1 – %2").arg(a, e.end.toString(QStringLiteral("HH:mm")));
}
} // namespace

CalendarDayView::CalendarDayView(QWidget *parent) : QWidget(parent) {
  m_date = QDate::currentDate();
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(UiScale::dp(6));

  // Quiet mode row: current view + ⋯ (no fat segment chips).
  m_modeBar = new QWidget(this);
  auto *modeLay = new QHBoxLayout(m_modeBar);
  modeLay->setContentsMargins(0, 0, 0, 0);
  modeLay->setSpacing(UiScale::dp(4));

  m_modeLabel = new QLabel(modeLabel(Mode::Day), m_modeBar);
  m_modeLabel->setCursor(Qt::PointingHandCursor);
  m_modeLabel->setToolTip(QStringLiteral("Ansicht wechseln"));
  m_modeLabel->installEventFilter(this);
  m_modeLabel->setStyleSheet(
      QStringLiteral("color: %1; font-size: 12px; font-weight: 500;"
                     "background: transparent;")
          .arg(muted()));
  modeLay->addWidget(m_modeLabel, 0, Qt::AlignVCenter);

  m_btnAdd = new QPushButton(QStringLiteral("＋ Termin"), m_modeBar);
  m_btnAdd->setCursor(Qt::PointingHandCursor);
  m_btnAdd->setFlat(true);
  connect(m_btnAdd, &QPushButton::clicked, this, [this]() {
    requestCreate(QDateTime(m_date, QTime(9, 0)));
  });
  modeLay->addWidget(m_btnAdd, 0, Qt::AlignVCenter);
  modeLay->addStretch(1);

  // Full calendar only — compact board uses the mode label as the control.
  m_btnModeMore = new QPushButton(QStringLiteral("⋯"), m_modeBar);
  m_btnModeMore->setCursor(Qt::PointingHandCursor);
  m_btnModeMore->setFlat(true);
  m_btnModeMore->setFixedSize(UiScale::dp(28), UiScale::dp(28));
  m_btnModeMore->setToolTip(QStringLiteral("Ansicht"));
  connect(m_btnModeMore, &QPushButton::clicked, this,
          &CalendarDayView::showModeMenu);
  modeLay->addWidget(m_btnModeMore, 0, Qt::AlignVCenter);
  root->addWidget(m_modeBar);

  m_btnGoogle = new QPushButton(this);
  m_btnGoogle->setCursor(Qt::PointingHandCursor);
  m_btnGoogle->setFlat(true);
  m_btnGoogle->setMinimumHeight(UiScale::dp(24));
  connect(m_btnGoogle, &QPushButton::clicked, this, [this]() {
    if (CalendarService::instance().hasGoogleAccess()) {
      CalendarService::instance().disconnectGoogle();
    } else {
      CalendarService::instance().connectGoogle();
    }
    refreshGoogleButton();
  });
  root->addWidget(m_btnGoogle, 0, Qt::AlignLeft);

  m_navBar = new QWidget(this);
  auto *hdr = new QHBoxLayout(m_navBar);
  hdr->setContentsMargins(0, 0, 0, 0);
  hdr->setSpacing(UiScale::dp(6));
  auto *btnPrev = new QPushButton(QStringLiteral("‹"), m_navBar);
  auto *btnNext = new QPushButton(QStringLiteral("›"), m_navBar);
  auto *btnToday = new QPushButton(QStringLiteral("Heute"), m_navBar);
  btnPrev->setObjectName(QStringLiteral("CalPrev"));
  btnNext->setObjectName(QStringLiteral("CalNext"));
  btnToday->setObjectName(QStringLiteral("CalToday"));
  m_btnAdd->setObjectName(QStringLiteral("CalAdd"));
  for (QPushButton *b : {btnPrev, btnNext, btnToday}) {
    b->setFlat(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(BlopStyle::quietIconButtonQss());
    b->setMinimumSize(UiScale::dp(36), UiScale::dp(32));
  }
  m_dateLabel = new QLabel(m_navBar);
  m_dateLabel->setAlignment(Qt::AlignCenter);
  m_dateLabel->setWordWrap(true);
  hdr->addWidget(btnPrev, 0);
  hdr->addWidget(m_dateLabel, 1);
  hdr->addWidget(btnToday, 0);
  hdr->addWidget(btnNext, 0);
  root->addWidget(m_navBar);

  connect(&CalendarService::instance(), &CalendarService::eventsChanged, this,
          [this]() {
            refreshGoogleButton();
            refresh();
          });
  refreshGoogleButton();

  connect(btnPrev, &QPushButton::clicked, this, [this]() {
    if (m_mode == Mode::Week)
      setDate(m_date.addDays(-7));
    else if (m_mode == Mode::Month)
      setDate(m_date.addMonths(-1));
    else
      setDate(m_date.addDays(-1));
  });
  connect(btnNext, &QPushButton::clicked, this, [this]() {
    if (m_mode == Mode::Week)
      setDate(m_date.addDays(7));
    else if (m_mode == Mode::Month)
      setDate(m_date.addMonths(1));
    else
      setDate(m_date.addDays(1));
  });
  connect(btnToday, &QPushButton::clicked, this,
          [this]() { setDate(QDate::currentDate()); });

  m_stack = new QStackedWidget(this);
  m_stack->setStyleSheet(
      QStringLiteral("QStackedWidget { background: transparent; border: none; }"));

  auto styleScroll = [](QScrollArea *sa, QWidget *host) {
    sa->setAttribute(Qt::WA_StyledBackground, true);
    sa->setFrameShape(QFrame::NoFrame);
    sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sa->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"));
    if (sa->viewport()) {
      sa->viewport()->setAutoFillBackground(false);
      sa->viewport()->setStyleSheet(
          QStringLiteral("background: transparent;"));
    }
    if (host) {
      host->setAttribute(Qt::WA_StyledBackground, true);
      host->setStyleSheet(QStringLiteral("background: transparent;"));
    }
  };

  // --- Tag (agenda + timeline) ---
  m_dayPage = new QWidget(m_stack);
  auto *dayRoot = new QVBoxLayout(m_dayPage);
  dayRoot->setContentsMargins(0, 0, 0, 0);
  dayRoot->setSpacing(UiScale::dp(6));
  auto *agendaHost = new QWidget(m_dayPage);
  m_dayAgendaLay = new QVBoxLayout(agendaHost);
  m_dayAgendaLay->setContentsMargins(0, 0, 0, 0);
  m_dayAgendaLay->setSpacing(UiScale::dp(4));
  dayRoot->addWidget(agendaHost, 0);

  m_dayScroll = new QScrollArea(m_dayPage);
  m_dayScroll->setWidgetResizable(false);
  m_timeline = new QWidget;
  m_timeline->setObjectName(QStringLiteral("CalDayTimeline"));
  m_timeline->setAttribute(Qt::WA_StyledBackground, true);
  m_timeline->setStyleSheet(
      QStringLiteral("QWidget#CalDayTimeline { background: transparent; }"));
  m_dayScroll->setWidget(m_timeline);
  m_dayScroll->viewport()->installEventFilter(this);
  styleScroll(m_dayScroll, m_timeline);
  dayRoot->addWidget(m_dayScroll, 1);
  m_stack->addWidget(m_dayPage);

  // --- Woche ---
  m_weekScroll = new QScrollArea(m_stack);
  m_weekScroll->setWidgetResizable(true);
  m_weekHost = new QWidget;
  m_weekLay = new QVBoxLayout(m_weekHost);
  m_weekLay->setContentsMargins(0, 0, 0, 0);
  m_weekLay->setSpacing(UiScale::dp(8));
  m_weekLay->addStretch(1);
  m_weekScroll->setWidget(m_weekHost);
  styleScroll(m_weekScroll, m_weekHost);
  m_stack->addWidget(m_weekScroll);

  // --- Monat ---
  auto *monthPage = new QWidget(m_stack);
  auto *monthLay = new QVBoxLayout(monthPage);
  monthLay->setContentsMargins(0, 0, 0, 0);
  monthLay->setSpacing(UiScale::dp(8));
  m_monthCal = new QCalendarWidget(monthPage);
  m_monthCal->setGridVisible(false);
  m_monthCal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
  m_monthCal->setNavigationBarVisible(false);
  m_monthCal->setSelectedDate(m_date);
  connect(m_monthCal, &QCalendarWidget::clicked, this,
          [this](const QDate &d) { setDate(d); });
  monthLay->addWidget(m_monthCal, 0);
  m_monthListScroll = new QScrollArea(monthPage);
  m_monthListScroll->setWidgetResizable(true);
  m_monthListScroll->setFrameShape(QFrame::NoFrame);
  m_monthListScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_monthListScroll->setStyleSheet(
      QStringLiteral("QScrollArea { background: transparent; border: none; }"));
  m_monthListHost = new QWidget;
  m_monthListLay = new QVBoxLayout(m_monthListHost);
  m_monthListLay->setContentsMargins(0, 0, 0, 0);
  m_monthListLay->setSpacing(UiScale::dp(6));
  m_monthListLay->addStretch(1);
  m_monthListScroll->setWidget(m_monthListHost);
  monthLay->addWidget(m_monthListScroll, 1);
  m_stack->addWidget(monthPage);

  root->addWidget(m_stack, 1);

  buildOverlayHeader();

  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          &CalendarDayView::refresh);

  setMode(Mode::Day);
  applyCompactChrome();
}

CalendarDayView::~CalendarDayView() {
  // QCalendarWidget owns an internal QAbstractItemView whose model is a
  // sibling. During parent-tree teardown (~BlopModal after the overlay
  // close control) the model can die first; ~QAbstractItemView then
  // disconnects from the freed model and SIGSEGVs. Detach while both
  // objects are still alive.
  disconnect(&BlopTheme::instance(), nullptr, this, nullptr);
  disconnect(&CalendarService::instance(), nullptr, this, nullptr);
  if (!m_monthCal)
    return;
  const QList<QAbstractItemView *> views =
      m_monthCal->findChildren<QAbstractItemView *>();
  for (QAbstractItemView *view : views) {
    if (view)
      view->setModel(nullptr);
  }
}

QString CalendarDayView::modeLabel(Mode mode) {
  switch (mode) {
  case Mode::Week:
    return QStringLiteral("Woche");
  case Mode::Month:
    return QStringLiteral("Monat");
  case Mode::Day:
  default:
    return QStringLiteral("Tag");
  }
}

void CalendarDayView::syncModeLabel() {
  if (m_modeLabel) {
    // Compact: label is the only view control — hint with a quiet caret.
    const QString base = modeLabel(m_mode);
    m_modeLabel->setText(m_compact ? base + QStringLiteral(" ▾") : base);
  }
  if (m_segDay)
    m_segDay->setChecked(m_mode == Mode::Day);
  if (m_segWeek)
    m_segWeek->setChecked(m_mode == Mode::Week);
  if (m_segMonth)
    m_segMonth->setChecked(m_mode == Mode::Month);
}

void CalendarDayView::showModeMenu() {
  QWidget *anchor = m_btnModeMore && m_btnModeMore->isVisible()
                        ? static_cast<QWidget *>(m_btnModeMore)
                        : static_cast<QWidget *>(m_modeLabel);
  if (!anchor)
    return;
  QList<BlopInWindowMenu::Item> items;
  const Mode modes[] = {Mode::Day, Mode::Week, Mode::Month};
  for (Mode m : modes) {
    BlopInWindowMenu::Item it;
    it.label = modeLabel(m);
    it.handler = [this, m]() { setMode(m); };
    it.checkable = true;
    it.checked = (m == m_mode);
    items.push_back(it);
  }
  BlopInWindowMenu::Item sep;
  sep.separator = true;
  items.push_back(sep);
  const bool linked = CalendarService::instance().hasGoogleAccess();
  BlopInWindowMenu::Item google;
  google.label = linked ? QStringLiteral("Google trennen")
                        : QStringLiteral("Google verbinden");
  google.glyph = QStringLiteral("cloud");
  google.handler = [this]() {
         if (CalendarService::instance().hasGoogleAccess())
           CalendarService::instance().disconnectGoogle();
         else
           CalendarService::instance().connectGoogle();
         refreshGoogleButton();
       };
  items.push_back(google);
  BlopInWindowMenu::show(
      this, anchor->mapToGlobal(QPoint(0, anchor->height())), items);
}

void CalendarDayView::requestCreate(const QDateTime &presetStart) {
  CalendarEvent draft;
  if (!CalendarEventEditor::promptNew(this, presetStart, &draft))
    return;
  CalendarService::instance().createEvent(draft.title, draft.start, draft.end,
                                          draft.allDay, draft.location,
                                          draft.color);
  refresh();
}

void CalendarDayView::setCompact(bool on) {
  if (m_compact == on) {
    applyCompactChrome();
    return;
  }
  m_compact = on;
  applyCompactChrome();
  rebuildAll();
}

void CalendarDayView::buildOverlayHeader() {
  auto *root = qobject_cast<QVBoxLayout *>(layout());
  if (!root)
    return;
  m_overlayHeader = new QWidget(this);
  m_overlayHeader->setObjectName(QStringLiteral("CalOverlayHeader"));
  auto *col = new QVBoxLayout(m_overlayHeader);
  col->setContentsMargins(0, 0, 0, 0);
  col->setSpacing(UiScale::dp(12));

  auto *row1 = new QHBoxLayout();
  row1->setContentsMargins(0, 0, 0, 0);
  row1->setSpacing(UiScale::dp(8));
  auto *title = new QLabel(QStringLiteral("Kalender"), m_overlayHeader);
  title->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 18px; font-weight: 700; background: transparent;")
                            .arg(ink()));
  row1->addWidget(title, 0, Qt::AlignVCenter);

  auto *seg = new QWidget(m_overlayHeader);
  seg->setObjectName(QStringLiteral("CalViewSegment"));
  auto *segLay = new QHBoxLayout(seg);
  segLay->setContentsMargins(UiScale::dp(3), UiScale::dp(3), UiScale::dp(3),
                             UiScale::dp(3));
  segLay->setSpacing(0);
  auto *group = new QButtonGroup(seg);
  group->setExclusive(true);
  const struct {
    const char *label;
    Mode mode;
    QPushButton **slot;
  } segs[] = {{"Tag", Mode::Day, &m_segDay},
              {"Woche", Mode::Week, &m_segWeek},
              {"Monat", Mode::Month, &m_segMonth}};
  for (const auto &s : segs) {
    auto *b = new QPushButton(QString::fromUtf8(s.label), seg);
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedHeight(UiScale::dp(26));
    group->addButton(b);
    *s.slot = b;
    const Mode mode = s.mode;
    connect(b, &QPushButton::clicked, this, [this, mode]() { setMode(mode); });
    segLay->addWidget(b);
  }
  if (m_segDay)
    m_segDay->setChecked(true);
  row1->addWidget(seg, 0, Qt::AlignVCenter);
  row1->addStretch(1);

  m_btnOverlayGoogle = new QPushButton(m_overlayHeader);
  m_btnOverlayGoogle->setCursor(Qt::PointingHandCursor);
  m_btnOverlayGoogle->setFixedHeight(UiScale::dp(32));
  connect(m_btnOverlayGoogle, &QPushButton::clicked, this, [this]() {
    if (CalendarService::instance().hasGoogleAccess())
      CalendarService::instance().disconnectGoogle();
    else
      CalendarService::instance().connectGoogle();
    refreshGoogleButton();
  });
  row1->addWidget(m_btnOverlayGoogle, 0, Qt::AlignVCenter);

  m_btnOverlayAdd = new QPushButton(QStringLiteral("+ Termin"), m_overlayHeader);
  m_btnOverlayAdd->setCursor(Qt::PointingHandCursor);
  m_btnOverlayAdd->setFixedHeight(UiScale::dp(32));
  connect(m_btnOverlayAdd, &QPushButton::clicked, this, [this]() {
    requestCreate(QDateTime(m_date, QTime(9, 0)));
  });
  row1->addWidget(m_btnOverlayAdd, 0, Qt::AlignVCenter);

  m_btnClose = new QPushButton(QStringLiteral("✕"), m_overlayHeader);
  m_btnClose->setObjectName(QStringLiteral("CalOverlayClose"));
  m_btnClose->setCursor(Qt::PointingHandCursor);
  m_btnClose->setFocusPolicy(Qt::NoFocus);
  const int closeHit = UiScale::dp(BlopStyle::touchTargetMinDp());
  m_btnClose->setFixedSize(closeHit, closeHit);
  connect(m_btnClose, &QPushButton::clicked, this, [this]() {
    if (BlopModal *modal = BlopModal::hostOf(this))
      modal->dismiss();
  });
  row1->addWidget(m_btnClose, 0, Qt::AlignVCenter);
  col->addLayout(row1);

  auto *row2 = new QHBoxLayout();
  row2->setContentsMargins(0, 0, 0, 0);
  row2->setSpacing(UiScale::dp(8));
  m_overlayDate = new QLabel(m_overlayHeader);
  row2->addWidget(m_overlayDate, 0, Qt::AlignVCenter);
  m_emptyBadge = new QLabel(QStringLiteral("Keine Termine an diesem Tag"),
                            m_overlayHeader);
  m_emptyBadge->setStyleSheet(QStringLiteral(
      "color: #9CA3AF; font-size: 12px; font-weight: 500; background: transparent;"));
  row2->addWidget(m_emptyBadge, 0, Qt::AlignVCenter);

  auto *nav = new QWidget(m_overlayHeader);
  auto *navLay = new QHBoxLayout(nav);
  navLay->setContentsMargins(0, 0, 0, 0);
  navLay->setSpacing(UiScale::dp(4));
  auto *prev = new QPushButton(QStringLiteral("‹"), nav);
  auto *today = new QPushButton(QStringLiteral("Heute"), nav);
  auto *next = new QPushButton(QStringLiteral("›"), nav);
  prev->setObjectName(QStringLiteral("CalOverlayPrev"));
  today->setObjectName(QStringLiteral("CalOverlayToday"));
  next->setObjectName(QStringLiteral("CalOverlayNext"));
  for (QPushButton *b : {prev, today, next}) {
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedHeight(UiScale::dp(30));
    if (b == today)
      b->setMinimumWidth(UiScale::dp(64));
    else
      b->setFixedWidth(UiScale::dp(30));
    navLay->addWidget(b);
  }
  connect(prev, &QPushButton::clicked, this, [this]() {
    if (m_mode == Mode::Week)
      setDate(m_date.addDays(-7));
    else if (m_mode == Mode::Month)
      setDate(m_date.addMonths(-1));
    else
      setDate(m_date.addDays(-1));
  });
  connect(next, &QPushButton::clicked, this, [this]() {
    if (m_mode == Mode::Week)
      setDate(m_date.addDays(7));
    else if (m_mode == Mode::Month)
      setDate(m_date.addMonths(1));
    else
      setDate(m_date.addDays(1));
  });
  connect(today, &QPushButton::clicked, this,
          [this]() { setDate(QDate::currentDate()); });
  // Keep day-nav on the left of the date row. The close button sits on the
  // row above; a right-aligned › used to sit under ×, so a low close click
  // advanced the day instead of dismissing the calendar.
  row2->addSpacing(UiScale::dp(8));
  row2->addWidget(nav, 0, Qt::AlignVCenter);
  row2->addStretch(1);
  col->addLayout(row2);

  m_overlayHeader->hide();
  root->insertWidget(0, m_overlayHeader);
}

void CalendarDayView::applyOverlaySheet() {
  const bool full = !m_compact && !m_minimal;
  if (auto *root = qobject_cast<QVBoxLayout *>(layout())) {
    if (full)
      root->setContentsMargins(UiScale::dp(24), UiScale::dp(20), UiScale::dp(24),
                               UiScale::dp(20));
    else
      root->setContentsMargins(0, 0, 0, 0);
  }
  if (m_overlayHeader)
    m_overlayHeader->setVisible(full);
  if (m_modeBar)
    m_modeBar->setVisible(false);
  if (m_btnGoogle)
    m_btnGoogle->setVisible(false);
  if (m_navBar)
    m_navBar->setVisible(m_compact && !m_minimal);

  const QString fill = sheetFill();
  setAttribute(Qt::WA_StyledBackground, true);
  setObjectName(QStringLiteral("CalendarDayView"));
  const bool dark = BlopTheme::instance().isDark();
  if (full) {
    setStyleSheet(QStringLiteral(
                      "QWidget#CalendarDayView { background: %1; }"
                      "QWidget#CalViewSegment {"
                      "  background: %2; border: none; border-radius: 8px;"
                      "}"
                      "QWidget#CalViewSegment QPushButton {"
                      "  color: %5; background: transparent; border: none;"
                      "  border-radius: 6px; padding: 0 10px;"
                      "  font-size: 12px; font-weight: 600;"
                      "}"
                      "QWidget#CalViewSegment QPushButton:checked {"
                      "  color: %3; background: %4;"
                      "}")
                      .arg(fill,
                           dark ? QStringLiteral("#131313")
                                : QStringLiteral("#E5E7EB"),
                           dark ? QStringLiteral("#F3F4F6")
                                : QStringLiteral("#111827"),
                           dark ? QStringLiteral("#2D3340")
                                : QStringLiteral("#FFFFFF"),
                           dark ? QStringLiteral("#9CA3AF")
                                : QStringLiteral("#475569")));
  } else {
    setStyleSheet(QString());
  }

  const QString quiet = QStringLiteral(
                            "QPushButton {"
                            "  color: %1; background: %4;"
                            "  border: 1px solid %2; border-radius: 10px;"
                            "  padding: 0 10px; font-size: 12px; font-weight: 600;"
                            "}"
                            "QPushButton:hover { background: %3; }")
                            .arg(ink(),
                                 BlopOverlay::css(BlopOverlay::borderColor()),
                                 BlopOverlay::css(BlopOverlay::hoverFill()),
                                 BlopOverlay::css(BlopOverlay::inputBg()));
  if (m_btnOverlayGoogle)
    m_btnOverlayGoogle->setStyleSheet(quiet);
  for (const char *name :
       {"CalOverlayPrev", "CalOverlayToday", "CalOverlayNext"}) {
    if (auto *b = m_overlayHeader
                      ? m_overlayHeader->findChild<QPushButton *>(
                            QString::fromLatin1(name))
                      : nullptr) {
      b->setStyleSheet(quiet);
    }
  }
  if (m_btnOverlayAdd) {
    QColor ah = BlopOverlay::accent();
    ah = ah.darker(112);
    m_btnOverlayAdd->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  color: %1; background: %2; border: none;"
        "  border-radius: 10px; padding: 0 14px;"
        "  font-size: 13px; font-weight: 600;"
        "}"
        "QPushButton:hover { background: %3; }")
        .arg(BlopOverlay::css(BlopOverlay::accentText()),
             BlopOverlay::css(BlopOverlay::accent()), BlopOverlay::css(ah)));
  }
  if (m_btnClose) {
    m_btnClose->setStyleSheet(QStringLiteral(
                                  "QPushButton {"
                                  "  color: %1; background: transparent; border: none;"
                                  "  border-radius: 6px; font-size: 14px;"
                                  "}"
                                  "QPushButton:hover { background: %2; }")
                                  .arg(ink(),
                                       dark ? QStringLiteral("rgba(255,255,255,0.08)")
                                            : QStringLiteral("#F3F4F6")));
  }
  if (m_overlayDate) {
    m_overlayDate->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 15px; font-weight: 600; background: transparent;")
                                     .arg(ink()));
  }

  const QString scrollFill = full ? QStringLiteral("background: %1;").arg(fill)
                                  : QStringLiteral("background: transparent;");
  auto paintScroll = [&](QScrollArea *sa) {
    if (!sa)
      return;
    sa->setStyleSheet(QStringLiteral(
                          "QScrollArea { %1 border: none; }"
                          "QScrollArea > QWidget > QWidget { %1 }")
                          .arg(scrollFill));
    if (sa->viewport())
      sa->viewport()->setStyleSheet(scrollFill);
    if (full) {
      sa->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
      if (auto *bar = sa->verticalScrollBar()) {
        bar->setStyleSheet(slimScrollQss());
        bar->setEnabled(true);
      }
    }
  };
  paintScroll(m_dayScroll);
  paintScroll(m_weekScroll);
  paintScroll(m_monthListScroll);
}

void CalendarDayView::applyCompactChrome() {
  if (m_modeBar)
    m_modeBar->setVisible(!m_compact && !m_minimal);
  if (m_modeLabel) {
    m_modeLabel->setStyleSheet(
        QStringLiteral("color: %1; font-size: %2px; font-weight: 500;"
                       "background: transparent;")
            .arg(muted())
            .arg(m_compact ? 12 : 13));
  }
  if (m_btnAdd) {
    const QString pill = QStringLiteral(
        "QPushButton {"
        "  color: %1; font-size: 12px; font-weight: 600;"
        "  background: %2; border: 1px solid %3;"
        "  border-radius: 10px; padding: 0 12px;"
        "  min-height: %4px; max-height: %4px;"
        "}"
        "QPushButton:hover { background: %5; }")
                             .arg(ink(),
                                  BlopOverlay::css(BlopOverlay::inputBg()),
                                  BlopOverlay::css(BlopOverlay::borderColor()),
                                  QString::number(UiScale::dp(30)),
                                  BlopOverlay::css(BlopOverlay::hoverFill()));
    if (m_compact) {
      m_btnAdd->setFlat(false);
      m_btnAdd->setFixedHeight(UiScale::dp(30));
      m_btnAdd->setStyleSheet(pill);
      for (const char *name : {"CalToday", "CalPrev", "CalNext"}) {
        if (auto *b = findChild<QPushButton *>(QLatin1String(name))) {
          b->setFlat(false);
          b->setFixedHeight(UiScale::dp(30));
          b->setStyleSheet(pill);
        }
      }
    } else {
      m_btnAdd->setStyleSheet(BlopTheme::tertiaryButtonQss());
    }
  }
  if (m_btnModeMore) {
    // Board tiles: no second ⋯ — mode label opens the menu.
    m_btnModeMore->setVisible(!m_compact && !m_minimal);
    if (m_compact) {
      const int s = UiScale::dp(26);
      m_btnModeMore->setFixedSize(s, s);
      m_btnModeMore->setStyleSheet(
          QStringLiteral("QPushButton {"
                         "  color: %1; font-size: 16px; font-weight: 600;"
                         "  background: transparent; border: none;"
                         "  border-radius: %2px; padding: 0;"
                         "}"
                         "QPushButton:hover { color: %3; background: %4; }")
              .arg(muted(), QString::number(BlopStyle::radiusMdDp()), ink(),
                   BlopTheme::instance().isDark()
                       ? QStringLiteral("rgba(255,255,255,0.06)")
                       : QStringLiteral("rgba(15,23,42,0.05)")));
    } else {
      const int s = UiScale::dp(BlopStyle::touchTargetMinDp());
      m_btnModeMore->setFixedSize(s, s);
      m_btnModeMore->setStyleSheet(
          BlopStyle::quietIconButtonQss(BlopStyle::radiusMdDp()));
    }
  }
  if (m_btnGoogle) {
    m_btnGoogle->setMinimumHeight(UiScale::dp(m_compact ? 22 : 28));
    refreshGoogleButton();
  }

  // Compact board tiles must not trap wheel / finger scroll — otherwise the
  // dashboard page and rubber-band bounce feel "dead" over the calendar card.
  auto tuneNested = [this](QScrollArea *sa) {
    if (!sa)
      return;
    if (m_compact) {
      sa->setProperty("blopFitContents", true);
      sa->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
      if (auto *bar = sa->verticalScrollBar())
        bar->setEnabled(false);
    } else {
      sa->setProperty("blopFitContents", false);
      sa->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
      if (auto *bar = sa->verticalScrollBar())
        bar->setEnabled(true);
    }
  };
  tuneNested(m_dayScroll);
  tuneNested(m_weekScroll);
  tuneNested(m_monthListScroll);
  applyOverlaySheet();
}

void CalendarDayView::setMinimal(bool on) {
  if (m_minimal == on)
    return;
  m_minimal = on;
  if (m_minimal)
    setMode(Mode::Day);
  if (m_dayScroll)
    m_dayScroll->setVisible(!m_minimal); // tiny tiles: agenda only
  applyOverlaySheet();
  rebuildAll();
}

void CalendarDayView::setMode(Mode mode) {
  if (m_minimal)
    mode = Mode::Day;
  m_mode = mode;
  syncModeLabel();
  if (m_stack)
    m_stack->setCurrentIndex(static_cast<int>(mode));
  if (m_navBar)
    m_navBar->setVisible(m_compact && !m_minimal);
  rebuildAll();
}

void CalendarDayView::setDate(const QDate &date) {
  if (!date.isValid())
    return;
  if (date == m_date) {
    refresh();
    return;
  }
  m_date = date;
  emit dateChanged(m_date);
  refresh();
}

void CalendarDayView::refresh() { rebuildAll(); }

void CalendarDayView::updateChrome() {
  if (m_dateLabel) {
    m_dateLabel->setStyleSheet(
        QStringLiteral(
            "color: %1; font-size: 15px; font-weight: 650; background: transparent;")
            .arg(ink()));
  }
  refreshGoogleButton();
  auto &loc = BlopLocale::instance();
  QString text;
  switch (m_mode) {
  case Mode::Week: {
    const QDate start = m_date.addDays(-(m_date.dayOfWeek() - 1));
    const QDate end = start.addDays(6);
    text = QStringLiteral("%1 – %2")
               .arg(loc.formatDate(start, QStringLiteral("d. MMM")),
                    loc.formatDate(end, QStringLiteral("d. MMM yyyy")));
    break;
  }
  case Mode::Month:
    text = loc.formatDate(m_date, QStringLiteral("MMMM yyyy"));
    break;
  case Mode::Day:
  default:
    text = loc.formatDate(m_date, QStringLiteral("dddd, d. MMMM yyyy"));
    break;
  }
  if (m_dateLabel)
    m_dateLabel->setText(text);
  if (m_overlayDate)
    m_overlayDate->setText(text);
  if (m_emptyBadge) {
    const bool empty =
        m_mode == Mode::Day &&
        CalendarService::instance().eventsForDay(m_date).isEmpty();
    m_emptyBadge->setVisible(!m_compact && !m_minimal && empty);
  }
}

void CalendarDayView::refreshGoogleButton() {
  const bool linked = CalendarService::instance().hasGoogleAccess();
  if (m_btnOverlayGoogle) {
    m_btnOverlayGoogle->setText(linked ? QStringLiteral("Google trennen")
                                       : QStringLiteral("Google Kalender verbinden"));
  }
  if (!m_btnGoogle)
    return;
  m_btnGoogle->setText(linked ? QStringLiteral("Google trennen")
                              : QStringLiteral("Google verbinden"));
  m_btnGoogle->setStyleSheet(
      QStringLiteral("QPushButton {"
                     "  color: %1; font-size: 12px; font-weight: 600;"
                     "  background: transparent; border: none; padding: 4px 6px;"
                     "}"
                     "QPushButton:hover { color: %2; }")
          .arg(accent(), accentHover()));
  // Board tiles keep Google in the ⋯ menu. The overlay has its own button.
  m_btnGoogle->setVisible(false);
}

void CalendarDayView::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  if (m_mode == Mode::Day)
    rebuildDay();
}

void CalendarDayView::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Back) {
    if (BlopModal *modal = BlopModal::hostOf(this)) {
      modal->dismiss();
      event->accept();
      return;
    }
  }
  QWidget::keyPressEvent(event);
}

bool CalendarDayView::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_modeLabel &&
      event->type() == QEvent::MouseButtonRelease) {
    showModeMenu();
    return true;
  }

  // Compact tiles: bubble wheel to the dashboard page scroller so nested
  // day/week lists cannot swallow page scroll + bounce.
  if (m_compact && event->type() == QEvent::Wheel) {
    for (QWidget *p = parentWidget(); p; p = p->parentWidget()) {
      if (auto *sa = qobject_cast<QScrollArea *>(p)) {
        if (sa->property("blopFitContents").toBool())
          continue;
        if (QScrollBar *bar = sa->verticalScrollBar()) {
          if (bar->isEnabled() && bar->maximum() > bar->minimum()) {
            QCoreApplication::sendEvent(sa->viewport(), event);
            return true;
          }
        }
      }
    }
  }

  if (m_dayScroll && watched == m_dayScroll->viewport()) {
    if (event->type() == QEvent::MouseButtonPress) {
      auto *me = static_cast<QMouseEvent *>(event);
      m_pressPos = me->pos();
      m_swiping = false;
    } else if (event->type() == QEvent::MouseMove) {
      auto *me = static_cast<QMouseEvent *>(event);
      if ((me->buttons() & Qt::LeftButton) &&
          qAbs(me->pos().x() - m_pressPos.x()) > UiScale::dp(48))
        m_swiping = true;
    } else if (event->type() == QEvent::MouseButtonRelease) {
      auto *me = static_cast<QMouseEvent *>(event);
      const int dx = me->pos().x() - m_pressPos.x();
      if (m_swiping && qAbs(dx) > UiScale::dp(64)) {
        setDate(m_date.addDays(dx < 0 ? 1 : -1));
        m_swiping = false;
        return true;
      }
      m_swiping = false;
    }
    return QWidget::eventFilter(watched, event);
  }

  auto *w = qobject_cast<QWidget *>(watched);
  if (!w)
    return QWidget::eventFilter(watched, event);

  if (event->type() == QEvent::MouseButtonRelease && !m_swiping) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() != Qt::LeftButton)
      return QWidget::eventFilter(watched, event);

    const QString eventId = w->property("eventId").toString();
    if (!eventId.isEmpty()) {
      CalendarEvent found;
      found.id = eventId;
      found.title = w->property("eventTitle").toString();
      if (found.title.isEmpty())
        found.title = QStringLiteral("Termin");
      showEventMenu(found, me->globalPosition().toPoint());
      return true;
    }
    if (w->property("calHit").toBool()) {
      const int hourPx = UiScale::dp(m_compact ? kHourPxCompact : kHourPxFull);
      const int y = me->pos().y();
      const int minutesFromStart = (y * 60) / qMax(1, hourPx);
      int totalMin = kDayStartHour * 60 + minutesFromStart;
      totalMin = (totalMin / 15) * 15;
      QTime t(totalMin / 60, totalMin % 60);
      if (!t.isValid())
        t = QTime(9, 0);
      requestCreate(QDateTime(m_date, t));
      return true;
    }
  }
  return QWidget::eventFilter(watched, event);
}

void CalendarDayView::showEventMenu(const CalendarEvent &e,
                                    const QPoint &globalPos) {
  QList<BlopInWindowMenu::Item> items;
  BlopInWindowMenu::Item edit;
  edit.label = QStringLiteral("Bearbeiten");
  edit.glyph = QStringLiteral("pencil");
  edit.handler = [this, e]() {
    // The hit widget only carries id/title; load the full event.
    CalendarEvent full = CalendarService::instance().eventById(e.id);
    if (full.id.isEmpty())
      return;
    CalendarEvent edited;
    if (!CalendarEventEditor::promptEdit(this, full, &edited))
      return;
    CalendarService::instance().updateEvent(edited);
    refresh();
  };
  items.push_back(edit);
  BlopInWindowMenu::Item del;
  del.label = QStringLiteral("Löschen");
  del.glyph = QStringLiteral("trash");
  del.destructive = true;
  del.handler = [this, e]() { confirmDelete(e); };
  items.push_back(del);
  BlopInWindowMenu::show(this, globalPos, items);
}

void CalendarDayView::confirmDelete(const CalendarEvent &e) {
  if (!BlopDialogs::confirm(
          this, QStringLiteral("Termin löschen"),
          QStringLiteral("„%1“ wirklich löschen?").arg(e.title),
          QStringLiteral("Löschen"), QStringLiteral("Abbrechen")))
    return;
  CalendarService::instance().removeEvent(e.id);
}

QWidget *CalendarDayView::makeEventRow(const CalendarEvent &e, QWidget *parent) {
  auto *row = new QFrame(parent);
  row->setObjectName(QStringLiteral("CalEventRow"));
  row->setAttribute(Qt::WA_StyledBackground, true);
  row->setCursor(Qt::PointingHandCursor);
  const QString stripe =
      (!e.color.isEmpty() && QColor(e.color).isValid()) ? e.color : accent();
  row->setStyleSheet(QStringLiteral(
                         "QFrame#CalEventRow {"
                         "  background: %1;"
                         "  border: 1px solid %2;"
                         "  border-left: 3px solid %3;"
                         "  border-radius: 8px;"
                         "}")
                         .arg(cardBg(), hairline(), stripe));
  auto *rl = new QHBoxLayout(row);
  rl->setContentsMargins(UiScale::dp(10), UiScale::dp(8), UiScale::dp(10),
                         UiScale::dp(8));
  rl->setSpacing(UiScale::dp(8));

  auto *textCol = new QVBoxLayout();
  textCol->setContentsMargins(0, 0, 0, 0);
  textCol->setSpacing(2);
  auto *title = new QLabel(e.title.isEmpty() ? QStringLiteral("Termin") : e.title,
                           row);
  title->setWordWrap(true);
  title->setStyleSheet(
      QStringLiteral(
          "color: %1; font-size: 13px; font-weight: 650; background: transparent;")
          .arg(ink()));
  auto *when = new QLabel(formatWhen(e), row);
  when->setStyleSheet(
      QStringLiteral("color: %1; font-size: 11px; background: transparent;")
          .arg(muted()));
  textCol->addWidget(title);
  textCol->addWidget(when);
  if (!e.location.isEmpty()) {
    auto *loc = new QLabel(e.location, row);
    loc->setStyleSheet(
        QStringLiteral("color: %1; font-size: 11px; background: transparent;")
            .arg(muted()));
    textCol->addWidget(loc);
  }
  rl->addLayout(textCol, 1);

  row->setProperty("eventId", e.id);
  row->setProperty("eventTitle", e.title);
  row->installEventFilter(this);
  return row;
}

void CalendarDayView::rebuildAll() {
  updateChrome();
  rebuildDay();
  rebuildWeek();
  rebuildMonthList();
  if (m_monthCal && m_monthCal->selectedDate() != m_date)
    m_monthCal->setSelectedDate(m_date);
}

void CalendarDayView::rebuildDay() {
  if (m_dayAgendaLay) {
    // Laufender Skeleton-Platzhalter ueberlebt den Rebuild kurz, damit das
    // erste Daten-Arrival per Crossfade uebergeben wird (Skeleton-Handoff).
    BlopSkeleton *oldSkeleton = nullptr;
    while (QLayoutItem *it = m_dayAgendaLay->takeAt(0)) {
      if (it->widget()) {
        if (auto *skel = qobject_cast<BlopSkeleton *>(it->widget())) {
          if (!oldSkeleton)
            oldSkeleton = skel;
          else
            delete skel;
        } else {
          delete it->widget();
        }
      }
      delete it;
    }
    QWidget *agendaHost = m_dayAgendaLay->parentWidget();
    const auto dayEvents = CalendarService::instance().eventsForDay(m_date);
    if (dayEvents.isEmpty()) {
      if (CalendarService::instance().isSyncing()) {
        // Sync laeuft + noch keine Termine: Skeleton statt "Keine Termine".
        auto *skel = new BlopSkeleton(agendaHost);
        skel->setMinimumHeight(UiScale::dp(54));
        m_dayAgendaLay->addWidget(skel);
        if (oldSkeleton)
          delete oldSkeleton;
      } else if (m_compact || m_minimal) {
        auto *empty = new QLabel(QStringLiteral("Keine Termine an diesem Tag."),
                                 agendaHost);
        empty->setWordWrap(true);
        empty->setStyleSheet(
            QStringLiteral("color: %1; font-size: 13px; background: transparent;")
                .arg(muted()));
        m_dayAgendaLay->addWidget(empty);
        if (oldSkeleton)
          delete oldSkeleton;
      } else if (oldSkeleton) {
        delete oldSkeleton;
      }
    } else {
      auto *rowsHost = new QWidget(agendaHost);
      auto *rowsLay = new QVBoxLayout(rowsHost);
      rowsLay->setContentsMargins(0, 0, 0, 0);
      rowsLay->setSpacing(m_dayAgendaLay->spacing());
      const int limit = m_minimal ? 4 : 8;
      int n = 0;
      for (const CalendarEvent &e : dayEvents) {
        if (n++ >= limit)
          break;
        rowsLay->addWidget(makeEventRow(e, rowsHost));
      }
      m_dayAgendaLay->addWidget(rowsHost);
      if (oldSkeleton) {
        // Erste echte Daten: Skeleton per Crossfade an den Inhalt
        // uebergeben (Platzhalter bleibt bis Fade-Ende sichtbar).
        m_dayAgendaLay->addWidget(oldSkeleton);
        rowsHost->hide();
        BlopMotionFx::handoff(oldSkeleton, rowsHost);
        QTimer::singleShot(BlopMotion::duration(BlopMotion::kStandard) + 50,
                           oldSkeleton,
                           [oldSkeleton]() { oldSkeleton->deleteLater(); });
      }
    }
  }

  if (!m_timeline || !m_dayScroll || m_minimal)
    return;

  const auto dayEvents = CalendarService::instance().eventsForDay(m_date);
  // Compact board tile with nothing on the day: skip the empty hour grid.
  if (m_compact && dayEvents.isEmpty()) {
    m_timeline->hide();
    m_dayScroll->hide();
    return;
  }
  m_dayScroll->show();
  m_timeline->show();

  const QList<QWidget *> kids =
      m_timeline->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
  for (QWidget *c : kids)
    delete c;

  const int hourPx = UiScale::dp(m_compact ? kHourPxCompact : kHourPxFull);
  const int hours = kDayEndHour - kDayStartHour;
  const int labelW = m_compact ? UiScale::dp(44) : UiScale::dp(56);
  int timelineW = m_dayScroll->viewport()->width();
  if (timelineW < UiScale::dp(120))
    timelineW = qMax(UiScale::dp(200), this->width());
  const int height = hours * hourPx;
  m_timeline->setFixedSize(timelineW, height);
  m_timeline->show();

  for (int h = kDayStartHour; h < kDayEndHour; ++h) {
    const int y = (h - kDayStartHour) * hourPx;
    auto *hourLbl = new QLabel(
        QStringLiteral("%1:00").arg(h, 2, 10, QLatin1Char('0')), m_timeline);
    if (m_compact) {
      hourLbl->setGeometry(0, y, labelW - 4, UiScale::dp(18));
      hourLbl->setStyleSheet(
          QStringLiteral("color: %1; font-size: 11px; background: transparent;")
              .arg(muted()));
    } else {
      hourLbl->setAlignment(Qt::AlignRight | Qt::AlignTop);
      hourLbl->setGeometry(0, y, labelW, UiScale::dp(18));
      hourLbl->setStyleSheet(QStringLiteral(
          "color: #6B7280; font-size: 12px; background: transparent;"
          "padding-right: 12px;"));
    }
    hourLbl->show();
    auto *rule = new QFrame(m_timeline);
    rule->setGeometry(labelW, y, qMax(1, timelineW - labelW), 1);
    const QString ruleColor =
        m_compact ? hairline()
                  : (BlopTheme::instance().isDark()
                         ? QStringLiteral("rgba(255,255,255,0.06)")
                         : QStringLiteral("rgba(0,0,0,0.06)"));
    rule->setStyleSheet(QStringLiteral("background: %1; border: none;").arg(ruleColor));
    rule->show();
  }

  auto *hit = new QWidget(m_timeline);
  hit->setGeometry(labelW, 0, qMax(1, timelineW - labelW), height);
  hit->setAttribute(Qt::WA_TranslucentBackground, true);
  hit->setStyleSheet(QStringLiteral("background: transparent;"));
  hit->setCursor(Qt::PointingHandCursor);
  hit->setProperty("calHit", true);
  hit->installEventFilter(this);
  hit->show();

  const auto events = CalendarService::instance().eventsForDay(m_date);
  for (const CalendarEvent &e : events) {
    QTime startT = e.allDay ? QTime(kDayStartHour, 0) : e.start.time();
    QTime endT = e.allDay ? QTime(kDayEndHour, 0)
                          : (e.end.isValid() ? e.end.time() : startT.addSecs(3600));
    if (e.start.date() < m_date)
      startT = QTime(kDayStartHour, 0);
    if (e.end.isValid() && e.end.date() > m_date)
      endT = QTime(kDayEndHour, 0);

    int startMin = startT.hour() * 60 + startT.minute();
    int endMin = endT.hour() * 60 + endT.minute();
    const int dayStartMin = kDayStartHour * 60;
    const int dayEndMin = kDayEndHour * 60;
    startMin = qBound(dayStartMin, startMin, dayEndMin - 15);
    endMin = qBound(startMin + 20, endMin, dayEndMin);
    const int y = ((startMin - dayStartMin) * hourPx) / 60;
    const int hgt =
        qMax(UiScale::dp(22), ((endMin - startMin) * hourPx) / 60 - 2);

    auto *chip = new QFrame(m_timeline);
    chip->setGeometry(labelW + 4, y, qMax(1, timelineW - labelW - 10), hgt);
    chip->setAttribute(Qt::WA_StyledBackground, true);
    chip->setCursor(Qt::PointingHandCursor);
    chip->setStyleSheet(QStringLiteral(
                            "QFrame {"
                            "  background: %1;"
                            "  border: 1px solid %2;"
                            "  border-left: 3px solid %3;"
                            "  border-radius: 6px;"
                            "}")
                            .arg(cardBg(), hairline(), accent()));
    auto *chipLay = new QVBoxLayout(chip);
    chipLay->setContentsMargins(UiScale::dp(8), UiScale::dp(4), UiScale::dp(8),
                                UiScale::dp(4));
    chipLay->setSpacing(0);
    auto *title = new QLabel(
        e.title.isEmpty() ? QStringLiteral("Termin") : e.title, chip);
    title->setWordWrap(true);
    title->setStyleSheet(
        QStringLiteral(
            "color: %1; font-size: 12px; font-weight: 650; background: transparent;")
            .arg(ink()));
    chipLay->addWidget(title);
    if (!e.allDay && hgt > UiScale::dp(34)) {
      auto *when = new QLabel(formatWhen(e), chip);
      when->setStyleSheet(
          QStringLiteral("color: %1; font-size: 11px; background: transparent;")
              .arg(muted()));
      chipLay->addWidget(when);
    }
    chip->setProperty("eventId", e.id);
    chip->setProperty("eventTitle", e.title);
    chip->installEventFilter(this);
    chip->show();
    chip->raise();
  }

  if (m_date == QDate::currentDate()) {
    const int nowMin =
        QTime::currentTime().hour() * 60 + QTime::currentTime().minute();
    const int y =
        qMax(0, ((nowMin - kDayStartHour * 60) * hourPx) / 60 - hourPx);
    QTimer::singleShot(0, this, [this, y]() {
      if (m_dayScroll)
        m_dayScroll->verticalScrollBar()->setValue(y);
    });
  }
}

void CalendarDayView::rebuildWeek() {
  if (!m_weekLay)
    return;
  while (QLayoutItem *it = m_weekLay->takeAt(0)) {
    if (it->widget())
      delete it->widget();
    delete it;
  }

  const QDate start = m_date.addDays(-(m_date.dayOfWeek() - 1));
  bool any = false;
  for (int i = 0; i < 7; ++i) {
    const QDate d = start.addDays(i);
    const auto events = CalendarService::instance().eventsForDay(d);
    auto *dayHdr = new QLabel(
        BlopLocale::instance().formatDate(d, QStringLiteral("ddd, d. MMM")),
        m_weekHost);
    dayHdr->setStyleSheet(
        QStringLiteral(
            "color: %1; font-size: 12px; font-weight: 700; background: transparent;")
            .arg(d == QDate::currentDate() ? accent() : muted()));
    m_weekLay->addWidget(dayHdr);
    if (events.isEmpty()) {
      auto *none = new QLabel(QStringLiteral("—"), m_weekHost);
      none->setStyleSheet(
          QStringLiteral("color: %1; font-size: 12px; background: transparent;")
              .arg(muted()));
      m_weekLay->addWidget(none);
    } else {
      any = true;
      for (const CalendarEvent &e : events)
        m_weekLay->addWidget(makeEventRow(e, m_weekHost));
    }
  }
  if (!any) {
    // keep structure; optional hint at top already covered per-day dashes
  }
  m_weekLay->addStretch(1);
}

void CalendarDayView::rebuildMonthList() {
  if (!m_monthListLay)
    return;
  while (QLayoutItem *it = m_monthListLay->takeAt(0)) {
    if (it->widget())
      delete it->widget();
    delete it;
  }
  const auto events = CalendarService::instance().eventsForDay(m_date);
  if (events.isEmpty()) {
    auto *empty =
        new QLabel(QStringLiteral("Keine Termine an diesem Tag."), m_monthListHost);
    empty->setWordWrap(true);
    empty->setStyleSheet(
        QStringLiteral("color: %1; font-size: 13px; background: transparent;")
            .arg(muted()));
    m_monthListLay->addWidget(empty);
  } else {
    for (const CalendarEvent &e : events)
      m_monthListLay->addWidget(makeEventRow(e, m_monthListHost));
  }
  m_monthListLay->addStretch(1);
}
