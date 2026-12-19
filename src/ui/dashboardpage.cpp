#include "dashboardpage.h"

#include "blop_inwindow_menu.h"
#include "blop_modal.h"
#include "blop_scroll.h"
#include "blop_theme.h"
#include "bloplocale.h"
#include "blopstyle.h"
#include "calendardayview.h"
#include "calendarservice.h"
#include "dashcanvas.h"
#include "dashparts.h"
#include "donetodosoverlay.h"
#include "blop_dialogs.h"
#include "focustimer.h"
#include "dashpagescroll.h"
#include "dashrightrail.h"
#include "overlayscrollindicator.h"
#include "uiscale.h"

#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QToolButton>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QHideEvent>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShowEvent>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <QHash>
#include <functional>

namespace {
QString pageBg() {
  return BlopTheme::instance().isDark()
             ? BlopStyle::obsidianContent().name(QColor::HexRgb)
             : QStringLiteral("#F8FAFC");
}

QString muted() {
  return BlopTheme::instance().isDark()
             ? QColor(255, 255, 255, 150).name(QColor::HexArgb)
             : BlopStyle::paperInkMuted().name(QColor::HexRgb);
}

QString dashPanelInk() {
  return BlopTheme::instance().isDark() ? QStringLiteral("#E6E6E6")
                                        : QStringLiteral("#1F2937");
}
QString dashPanelMuted() {
  return BlopTheme::instance().isDark() ? QStringLiteral("#8A8A8A")
                                        : QStringLiteral("#64748B");
}

QString phonePillQss(bool accented) {
  const int rad = UiScale::dp(BlopStyle::radiusMdDp());
  const int minH = UiScale::dp(BlopStyle::touchTargetMinDp() - 4);
  const QColor accC = BlopTheme::accentPrimary();
  auto rgba = [](const QColor &base, qreal a) {
    return QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(base.red())
        .arg(base.green())
        .arg(base.blue())
        .arg(QString::number(a, 'f', 2));
  };
  if (accented) {
    return QStringLiteral(
               "QPushButton {"
               "  background: %1; color: %2;"
               "  border: 1px solid %3;"
               "  border-radius: %4px; padding: 0 12px; font-weight: 600;"
               "  font-size: 12px; min-height: %5px;"
               "}"
               "QPushButton:hover { background: %6; }")
        .arg(rgba(accC, BlopTheme::instance().isDark() ? 0.16 : 0.10),
             accC.name(QColor::HexRgb),
             rgba(accC, BlopTheme::instance().isDark() ? 0.40 : 0.35),
             QString::number(rad), QString::number(minH),
             rgba(accC, BlopTheme::instance().isDark() ? 0.24 : 0.16));
  }
  return QStringLiteral(
             "QPushButton {"
             "  background: rgba(255,255,255,0.78); color: %1;"
             "  border: 1px solid rgba(15,23,42,0.08); border-radius: %2px;"
             "  padding: 0 10px; font-weight: 500; font-size: 11px;"
             "  min-height: %3px;"
             "}"
             "QPushButton:hover { background: rgba(255,255,255,0.95); }")
      .arg(muted(), QString::number(rad), QString::number(minH));
}
} // namespace

DashboardPage::DashboardPage(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("DashboardPage"));
  setAttribute(Qt::WA_StyledBackground, true);

  m_root = new QVBoxLayout(this);
  m_root->setContentsMargins(0, 0, 0, 0);
  m_root->setSpacing(0);

  m_bodyRow = new QWidget(this);
  auto *shellLay = new QHBoxLayout(m_bodyRow);
  shellLay->setContentsMargins(0, 0, 0, 0);
  shellLay->setSpacing(0);

  m_mainCol = new QWidget(m_bodyRow);
  m_mainCol->setObjectName(QStringLiteral("DashMainCol"));
  auto *mainLay = new QVBoxLayout(m_mainCol);
  mainLay->setContentsMargins(0, 0, 0, 0);
  mainLay->setSpacing(0);

  m_scroll = new DashPageScroll(m_mainCol);
  m_scroll->setObjectName(QStringLiteral("DashPageScroll"));
  m_scroll->setWidgetResizable(true);
  m_scroll->setFrameShape(QFrame::NoFrame);
  m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scroll->setStyleSheet(QStringLiteral(
      "QScrollArea#DashPageScroll { background: transparent; border: none; }"
      "QScrollArea#DashPageScroll > QWidget > QWidget { background: transparent; }"
      "QScrollBar:vertical, QScrollBar:horizontal { width: 0px; height: 0px; }"));
  OverlayScrollIndicator::install(m_scroll);
  BlopScroll::enableFingerScroll(m_scroll, BlopScroll::Axes::VerticalOnly);
#ifndef Q_OS_ANDROID
  // Transparent viewport over the animated ink: never let scroll blits
  // smear — repaint the viewport region on every scroll step.
  m_scroll->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);
  connect(m_scroll->verticalScrollBar(), &QScrollBar::valueChanged, this,
          [this]() { m_scroll->viewport()->update(); });
#endif

  m_canvas = new DashCanvas(m_scroll);
  m_scroll->setWidget(m_canvas);
  mainLay->addWidget(m_scroll, 1);
  shellLay->addWidget(m_mainCol, 1);

  m_rightRail = new DashRightRail(m_bodyRow);
  connect(m_rightRail, &DashRightRail::openNotePath, this,
          &DashboardPage::openNotePath);
  connect(m_rightRail, &DashRightRail::customizeClicked, this,
          &DashboardPage::toggleEditMode);
  connect(m_rightRail, &DashRightRail::moreClicked, this,
          &DashboardPage::showOverflowMenu);
  connect(m_rightRail, &DashRightRail::undoClicked, this,
          &DashboardPage::undoLayout);
  connect(m_rightRail, &DashRightRail::newNoteRequested, this,
          &DashboardPage::newNoteRequested);
  connect(m_rightRail, &DashRightRail::snapToNotesRequested, this,
          &DashboardPage::snapToNotesRequested);
  connect(m_rightRail, &DashRightRail::studyRequested, this,
          &DashboardPage::studyRequested);
  connect(m_rightRail, &DashRightRail::searchLibrary, this,
          &DashboardPage::searchLibrary);
  connect(m_rightRail, &DashRightRail::openCalendarRequested, this,
          &DashboardPage::showCalendarMaximized);
  connect(m_rightRail, &DashRightRail::contentChanged, this, [this]() {
    QTimer::singleShot(0, this, &DashboardPage::refresh);
  });
  shellLay->addWidget(m_rightRail, 0);
  m_root->addWidget(m_bodyRow, 1);

  // Phone fallback when the shell rail is hidden.
  buildPhoneChrome();

  connect(m_canvas, &DashCanvas::openNotePath, this, &DashboardPage::openNotePath);
  connect(m_canvas, &DashCanvas::editModeRequested, this,
          &DashboardPage::toggleEditMode);
  connect(m_canvas, &DashCanvas::overflowMenuRequested, this,
          &DashboardPage::showOverflowMenu);
  connect(m_canvas, &DashCanvas::newNoteRequested, this,
          &DashboardPage::newNoteRequested);
  connect(m_canvas, &DashCanvas::snapToNotesRequested, this,
          &DashboardPage::snapToNotesRequested);
  connect(m_canvas, &DashCanvas::studyRequested, this,
          &DashboardPage::studyRequested);
  connect(m_canvas, &DashCanvas::searchLibrary, this,
          &DashboardPage::searchLibrary);
  connect(m_canvas, &DashCanvas::maximizeCalendarRequested, this,
          &DashboardPage::showCalendarMaximized);
  connect(m_canvas, &DashCanvas::specsChanged, this,
          [this](const QVector<DashboardWidgetSpec> &specs) {
            if (m_editMode && !m_undoRestoring &&
                !layoutsEqual(m_committed, specs)) {
              m_undoStack.append(m_committed);
              while (m_undoStack.size() > 40)
                m_undoStack.removeFirst();
              updateUndoButton();
            }
            m_committed = specs;
            DashboardLayoutStore::save(specs);
            syncRailFromBoard();
#ifndef Q_OS_ANDROID
            syncBlocksPanel();
#endif
          });
  connect(m_canvas, &DashCanvas::blocksPanelRequested, this, [this]() {
#ifndef Q_OS_ANDROID
    setBlocksPanel(true);
#endif
  });
  connect(m_canvas, &DashCanvas::boardContentChanged, this, [this]() {
    if (m_rightRail)
      m_rightRail->refresh();
  });

  connect(&CalendarService::instance(), &CalendarService::eventsChanged, this,
          &DashboardPage::refresh, Qt::QueuedConnection);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this, [this]() {
    applyChrome();
    refresh();
  });
  connect(&BlopLocale::instance(), &BlopLocale::localeChanged, this,
          &DashboardPage::refresh);

  m_undoShortcut = new QShortcut(QKeySequence::Undo, this);
  m_undoShortcut->setContext(Qt::ApplicationShortcut);
  connect(m_undoShortcut, &QShortcut::activated, this, [this]() {
    if (m_editMode)
      undoLayout();
  });

  m_clockTimer = new QTimer(this);
  connect(m_clockTimer, &QTimer::timeout, this, &DashboardPage::updateHeader);
  m_clockTimer->start(30000);

  applyChrome();
  applyDensity();
  m_canvas->setPhoneMode(usePhone());
  m_canvas->setSpecs(DashboardLayoutStore::load());
  m_canvas->syncWidgets();
  m_committed = m_canvas->specs();
  syncRailFromBoard();
  updateHeader();
  updateUndoButton();
}

bool DashboardPage::usePhone() const {
  return UiScale::isAndroidPhoneUi(const_cast<DashboardPage *>(this)) ||
         UiScale::isPhoneSizedLayout(const_cast<DashboardPage *>(this));
}

void DashboardPage::applyChrome() {
#ifdef Q_OS_ANDROID
  setStyleSheet(QStringLiteral("QWidget#DashboardPage { background: %1; }")
                    .arg(pageBg()));
#else
  // Desktop: paintEvent owns the desk + vignette + ink.
  setStyleSheet(
      QStringLiteral("QWidget#DashboardPage { background: transparent; }"));
#endif
  if (m_btnPhoneCustomize)
    m_btnPhoneCustomize->setStyleSheet(phonePillQss(m_editMode));
  if (m_btnPhoneMore)
    m_btnPhoneMore->setStyleSheet(phonePillQss(m_editMode));
#ifndef Q_OS_ANDROID
  if (m_blocksPanel) {
    const bool dark = BlopTheme::instance().isDark();
    const QString card =
        dark ? QStringLiteral("#262626") : QStringLiteral("#FFFFFF");
    const QString border = dark ? QStringLiteral("rgba(255,255,255,.10)")
                                : QStringLiteral("rgba(15,23,42,.10)");
    const QString ink = dashPanelInk();
    const QString muted = dashPanelMuted();
    const QString accent =
        BlopTheme::accentPrimary().name(QColor::HexRgb);
    m_blocksPanel->setStyleSheet(QStringLiteral(
        "QFrame#DashBlocksPanel { background: %1; border: 1px solid %2;"
        "  border-radius: %3px; }"
        "QFrame#DashBlocksPanel QLabel { background: transparent; }"
        "QToolButton { color: %4; background: transparent; border: none;"
        "  font-size: 16px; padding: 2px 8px; }"
        "QFrame#DashPanelRow { background: %5; border-radius: 8px; }"
        "QPushButton#DashPanelAdd { color: %6; background: transparent;"
        "  border: 1px solid %2; border-radius: 6px; padding: 3px 4px;"
        "  font-size: 11px; font-weight: 600; }"
        "QPushButton#DashPanelRemove { color: %4; background: transparent;"
        "  border: none; padding: 3px 2px; font-size: 11px; }"
        "QPushButton#DashPanelUndo, QPushButton#DashPanelReset {"
        "  color: %4; background: transparent; border: none;"
        "  font-size: 11px; padding: 4px 6px; }"
        "QPushButton#DashPanelReset:hover { color: #E06C75; }"
        "QScrollArea { background: transparent; border: none; }")
        .arg(card, border,
             QString::number(UiScale::dp(14)), muted,
             dark ? QStringLiteral("rgba(255,255,255,.04)")
                  : QStringLiteral("rgba(15,23,42,.04)"),
             accent));
    if (m_panelList)
      m_panelList->setStyleSheet(QStringLiteral("background: transparent;"));
    // Rebuild rows so ink/muted label colors follow the theme.
    syncBlocksPanel();
  }
#endif
}

void DashboardPage::applyDensity() {
  const bool phone = usePhone();
  if (m_bodyRow) {
    if (auto *lay = qobject_cast<QBoxLayout *>(m_bodyRow->layout())) {
      lay->setContentsMargins(0, 0, 0, 0);
      lay->setSpacing(0);
    }
  }
  if (m_canvas)
    m_canvas->setPhoneMode(phone);
  if (m_rightRail) {
    // Desktop: rail modules are board blocks now — rail only shows on phone.
    m_rightRail->setVisible(phone);
    if (m_canvas)
      m_canvas->setBesideRail(!phone && m_rightRail->isVisible());
  } else if (m_canvas) {
    m_canvas->setBesideRail(false);
  }
  if (m_phoneChrome)
    m_phoneChrome->setVisible(phone);
  layoutPhoneChrome();
}

void DashboardPage::buildPhoneChrome() {
  m_phoneChrome = new QWidget(m_mainCol);
  m_phoneChrome->setObjectName(QStringLiteral("DashPhoneChrome"));
  m_phoneChrome->setAttribute(Qt::WA_StyledBackground, true);
  m_phoneChrome->setStyleSheet(QStringLiteral("background: transparent;"));
  auto *lay = new QHBoxLayout(m_phoneChrome);
  lay->setContentsMargins(UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()),
                          UiScale::dp(BlopStyle::edgeInsetDp()));
  lay->setSpacing(UiScale::dp(BlopStyle::controlGapDp()));

  m_btnPhoneCustomize = new QPushButton(QStringLiteral("Anpassen"), m_phoneChrome);
  m_btnPhoneCustomize->setCursor(Qt::PointingHandCursor);
  m_btnPhoneCustomize->setStyleSheet(phonePillQss(false));
  connect(m_btnPhoneCustomize, &QPushButton::clicked, this,
          &DashboardPage::toggleEditMode);
  lay->addWidget(m_btnPhoneCustomize, 0, Qt::AlignTop);

  m_btnPhoneMore = new QPushButton(QStringLiteral("⋯"), m_phoneChrome);
  m_btnPhoneMore->setCursor(Qt::PointingHandCursor);
  m_btnPhoneMore->setFixedSize(UiScale::dp(BlopStyle::touchTargetMinDp() - 4),
                               UiScale::dp(BlopStyle::touchTargetMinDp() - 4));
  m_btnPhoneMore->setVisible(false);
  m_btnPhoneMore->setStyleSheet(phonePillQss(false));
  connect(m_btnPhoneMore, &QPushButton::clicked, this,
          &DashboardPage::showOverflowMenu);
  lay->addWidget(m_btnPhoneMore, 0, Qt::AlignTop);

  m_phoneChrome->adjustSize();
  m_phoneChrome->setVisible(false);
  m_phoneChrome->raise();
}

void DashboardPage::layoutPhoneChrome() {
  if (!m_phoneChrome || !m_mainCol || !m_phoneChrome->isVisible())
    return;
  m_phoneChrome->adjustSize();
  const int w = m_phoneChrome->sizeHint().width();
  const int h = m_phoneChrome->sizeHint().height();
  const int x = qMax(0, m_mainCol->width() - w - UiScale::dp(4));
  const int y = UiScale::dp(2);
  m_phoneChrome->setGeometry(x, y, w, h);
  m_phoneChrome->raise();
}

void DashboardPage::paintEvent(QPaintEvent *event) {
#ifdef Q_OS_ANDROID
  QWidget::paintEvent(event);
#else
  Q_UNUSED(event);
  QPainter p(this);
  p.fillRect(rect(), BlopTheme::instance().isDark()
                         ? BlopStyle::libraryMain()
                         : BlopStyle::paperBgLibrary());
#endif
}

void DashboardPage::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  layoutPhoneChrome();
#ifndef Q_OS_ANDROID
  layoutBlocksPanel();
#endif
}

void DashboardPage::hideEvent(QHideEvent *event) {
  QWidget::hideEvent(event);
  if (m_clockTimer)
    m_clockTimer->stop();
#ifndef Q_OS_ANDROID
  FocusTimerService::instance().setDashboardVisible(false);
#endif
}

void DashboardPage::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  if (m_clockTimer && !m_clockTimer->isActive())
    m_clockTimer->start(30000);
#ifndef Q_OS_ANDROID
  FocusTimerService::instance().setDashboardVisible(true);
  if (qEnvironmentVariableIsSet("BLOP_DASH_DEBUG_EDIT") && !m_editMode)
    setEditMode(true);
  if (qEnvironmentVariableIsSet("BLOP_DASH_DEBUG_DONE")) {
    QTimer::singleShot(1500, this, [this]() {
      if (auto *link = findChild<CountUpLabel *>(
              QStringLiteral("DashDoneLink")))
        DoneTodosOverlay::open(link);
    });
  }
  if (!usePhone() && m_canvas && !m_editMode) {
    // Defer one turn so the tiles have their final geometry first.
    QTimer::singleShot(0, m_canvas, [this]() { m_canvas->playEntrance(); });
  }
#endif
}

void DashboardPage::keyPressEvent(QKeyEvent *event) {
#ifndef Q_OS_ANDROID
  if (event->key() == Qt::Key_Escape && m_editMode) {
    setEditMode(false);
    event->accept();
    return;
  }
#endif
  QWidget::keyPressEvent(event);
}

void DashboardPage::updateHeader() {
  if (m_btnPhoneCustomize) {
    m_btnPhoneCustomize->setText(m_editMode ? QStringLiteral("Fertig")
                                            : QStringLiteral("Anpassen"));
    m_btnPhoneCustomize->setStyleSheet(phonePillQss(m_editMode));
  }
  if (m_btnPhoneMore) {
    m_btnPhoneMore->setVisible(m_editMode && usePhone());
    m_btnPhoneMore->setStyleSheet(phonePillQss(m_editMode));
  }
  updateUndoButton();
}

void DashboardPage::refresh() {
  applyDensity();
  if (m_canvas) {
    m_canvas->setPhoneMode(usePhone());
    m_canvas->refreshAll();
    m_canvas->applyPositions();
  }
  syncRailFromBoard();
  if (m_rightRail)
    m_rightRail->refresh();
  updateHeader();
}

void DashboardPage::setEditMode(bool on) {
  if (m_editMode == on)
    return;
  m_editMode = on;
  if (m_btnPhoneCustomize) {
    m_btnPhoneCustomize->setText(on ? QStringLiteral("Fertig")
                                    : QStringLiteral("Anpassen"));
    m_btnPhoneCustomize->setStyleSheet(phonePillQss(on));
  }
  if (m_btnPhoneMore)
    m_btnPhoneMore->setVisible(on && usePhone());
  m_undoStack.clear();
  if (on && m_canvas)
    m_committed = m_canvas->specs();
  updateUndoButton();
  if (m_canvas)
    m_canvas->setEditMode(on);
  if (m_rightRail)
    m_rightRail->setEditMode(on);
#ifndef Q_OS_ANDROID
  setBlocksPanel(on && !usePhone());
#endif
  emit customizeToggled(on);
  layoutPhoneChrome();
}

void DashboardPage::toggleEditMode() { setEditMode(!m_editMode); }

bool DashboardPage::layoutsEqual(const QVector<DashboardWidgetSpec> &a,
                                 const QVector<DashboardWidgetSpec> &b) {
  if (a.size() != b.size())
    return false;
  for (const auto &x : a) {
    bool found = false;
    for (const auto &y : b) {
      if (y.id != x.id)
        continue;
      found = true;
      if (x.visible != y.visible || x.row != y.row || x.col != y.col ||
          x.sizeClass != y.sizeClass || x.bgEnabled != y.bgEnabled ||
          x.borderEnabled != y.borderEnabled || x.bgColor != y.bgColor ||
          x.borderColor != y.borderColor)
        return false;
      break;
    }
    if (!found)
      return false;
  }
  return true;
}

void DashboardPage::undoLayout() {
  if (!m_editMode || m_undoStack.isEmpty() || !m_canvas)
    return;
  const QVector<DashboardWidgetSpec> specs = m_undoStack.takeLast();
  m_undoRestoring = true;
  m_canvas->restoreSpecs(specs);
  m_undoRestoring = false;
  updateUndoButton();
}

void DashboardPage::updateUndoButton() {
  const bool can = m_editMode && !m_undoStack.isEmpty();
  if (m_rightRail)
    m_rightRail->setUndoAvailable(can, m_undoStack.size());
  layoutPhoneChrome();
}

void DashboardPage::syncRailFromBoard() {
  if (!m_rightRail || !m_canvas)
    return;
  QStringList occupied;
  for (const auto &s : m_canvas->specs()) {
    if (s.visible)
      occupied.append(s.id);
  }
  m_rightRail->setBoardOccupiedIds(occupied);
}

void DashboardPage::persistAndApply(const QVector<DashboardWidgetSpec> &specs) {
  if (m_canvas)
    m_canvas->restoreSpecs(specs);
  else
    DashboardLayoutStore::save(specs);
}

void DashboardPage::resetLayout() {
  DashboardLayoutStore::reset();
  persistAndApply(DashboardLayoutStore::defaults());
}

QWidget *DashboardPage::overflowAnchor() const {
  if (m_rightRail && m_rightRail->isVisible()) {
    if (QWidget *a = m_rightRail->overflowAnchor())
      return a;
  }
  if (m_btnPhoneMore && m_btnPhoneMore->isVisible())
    return m_btnPhoneMore;
  if (m_btnPhoneCustomize)
    return m_btnPhoneCustomize;
  return const_cast<DashboardPage *>(this);
}

void DashboardPage::showOverflowMenu() {
  QWidget *anchor = overflowAnchor();
  if (!anchor)
    return;
  QList<BlopInWindowMenu::Item> items;
  BlopInWindowMenu::Item blocks;
  blocks.label = QStringLiteral("Blöcke…");
  blocks.glyph = QStringLiteral("grid_tiles");
  blocks.submenu = true;
  blocks.handler = [this]() { showBlocksMenu(); };
  items.push_back(blocks);
  if (m_editMode) {
    BlopInWindowMenu::Item sep;
    sep.separator = true;
    items.push_back(sep);
    BlopInWindowMenu::Item reset;
    reset.label = QStringLiteral("Zurücksetzen");
    reset.glyph = QStringLiteral("undo");
    reset.destructive = true;
    reset.handler = [this]() { resetLayout(); };
    items.push_back(reset);
  }
  BlopInWindowMenu::show(
      this, anchor->mapToGlobal(QPoint(0, anchor->height())), items);
}

void DashboardPage::showBlocksMenu() {
  if (!m_canvas)
    return;
  QWidget *anchor = overflowAnchor();
  auto specs = m_canvas->specs();
  QList<BlopInWindowMenu::Item> items;
  for (const QString &id : DashboardLayoutStore::knownIds()) {
    bool visible = false;
    for (const auto &s : specs) {
      if (s.id == id) {
        visible = s.visible;
        break;
      }
    }
    BlopInWindowMenu::Item it;
    it.label = DashboardLayoutStore::displayName(id);
    it.handler = [this, id, visible]() {
      if (m_canvas)
        m_canvas->setBlockVisible(id, !visible);
    };
    it.checkable = true;
    it.checked = visible;
    items.push_back(it);
  }
  BlopInWindowMenu::Item sep;
  sep.separator = true;
  items.push_back(sep);
  BlopInWindowMenu::Item addBanner;
  addBanner.label = QStringLiteral("Banner hinzufügen");
  addBanner.glyph = QStringLiteral("plus");
  addBanner.handler = [this]() {
    if (m_canvas)
      m_canvas->addBanner();
  };
  items.push_back(addBanner);
  BlopInWindowMenu::show(
      this, anchor->mapToGlobal(QPoint(0, anchor->height())), items);
}

void DashboardPage::showCalendarMaximized() {
  if (m_calModal) {
    m_calModal->raise();
    return;
  }

  auto *day = new CalendarDayView();
  day->setProperty("blopOwnsBackground", true);
  day->setProperty("blopCalendarSheet", true);
  day->setCompact(false);
  day->setMinimal(false);
  day->setDate(QDate::currentDate());
  day->setMinimumSize(UiScale::dp(720), UiScale::dp(520));
  day->refresh();

  connect(day, &CalendarDayView::dateChanged, this,
          [this](const QDate &) { updateHeader(); });

  m_calModal = BlopModal::present(this, day, BlopModal::Mode::Card,
                                  QStringLiteral("Kalender"),
                                  UiScale::dp(880));
  connect(m_calModal, &BlopModal::dismissed, this,
          [this]() { m_calModal = nullptr; });
}

#ifndef Q_OS_ANDROID
// ---------------------------------------------------------------------------
// Edit-mode "Kacheln" side panel
// ---------------------------------------------------------------------------

void DashboardPage::setBlocksPanel(bool on) {
  if (m_panelOpen == on)
    return;
  m_panelOpen = on;
  const int w = UiScale::dp(300);
  if (m_canvas)
    m_canvas->setPanelInset(on ? w + UiScale::dp(14) : 0);

  if (!m_blocksPanel && !on)
    return;
  if (!m_blocksPanel) {
    m_blocksPanel = new QFrame(this);
    m_blocksPanel->setObjectName(QStringLiteral("DashBlocksPanel"));
    auto *lay = new QVBoxLayout(m_blocksPanel);
    lay->setContentsMargins(UiScale::dp(14), UiScale::dp(12),
                            UiScale::dp(14), UiScale::dp(10));
    lay->setSpacing(UiScale::dp(8));

    auto *head = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("Kacheln"), m_blocksPanel);
    QFont tf = title->font();
    tf.setPixelSize(15);
    tf.setWeight(QFont::DemiBold);
    title->setFont(tf);
    head->addWidget(title, 1);
    auto *close = new QToolButton(m_blocksPanel);
    close->setText(QStringLiteral("×"));
    close->setCursor(Qt::PointingHandCursor);
    close->setAutoRaise(true);
    connect(close, &QToolButton::clicked, this,
            [this]() { setBlocksPanel(false); });
    head->addWidget(close, 0);
    lay->addLayout(head);

    auto *scroll = new QScrollArea(m_blocksPanel);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_panelList = new QWidget();
    m_panelList->setLayout(new QVBoxLayout());
    m_panelList->layout()->setContentsMargins(0, 0, 0, 0);
    m_panelList->layout()->setSpacing(UiScale::dp(4));
    scroll->setWidget(m_panelList);
    lay->addWidget(scroll, 1);

    auto *foot = new QHBoxLayout();
    auto *undo = new QPushButton(QStringLiteral("Rückgängig"), m_blocksPanel);
    undo->setObjectName(QStringLiteral("DashPanelUndo"));
    undo->setCursor(Qt::PointingHandCursor);
    undo->setFlat(true);
    connect(undo, &QPushButton::clicked, this, &DashboardPage::undoLayout);
    foot->addWidget(undo, 0);
    foot->addStretch(1);
    auto *reset = new QPushButton(QStringLiteral("Layout zurücksetzen"),
                                  m_blocksPanel);
    reset->setObjectName(QStringLiteral("DashPanelReset"));
    reset->setCursor(Qt::PointingHandCursor);
    reset->setFlat(true);
    connect(reset, &QPushButton::clicked, this, [this]() {
      if (BlopDialogs::confirm(this, QStringLiteral("Layout zurücksetzen"),
                               QStringLiteral(
                                   "Alle Anpassungen am Dashboard werden "
                                   "verworfen. Fortfahren?")))
        resetLayout();
    });
    foot->addWidget(reset, 0);
    lay->addLayout(foot);
    m_blocksPanel->hide();
  }
  applyChrome();
  syncBlocksPanel();

  // Size the panel against the scroll area, then slide horizontally.
  const int top = m_scroll ? m_scroll->y() + UiScale::dp(8) : UiScale::dp(8);
  const int bottom =
      m_scroll ? m_scroll->y() + m_scroll->height() - UiScale::dp(8)
               : height() - UiScale::dp(8);
  m_blocksPanel->setFixedSize(w, qMax(100, bottom - top));
  const QPoint shown(width() - w - UiScale::dp(14), top);
  const QPoint hidden(width(), top);
  if (BlopMotion::reduceMotion()) {
    m_blocksPanel->move(on ? shown : hidden);
    m_blocksPanel->setVisible(on);
  } else {
    auto *anim = new QPropertyAnimation(m_blocksPanel, "pos", this);
    anim->setDuration(220);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->setStartValue(m_blocksPanel->isVisible() ? m_blocksPanel->pos()
                                                 : hidden);
    anim->setEndValue(on ? shown : hidden);
    if (on)
      m_blocksPanel->show();
    m_blocksPanel->raise();
    connect(anim, &QPropertyAnimation::finished, this, [this, on]() {
      if (!on)
        m_blocksPanel->hide();
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
  }
}

void DashboardPage::syncBlocksPanel() {
  if (!m_panelList || !m_canvas)
    return;
  auto *lay = qobject_cast<QVBoxLayout *>(m_panelList->layout());
  if (!lay)
    return;
  while (QLayoutItem *it = lay->takeAt(0)) {
    if (it->widget())
      it->widget()->deleteLater();
    delete it;
  }
  const auto specs = m_canvas->specs();
  auto specVisible = [&specs](const QString &id) {
    for (const auto &s : specs)
      if (s.id == id)
        return s.visible;
    return false;
  };

  auto addRow = [&](const QString &id, const QString &name,
                    const QString &desc, bool visible,
                    std::function<void()> action) {
    auto *row = new QFrame(m_panelList);
    row->setObjectName(QStringLiteral("DashPanelRow"));
    auto *rl = new QHBoxLayout(row);
    rl->setContentsMargins(UiScale::dp(8), UiScale::dp(6), UiScale::dp(8),
                           UiScale::dp(6));
    rl->setSpacing(UiScale::dp(8));
    auto *badge = new QLabel(row);
    badge->setFixedSize(UiScale::dp(22), UiScale::dp(22));
    badge->setPixmap(DashParts::blockBadgePixmap(id, UiScale::dp(22)));
    rl->addWidget(badge, 0, Qt::AlignTop);
    auto *mid = new QVBoxLayout();
    mid->setSpacing(1);
    auto *nm = new QLabel(name, row);
    QFont nf = nm->font();
    nf.setPixelSize(12);
    nf.setWeight(QFont::Medium);
    nm->setFont(nf);
    nm->setStyleSheet(QStringLiteral("color: %1;").arg(dashPanelInk()));
    nm->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    mid->addWidget(nm);
    auto *ds = new QLabel(desc, row);
    QFont df = ds->font();
    df.setPixelSize(11);
    ds->setFont(df);
    ds->setStyleSheet(QStringLiteral("color: %1;").arg(dashPanelMuted()));
    ds->setWordWrap(true);
    ds->setMaximumHeight(QFontMetrics(df).height() * 2 + 2);
    ds->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    mid->addWidget(ds);
    rl->addLayout(mid, 1);
    auto *btn = new QPushButton(
        visible ? QStringLiteral("Entfernen") : QStringLiteral("Hinzufügen"),
        row);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFlat(true);
    btn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    btn->setObjectName(visible ? QStringLiteral("DashPanelRemove")
                               : QStringLiteral("DashPanelAdd"));
    connect(btn, &QPushButton::clicked, this,
            [action]() { action(); });
    rl->addWidget(btn, 0, Qt::AlignVCenter);
    lay->addWidget(row);
  };

  static const QHash<QString, QString> descs = {
      {QStringLiteral("intro"), QStringLiteral("Begrüßung & Schnellerfassung")},
      {QStringLiteral("today"),
       QStringLiteral("Termine und Aufgaben des Tages")},
      {QStringLiteral("recent"),
       QStringLiteral("Zuletzt geöffnete Notizen")},
      {QStringLiteral("focus"), QStringLiteral("Fokus-Timer mit Pausen")},
      {QStringLiteral("study"), QStringLiteral("Einstieg in Study")},
      {QStringLiteral("calendar"),
       QStringLiteral("Monat, Woche oder Agenda")},
      {QStringLiteral("stats"), QStringLiteral("Notizen, Favoriten, Streak")},
      {QStringLiteral("todos"), QStringLiteral("Offene Aufgabenliste")},
      {QStringLiteral("shortcuts"), QStringLiteral("Schnellzugriff-Links")},
  };
  for (const QString &id : DashboardLayoutStore::knownIds()) {
    if (id == QLatin1String("intro"))
      continue; // intro is the header row, not a toggleable tile
    const bool vis = specVisible(id);
    addRow(id, DashboardLayoutStore::displayName(id),
           descs.value(id, QString()), vis,
           [this, id, vis]() {
             if (m_canvas)
               m_canvas->setBlockVisible(id, !vis);
           });
  }
  // Banner pseudo-row
  bool bannerVis = false;
  QString bannerId;
  for (const auto &s : specs) {
    if (DashboardLayoutStore::isBannerId(s.id) && s.visible) {
      bannerVis = true;
      bannerId = s.id;
    }
  }
  addRow(QStringLiteral("banner"), QStringLiteral("Banner"),
         QStringLiteral("Info- oder Hinweisleiste"), bannerVis,
         [this, bannerVis, bannerId]() {
           if (!m_canvas)
             return;
           if (bannerVis)
             m_canvas->removeBanner(bannerId);
           else
             m_canvas->addBanner();
         });
  lay->addStretch(1);
}

void DashboardPage::layoutBlocksPanel() {
  if (!m_blocksPanel)
    return;
  const int w = UiScale::dp(300);
  const int top = m_scroll ? m_scroll->y() + UiScale::dp(8) : UiScale::dp(8);
  const int bottom =
      m_scroll ? m_scroll->y() + m_scroll->height() - UiScale::dp(8)
               : height() - UiScale::dp(8);
  m_blocksPanel->setFixedSize(w, qMax(100, bottom - top));
  // While open the x is animated by setBlocksPanel; when closed park offscreen.
  const int x = m_panelOpen ? width() - w - UiScale::dp(14) : width();
  m_blocksPanel->move(x, top);
}
#endif
