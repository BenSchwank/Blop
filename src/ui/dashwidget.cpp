#include "dashwidget.h"

#include "blop_dialogs.h"
#include "blop_inwindow_menu.h"
#include "blop_theme.h"
#include "blopmotionfx.h"
#include "bloplocale.h"
#include "blopstyle.h"
#include "calendardayview.h"
#include "calendareventeditor.h"
#include "calendarservice.h"
#include "dashboardlayoutstore.h"
#include "dashdeskhero.h"
#include "dashparts.h"
#include "donetodosoverlay.h"
#include "editoroverlays.h"
#include "focustimer.h"
#include "libraryorgstore.h"
#include "todostore.h"
#include "uiscale.h"

#include <QCheckBox>
#include <QDate>
#include <QDateTime>
#include <QEvent>
#include <QLineEdit>
#include <QPointer>
#include <QTimer>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QBoxLayout>
#include <functional>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QSizePolicy>
#include <QTime>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QString ink() {
  return BlopTheme::instance().isDark()
             ? QColor(255, 255, 255, 220).name(QColor::HexArgb)
             : BlopStyle::paperInk().name(QColor::HexRgb);
}
QString muted() {
  return BlopTheme::instance().isDark()
             ? QColor(255, 255, 255, 150).name(QColor::HexArgb)
             : BlopStyle::paperInkMuted().name(QColor::HexRgb);
}
/// Soft sheet — clearly lifts off the desk without looking like an admin card.
QString cardBg() {
  return BlopTheme::instance().isDark()
             ? BlopStyle::obsidianSheet().name(QColor::HexRgb)
             : QStringLiteral("#FFFFFF");
}
QString cardBorder() {
  return BlopTheme::instance().isDark()
             ? QColor(255, 255, 255, 22).name(QColor::HexArgb)
             : QColor(55, 53, 47, 28).name(QColor::HexArgb);
}
QString accent() { return BlopTheme::accentPrimary().name(QColor::HexRgb); }

QColor withAlpha(QColor c, int a) {
  c.setAlpha(a);
  return c;
}

QColor lerpColor(const QColor &a, const QColor &b, qreal t) {
  return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                          a.greenF() + (b.greenF() - a.greenF()) * t,
                          a.blueF() + (b.blueF() - a.blueF()) * t,
                          a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QString checkBoxQss() {
  const int s = UiScale::dp(14);
  const int r = UiScale::dp(4);
  return QStringLiteral(
             "QCheckBox { spacing: %1px; background: transparent; }"
             "QCheckBox::indicator {"
             "  width: %2px; height: %2px;"
             "  border-radius: %3px;"
             "  border: 1.5px solid %4;"
             "  background: transparent;"
             "}"
             "QCheckBox::indicator:hover { border-color: %5; }"
             "QCheckBox::indicator:checked {"
             "  background: %5; border-color: %5;"
             "}")
      .arg(UiScale::dp(8))
      .arg(s)
      .arg(r)
      .arg(muted(), accent());
}

QLabel *makeMutedLine(const QString &text, QWidget *parent) {
  auto *l = new QLabel(text, parent);
  l->setWordWrap(true);
  l->setStyleSheet(QStringLiteral(
                       "color: %1; font-size: 12px; font-weight: 400;"
                       "background: transparent;")
                       .arg(muted()));
  return l;
}

QLabel *makeDueBadge(const QDateTime &due, QWidget *parent) {
  if (!due.isValid())
    return nullptr;
  const QDate today = QDate::currentDate();
  const QDate d = due.date();
  QString text;
  if (d == today)
    text = QStringLiteral("heute");
  else if (d == today.addDays(1))
    text = QStringLiteral("morgen");
  else
    text = d.toString(QStringLiteral("d.M."));
  auto *b = new QLabel(text, parent);
  b->setStyleSheet(QStringLiteral(
                       "color: %1; font-size: 11px; font-weight: 550;"
                       "background: %2; border-radius: 6px;"
                       "padding: 2px 7px;")
                       .arg(muted(),
                            BlopTheme::instance().isDark()
                                ? QStringLiteral("rgba(255,255,255,0.06)")
                                : QStringLiteral("rgba(15,23,42,0.05)")));
  return b;
}

void addHairline(QVBoxLayout *lay, QWidget *parent) {
  Q_UNUSED(lay);
  Q_UNUSED(parent);
  // Notion lists breathe via row padding — no dividers.
}

QString quietLinkQss() {
  return QStringLiteral(
             "QPushButton {"
             "  color: %1; font-size: 12px; font-weight: 450;"
             "  background: transparent; border: none;"
             "  text-align: left; padding: 2px 0;"
             "}"
             "QPushButton:hover { color: %2; }")
      .arg(muted(), accent());
}

class DashCornerGrip : public QWidget {
 public:
  explicit DashCornerGrip(QWidget *parent = nullptr) : QWidget(parent) {
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::SizeFDiagCursor);
    setAttribute(Qt::WA_StyledBackground, false);
  }

 protected:
  void enterEvent(QEnterEvent *event) override {
    QWidget::enterEvent(event);
    update();
  }
  void leaveEvent(QEvent *event) override {
    QWidget::leaveEvent(event);
    update();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const bool hot =
        underMouse() || (parentWidget() && parentWidget()->underMouse());
    const bool dark = BlopTheme::instance().isDark();
    const QColor c = hot ? BlopTheme::accentPrimary()
                         : (dark ? QColor(255, 255, 255, 90)
                                 : QColor(17, 24, 39, 70));
    p.setPen(QPen(c, 1.35, Qt::SolidLine, Qt::RoundCap));
    const qreal x = width() - 3.0;
    const qreal y = height() - 3.0;
    p.drawLine(QPointF(x - 9, y), QPointF(x, y - 9));
    p.drawLine(QPointF(x - 5, y), QPointF(x, y - 5));
  }
};
} // namespace

DashWidget::DashWidget(const QString &id, QWidget *parent)
    : QFrame(parent), m_id(id) {
  setObjectName(QStringLiteral("DashWidget"));
  setFrameShape(QFrame::NoFrame);
  setAttribute(Qt::WA_StyledBackground, true);
  setAttribute(Qt::WA_Hover, true);
  setProperty("dashBlockId", id);

  m_root = new QVBoxLayout(this);
  m_root->setContentsMargins(UiScale::dp(14), UiScale::dp(12), UiScale::dp(14),
                             UiScale::dp(12));
  m_root->setSpacing(UiScale::dp(8));

  m_header = new QWidget(this);
  auto *hdrLay = new QHBoxLayout(m_header);
  hdrLay->setContentsMargins(0, 0, 0, 0);
  hdrLay->setSpacing(UiScale::dp(8));

  m_grip = new QLabel(QStringLiteral("⋮⋮"), m_header);
  m_grip->setObjectName(QStringLiteral("DashDragGrip"));
  m_grip->setCursor(Qt::SizeAllCursor);
  m_grip->setVisible(false);
  m_grip->installEventFilter(this);
  m_grip->setStyleSheet(QStringLiteral(
                            "color: %1; font-size: 14px; font-weight: 700;"
                            "background: transparent; padding: 2px 4px;")
                            .arg(muted()));
  hdrLay->addWidget(m_grip, 0);

  // Colored block badge left of the title (color accents, surfaces stay gray).
  m_badge = new QLabel(m_header);
  m_badge->setFixedSize(UiScale::dp(22), UiScale::dp(22));
  m_badge->setStyleSheet(QStringLiteral("background: transparent;"));
  hdrLay->addWidget(m_badge, 0);

  m_title = new QLabel(DashboardLayoutStore::displayName(id), m_header);
  m_title->setObjectName(QStringLiteral("DashWidgetTitle"));
  m_title->setMinimumWidth(UiScale::dp(24));
  m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  m_title->setStyleSheet(QStringLiteral(
                             "color: %1; font-size: 15px; font-weight: 600;"
                             "letter-spacing: -0.3px; background: transparent;")
                             .arg(ink()));
  hdrLay->addWidget(m_title, 1);

  // Size comes from the corner resize handle only — no duplicate S/M/L chips.

  m_btnStyle = new QPushButton(QStringLiteral("Stil"), m_header);
  m_btnStyle->setCursor(Qt::PointingHandCursor);
  m_btnStyle->setFlat(true);
  m_btnStyle->setVisible(false);
  m_btnStyle->setFixedHeight(UiScale::dp(24));
  m_btnStyle->setStyleSheet(BlopStyle::quietIconButtonQss());
  m_btnStyle->setToolTip(QStringLiteral("Hintergrund & Rahmen"));
  connect(m_btnStyle, &QPushButton::clicked, this, &DashWidget::showStyleMenu);
  hdrLay->addWidget(m_btnStyle, 0);

  // Calendar header controls: range label + ‹ › + "+ Termin" (desktop only,
  // visibility managed in updateEditAffordances).
  m_calRange = new QLabel(m_header);
  m_calRange->setVisible(false);
  m_calRange->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; font-weight: 550; background: transparent;")
                                .arg(muted()));
  hdrLay->addWidget(m_calRange, 0, Qt::AlignVCenter);

  auto makeNavBtn = [this](const QString &text, const QString &name) {
    auto *b = new QPushButton(text, m_header);
    b->setObjectName(name);
    b->setFlat(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(BlopStyle::quietIconButtonQss());
    b->setFixedSize(UiScale::dp(30), UiScale::dp(28));
    b->setVisible(false);
    return b;
  };
  // Calendar view picker: quiet pill dropdown "Monat ▾" (desktop).
  m_calViewBtn = new QPushButton(m_header);
  m_calViewBtn->setObjectName(QStringLiteral("CalView"));
  m_calViewBtn->setFlat(true);
  m_calViewBtn->setCursor(Qt::PointingHandCursor);
  m_calViewBtn->setVisible(false);
  m_calViewBtn->setFixedHeight(UiScale::dp(26));
  m_calViewBtn->setStyleSheet(quietLinkQss());
  m_calViewBtn->setToolTip(tr("Ansicht wählen"));
  connect(m_calViewBtn, &QPushButton::clicked, this, [this]() {
    QMenu menu(m_calViewBtn);
    menu.setStyleSheet(BlopOverlay::menuQss());
    const QStringList keys{QStringLiteral("monat"),
                           QStringLiteral("woche"),
                           QStringLiteral("agenda")};
    const QStringList labels{tr("Monat"), tr("Woche"), tr("Agenda")};
    for (int i = 0; i < keys.size(); ++i) {
      QAction *a = menu.addAction(labels[i]);
      a->setCheckable(true);
      a->setChecked(m_calView == keys[i]);
      const QString key = keys[i];
      connect(a, &QAction::triggered, &menu, [this, key]() {
        if (m_calView == key)
          return;
        m_calView = key;
        QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        st.setValue(QStringLiteral("dashboard/calendar.view"), key);
        syncCalViewBtn();
        rebuildBody();
      });
    }
    menu.exec(m_calViewBtn->mapToGlobal(
        QPoint(0, m_calViewBtn->height())));
  });
  hdrLay->addWidget(m_calViewBtn, 0, Qt::AlignVCenter);

  // Skeleton-Handoff: sobald ein Google-Sync endet und die Heute-Kachel
  // noch einen Platzhalter zeigt, neu aufbauen (Handoff laeuft in setBody).
  connect(&CalendarService::instance(), &CalendarService::syncStateChanged,
          this, [this](bool syncing) {
            if (!syncing && m_id == QLatin1String("today") && m_bodyHost &&
                m_bodyHost->findChild<BlopSkeleton *>())
              rebuildBody();
          });

  m_calPrev = makeNavBtn(QStringLiteral("‹"), QStringLiteral("CalPrev"));
  m_calNext = makeNavBtn(QStringLiteral("›"), QStringLiteral("CalNext"));
  m_calPrev->setFixedSize(UiScale::dp(24), UiScale::dp(24));
  m_calNext->setFixedSize(UiScale::dp(24), UiScale::dp(24));
  connect(m_calPrev, &QPushButton::clicked, this, [this]() {
    m_calSelected = m_calView == QLatin1String("monat")
                        ? m_calSelected.addMonths(-1)
                        : m_calSelected.addDays(-7);
    rebuildBody();
  });
  connect(m_calNext, &QPushButton::clicked, this, [this]() {
    m_calSelected = m_calView == QLatin1String("monat")
                        ? m_calSelected.addMonths(1)
                        : m_calSelected.addDays(7);
    rebuildBody();
  });
  hdrLay->addWidget(m_calPrev, 0, Qt::AlignVCenter);
  hdrLay->addWidget(m_calNext, 0, Qt::AlignVCenter);

  // "Heute" quiet text button — lives on the calendar nav row, visible only
  // when the shown period doesn't contain today.
  m_calToday = new QPushButton(tr("Heute"), m_header);
  m_calToday->setObjectName(QStringLiteral("CalToday2"));
  m_calToday->setFlat(true);
  m_calToday->setCursor(Qt::PointingHandCursor);
  m_calToday->setVisible(false);
  m_calToday->setStyleSheet(quietLinkQss());
  connect(m_calToday, &QPushButton::clicked, this, [this]() {
    m_calSelected = QDate::currentDate();
    rebuildBody();
  });
  hdrLay->addWidget(m_calToday, 0, Qt::AlignVCenter);

  m_calAdd = new QPushButton(QStringLiteral("+ Termin"), m_header);
  m_calAdd->setObjectName(QStringLiteral("CalAdd"));
  m_calAdd->setFlat(true);
  m_calAdd->setCursor(Qt::PointingHandCursor);
  m_calAdd->setVisible(false);
  m_calAdd->setStyleSheet(QStringLiteral(
      "QPushButton {"
      "  color: #FFFFFF; background: %1; border: none; border-radius: %2px;"
      "  padding: 0 12px; font-size: 12px; font-weight: 600;"
      "  min-height: %3px; max-height: %3px;"
      "}"
      "QPushButton:hover { background: %4; }")
                              .arg(accent())
                              .arg(UiScale::dp(8))
                              .arg(UiScale::dp(28))
                              .arg(BlopTheme::accentHover().name(QColor::HexRgb)));
  connect(m_calAdd, &QPushButton::clicked, this, [this]() {
    CalendarEvent draft;
    const QDateTime preset(m_calSelected, QTime(9, 0));
    if (!CalendarEventEditor::promptNew(this, preset, &draft))
      return;
    CalendarService::instance().createEvent(draft.title, draft.start,
                                            draft.end, draft.allDay,
                                            draft.location, draft.color);
  });
  hdrLay->addWidget(m_calAdd, 0, Qt::AlignVCenter);

  m_headerLink = new QPushButton(m_header);
  m_headerLink->setFlat(true);
  m_headerLink->setCursor(Qt::PointingHandCursor);
  m_headerLink->setVisible(false);
  m_headerLink->setStyleSheet(quietLinkQss());
  m_headerLink->setText(tr("Alle anzeigen"));
  connect(m_headerLink, &QPushButton::clicked, this, [this]() {
    if (m_id == QLatin1String("today"))
      emit maximizeCalendarRequested();
    else
      emit snapToNotesRequested();
  });
  hdrLay->addWidget(m_headerLink, 0, Qt::AlignVCenter);

  // "focus" block: gear toggles the in-tile settings view (desktop only).
  m_btnGear = new QPushButton(QStringLiteral("⚙"), m_header);
  m_btnGear->setCursor(Qt::PointingHandCursor);
  m_btnGear->setFlat(true);
  m_btnGear->setVisible(false);
  m_btnGear->setFixedSize(UiScale::dp(22), UiScale::dp(22));
  m_btnGear->setStyleSheet(BlopStyle::quietIconButtonQss());
  m_btnGear->setToolTip(tr("Fokus-Einstellungen"));
  connect(m_btnGear, &QPushButton::clicked, this, [this]() {
    m_focusSettings = !m_focusSettings;
    m_focusSig.clear();
    rebuildBody();
  });
  hdrLay->addWidget(m_btnGear, 0, Qt::AlignVCenter);

  m_root->addWidget(m_header, 0);

  m_bodyHost = new QWidget(this);
  m_bodyHost->setObjectName(QStringLiteral("DashWidgetBody"));
  m_bodyLay = new QVBoxLayout(m_bodyHost);
  m_bodyLay->setContentsMargins(0, 0, 0, 0);
  m_bodyLay->setSpacing(0);
  m_root->addWidget(m_bodyHost, 1);

  m_resizeHandle = new DashCornerGrip(this);
  m_resizeHandle->setObjectName(QStringLiteral("DashResizeHandle"));
  m_resizeHandle->setVisible(false);
  m_resizeHandle->installEventFilter(this);

#ifndef Q_OS_ANDROID
  // Floating edit toolbar pill: [⋮⋮] [S M L XL] [●] [✕]. Anchored at the
  // tile's top-right, half outside the top edge, above neighbors.
  m_toolbar = new QFrame(this);
  m_toolbar->setObjectName(QStringLiteral("DashTileBar"));
  m_toolbar->setAttribute(Qt::WA_StyledBackground, true);
  m_toolbar->setVisible(false);
  {
    auto *tl = new QHBoxLayout(m_toolbar);
    tl->setContentsMargins(UiScale::dp(4), UiScale::dp(1), UiScale::dp(4),
                           UiScale::dp(1));
    tl->setSpacing(UiScale::dp(2));
    m_toolbar->setFixedHeight(UiScale::dp(26));

    m_tbGrip = new QLabel(QStringLiteral("⋮⋮"), m_toolbar);
    m_tbGrip->setCursor(Qt::SizeAllCursor);
    m_tbGrip->setMinimumWidth(UiScale::dp(22));
    m_tbGrip->setAlignment(Qt::AlignCenter);
    m_tbGrip->installEventFilter(this);
    tl->addWidget(m_tbGrip, 0);

    const QStringList chipIds{QStringLiteral("S"), QStringLiteral("M"),
                              QStringLiteral("L"), QStringLiteral("XL")};
    for (const QString &c : chipIds) {
      auto *b = new QPushButton(c, m_toolbar);
      b->setObjectName(QStringLiteral("DashTb%1").arg(c));
      b->setCursor(Qt::PointingHandCursor);
      b->setMinimumSize(UiScale::dp(22), UiScale::dp(22));
      connect(b, &QPushButton::clicked, this, [this, c]() {
        DashSizeClass sc = DashSizeClass::S;
        if (c == QLatin1String("M"))
          sc = DashSizeClass::Tall;
        else if (c == QLatin1String("L"))
          sc = DashSizeClass::M4;
        else if (c == QLatin1String("XL"))
          sc = DashSizeClass::XL;
        emit sizeClassPicked(sc);
      });
      tl->addWidget(b, 0);
    }

    auto *color = new QPushButton(QStringLiteral("●"), m_toolbar);
    color->setObjectName(QStringLiteral("DashTbColor"));
    color->setCursor(Qt::PointingHandCursor);
    color->setMinimumSize(UiScale::dp(22), UiScale::dp(22));
    connect(color, &QPushButton::clicked, this, &DashWidget::showColorPopover);
    tl->addWidget(color, 0);

    auto *hide = new QPushButton(QStringLiteral("✕"), m_toolbar);
    hide->setObjectName(QStringLiteral("DashTbHide"));
    hide->setCursor(Qt::PointingHandCursor);
    hide->setMinimumSize(UiScale::dp(22), UiScale::dp(22));
    hide->setToolTip(tr("Ausblenden"));
    connect(hide, &QPushButton::clicked, this,
            &DashWidget::blockHideRequested);
    tl->addWidget(hide, 0);
  }
#endif

#ifndef Q_OS_ANDROID
  // Card chrome snapshots the theme — re-apply on mode switches.
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          [this]() { applyChrome(); });
  // Focus tile follows the shared timer service (every second while running).
  connect(&FocusTimerService::instance(), &FocusTimerService::changed, this,
          [this]() { syncFocus(); });
#endif

  if (m_id == QLatin1String("calendar")) {
    const QString v = QSettings(QStringLiteral("Blop"),
                                QStringLiteral("BlopApp"))
                          .value(QStringLiteral("dashboard/calendar.view"),
                                 QStringLiteral("monat"))
                          .toString();
    if (v == QLatin1String("woche") || v == QLatin1String("agenda") ||
        v == QLatin1String("monat"))
      m_calView = v;
    syncCalViewBtn();
  }

  applyChrome();
  rebuildBody();
  updateEditAffordances();
}

DashWidget *DashWidget::create(const QString &id, QWidget *parent) {
  return new DashWidget(id, parent);
}

void DashWidget::applyChrome() {
  const bool intro = (m_id == QLatin1String("intro"));
  const bool banner = DashboardLayoutStore::isBannerId(m_id);
  // Banner + intro read as page chrome outside edit — no floating gray plate
  // under the cover (Notion title block).
  const bool chromeless = banner || (intro && !m_editMode);
  const int r = UiScale::dp(cardRadiusDp());
  const bool compact = isCompact();

  QString border = QStringLiteral("transparent");
  if (m_lifted) {
    border = withAlpha(BlopTheme::accentPrimary(), 170).name(QColor::HexArgb);
  } else if (m_editMode && !banner) {
    // m_hoverT doubles as the "added tile" pulse driver in edit mode.
    border = withAlpha(BlopTheme::accentPrimary(),
                       102 + int(m_hoverT * 60))
                 .name(QColor::HexArgb);
  } else if (!chromeless && m_borderEnabled) {
    if (!m_borderColor.isEmpty())
      border = m_borderColor;
#ifdef Q_OS_ANDROID
    else if (BlopTheme::instance().isDark())
      border = QStringLiteral("rgba(255,255,255,0.08)");
    else
      border = QStringLiteral("#E5E7EB");
#else
    else if (BlopTheme::instance().isDark())
      border = QStringLiteral("rgba(255,255,255,0.06)");
    else
      border = QStringLiteral("rgba(15,23,42,0.08)");
#endif
  }

  QString bg = QStringLiteral("transparent");
  if (m_lifted) {
    bg = BlopTheme::instance().isDark() ? QStringLiteral("#2C2C2C")
                                        : QStringLiteral("#FFFFFF");
  } else if (!chromeless && m_bgEnabled) {
    if (!m_bgColor.isEmpty())
      bg = m_bgColor;
    else if (BlopTheme::instance().isDark())
      bg = QStringLiteral("#262626");
    else
      bg = QStringLiteral("#FFFFFF");
  }

  QString hoverBg;
  QString hoverBorder = m_editMode ? accent() : border;
#ifndef Q_OS_ANDROID
  // Plain system look: default cards are solid; only the border lifts on
  // hover. User colors / lifted / chromeless keep their exact behavior.
  const bool defaultCard = !m_lifted && !chromeless && m_bgEnabled &&
                           m_bgColor.isEmpty();
  if (defaultCard) {
    const bool dark = BlopTheme::instance().isDark();
    // Animated hover: bg one step lighter, border fades toward the accent.
    // The animation owns the border — the QSS :hover rule is a no-op here.
    const QColor bgA = dark ? QColor(0x26, 0x26, 0x26) : QColor(0xFF, 0xFF, 0xFF);
    const QColor bgB = dark ? QColor(0x2B, 0x2B, 0x2B) : QColor(0xFA, 0xFA, 0xFA);
    bg = lerpColor(bgA, bgB, m_hoverT).name(QColor::HexRgb);
    const QColor bdA =
        dark ? QColor(255, 255, 255, 15) : QColor(15, 23, 42, 20);
    QColor bdHot = BlopTheme::accentPrimary();
    bdHot.setAlphaF(0.30);
    const QString animBorder =
        lerpColor(bdA, bdHot, m_hoverT).name(QColor::HexArgb);
    if (!m_editMode) {
      border = animBorder;
      hoverBorder = animBorder;
    }
  }
#endif

  // Edit mode: 1.5dp accent border; normal cards keep 1px.
  const int bw = m_editMode ? qMax(1, UiScale::dp(3) / 2) : 1;
  setStyleSheet(QStringLiteral(
                    "QFrame#DashWidget {"
                    "  background: %1;"
                    "  border: %6px solid %2;"
                    "  border-radius: %3px;"
                    "}"
                    "QFrame#DashWidget:hover {"
                    "%4"
                    "  border-color: %5;"
                    "}")
                    .arg(bg, border, QString::number(r),
                         hoverBg.isEmpty()
                             ? QString()
                             : QStringLiteral("  background: %1;").arg(hoverBg),
                         hoverBorder)
                    .arg(bw));
  setGraphicsEffect(nullptr);
  const QString editInk = QStringLiteral("#9CA3AF");
  if (m_grip) {
    m_grip->setStyleSheet(QStringLiteral(
                              "color: %1; font-size: 14px; font-weight: 700;"
                              "background: transparent; padding: 2px 4px;")
                              .arg(m_editMode ? editInk : muted()));
  }
  if (m_title) {
    // In-tile title: ink-colored, 13px/650 (Mosaik tiles read as cards).
    const int titlePx = 13;
    m_title->setStyleSheet(
        QStringLiteral("color: %1; font-size: %2px; font-weight: 650;"
                       "letter-spacing: 0.15px; background: transparent;")
            .arg(m_editMode ? editInk : ink())
            .arg(titlePx));
  }
  if (m_badge) {
    const QPixmap pm = DashParts::blockBadgePixmap(m_id, UiScale::dp(22));
    m_badge->setPixmap(pm);
    m_badge->setVisible(!pm.isNull());
  }
  if (m_root) {
    if (banner) {
      // Full-bleed cover — never switch to card insets (that read as a gray bar).
      m_root->setContentsMargins(0, 0, 0, 0);
      m_root->setSpacing(0);
    } else if (intro && !m_editMode) {
      // Breathe under the cover — greeting descenders + CTA chips need room.
      m_root->setContentsMargins(UiScale::dp(4), UiScale::dp(8),
                                 UiScale::dp(4), UiScale::dp(10));
      m_root->setSpacing(UiScale::dp(4));
    } else if (compact) {
      m_root->setContentsMargins(UiScale::dp(10), UiScale::dp(8),
                                 UiScale::dp(10), UiScale::dp(8));
      m_root->setSpacing(UiScale::dp(6));
    } else {
      m_root->setContentsMargins(UiScale::dp(14), UiScale::dp(12),
                                 UiScale::dp(14), UiScale::dp(12));
      m_root->setSpacing(UiScale::dp(8));
    }
  }
  adaptHeaderDensity();
}

void DashWidget::applyChromePrefs(bool bgEnabled, bool borderEnabled,
                                  const QString &bgColor,
                                  const QString &borderColor) {
  m_bgEnabled = bgEnabled;
  m_borderEnabled = borderEnabled;
  m_bgColor = bgColor;
  m_borderColor = borderColor;
  applyChrome();
}

void DashWidget::setEditMode(bool on) {
  const bool changed = (m_editMode != on);
  m_editMode = on;
  updateEditAffordances();
  applyChrome();
  // Intro edit affordance + calendar chrome depend on edit/size state.
  if (changed && (m_id == QLatin1String("intro") ||
                  m_id == QLatin1String("calendar"))) {
    rebuildBody();
    // buildCalendar() reparents fresh Cal* buttons — re-hide after rebuild.
    updateEditAffordances();
  }
}

void DashWidget::setPhoneMode(bool phone) {
  if (m_phone == phone)
    return;
  m_phone = phone;
  updateEditAffordances();
}

void DashWidget::updateEditAffordances() {
  const bool showChrome = m_editMode;
  // On phone the board is a stack — move/resize handles do nothing.
  const bool showHandles = m_editMode && !m_phone;
  if (m_grip)
    m_grip->setVisible(false); // drag affordance moved into the tile toolbar
  if (m_btnStyle)
    m_btnStyle->setVisible(false); // replaced by the toolbar's ● color popover
  if (m_toolbar) {
    const bool showTb = showHandles && !DashboardLayoutStore::isBannerId(m_id);
    m_toolbar->setVisible(showTb);
    if (showTb) {
      layoutTileToolbar();
      syncTileToolbar();
      m_toolbar->raise();
    }
  }
  if (m_resizeHandle) {
    m_resizeHandle->setVisible(showHandles);
    if (showHandles)
      layoutResizeHandle();
  }
  // Intro / banner read as page chrome — hide card title outside edit.
  // Banner keeps chromeless even while editing (hero owns cover/wash controls).
  if (m_title) {
    if (DashboardLayoutStore::isBannerId(m_id))
      m_title->setVisible(false);
    else {
      const bool chromeless = (m_id == QLatin1String("intro"));
      m_title->setVisible(!chromeless || m_editMode);
    }
  }
  if (m_header) {
    if (DashboardLayoutStore::isBannerId(m_id))
      m_header->setVisible(false);
    else {
      const bool chromeless = (m_id == QLatin1String("intro"));
      m_header->setVisible(m_editMode || !chromeless);
    }
  }
  if (m_btnStyle && DashboardLayoutStore::isBannerId(m_id))
    m_btnStyle->setVisible(false);
  if (m_grip && DashboardLayoutStore::isBannerId(m_id))
    m_grip->setVisible(false);
  if (auto *hero = findChild<DashDeskHero *>())
    hero->setEditMode(m_editMode);
  const bool calBlock = m_id == QLatin1String("calendar");
  const bool todayBlock = m_id == QLatin1String("today");
  // Desktop-only header controls (the member buttons exist on every block —
  // on Android the reparented CalendarDayView buttons own these names).
  const QStringList navNames{QStringLiteral("CalToday"),
                             QStringLiteral("CalPrev"),
                             QStringLiteral("CalNext")};
  for (const QString &name : navNames) {
    if (auto *btn = findChild<QPushButton *>(name))
      btn->setVisible(calBlock && !m_editMode);
  }
  for (const QString &name : {QStringLiteral("CalAdd")}) {
    for (auto *btn : findChildren<QPushButton *>(name))
      btn->setVisible((calBlock || todayBlock) && !m_editMode && !m_phone);
  }
  if (m_calRange)
    m_calRange->setVisible((calBlock || todayBlock) && !m_editMode && !m_phone);
  if (m_calToday)
    m_calToday->setVisible(calBlock && m_calTodayWanted && !m_editMode &&
                           !m_phone);
  if (m_calViewBtn)
    m_calViewBtn->setVisible(calBlock && !m_editMode && !m_phone);
  if (m_headerLink) {
    const bool linked = m_id == QLatin1String("recent") || todayBlock;
    m_headerLink->setText(todayBlock ? QStringLiteral("Kalender")
                                     : QStringLiteral("Alle anzeigen"));
    m_headerLink->setVisible(linked && !m_editMode && !m_phone);
  }
  if (m_btnGear)
    m_btnGear->setVisible(m_id == QLatin1String("focus") && !m_editMode &&
                          !m_phone);
  adaptHeaderDensity();
}

void DashWidget::setLifted(bool lifted) {
  if (m_lifted == lifted)
    return;
  m_lifted = lifted;
  applyChrome();
}

void DashWidget::setSizeClass(DashSizeClass sizeClass) {
  if (m_sizeClass == sizeClass)
    return;
  const int wasCs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const int wasRs = DashboardLayoutStore::rowSpanFor(m_sizeClass);
  m_sizeClass = sizeClass;
  const int isCs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const int isRs = DashboardLayoutStore::rowSpanFor(m_sizeClass);
  const bool wasTiny = wasCs <= 3 || wasRs <= 2;
  const bool isTiny = isCs <= 3 || isRs <= 2;
  if (wasCs != isCs || wasRs != isRs || wasTiny != isTiny ||
      m_id == QLatin1String("calendar") || m_id == QLatin1String("shortcuts") ||
      m_id == QLatin1String("recent") || m_id == QLatin1String("todos") ||
      m_id == QLatin1String("stats") ||
      m_id == QLatin1String("today"))
    rebuildBody();
  adaptHeaderDensity();
  applyChrome();
}

int DashWidget::cardRadiusDp() { return 14; }

void DashWidget::layoutResizeHandle() {
  if (!m_resizeHandle)
    return;
  const int grip = UiScale::dp(16);
  const int inset = UiScale::dp(6);
  m_resizeHandle->setGeometry(width() - grip - inset, height() - grip - inset,
                              grip, grip);
  m_resizeHandle->raise();
}

void DashWidget::setBody(QWidget *body) {
  // Skeleton-Handoff (Heute-Kachel): ein laufendes Skeleton kurz am
  // m_bodyHost parken, damit der Crossfade auf den echten Inhalt laufen
  // kann (statt es mit dem alten Body zu loeschen).
  BlopSkeleton *oldSkel =
      (m_id == QLatin1String("today"))
          ? m_bodyHost->findChild<BlopSkeleton *>()
          : nullptr;
  if (oldSkel) {
    oldSkel->setParent(m_bodyHost);
    oldSkel->hide();
  }
  // Never delete synchronously: a rebuild can be triggered from a child's
  // own event handler (e.g. FocusDial drag → service → syncFocus). Detach
  // first so findChild can't hit the stale body, then defer the delete.
  while (QLayoutItem *it = m_bodyLay->takeAt(0)) {
    if (QWidget *w = it->widget()) {
      w->hide();
      w->setParent(nullptr);
      w->deleteLater();
    }
    delete it;
  }
  if (body) {
    body->setParent(m_bodyHost);
    // Intro hugs content — stretch would invent empty white under the CTAs.
    const int stretch = (m_id == QLatin1String("intro")) ? 0 : 1;
    m_bodyLay->addWidget(body, stretch);
  }
  QWidget *newEvents =
      body ? body->findChild<QWidget *>(QStringLiteral("DashTodayEvents"))
           : nullptr;
  if (oldSkel && newEvents) {
    newEvents->hide();
    QPointer<BlopSkeleton> safe(oldSkel);
    QTimer::singleShot(0, this, [this, safe, newEvents]() {
      if (!safe || !newEvents || !m_bodyHost)
        return;
      const QPoint pos = newEvents->mapTo(m_bodyHost, QPoint(0, 0));
      safe->setGeometry(QRect(pos, newEvents->size()));
      safe->show();
      safe->raise();
      BlopMotionFx::handoff(safe, newEvents);
      QTimer::singleShot(BlopMotion::duration(BlopMotion::kStandard) + 60,
                         safe, [safe]() {
                           if (safe)
                             safe->deleteLater();
                         });
    });
  } else if (oldSkel) {
    oldSkel->deleteLater();
  }
}

QSize DashWidget::sizeHint() const {
  if (m_id == QLatin1String("intro") && m_root) {
    const int w = width() > 0 ? width() : UiScale::dp(480);
    m_root->activate();
    // Greeting + meta + CTA row — floor beats underreported stylesheet hints.
    const int h = qMax(UiScale::dp(176),
                       qMax(m_root->totalSizeHint().height(),
                            m_root->totalMinimumSize().height()));
    return QSize(w, h);
  }
  return QFrame::sizeHint();
}

QSize DashWidget::minimumSizeHint() const {
  if (m_id == QLatin1String("intro") && m_root) {
    const int w = width() > 0 ? width() : UiScale::dp(280);
    m_root->activate();
    const int h = qMax(UiScale::dp(176),
                       qMax(m_root->totalMinimumSize().height(),
                            m_root->totalSizeHint().height()));
    return QSize(w, h);
  }
  return QFrame::minimumSizeHint();
}

void DashWidget::refreshContent() {
  // Keep the banner widget alive across board refreshes so an open file dialog
  // / in-progress crop cannot leave a stale hero on screen without its cover.
  if (DashboardLayoutStore::isBannerId(m_id)) {
    if (auto *hero = findChild<DashDeskHero *>()) {
      hero->reloadCover();
      hero->setEditMode(m_editMode);
      return;
    }
  }
  rebuildBody();
}

void DashWidget::rebuildBody() {
  QWidget *body = nullptr;
  if (m_id == QLatin1String("intro"))
    body = buildIntro();
  else if (DashboardLayoutStore::isBannerId(m_id))
    body = buildBanner();
  else if (m_id == QLatin1String("today"))
    body = buildToday();
  else if (m_id == QLatin1String("stats"))
    body = buildStats();
  else if (m_id == QLatin1String("todos"))
    body = buildTodos();
  else if (m_id == QLatin1String("focus"))
    body = buildFocus();
  else if (m_id == QLatin1String("study"))
    body = buildStudy();
  else if (m_id == QLatin1String("calendar"))
    body = buildCalendar();
  else if (m_id == QLatin1String("recent"))
    body = buildRecent();
  else if (m_id == QLatin1String("shortcuts"))
    body = buildShortcuts();
  setBody(body);
}

#ifdef Q_OS_ANDROID
QWidget *DashWidget::buildIntro() {
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, UiScale::dp(28), 0, UiScale::dp(4));
  lay->setSpacing(UiScale::dp(8));

  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString custom =
      st.value(QStringLiteral("dashboard/intro.customGreeting")).toString().trimmed();
  QString hello = custom;
  if (hello.isEmpty()) {
    const int h = QTime::currentTime().hour();
    if (h < 11)
      hello = BlopLocale::instance().goodMorning();
    else if (h < 17)
      hello = BlopLocale::instance().goodAfternoon();
    else
      hello = BlopLocale::instance().goodEvening();
  }

  auto *helloLbl = new QLabel(hello, body);
  helloLbl->setWordWrap(true);
  helloLbl->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  const int helloPx = m_sizeClass == DashSizeClass::Title ? 28 : 32;
  // Real QFont so sizeHint/fontMetrics include descenders (stylesheet fonts don't).
  QFont helloFont = helloLbl->font();
  helloFont.setPixelSize(helloPx);
  helloFont.setWeight(QFont::DemiBold);
  helloFont.setLetterSpacing(QFont::AbsoluteSpacing, -1.0);
  helloLbl->setFont(helloFont);
  helloLbl->setStyleSheet(
      QStringLiteral("color: %1; background: transparent; padding: 0;")
          .arg(ink()));
  const int helloH =
      QFontMetrics(helloFont).height() + UiScale::dp(6);
  helloLbl->setFixedHeight(helloH);
  lay->addWidget(helloLbl);

  int open = 0;
  for (const auto &t : TodoStore::load()) {
    if (!t.done)
      ++open;
  }
  const int events =
      CalendarService::instance().eventsForDay(QDate::currentDate()).size();
  const QString dateStr = BlopLocale::instance().formatDate(
      QDate::currentDate(), QStringLiteral("dddd, d. MMMM"));

  QString focus;
  if (events == 0 && open == 0) {
    focus = BlopLocale::instance().isGerman()
                ? QStringLiteral("ruhiger Tag")
                : QStringLiteral("quiet day");
  } else {
    QStringList bits;
    if (events > 0) {
      if (BlopLocale::instance().isGerman())
        bits << (events == 1 ? QStringLiteral("1 Termin")
                             : QStringLiteral("%1 Termine").arg(events));
      else
        bits << (events == 1 ? QStringLiteral("1 event")
                             : QStringLiteral("%1 events").arg(events));
    }
    if (open > 0) {
      if (BlopLocale::instance().isGerman())
        bits << (open == 1 ? QStringLiteral("1 Aufgabe")
                           : QStringLiteral("%1 Aufgaben").arg(open));
      else
        bits << (open == 1 ? QStringLiteral("1 task")
                           : QStringLiteral("%1 tasks").arg(open));
    }
    focus = bits.join(QStringLiteral(" · "));
  }

  auto *meta = new QLabel(
      QStringLiteral("%1  ·  %2").arg(dateStr, focus), body);
  meta->setWordWrap(true);
  meta->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  QFont metaFont = meta->font();
  metaFont.setPixelSize(13);
  metaFont.setWeight(QFont::Medium);
  meta->setFont(metaFont);
  meta->setStyleSheet(
      QStringLiteral("color: %1; background: transparent;")
          .arg(muted()));
  meta->setFixedHeight(QFontMetrics(metaFont).height() + UiScale::dp(2));
  lay->addWidget(meta);

  // Quick actions fill the empty title strip — Notion-page feeling.
  auto *actions = new QWidget(body);
  actions->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  auto *actLay = new QHBoxLayout(actions);
  actLay->setContentsMargins(0, UiScale::dp(2), 0, 0);
  actLay->setSpacing(UiScale::dp(10));
  struct Quick {
    const char *de;
    const char *en;
    std::function<void()> fire;
  };
  const QList<Quick> quicks = {
      {"Neue Notiz", "New note", [this]() { emit newNoteRequested(); }},
      {"Bibliothek", "Library", [this]() { emit snapToNotesRequested(); }},
      {"Lernen", "Study", [this]() { emit studyRequested(); }},
  };
  const QString chipBg =
      BlopTheme::instance().isDark() ? QStringLiteral("rgba(255,255,255,0.09)")
                                     : QStringLiteral("rgba(55,53,47,0.08)");
  const QString chipHover =
      BlopTheme::instance().isDark() ? QStringLiteral("rgba(255,255,255,0.14)")
                                     : QStringLiteral("rgba(55,53,47,0.12)");
  const QColor accC = BlopTheme::accentPrimary();
  const QString primaryBg =
      QStringLiteral("rgba(%1,%2,%3,%4)")
          .arg(accC.red())
          .arg(accC.green())
          .arg(accC.blue())
          .arg(BlopTheme::instance().isDark() ? QStringLiteral("0.22")
                                              : QStringLiteral("0.14"));
  const QString primaryHover =
      QStringLiteral("rgba(%1,%2,%3,%4)")
          .arg(accC.red())
          .arg(accC.green())
          .arg(accC.blue())
          .arg(BlopTheme::instance().isDark() ? QStringLiteral("0.32")
                                              : QStringLiteral("0.22"));
  bool first = true;
  for (const auto &q : quicks) {
    auto *btn = new QPushButton(
        BlopLocale::instance().isGerman() ? QString::fromUtf8(q.de)
                                          : QString::fromUtf8(q.en),
        actions);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFlat(true);
    btn->setMinimumHeight(UiScale::dp(36));
    const bool primary = first;
    first = false;
    btn->setStyleSheet(
        QStringLiteral("QPushButton {"
                       "  background: %1; border: none; border-radius: %2px;"
                       "  color: %3; font-size: 14px; font-weight: 600;"
                       "  padding: 8px 14px;"
                       "}"
                       "QPushButton:hover { background: %4; }")
            .arg(primary ? primaryBg : chipBg)
            .arg(UiScale::dp(12))
            .arg(primary ? accC.name(QColor::HexRgb) : ink())
            .arg(primary ? primaryHover : chipHover));
    connect(btn, &QPushButton::clicked, this, q.fire);
    actLay->addWidget(btn, 0);
  }
  actLay->addStretch(1);
  lay->addWidget(actions);

  if (m_editMode) {
    auto *edit = new QPushButton(
        BlopLocale::instance().isGerman() ? QStringLiteral("Text anpassen…")
                                          : QStringLiteral("Edit text…"),
        body);
    edit->setCursor(Qt::PointingHandCursor);
    edit->setFlat(true);
    edit->setStyleSheet(
        QStringLiteral("QPushButton { color: %1; font-size: 12px; font-weight: 550;"
                       "  background: transparent; border: none; text-align: left;"
                       "  padding: 4px 0; }"
                       "QPushButton:hover { color: %2; }")
            .arg(accent(), BlopTheme::accentHover().name(QColor::HexRgb)));
    connect(edit, &QPushButton::clicked, this, [this, edit]() {
      QList<BlopInWindowMenu::Item> items;
      BlopInWindowMenu::Item custom;
      custom.label = QStringLiteral("Text ändern…");
      custom.glyph = QStringLiteral("pencil");
      custom.handler = [this]() {
        QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        const QString cur =
            st.value(QStringLiteral("dashboard/intro.customGreeting"))
                .toString();
        const QString next = BlopDialogs::promptText(
            this, QStringLiteral("Begrüßung"),
            QStringLiteral("Eigener Begrüßungstext:"), cur);
        // Cancel returns empty — keep existing custom text.
        if (next.isEmpty())
          return;
        st.setValue(QStringLiteral("dashboard/intro.customGreeting"),
                    next.trimmed());
        emit contentChanged();
        rebuildBody();
      };
      items.push_back(custom);
      BlopInWindowMenu::Item auto_;
      auto_.label = QStringLiteral("Automatisch (Tageszeit)");
      auto_.glyph = QStringLiteral("undo");
      auto_.handler = [this]() {
        QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        st.remove(QStringLiteral("dashboard/intro.customGreeting"));
        emit contentChanged();
        rebuildBody();
      };
      items.push_back(auto_);
      BlopInWindowMenu::show(
          this, edit->mapToGlobal(QPoint(0, edit->height())), items);
    });
    lay->addWidget(edit, 0, Qt::AlignLeft);
  }

  return body;
}
#else
QWidget *DashWidget::buildIntro() {
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, UiScale::dp(20), 0, UiScale::dp(4));
  lay->setSpacing(UiScale::dp(8));

  QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
  const QString custom =
      st.value(QStringLiteral("dashboard/intro.customGreeting")).toString().trimmed();
  QString hello = custom;
  if (hello.isEmpty()) {
    const int h = QTime::currentTime().hour();
    if (h < 11)
      hello = BlopLocale::instance().goodMorning();
    else if (h < 17)
      hello = BlopLocale::instance().goodAfternoon();
    else
      hello = BlopLocale::instance().goodEvening();
  }

  // Greeting row: hello left, quiet Anpassen/⋯ top-right.
  auto *top = new QWidget(body);
  auto *topLay = new QHBoxLayout(top);
  topLay->setContentsMargins(0, 0, 0, 0);
  topLay->setSpacing(UiScale::dp(8));

  const QString uname =
      st.value(QStringLiteral("username")).toString().trimmed();
  auto *helloLbl = new QLabel(top);
  if (!uname.isEmpty() && uname != QLatin1String("Gast")) {
    helloLbl->setTextFormat(Qt::RichText);
    helloLbl->setText(
        QStringLiteral("%1, <span style=\"color:%2;\">%3</span>")
            .arg(hello.toHtmlEscaped(), accent(), uname.toHtmlEscaped()));
  } else {
    helloLbl->setText(hello);
  }
  helloLbl->setWordWrap(false);
  QFont helloFont = helloLbl->font();
  helloFont.setPixelSize(20);
  helloFont.setWeight(QFont::Bold);
  helloFont.setLetterSpacing(QFont::AbsoluteSpacing, -0.4);
  helloLbl->setFont(helloFont);
  helloLbl->setStyleSheet(
      QStringLiteral("color: %1; background: transparent; padding: 0;")
          .arg(ink()));
  helloLbl->setFixedHeight(QFontMetrics(helloFont).height() + UiScale::dp(6));
  topLay->addWidget(helloLbl, 0);
  topLay->addStretch(1);

  auto *anpassen = new QPushButton(
      m_editMode ? QStringLiteral("Fertig") : QStringLiteral("Anpassen"), top);
  anpassen->setObjectName(QStringLiteral("DashAnpassen"));
  anpassen->setCursor(Qt::PointingHandCursor);
  anpassen->setFlat(true);
  if (m_editMode) {
    anpassen->setFixedHeight(UiScale::dp(28));
    anpassen->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  color: #FFFFFF; background: %1; border: none; border-radius: 8px;"
        "  padding: 0 12px; font-size: 12px; font-weight: 600;"
        "}"
        "QPushButton:hover { background: %2; }")
        .arg(accent(), BlopTheme::accentHover().name(QColor::HexRgb)));
  } else {
    anpassen->setStyleSheet(quietLinkQss());
  }
  connect(anpassen, &QPushButton::clicked, this,
          &DashWidget::editModeRequested);
  topLay->addWidget(anpassen, 0, Qt::AlignVCenter);

  if (m_editMode) {
    auto *tiles = new QPushButton(QStringLiteral("Kacheln"), top);
    tiles->setCursor(Qt::PointingHandCursor);
    tiles->setFlat(true);
    tiles->setFixedHeight(UiScale::dp(28));
    tiles->setStyleSheet(quietLinkQss());
    connect(tiles, &QPushButton::clicked, this,
            &DashWidget::blocksPanelRequested);
    topLay->addWidget(tiles, 0, Qt::AlignVCenter);
  }

  if (m_editMode) {
    auto *more = new QPushButton(QStringLiteral("⋯"), top);
    more->setCursor(Qt::PointingHandCursor);
    more->setFlat(true);
    more->setFixedWidth(UiScale::dp(32));
    more->setStyleSheet(quietLinkQss());
    connect(more, &QPushButton::clicked, this,
            &DashWidget::overflowMenuRequested);
    topLay->addWidget(more, 0, Qt::AlignVCenter);
  }
  lay->addWidget(top);

  const DashParts::BoardStats bst = DashParts::boardStats();
  const QString dateStr = BlopLocale::instance().formatDate(
      QDate::currentDate(), QStringLiteral("dddd, d. MMMM"));
  auto *meta = new CountUpLabel(
      [this, dateStr, bst](double t) {
        const int open = qRound(bst.openTodos * t);
        const int notes = qRound(bst.notes * t);
        const int favs = qRound(bst.favorites * t);
        return QStringLiteral("%1 · %2 · %3 · %4")
            .arg(dateStr,
                 open == 1 ? QStringLiteral("1 Aufgabe offen")
                           : tr("%1 Aufgaben offen").arg(open),
                 notes == 1 ? QStringLiteral("1 Notiz")
                            : tr("%1 Notizen").arg(notes),
                 favs == 1 ? QStringLiteral("1 Favorit")
                           : tr("%1 Favoriten").arg(favs));
      },
      body);
  meta->setWordWrap(true);
  meta->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  QFont metaFont = meta->font();
  metaFont.setPixelSize(12);
  metaFont.setWeight(QFont::Medium);
  meta->setFont(metaFont);
  meta->setStyleSheet(
      QStringLiteral("color: %1; background: transparent;").arg(muted()));
  meta->setFixedHeight(QFontMetrics(metaFont).height() + UiScale::dp(2));
  lay->addWidget(meta);

  // Capture row: quick todo field + primary "Neue Notiz".
  auto *row = new QWidget(body);
  auto *rowLay = new QHBoxLayout(row);
  rowLay->setContentsMargins(0, UiScale::dp(4), 0, 0);
  rowLay->setSpacing(UiScale::dp(10));

  auto *capture = new QLineEdit(row);
  capture->setPlaceholderText(
      QStringLiteral("Was steht an? (Enter = neue Aufgabe)"));
  capture->setClearButtonEnabled(true);
  const int capRad = UiScale::dp(10);
  const bool capDark = BlopTheme::instance().isDark();
  capture->setStyleSheet(QStringLiteral(
      "QLineEdit {"
      "  color: %1; background: %2; border: 1px solid %3;"
      "  border-radius: %4px; padding: 4px 12px; font-size: 13px;"
      "}"
      "QLineEdit:focus { border: 1px solid %5; }")
                             .arg(ink(),
                                  capDark
                                      ? QStringLiteral("rgba(0,0,0,0.22)")
                                      : QStringLiteral("rgba(255,255,255,0.80)"),
                                  capDark
                                      ? QStringLiteral("rgba(255,255,255,0.10)")
                                      : QStringLiteral("rgba(15,23,42,0.12)"),
                                  QString::number(capRad),
                                  BlopTheme::accentPrimary().name(QColor::HexRgb)));
  capture->setFixedHeight(UiScale::dp(32));
  connect(capture, &QLineEdit::returnPressed, this, [this, capture]() {
    const QString t = capture->text().trimmed();
    if (t.isEmpty())
      return;
    TodoStore::add(t);
    capture->clear();
    emit contentChanged();
  });
  rowLay->addWidget(capture, 1);

  const QColor accC = BlopTheme::accentPrimary();
  auto *newNote = new QPushButton(QStringLiteral("Neue Notiz"), row);
  newNote->setCursor(Qt::PointingHandCursor);
  newNote->setFixedHeight(UiScale::dp(28));
  newNote->setStyleSheet(QStringLiteral(
      "QPushButton {"
      "  color: #FFFFFF; background: %1; border: none; border-radius: %2px;"
      "  padding: 0 12px; font-size: 12px; font-weight: 600;"
      "}"
      "QPushButton:hover { background: %3; }")
                             .arg(accC.name(QColor::HexRgb))
                             .arg(UiScale::dp(8))
                             .arg(BlopTheme::accentHover().name(QColor::HexRgb)));
  connect(newNote, &QPushButton::clicked, this,
          &DashWidget::newNoteRequested);
  rowLay->addWidget(newNote, 0);
  lay->addWidget(row);

  if (m_editMode) {
    auto *edit = new QPushButton(QStringLiteral("Text anpassen…"), body);
    edit->setCursor(Qt::PointingHandCursor);
    edit->setFlat(true);
    edit->setStyleSheet(
        QStringLiteral("QPushButton { color: %1; font-size: 12px; font-weight: 550;"
                       "  background: transparent; border: none; text-align: left;"
                       "  padding: 4px 0; }"
                       "QPushButton:hover { color: %2; }")
            .arg(accent(), BlopTheme::accentHover().name(QColor::HexRgb)));
    connect(edit, &QPushButton::clicked, this, [this, edit]() {
      QList<BlopInWindowMenu::Item> items;
      BlopInWindowMenu::Item custom;
      custom.label = QStringLiteral("Text ändern…");
      custom.glyph = QStringLiteral("pencil");
      custom.handler = [this]() {
        QSettings st2(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        const QString cur =
            st2.value(QStringLiteral("dashboard/intro.customGreeting"))
                .toString();
        const QString next = BlopDialogs::promptText(
            this, QStringLiteral("Begrüßung"),
            QStringLiteral("Eigener Begrüßungstext:"), cur);
        if (next.isEmpty())
          return;
        st2.setValue(QStringLiteral("dashboard/intro.customGreeting"),
                     next.trimmed());
        emit contentChanged();
        rebuildBody();
      };
      items.push_back(custom);
      BlopInWindowMenu::Item auto_;
      auto_.label = QStringLiteral("Automatisch (Tageszeit)");
      auto_.glyph = QStringLiteral("undo");
      auto_.handler = [this]() {
        QSettings st2(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        st2.remove(QStringLiteral("dashboard/intro.customGreeting"));
        emit contentChanged();
        rebuildBody();
      };
      items.push_back(auto_);
      BlopInWindowMenu::show(
          this, edit->mapToGlobal(QPoint(0, edit->height())), items);
    });
    lay->addWidget(edit, 0, Qt::AlignLeft);
  }

  return body;
}
#endif

QWidget *DashWidget::buildBanner() {
  auto *hero = new DashDeskHero(m_id);
  hero->setEditMode(m_editMode);
  connect(hero, &DashDeskHero::removeRequested, this, [this]() {
    emit removeBannerRequested(m_id);
  });
  return hero;
}

bool DashWidget::eventFilter(QObject *watched, QEvent *event) {
  if (m_editMode && event->type() == QEvent::MouseButtonPress) {
    const auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      if (watched == m_grip) {
        emit dragHandlePressed(me->globalPosition().toPoint());
        return true;
      }
      if (watched == m_resizeHandle) {
        emit resizeHandlePressed(me->globalPosition().toPoint());
        return true;
      }
      if (watched == m_tbGrip) {
        emit dragHandlePressed(me->globalPosition().toPoint());
        return true;
      }
    }
  }
  return QFrame::eventFilter(watched, event);
}

void DashWidget::animateHover(qreal target) {
#ifndef Q_OS_ANDROID
  if (BlopMotion::reduceMotion() || m_editMode || m_phone) {
    m_hoverT = target;
    applyChrome();
    return;
  }
  if (m_hoverAnim)
    m_hoverAnim->stop();
  auto *a = new QVariantAnimation(this);
  a->setStartValue(m_hoverT);
  a->setEndValue(target);
  a->setDuration(BlopMotion::duration(140));
  a->setEasingCurve(QEasingCurve::OutCubic);
  connect(a, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_hoverT = v.toDouble();
            applyChrome();
          });
  m_hoverAnim = a;
  a->start(QAbstractAnimation::DeleteWhenStopped);
#else
  m_hoverT = target;
#endif
}

void DashWidget::enterEvent(QEnterEvent *event) {
  QFrame::enterEvent(event);
  if (m_resizeHandle)
    m_resizeHandle->update();
  animateHover(1.0);
}

void DashWidget::leaveEvent(QEvent *event) {
  QFrame::leaveEvent(event);
  if (m_resizeHandle)
    m_resizeHandle->update();
  animateHover(0.0);
}

void DashWidget::resizeEvent(QResizeEvent *event) {
  QFrame::resizeEvent(event);
  if (m_editMode) {
    layoutResizeHandle();
    layoutTileToolbar();
  }
  adaptHeaderDensity();
}

#ifndef Q_OS_ANDROID
void DashWidget::layoutTileToolbar() {
  if (!m_toolbar)
    return;
  m_toolbar->adjustSize();
  const QSize sz = m_toolbar->sizeHint();
  // Top-right, overlapping the top edge by half its height.
  m_toolbar->setGeometry(qMax(0, width() - sz.width() - UiScale::dp(10)),
                         -sz.height() / 2, sz.width(), sz.height());
  m_toolbar->raise();
}

void DashWidget::syncTileToolbar() {
  if (!m_toolbar)
    return;
  const bool dark = BlopTheme::instance().isDark();
  m_toolbar->setStyleSheet(QStringLiteral(
      "QFrame#DashTileBar {"
      "  background: %1; border: 1px solid %2; border-radius: %3px;"
      "}")
      .arg(dark ? QStringLiteral("#2E2E2E") : QStringLiteral("#FFFFFF"),
           dark ? QStringLiteral("rgba(255,255,255,0.12)")
                : QStringLiteral("rgba(15,23,42,0.12)"),
           QString::number(UiScale::dp(10))));
  if (m_tbGrip)
    m_tbGrip->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; font-weight: 700; padding: 0 2px;")
                                .arg(muted()));
  struct Map {
    const char *obj;
    DashSizeClass sc;
  };
  const Map maps[] = {{"DashTbS", DashSizeClass::S},
                      {"DashTbM", DashSizeClass::Tall},
                      {"DashTbL", DashSizeClass::M4},
                      {"DashTbXL", DashSizeClass::XL}};
  for (const Map &mm : maps) {
    auto *b = m_toolbar->findChild<QPushButton *>(QLatin1String(mm.obj));
    if (!b)
      continue;
    const bool on = m_sizeClass == mm.sc;
    b->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  color: %1; background: %2; border: none; border-radius: %3px;"
        "  padding: 0 6px; font-size: 11px; font-weight: 600;"
        "}"
        "QPushButton:hover { background: %5; }")
        .arg(on ? accent() : muted(),
             on ? BlopTheme::accentSubtle().name(QColor::HexArgb)
                : QStringLiteral("transparent"),
             QString::number(UiScale::dp(9)),
             dark ? QStringLiteral("rgba(255,255,255,0.08)")
                  : QStringLiteral("rgba(15,23,42,0.06)")));
  }
  for (const char *obj : {"DashTbColor", "DashTbHide"}) {
    if (auto *b = m_toolbar->findChild<QPushButton *>(QLatin1String(obj))) {
      b->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  color: %1; background: transparent; border: none;"
          "  border-radius: %2px; padding: 0 4px; font-size: 11px;"
          "}"
          "QPushButton:hover { background: %3; }")
          .arg(muted(), QString::number(UiScale::dp(9)),
               dark ? QStringLiteral("rgba(255,255,255,0.08)")
                    : QStringLiteral("rgba(15,23,42,0.06)")));
    }
  }
}

/// Blend `tint` over `base` at `a` alpha → resulting opaque color.
static QColor tintOver(const QColor &base, const QColor &tint, qreal a) {
  return QColor::fromRgbF(tint.redF() * a + base.redF() * (1.0 - a),
                          tint.greenF() * a + base.greenF() * (1.0 - a),
                          tint.blueF() * a + base.blueF() * (1.0 - a));
}

void DashWidget::showColorPopover() {
  auto *pop = new QFrame(this, Qt::Popup | Qt::FramelessWindowHint);
  pop->setAttribute(Qt::WA_StyledBackground, true);
  pop->setAttribute(Qt::WA_DeleteOnClose, true);
  const bool dark = BlopTheme::instance().isDark();
  pop->setStyleSheet(QStringLiteral(
      "QFrame { background: %1; border: 1px solid %2; border-radius: %3px; }")
      .arg(dark ? QStringLiteral("#2E2E2E") : QStringLiteral("#FFFFFF"),
           dark ? QStringLiteral("rgba(255,255,255,0.12)")
                : QStringLiteral("rgba(15,23,42,0.12)"),
           QString::number(UiScale::dp(10))));
  auto *lay = new QVBoxLayout(pop);
  lay->setContentsMargins(UiScale::dp(10), UiScale::dp(10), UiScale::dp(10),
                          UiScale::dp(10));
  lay->setSpacing(UiScale::dp(6));

  const QColor card =
      dark ? QColor(0x26, 0x26, 0x26) : QColor(0xFF, 0xFF, 0xFF);
  const qreal tintA = dark ? 0.14 : 0.10;
  struct Sw {
    QString name;
    QColor tint; // invalid = Standard
  };
  const QVector<Sw> swatches{
      {tr("Standard"), QColor()},
      {tr("Lila"), QColor(0x8B, 0x5C, 0xF6)},
      {tr("Blau"), QColor(0x5B, 0x9D, 0xFF)},
      {tr("Türkis"), QColor(0x14, 0xB8, 0xA6)},
      {tr("Grün"), QColor(0x10, 0xB9, 0x81)},
      {tr("Gelb"), QColor(0xEA, 0xB3, 0x08)},
      {tr("Orange"), QColor(0xF5, 0x9E, 0x0B)},
      {tr("Rosa"), QColor(0xEC, 0x48, 0x99)},
  };
  auto *grid = new QWidget(pop);
  auto *gl = new QGridLayout(grid);
  gl->setContentsMargins(0, 0, 0, 0);
  gl->setSpacing(UiScale::dp(6));
  const int d = UiScale::dp(22);
  for (int i = 0; i < swatches.size(); ++i) {
    const Sw sw = swatches[i];
    const QColor shown =
        sw.tint.isValid() ? tintOver(card, sw.tint, tintA) : card;
    auto *b = new QPushButton(grid);
    b->setToolTip(sw.name);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedSize(d, d);
    b->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; border: 1px solid %2;"
        "  border-radius: %3px; }"
        "QPushButton:hover { border-color: %4; }")
        .arg(shown.name(QColor::HexRgb), DashParts::cardBorderCss(),
             QString::number(d / 2), accent()));
    connect(b, &QPushButton::clicked, this, [this, sw, shown, pop]() {
      m_bgEnabled = true;
      m_bgColor = sw.tint.isValid() ? shown.name(QColor::HexRgb) : QString();
      applyChrome();
      emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                              m_borderColor);
      pop->close();
    });
    gl->addWidget(b, i / 4, i % 4);
  }
  lay->addWidget(grid);

  auto *frame = new QCheckBox(tr("Rahmen"), pop);
  frame->setChecked(m_borderEnabled);
  frame->setStyleSheet(QStringLiteral(
      "QCheckBox { color: %1; font-size: 12px; background: transparent; }")
                           .arg(ink()));
  connect(frame, &QCheckBox::toggled, this, [this](bool on) {
    m_borderEnabled = on;
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  });
  lay->addWidget(frame, 0, Qt::AlignLeft);

  pop->adjustSize();
  const QPoint anchor = m_toolbar
                            ? m_toolbar->mapToGlobal(QPoint(
                                  m_toolbar->width(), m_toolbar->height()))
                            : mapToGlobal(QPoint(width(), 0));
  pop->move(anchor - QPoint(pop->width(), -UiScale::dp(4)));
  pop->show();
}

void DashWidget::pulseHighlight() {
  if (BlopMotion::reduceMotion()) {
    m_hoverT = 0.0;
    applyChrome();
    return;
  }
  if (m_hoverAnim)
    m_hoverAnim->stop();
  m_hoverT = 1.0;
  applyChrome();
  auto *a = new QVariantAnimation(this);
  a->setStartValue(1.0);
  a->setEndValue(0.0);
  a->setDuration(BlopMotion::duration(600));
  a->setEasingCurve(QEasingCurve::OutCubic);
  connect(a, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) {
            m_hoverT = v.toDouble();
            applyChrome();
          });
  m_hoverAnim = a;
  a->start(QAbstractAnimation::DeleteWhenStopped);
}
#endif

bool DashWidget::isCompact() const {
  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const int rs = DashboardLayoutStore::rowSpanFor(m_sizeClass);
  return cs <= 3 || rs <= 2 || width() < UiScale::dp(220);
}

int DashWidget::maxListItems() const {
  const int rs = DashboardLayoutStore::rowSpanFor(m_sizeClass);
  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  if (rs <= 2 || cs <= 3)
    return 2;
  if (rs <= 3)
    return 4;
  return 6;
}

QString DashWidget::elideForWidth(const QString &text, int widthPx,
                                  int fontPx) const {
  QFont f = font();
  f.setPixelSize(fontPx);
  const QFontMetrics fm(f);
  return fm.elidedText(text, Qt::ElideRight, qMax(UiScale::dp(40), widthPx));
}

void DashWidget::adaptHeaderDensity() {
  if (!m_title)
    return;
  const QString full = DashboardLayoutStore::displayName(m_id);
  const int fontPx = isCompact() ? 13 : 15;
  // Leave room for grip + Stil in edit mode.
  const int budget =
      qMax(UiScale::dp(48), width() - UiScale::dp(m_editMode ? 96 : 32));
  m_title->setText(elideForWidth(full, budget, fontPx));
  m_title->setToolTip(full);
}

void DashWidget::showStyleMenu() {
  QList<BlopInWindowMenu::Item> items;

  BlopInWindowMenu::Item bgToggle;
  bgToggle.label = QStringLiteral("Hintergrund");
  bgToggle.glyph = QStringLiteral("palette");
  bgToggle.checkable = true;
  bgToggle.checked = m_bgEnabled;
  bgToggle.handler = [this]() {
    m_bgEnabled = !m_bgEnabled;
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(bgToggle);

  BlopInWindowMenu::Item bgColor;
  bgColor.label = QStringLiteral("Hintergrundfarbe…");
  bgColor.glyph = QStringLiteral("palette");
  bgColor.handler = [this]() {
    QColor start = m_bgColor.isEmpty() ? QColor(cardBg()) : QColor(m_bgColor);
    if (!start.isValid())
      start = BlopTheme::instance().isDark() ? BlopStyle::obsidianSheet()
                                             : QColor(Qt::white);
    QColor c = start;
    if (!showColorPickerOverlay(window() ? window() : this, &c,
                                QStringLiteral("Hintergrundfarbe")))
      return;
    m_bgEnabled = true;
    m_bgColor = c.name(QColor::HexRgb);
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(bgColor);

  BlopInWindowMenu::Item bgReset;
  bgReset.label = QStringLiteral("Hintergrund zurücksetzen");
  bgReset.glyph = QStringLiteral("undo");
  bgReset.handler = [this]() {
    m_bgColor.clear();
    m_bgEnabled = true;
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(bgReset);

  BlopInWindowMenu::Item sep;
  sep.separator = true;
  items.push_back(sep);

  BlopInWindowMenu::Item borderToggle;
  borderToggle.label = QStringLiteral("Rahmen");
  borderToggle.glyph = QStringLiteral("layout_single");
  borderToggle.checkable = true;
  borderToggle.checked = m_borderEnabled;
  borderToggle.handler = [this]() {
    m_borderEnabled = !m_borderEnabled;
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(borderToggle);

  BlopInWindowMenu::Item borderColor;
  borderColor.label = QStringLiteral("Rahmenfarbe…");
  borderColor.glyph = QStringLiteral("palette");
  borderColor.handler = [this]() {
    QColor start =
        m_borderColor.isEmpty() ? QColor(cardBorder()) : QColor(m_borderColor);
    if (!start.isValid())
      start = BlopTheme::accentPrimary();
    QColor c = start;
    if (!showColorPickerOverlay(window() ? window() : this, &c,
                                QStringLiteral("Rahmenfarbe")))
      return;
    m_borderEnabled = true;
    m_borderColor = c.name(QColor::HexRgb);
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(borderColor);

  BlopInWindowMenu::Item borderReset;
  borderReset.label = QStringLiteral("Rahmen zurücksetzen");
  borderReset.glyph = QStringLiteral("undo");
  borderReset.handler = [this]() {
    m_borderColor.clear();
    m_borderEnabled = true;
    applyChrome();
    emit chromePrefsChanged(m_bgEnabled, m_borderEnabled, m_bgColor,
                            m_borderColor);
  };
  items.push_back(borderReset);

  const QPoint g =
      m_btnStyle ? m_btnStyle->mapToGlobal(QPoint(0, m_btnStyle->height()))
                 : mapToGlobal(QPoint(width() - UiScale::dp(40), 0));
  BlopInWindowMenu::show(this, g, items);
}

void DashWidget::debugShowCalViewMenu() {
  if (m_calViewBtn)
    m_calViewBtn->click();
}

#ifdef Q_OS_ANDROID
QWidget *DashWidget::buildToday() {
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(2));

  const QDate today = QDate::currentDate();
  const auto todos = TodoStore::load();
  const auto events = CalendarService::instance().eventsForDay(today);

  int overdue = 0;
  for (const auto &t : todos) {
    if (!t.done && t.due.isValid() && t.due.date() < today)
      ++overdue;
  }
  if (overdue > 0) {
    auto *warn = new QLabel(
        QStringLiteral("%1 überfällig").arg(overdue), body);
    warn->setStyleSheet(QStringLiteral(
                            "color: #E06C75; font-size: 12px; font-weight: 600;"
                            "background: transparent; padding: 2px 0 6px 0;"));
    lay->addWidget(warn);
  }

  int evShown = 0;
  const bool compact = isCompact();
  const int fontPx = compact ? 12 : 14;
  const int maxEv = compact ? 1 : 2;
  const int maxTodo = compact ? 2 : 4;
  const int textBudget =
      qMax(UiScale::dp(56),
           (DashboardLayoutStore::colSpanFor(m_sizeClass) * UiScale::dp(28)) -
               UiScale::dp(24));
  for (const auto &ev : events) {
    if (evShown >= maxEv)
      break;
    QString line = ev.title;
    if (!ev.allDay && ev.start.isValid())
      line = QStringLiteral("%1 · %2")
                 .arg(ev.start.time().toString(QStringLiteral("HH:mm")),
                      ev.title);
    line = elideForWidth(line, textBudget, fontPx);
    auto *lbl = new QLabel(line, body);
    lbl->setToolTip(ev.title);
    lbl->setWordWrap(false);
    lbl->setStyleSheet(
        QStringLiteral("color: %1; font-size: %2px; font-weight: 500;"
                       "background: transparent; padding: %3px 0;")
            .arg(ink())
            .arg(fontPx)
            .arg(compact ? 3 : 6));
    lay->addWidget(lbl);
    if (evShown == 0)
      addHairline(lay, body);
    ++evShown;
  }

  int shown = 0;
  for (const auto &t : todos) {
    if (t.done || shown >= maxTodo)
      continue;
    if (t.due.isValid() && t.due.date() > today)
      continue;
    if (shown > 0 || evShown > 0)
      addHairline(lay, body);
    auto *row = new QWidget(body);
    auto *rowLay = new QHBoxLayout(row);
    rowLay->setContentsMargins(0, UiScale::dp(6), 0, UiScale::dp(6));
    rowLay->setSpacing(UiScale::dp(8));
    auto *cb = new QCheckBox(row);
    cb->setChecked(false);
    cb->setStyleSheet(checkBoxQss());
    const QString tid = t.id;
    connect(cb, &QCheckBox::toggled, this, [this, tid](bool on) {
      if (on) {
        TodoStore::setDone(tid, true);
        emit contentChanged();
      }
    });
    rowLay->addWidget(cb, 0);
    auto *lbl = new QLabel(t.title, row);
    lbl->setStyleSheet(QStringLiteral(
                           "color: %1; font-size: 14px; background: transparent;")
                           .arg(ink()));
    lbl->setWordWrap(true);
    rowLay->addWidget(lbl, 1);
    if (QLabel *due = makeDueBadge(t.due, row))
      rowLay->addWidget(due, 0);
    lay->addWidget(row);
    ++shown;
  }
  if (shown == 0 && evShown == 0 && overdue == 0)
    lay->addWidget(makeMutedLine(QStringLiteral("Nichts Dringendes."), body));
  lay->addStretch(1);
  return body;
}
#else
QWidget *DashWidget::buildToday() {
  const QDate today = QDate::currentDate();
  const QDateTime now = QDateTime::currentDateTime();
  if (m_calRange)
    m_calRange->setText(QLocale().toString(today, QStringLiteral("ddd, d. MMM")));

  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  const bool compact = isCompact();
  const int fontPx = compact ? 12 : 13.5;
  const int textBudget =
      qMax(UiScale::dp(56),
           (DashboardLayoutStore::colSpanFor(m_sizeClass) * UiScale::dp(80)) -
               UiScale::dp(140));

  // --- Day timeline: all-day first, then timed rows -------------------------
  auto *eventsHost = new QWidget(body);
  eventsHost->setObjectName(QStringLiteral("DashTodayEvents"));
  auto *evLay = new QVBoxLayout(eventsHost);
  evLay->setContentsMargins(0, 0, 0, 0);
  evLay->setSpacing(0);
  lay->addWidget(eventsHost, 0);

  const auto events = CalendarService::instance().eventsForDay(today);
  const bool showSkeleton =
      CalendarService::instance().isSyncing() && events.isEmpty();
  if (showSkeleton) {
    auto *skel = new BlopSkeleton(eventsHost);
    skel->setMinimumHeight(UiScale::dp(64));
    evLay->addWidget(skel);
  }
  if (!showSkeleton) {
  auto *daybar = new DayTimelineBar(eventsHost);
  daybar->setEvents(events);
  evLay->addWidget(daybar, 0);
  bool nextTagged = false;
  auto tagBadge = [&](const QString &text, QWidget *parent) {
    auto *b = new QLabel(text, parent);
    b->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 10px; font-weight: 700; letter-spacing: 0.5px;"
        "background: transparent; padding-left: 6px;")
                         .arg(accent()));
    return b;
  };
  for (const auto &ev : events) {
    auto *row = new QWidget(eventsHost);
    auto *rl = new QHBoxLayout(row);
    rl->setContentsMargins(0, UiScale::dp(6), 0, UiScale::dp(6));
    rl->setSpacing(UiScale::dp(12));
    QString timeStr;
    if (ev.allDay)
      timeStr = QStringLiteral("Ganztägig");
    else if (ev.start.isValid() && ev.end.isValid())
      timeStr = QStringLiteral("%1 – %2")
                    .arg(ev.start.time().toString(QStringLiteral("HH:mm")),
                         ev.end.time().toString(QStringLiteral("HH:mm")));
    else if (ev.start.isValid())
      timeStr = ev.start.time().toString(QStringLiteral("HH:mm"));
    auto *t = new QLabel(timeStr, row);
    t->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; background: transparent;")
                         .arg(muted()));
    t->setFixedWidth(UiScale::dp(86));
    rl->addWidget(t, 0);
    auto *w = new QLabel(elideForWidth(ev.title, textBudget, fontPx), row);
    w->setToolTip(ev.title);
    w->setStyleSheet(QStringLiteral(
        "color: %1; font-size: %2px; font-weight: 500; background: transparent;")
                         .arg(ink())
                         .arg(fontPx));
    rl->addWidget(w, 1);
    if (!ev.allDay && ev.start.isValid() && ev.end.isValid() &&
        ev.start <= now && now < ev.end)
      rl->addWidget(tagBadge(QStringLiteral("JETZT"), row), 0);
    else if (!ev.allDay && ev.start.isValid() && ev.start > now && !nextTagged) {
      nextTagged = true;
      rl->addWidget(tagBadge(QStringLiteral("ALS NÄCHSTES"), row), 0);
    }
    evLay->addWidget(row, 0);
  }
  if (events.isEmpty())
    evLay->addWidget(
        makeMutedLine(QStringLiteral("Keine Termine heute."), eventsHost));
  } // !showSkeleton

  // --- Aufgaben --------------------------------------------------------------
  auto *sep = new QLabel(QStringLiteral("AUFGABEN"), body);
  sep->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 11px; font-weight: 700; letter-spacing: 0.8px;"
      "background: transparent; padding-top: %2px;")
                         .arg(muted())
                         .arg(UiScale::dp(8)));
  lay->addWidget(sep);

  // Sort: overdue → due today → no due → upcoming.
  auto todos = TodoStore::load();
  auto rank = [&](const TodoItem &t) {
    if (!t.due.isValid())
      return 2;
    const QDate d = t.due.date();
    if (d < today)
      return 0;
    if (d == today)
      return 1;
    return 3;
  };
  QVector<TodoItem> open;
  int doneCount = 0;
  for (const auto &t : todos) {
    if (t.done)
      ++doneCount;
    else
      open.append(t);
  }
  std::stable_sort(open.begin(), open.end(),
                   [&](const TodoItem &a, const TodoItem &b) {
                     return rank(a) < rank(b);
                   });

  const int maxItems = maxListItems();
  int shown = 0;
  for (const auto &t : open) {
    if (shown >= maxItems)
      break;
    auto *row = new QWidget(body);
    auto *rl = new QHBoxLayout(row);
    rl->setContentsMargins(0, UiScale::dp(6), 0, UiScale::dp(6));
    rl->setSpacing(UiScale::dp(8));
    auto *cb = new QCheckBox(row);
    cb->setStyleSheet(checkBoxQss());
    const QString tid = t.id;
    connect(cb, &QCheckBox::toggled, this, [this, tid](bool on) {
      if (on) {
        TodoStore::setDone(tid, true);
        emit contentChanged();
      }
    });
    rl->addWidget(cb, 0);
    auto *lbl = new QLabel(elideForWidth(t.title, textBudget, fontPx), row);
    lbl->setToolTip(t.title);
    lbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: %2px; font-weight: 500; background: transparent;")
                           .arg(ink())
                           .arg(fontPx));
    rl->addWidget(lbl, 1);
    if (t.due.isValid() && t.due.date() < today) {
      auto *b = new QLabel(QStringLiteral("überfällig"), row);
      b->setStyleSheet(QStringLiteral(
          "color: #E06C75; font-size: 11px; font-weight: 600;"
          "background: rgba(224,108,117,0.12); border-radius: 6px;"
          "padding: 2px 7px;"));
      rl->addWidget(b, 0);
    } else if (QLabel *due = makeDueBadge(t.due, row)) {
      rl->addWidget(due, 0);
    }
    lay->addWidget(row, 0);
    ++shown;
  }
  if (open.size() > shown)
    lay->addWidget(makeMutedLine(
        QStringLiteral("+%1 weitere").arg(open.size() - shown), body));
  if (open.isEmpty())
    lay->addWidget(
        makeMutedLine(QStringLiteral("Keine offenen Aufgaben."), body));

  lay->addStretch(1);
  if (doneCount > 0) {
    auto *done = new CountUpLabel(
        [doneCount](double t) {
          return QStringLiteral("%1 erledigt ›").arg(qRound(doneCount * t));
        },
        body);
    done->setObjectName(QStringLiteral("DashDoneLink"));
    done->setLinkMode(true);
    done->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; font-weight: 400; background: transparent;")
                            .arg(muted()));
    connect(done, &CountUpLabel::clicked, this, [this, done]() {
      if (auto *ov = DoneTodosOverlay::open(done))
        // Refresh once the morph-back finished — a live refresh would
        // rebuild this tile (and the anchor) mid-animation.
        connect(ov, &DoneTodosOverlay::finished, this,
                [this]() { emit contentChanged(); });
    });
    lay->addWidget(done);
  }
  return body;
}
#endif

QWidget *DashWidget::buildTodos() {
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  const bool compact = isCompact();
  // Shared list rhythm with Zuletzt — same type size and row padding.
  const int fontPx = compact ? 13 : 14;
  const int padY = compact ? 6 : 8;
  const int maxItems = maxListItems();
  const int textBudget =
      qMax(UiScale::dp(56),
           (DashboardLayoutStore::colSpanFor(m_sizeClass) * UiScale::dp(28)) -
               UiScale::dp(compact ? 48 : 64));

  const auto todos = TodoStore::load();
  int shown = 0;
  int openCount = 0;
  for (const auto &t : todos) {
    if (t.done)
      continue;
    ++openCount;
    if (shown >= maxItems)
      continue;
    if (shown > 0)
      addHairline(lay, body);
    auto *row = new QWidget(body);
    auto *rowLay = new QHBoxLayout(row);
    rowLay->setContentsMargins(0, UiScale::dp(padY), 0, UiScale::dp(padY));
    rowLay->setSpacing(UiScale::dp(8));
    auto *cb = new QCheckBox(row);
    cb->setStyleSheet(checkBoxQss());
    const QString tid = t.id;
    connect(cb, &QCheckBox::toggled, this, [this, tid](bool on) {
      TodoStore::setDone(tid, on);
      emit contentChanged();
    });
    rowLay->addWidget(cb, 0);
    const QString shownTitle = elideForWidth(t.title, textBudget, fontPx);
    auto *lbl = new QLabel(shownTitle, row);
    lbl->setToolTip(t.title);
    lbl->setStyleSheet(
        QStringLiteral("color: %1; font-size: %2px; font-weight: 500;"
                       "background: transparent;")
            .arg(ink())
            .arg(fontPx));
    lbl->setWordWrap(false);
    rowLay->addWidget(lbl, 1);
    if (!compact) {
      if (QLabel *due = makeDueBadge(t.due, row))
        rowLay->addWidget(due, 0);
    }
    lay->addWidget(row);
    ++shown;
  }
  if (shown == 0)
    lay->addWidget(
        makeMutedLine(QStringLiteral("Keine offenen Aufgaben."), body));
  else if (openCount > shown)
    lay->addWidget(makeMutedLine(
        QStringLiteral("+%1 weitere").arg(openCount - shown), body));
  lay->addStretch(1);

  if (!compact) {
    auto *add = new QPushButton(QStringLiteral("Neue Aufgabe"), body);
    add->setCursor(Qt::PointingHandCursor);
    add->setFlat(true);
    add->setStyleSheet(quietLinkQss());
    connect(add, &QPushButton::clicked, this, [this]() {
      const QString title = BlopDialogs::promptText(
          this, QStringLiteral("Neue Aufgabe"), QStringLiteral("Titel:"));
      const QString trimmed = title.trimmed();
      if (trimmed.isEmpty())
        return;
      TodoStore::add(trimmed);
      emit contentChanged();
    });
    lay->addWidget(add, 0, Qt::AlignLeft);
  }
  return body;
}

#ifndef Q_OS_ANDROID
#ifndef Q_OS_ANDROID
static QString focusNextText(); // defined near buildFocus()
static QString focusMetaText();
#endif

QString DashWidget::focusSignature() const {
  auto &svc = FocusTimerService::instance();
  // Only fields that change the widget structure — durations, preset name
  // and round index are updated in place in syncFocus (rebuilding here
  // would delete the dial inside its own mouse/wheel event).
  return QStringLiteral("%1|%2|%3|%4")
      .arg(int(svc.phase()))
      .arg(svc.running())
      .arg(svc.started())
      .arg(m_focusSettings);
}

void DashWidget::syncFocus() {
  if (m_id != QLatin1String("focus") || m_phone)
    return;
  const QString sig = focusSignature();
  if (sig != m_focusSig) {
    m_focusSig = sig;
    rebuildBody();
    return;
  }
  auto &svc = FocusTimerService::instance();
  const int s = svc.remainingSecs();
  const QString timeText = QStringLiteral("%1:%2")
                               .arg(s / 60, 2, 10, QLatin1Char('0'))
                               .arg(s % 60, 2, 10, QLatin1Char('0'));
  const bool work = svc.phase() == FocusTimerService::Phase::Work;
  const QColor arc =
      work ? BlopTheme::accentPrimary() : QColor(0x10, 0xB9, 0x81);
  if (auto *dial =
          findChild<FocusDial *>(QStringLiteral("DashFocusRing"))) {
    const double v = svc.started() ? svc.remainingSecs() / 60.0
                                   : svc.durationSecs() / 60.0;
    dial->setState(v, timeText, svc.phaseLabel(), arc);
    dial->setAdjustable(!svc.started());
    dial->setTickEnabled(svc.sound());
  }
  if (auto *btn =
          findChild<RoundIconButton *>(QStringLiteral("DashFocusToggle"))) {
    btn->setGlyph(svc.running() ? RoundIconButton::Pause
                              : RoundIconButton::Play);
    btn->setToolTip(svc.running() ? tr("Pause") : tr("Start"));
  }
  if (auto *reset =
          findChild<RoundIconButton *>(QStringLiteral("DashFocusReset")))
    reset->setVisible(svc.started());
  if (auto *skip =
          findChild<RoundIconButton *>(QStringLiteral("DashFocusSkip")))
    skip->setVisible(svc.started());
  if (auto *preset =
          findChild<QPushButton *>(QStringLiteral("DashFocusPreset"))) {
    preset->setText(svc.isCustomized() ? tr("Eigene") : svc.activePreset());
  }
#ifndef Q_OS_ANDROID
  if (auto *head =
          findChild<QLabel *>(QStringLiteral("DashFocusPhase"))) {
    head->setText(svc.phaseLabel());
    head->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 15px; font-weight: 650; background: transparent;")
                            .arg(arc.name(QColor::HexRgb)));
  }
  if (auto *next =
          findChild<QLabel *>(QStringLiteral("DashFocusNext")))
    next->setText(focusNextText());
  if (auto *segs =
          findChild<FocusRoundSegments *>(QStringLiteral("DashFocusRounds")))
    segs->setState(svc.round(), svc.roundsTotal(),
                   svc.started() ? (work ? svc.fraction() : 1.0) : 0.0, arc);
  if (auto *weekChart =
          findChild<FocusWeekChart *>(QStringLiteral("DashFocusWeek")))
    weekChart->refresh();
#endif
  if (auto *meta =
          findChild<QLabel *>(QStringLiteral("DashFocusMeta"))) {
    meta->setText(focusMetaText());
  }
}

QWidget *DashWidget::buildFocusSettings() {
  auto &svc = FocusTimerService::instance();
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(6));

  const QString spinQss = QStringLiteral(
      "QSpinBox {"
      "  color: %1; background: %2; border: 1px solid %3; border-radius: 6px;"
      "  padding: 2px 6px; font-size: 12px; min-height: %4px;"
      "}")
      .arg(ink(), DashParts::cardFillCss(), DashParts::cardBorderCss())
      .arg(UiScale::dp(24));

  struct Row {
    QString label;
    int value;
    int lo, hi;
    std::function<void(int)> set;
  };
  const QVector<Row> rows{
      {tr("Arbeit"), svc.workMin(), 1, 180,
       [](int v) { FocusTimerService::instance().setWorkMin(v); }},
      {tr("Kurze Pause"), svc.shortMin(), 1, 60,
       [](int v) { FocusTimerService::instance().setShortMin(v); }},
      {tr("Lange Pause"), svc.longMin(), 1, 90,
       [](int v) { FocusTimerService::instance().setLongMin(v); }},
      {tr("Runden"), svc.rounds(), 1, 12,
       [](int v) { FocusTimerService::instance().setRounds(v); }},
  };
  for (const Row &r : rows) {
    auto *row = new QWidget(body);
    auto *rl = new QHBoxLayout(row);
    rl->setContentsMargins(0, 0, 0, 0);
    auto *lbl = new QLabel(r.label, row);
    lbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; background: transparent;").arg(ink()));
    rl->addWidget(lbl, 1);
    auto *spin = new QSpinBox(row);
    spin->setRange(r.lo, r.hi);
    spin->setSuffix(QStringLiteral(" min"));
    if (r.label == tr("Runden"))
      spin->setSuffix(QString());
    spin->setValue(r.value);
    spin->setStyleSheet(spinQss);
    const auto setter = r.set;
    connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [setter](int v) { setter(v); });
    rl->addWidget(spin, 0);
    lay->addWidget(row);
  }

  const QString cbQss = QStringLiteral(
      "QCheckBox { color: %1; font-size: 12px; background: transparent;"
      "  spacing: 6px; }"
      "QCheckBox::indicator { width: %2px; height: %2px; }")
                            .arg(ink())
                            .arg(UiScale::dp(14));
  auto *autoStart = new QCheckBox(tr("Nächste Phase automatisch starten"), body);
  autoStart->setChecked(svc.autoStart());
  autoStart->setStyleSheet(cbQss);
  connect(autoStart, &QCheckBox::toggled, this,
          [](bool on) { FocusTimerService::instance().setAutoStart(on); });
  lay->addWidget(autoStart);
  auto *sound = new QCheckBox(tr("Ton am Ende"), body);
  sound->setChecked(svc.sound());
  sound->setStyleSheet(cbQss);
  connect(sound, &QCheckBox::toggled, this,
          [](bool on) { FocusTimerService::instance().setSound(on); });
  lay->addWidget(sound);

  lay->addStretch(1);
  auto *done = new QPushButton(tr("Fertig"), body);
  done->setCursor(Qt::PointingHandCursor);
  done->setFixedHeight(UiScale::dp(28));
  done->setStyleSheet(QStringLiteral(
      "QPushButton {"
      "  color: #FFFFFF; background: %1; border: none; border-radius: 8px;"
      "  padding: 0 12px; font-size: 12px; font-weight: 600;"
      "}"
      "QPushButton:hover { background: %2; }")
                          .arg(accent(),
                               BlopTheme::accentHover().name(QColor::HexRgb)));
  connect(done, &QPushButton::clicked, this, [this]() {
    m_focusSettings = false;
    m_focusSig.clear();
    rebuildBody();
  });
  lay->addWidget(done, 0, Qt::AlignRight);
  return body;
}
#endif

#ifndef Q_OS_ANDROID
/// Subline under the phase headline: what comes next (or "ready" when idle).
static QString focusNextText() {
  auto &svc = FocusTimerService::instance();
  using Ph = FocusTimerService::Phase;
  if (!svc.started())
    return DashWidget::tr("Bereit · %1 Min")
        .arg(svc.durationSecs() / 60);
  if (svc.phase() == Ph::Work) {
    const bool last = svc.round() >= svc.roundsTotal();
    return DashWidget::tr("Danach %1 Min %2")
        .arg(last ? svc.longMin() : svc.shortMin())
        .arg(last ? DashWidget::tr("lange Pause")
                  : DashWidget::tr("Pause"));
  }
  return DashWidget::tr("Danach %1 Min Fokus").arg(svc.workMin());
}

/// "Heute X Min · Woche Y" for the quiet meta line under the controls.
static QString focusMetaText() {
  const QDate today = QDate::currentDate();
  const QDate monday = today.addDays(-(today.dayOfWeek() - 1));
  int week = 0;
  for (int i = 0; i < 7; ++i)
    week += DashParts::focusMinutes(monday.addDays(i));
  const QString weekText =
      week >= 60
          ? QStringLiteral("%1 h %2").arg(week / 60).arg(week % 60, 2, 10,
                                                         QLatin1Char('0'))
          : QStringLiteral("%1 Min").arg(week);
  return DashWidget::tr(" · Heute %1 Min · Woche %2")
      .arg(DashParts::focusMinutes())
      .arg(weekText);
}
#endif

QWidget *DashWidget::buildFocus() {
#ifndef Q_OS_ANDROID
  auto &svc = FocusTimerService::instance();
  if (m_focusSettings)
    return buildFocusSettings();

  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(4));

  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const bool narrow = cs <= 3;

  const int s = svc.remainingSecs();
  const QString timeText = QStringLiteral("%1:%2")
                               .arg(s / 60, 2, 10, QLatin1Char('0'))
                               .arg(s % 60, 2, 10, QLatin1Char('0'));
  const bool work = svc.phase() == FocusTimerService::Phase::Work;
  const QColor arc =
      work ? BlopTheme::accentPrimary() : QColor(0x10, 0xB9, 0x81);

  // --- dial, centered --------------------------------------------------------
  auto *dial = new FocusDial(body);
  dial->setObjectName(QStringLiteral("DashFocusRing"));
  // Non-narrow tiles are wide but short → horizontal group: 150dp dial
  // left, controls column right. Narrow keeps the stacked layout.
  dial->setFixedSize(UiScale::dp(narrow ? 96 : 150),
                     UiScale::dp(narrow ? 96 : 150));
  const double dialVal = svc.started() ? svc.remainingSecs() / 60.0
                                       : svc.durationSecs() / 60.0;
  dial->setState(dialVal, timeText, svc.phaseLabel(), arc);
  dial->setAdjustable(!svc.started());
  dial->setTickEnabled(svc.sound());
  dial->setToolTip(tr("Ziehen zum Einstellen · Klick in die Mitte startet"));
  connect(dial, &FocusDial::minutesPicked, this, [](int m) {
    FocusTimerService::instance().setCurrentPhaseMin(m);
  });
  connect(dial, &FocusDial::centerActivated, this, []() {
    FocusTimerService::instance().toggle();
  });
  if (narrow) {
    lay->addStretch(1);
    lay->addWidget(dial, 0, Qt::AlignHCenter);
    lay->addSpacing(UiScale::dp(8));
  }

  // --- controls: [reset] ▶ [skip], side buttons only while started -----------
  auto *ctrl = new QWidget(body);
  auto *ctrlLay = new QHBoxLayout(ctrl);
  ctrlLay->setContentsMargins(0, 0, 0, 0);
  ctrlLay->setSpacing(UiScale::dp(10));
  auto *reset = new RoundIconButton(RoundIconButton::Reset, false, ctrl);
  reset->setObjectName(QStringLiteral("DashFocusReset"));
  reset->setToolTip(tr("Zurücksetzen"));
  connect(reset, &RoundIconButton::clicked, this,
          []() { FocusTimerService::instance().reset(); });
  ctrlLay->addWidget(reset);
  auto *toggle = new RoundIconButton(
      svc.running() ? RoundIconButton::Pause : RoundIconButton::Play,
      true, ctrl);
  toggle->setObjectName(QStringLiteral("DashFocusToggle"));
  toggle->setToolTip(svc.running() ? tr("Pause") : tr("Start"));
  connect(toggle, &RoundIconButton::clicked, this,
          []() { FocusTimerService::instance().toggle(); });
  ctrlLay->addWidget(toggle);
  auto *skip = new RoundIconButton(RoundIconButton::Skip, false, ctrl);
  skip->setObjectName(QStringLiteral("DashFocusSkip"));
  skip->setToolTip(tr("Überspringen"));
  connect(skip, &RoundIconButton::clicked, this,
          []() { FocusTimerService::instance().skip(); });
  ctrlLay->addWidget(skip);
  if (!svc.started()) {
    reset->setVisible(false);
    skip->setVisible(false);
  }
  if (narrow)
    lay->addWidget(ctrl, 0, Qt::AlignHCenter);

  // --- quiet meta line: "Pomodoro · Runde 1/4 · Heute 25 Min" -----------------
  auto *meta = new QWidget(body);
  auto *metaLay = new QHBoxLayout(meta);
  metaLay->setContentsMargins(0, UiScale::dp(2), 0, 0);
  metaLay->setSpacing(0);
  auto *presetLink = new QPushButton(
      svc.isCustomized() ? tr("Eigene") : svc.activePreset(), meta);
  presetLink->setObjectName(QStringLiteral("DashFocusPreset"));
  presetLink->setFlat(true);
  presetLink->setCursor(Qt::PointingHandCursor);
  presetLink->setStyleSheet(quietLinkQss());
  presetLink->setToolTip(tr("Preset wählen"));
  connect(presetLink, &QPushButton::clicked, this, [this, presetLink]() {
    auto &svc2 = FocusTimerService::instance();
    QMenu menu(presetLink);
    menu.setStyleSheet(BlopOverlay::menuQss());
    for (const auto &p : FocusTimerService::builtinPresets()) {
      QAction *a = menu.addAction(p.name);
      a->setCheckable(true);
      a->setChecked(!svc2.isCustomized() && svc2.activePreset() == p.name);
      const QString name = p.name;
      connect(a, &QAction::triggered, &menu,
              [name]() { FocusTimerService::instance().applyPreset(name); });
    }
    const auto users = svc2.userPresets();
    if (!users.isEmpty())
      menu.addSeparator();
    for (const auto &p : users) {
      QAction *a = menu.addAction(p.name);
      a->setCheckable(true);
      a->setChecked(!svc2.isCustomized() && svc2.activePreset() == p.name);
      const QString name = p.name;
      connect(a, &QAction::triggered, &menu,
              [name]() { FocusTimerService::instance().applyPreset(name); });
    }
    menu.addSeparator();
    QAction *save = menu.addAction(tr("Als Preset speichern…"));
    connect(save, &QAction::triggered, &menu, [this]() {
      const QString name =
          BlopDialogs::promptText(this, tr("Preset speichern"), tr("Name:"));
      if (!name.trimmed().isEmpty())
        FocusTimerService::instance().savePreset(name.trimmed());
    });
    if (!users.isEmpty()) {
      QMenu *del = menu.addMenu(tr("Löschen"));
      for (const auto &p : users) {
        const QString name = p.name;
        QAction *a = del->addAction(name);
        connect(a, &QAction::triggered, del, [this, name]() {
          if (BlopDialogs::confirm(
                  this, tr("Preset löschen"),
                  tr("\"%1\" wirklich löschen?").arg(name), tr("Löschen"),
                  tr("Abbrechen")))
            FocusTimerService::instance().deletePreset(name);
        });
      }
    }
    menu.exec(presetLink->mapToGlobal(
        QPoint(0, presetLink->height())));
  });
  metaLay->addWidget(presetLink);
  auto *metaLbl = new QLabel(meta);
  metaLbl->setObjectName(QStringLiteral("DashFocusMeta"));
  metaLbl->setText(focusMetaText());
  metaLbl->setStyleSheet(
      QStringLiteral("color: %1; font-size: 11px; background: transparent;")
          .arg(muted()));
  metaLay->addWidget(metaLbl);
  if (narrow) {
    lay->addWidget(meta, 0, Qt::AlignHCenter);
    lay->addStretch(1);
  }
  if (!narrow) {
    // Horizontal group: [dial 150] 16dp [controls column], centered.
    auto *group = new QWidget(body);
    auto *gl = new QHBoxLayout(group);
    gl->setContentsMargins(0, 0, 0, 0);
    gl->setSpacing(UiScale::dp(16));
    dial->setParent(group);
    gl->addWidget(dial, 0, Qt::AlignVCenter);
    auto *col = new QWidget(group);
    auto *colLay = new QVBoxLayout(col);
    colLay->setContentsMargins(0, 0, 0, 0);
    colLay->setSpacing(UiScale::dp(4));

    // Headline + what-comes-next + round segments fill the wide tile.
    auto *phaseHead = new QLabel(svc.phaseLabel(), col);
    phaseHead->setObjectName(QStringLiteral("DashFocusPhase"));
    phaseHead->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 15px; font-weight: 650; background: transparent;")
                                 .arg(arc.name(QColor::HexRgb)));
    colLay->addWidget(phaseHead, 0, Qt::AlignLeft);

    auto *nextLbl = new QLabel(focusNextText(), col);
    nextLbl->setObjectName(QStringLiteral("DashFocusNext"));
    nextLbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 11px; background: transparent;")
                               .arg(muted()));
    colLay->addWidget(nextLbl, 0, Qt::AlignLeft);

    auto *segs = new FocusRoundSegments(col);
    segs->setObjectName(QStringLiteral("DashFocusRounds"));
    segs->setState(svc.round(), svc.roundsTotal(),
                   svc.started() ? (work ? svc.fraction() : 1.0) : 0.0, arc);
    colLay->addSpacing(UiScale::dp(4));
    colLay->addWidget(segs);

    colLay->addSpacing(UiScale::dp(4));
    ctrl->setParent(col);
    meta->setParent(col);
    colLay->addWidget(ctrl, 0, Qt::AlignLeft);
    colLay->addWidget(meta, 0, Qt::AlignLeft);
    colLay->addStretch(1);
    auto *week = new FocusWeekChart(col);
    week->setObjectName(QStringLiteral("DashFocusWeek"));
    colLay->addWidget(week);
    gl->addWidget(col, 1, Qt::AlignVCenter);
    lay->addStretch(1);
    lay->addWidget(group, 0, Qt::AlignHCenter);
    lay->addStretch(1);
  }
  return body;
#else
  // Phone: minimal service-backed tile (same look as before).
  auto &svc = FocusTimerService::instance();
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(6));
  const int s = svc.remainingSecs();
  auto *lbl = new QLabel(QStringLiteral("%1:%2")
                             .arg(s / 60, 2, 10, QLatin1Char('0'))
                             .arg(s % 60, 2, 10, QLatin1Char('0')),
                         body);
  lbl->setObjectName(QStringLiteral("DashFocusLabel"));
  QFont tf = lbl->font();
  tf.setPixelSize(24);
  tf.setWeight(QFont::Bold);
  lbl->setFont(tf);
  lbl->setStyleSheet(
      QStringLiteral("color: %1; background: transparent;").arg(ink()));
  lay->addWidget(lbl);
  auto *hint = new QLabel(svc.phaseLabel(), body);
  hint->setStyleSheet(
      QStringLiteral("color: %1; font-size: 11px; background: transparent;")
          .arg(muted()));
  lay->addWidget(hint);
  auto *toggle = new QPushButton(
      svc.running() ? tr("Pause") : tr("Start"), body);
  toggle->setCursor(Qt::PointingHandCursor);
  connect(toggle, &QPushButton::clicked, this,
          [](bool) { FocusTimerService::instance().toggle(); });
  lay->addWidget(toggle);
  lay->addStretch(1);
  return body;
#endif
}


QWidget *DashWidget::buildStudy() {
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(6));

  auto *title = new QLabel(QStringLiteral("Study öffnen"), body);
  title->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 13px; font-weight: 650; background: transparent;")
                           .arg(ink()));
  lay->addWidget(title);

  auto *sub = new QLabel(
      QStringLiteral("Karteikarten, Klausuren & Lernpfade"), body);
  sub->setWordWrap(true);
  sub->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; background: transparent;").arg(muted()));
  lay->addWidget(sub);

  lay->addStretch(1);
  const bool dark = BlopTheme::instance().isDark();
  auto *open = new QPushButton(QStringLiteral("Öffnen"), body);
  open->setCursor(Qt::PointingHandCursor);
  open->setFixedHeight(UiScale::dp(28));
  open->setStyleSheet(QStringLiteral(
      "QPushButton {"
      "  color: %1; background: %2; border: 1px solid %3; border-radius: 8px;"
      "  padding: 0 12px; font-size: 12px; font-weight: 600;"
      "}"
      "QPushButton:hover { background: %4; }")
                          .arg(ink(),
                               dark ? QStringLiteral("rgba(255,255,255,0.06)")
                                    : QStringLiteral("rgba(15,23,42,0.05)"),
                               DashParts::cardBorderCss(),
                               dark ? QStringLiteral("rgba(255,255,255,0.10)")
                                    : QStringLiteral("rgba(15,23,42,0.08)")));
  connect(open, &QPushButton::clicked, this, &DashWidget::studyRequested);
  lay->addWidget(open, 0, Qt::AlignLeft);
  return body;
}

QWidget *DashWidget::buildStats() {
  auto *body = new QWidget();
  auto *lay = new QHBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(10));

  const DashParts::BoardStats st = DashParts::boardStats();

  auto *kpiTodos = new KpiTile(body);
  kpiTodos->setData(tr("Offene Aufgaben"), QString::number(st.openTodos),
                    st.overdueTodos > 0
                        ? tr("davon %1 überfällig").arg(st.overdueTodos)
                        : tr("Aufgaben"),
                    QStringLiteral("list_lines"));
  lay->addWidget(kpiTodos, 1);

  auto *kpiCal = new KpiTile(body);
  kpiCal->setData(tr("Termine heute"), QString::number(st.eventsToday),
                  st.hasNextEvent
                      ? tr("Nächster um %1").arg(
                            st.nextEvent.toString(QStringLiteral("HH:mm")))
                      : tr("Keine weiteren"),
                  QStringLiteral("calendar"));
  connect(kpiCal, &KpiTile::activated, this,
          &DashWidget::maximizeCalendarRequested);
  lay->addWidget(kpiCal, 1);

  auto *kpiNotes = new KpiTile(body);
  kpiNotes->setData(tr("Notizen"), QString::number(st.notes),
                    st.notesThisWeek > 0
                        ? tr("+%1 diese Woche").arg(st.notesThisWeek)
                        : tr("in der Bibliothek"),
                    QStringLiteral("note"));
  connect(kpiNotes, &KpiTile::activated, this,
          &DashWidget::snapToNotesRequested);
  lay->addWidget(kpiNotes, 1);

  return body;
}

void DashWidget::syncCalViewBtn() {
  if (!m_calViewBtn)
    return;
  QString label = tr("Monat");
  if (m_calView == QLatin1String("woche"))
    label = tr("Woche");
  else if (m_calView == QLatin1String("agenda"))
    label = tr("Agenda");
  m_calViewBtn->setText(label + QStringLiteral(" ▾"));
}

QWidget *DashWidget::buildCalendar() {
#ifdef Q_OS_ANDROID
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(6));

  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const int rs = DashboardLayoutStore::rowSpanFor(m_sizeClass);
  const bool tiny = cs <= 3 || rs <= 2;

  auto *day = new CalendarDayView(body);
  day->setCompact(true);
  // Tiny tiles stay agenda-only; normal/tall tiles keep Tag/Woche/Monat + create.
  day->setMinimal(tiny && !m_editMode);
  day->setDate(QDate::currentDate());
  day->refresh();
  lay->addWidget(day, 1);
  if (auto *hdr = qobject_cast<QHBoxLayout *>(m_header->layout())) {
    for (const char *name : {"CalToday", "CalPrev", "CalNext", "CalAdd"}) {
      const auto stale =
          m_header->findChildren<QPushButton *>(QLatin1String(name));
      for (QPushButton *old : stale)
        delete old;
      if (auto *b = day->findChild<QPushButton *>(QLatin1String(name))) {
        b->setParent(m_header);
        hdr->addWidget(b, 0, Qt::AlignVCenter);
      }
    }
  }
  return body;
#else
  if (!m_calSelected.isValid())
    m_calSelected = QDate::currentDate();
  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);

  // Header range label per view.
  if (m_calRange) {
    if (m_calView == QLatin1String("monat")) {
      m_calRange->setText(QLocale().toString(
          QDate(m_calSelected.year(), m_calSelected.month(), 1),
          QStringLiteral("MMMM yyyy")));
    } else if (m_calView == QLatin1String("woche")) {
      const QDate mon = m_calSelected.addDays(1 - m_calSelected.dayOfWeek());
      m_calRange->setText(QStringLiteral("%1 – %2")
                              .arg(QLocale().toString(
                                  mon, QStringLiteral("d. MMM")),
                                   QLocale().toString(
                                       mon.addDays(6),
                                       QStringLiteral("d. MMM yyyy"))));
    } else {
      m_calRange->setText(QStringLiteral("%1 – %2")
                              .arg(QLocale().toString(
                                  m_calSelected, QStringLiteral("d. MMM")),
                                   QLocale().toString(
                                       m_calSelected.addDays(6),
                                       QStringLiteral("d. MMM"))));
    }
  }

  // Shared: open an event the same way the old list did.
  auto openEvent = [this](const QString &id) {
    const CalendarEvent ev = CalendarService::instance().eventById(id);
    if (ev.id.isEmpty())
      return;
    CalendarEvent out;
    if (CalendarEventEditor::promptEdit(this, ev, &out))
      CalendarService::instance().updateEvent(out);
  };

  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(8));

  // Header row 2: period title | "Heute" + ‹ ›.
  auto *nav = new QWidget(body);
  auto *navLay = new QHBoxLayout(nav);
  navLay->setContentsMargins(0, 0, 0, 0);
  navLay->setSpacing(UiScale::dp(4));
  if (m_calRange) {
    m_calRange->setParent(nav);
    navLay->addWidget(m_calRange, 0, Qt::AlignVCenter);
    m_calRange->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 15px; font-weight: 600;"
        " background: transparent;")
                                .arg(ink()));
  }
  navLay->addStretch(1);
  // "Heute" only when the shown period doesn't contain today.
  const QDate today = QDate::currentDate();
  bool onPeriod = true;
  if (m_calView == QLatin1String("monat"))
    onPeriod = m_calSelected.year() == today.year() &&
               m_calSelected.month() == today.month();
  else if (m_calView == QLatin1String("woche")) {
    const QDate mon = m_calSelected.addDays(1 - m_calSelected.dayOfWeek());
    onPeriod = today >= mon && today <= mon.addDays(6);
  } else {
    onPeriod = m_calSelected == today;
  }
  m_calTodayWanted = !onPeriod;
  for (QWidget *w : {static_cast<QWidget *>(m_calToday),
                     static_cast<QWidget *>(m_calPrev),
                     static_cast<QWidget *>(m_calNext)}) {
    if (w) {
      w->setParent(nav);
      navLay->addWidget(w, 0, Qt::AlignVCenter);
    }
  }
  lay->addWidget(nav, 0);

  // Row 1 "+" becomes a compact ghost icon button on the calendar block.
  if (m_calAdd) {
    m_calAdd->setText(QStringLiteral("+"));
    m_calAdd->setToolTip(tr("Neuer Termin"));
    m_calAdd->setFixedSize(UiScale::dp(26), UiScale::dp(26));
    m_calAdd->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  color: %1; background: %2; border: none; border-radius: %3px;"
        "  font-size: 15px; font-weight: 600; padding: 0;"
        "}"
        "QPushButton:hover { background: %4; }")
        .arg(accent(), BlopTheme::accentSubtle().name(QColor::HexArgb),
             QString::number(UiScale::dp(8)),
             BlopTheme::instance().isDark()
                 ? QStringLiteral("rgba(255,255,255,0.10)")
                 : QStringLiteral("rgba(15,23,42,0.08)")));
  }

  syncCalViewBtn();

  if (m_calView == QLatin1String("monat")) {
    const int csWide = cs >= 9;
    QBoxLayout *split =
        csWide ? static_cast<QBoxLayout *>(new QHBoxLayout())
               : static_cast<QBoxLayout *>(new QVBoxLayout());
    split->setContentsMargins(0, 0, 0, 0);
    split->setSpacing(UiScale::dp(12));
    auto *splitHost = new QWidget(body);
    splitHost->setLayout(split);
    lay->addWidget(splitHost, 1);

    auto *grid = new MonthGrid(splitHost);
    grid->setMonth(m_calSelected);
    grid->setSelected(m_calSelected);
    // Events for the visible 42 days (pills or dots inside the grid).
    QHash<QDate, QVector<CalendarEvent>> byDay;
    const QDate first =
        QDate(m_calSelected.year(), m_calSelected.month(), 1)
            .addDays(1 - QDate(m_calSelected.year(), m_calSelected.month(), 1)
                              .dayOfWeek());
    for (int i = 0; i < 42; ++i) {
      const QDate d = first.addDays(i);
      const auto evs = CalendarService::instance().eventsForDay(d);
      if (!evs.isEmpty())
        byDay.insert(d, evs);
    }
    grid->setEvents(byDay);
    connect(grid, &MonthGrid::dayPicked, this, [this](const QDate &d) {
      m_calSelected = d;
      rebuildBody();
    });
    // Stacked: grid takes its natural height, the day list gets the rest.
    // Wide: grid fills the remaining width, list is a fixed right column.
    split->addWidget(grid, csWide ? 1 : 0);

    auto *timeline = new TimelineList(splitHost);
    timeline->setEvents(
        CalendarService::instance().eventsForDay(m_calSelected),
        m_calSelected == QDate::currentDate());
    connect(timeline, &TimelineList::eventPicked, this, openEvent);
    connect(timeline, &TimelineList::addRequested, this, [this]() {
      if (m_calAdd)
        m_calAdd->click();
    });
    if (csWide) {
      timeline->setFixedWidth(UiScale::dp(220));
      split->addWidget(timeline, 0);
    } else {
      split->addWidget(timeline, 1);
    }
    return body;
  }

  if (m_calView == QLatin1String("woche")) {
    const QDate mon = m_calSelected.addDays(1 - m_calSelected.dayOfWeek());
    QVector<CalendarEvent> week;
    for (int i = 0; i < 7; ++i) {
      const auto dayEvs =
          CalendarService::instance().eventsForDay(mon.addDays(i));
      for (const auto &e : dayEvs)
        week.append(e);
    }
    // Fixed day-name header above the scrollable grid — never scrolls away.
    auto *weekHeader = new WeekHeader(body);
    weekHeader->setWeek(mon);
    lay->addWidget(weekHeader, 0);
    auto *sa = new QScrollArea(body);
    sa->setWidgetResizable(true);
    sa->setFrameShape(QFrame::NoFrame);
    sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sa->setStyleSheet(
        QStringLiteral(
            "QScrollArea { background: transparent; border: none; }") +
        (BlopTheme::instance().isDark() ? BlopStyle::darkScrollbarQss()
                                       : BlopStyle::paperScrollbarQss()));
    auto *weekGrid = new WeekGrid(sa);
    weekGrid->setHeaderExternal(true);
    weekGrid->setWeek(mon);
    weekGrid->setEvents(week);
    connect(weekGrid, &WeekGrid::eventPicked, this, openEvent);
    sa->setWidget(weekGrid);
    lay->addWidget(sa, 1);
    // Auto-scroll so "now" is in view.
    const int ny = weekGrid->nowLineY();
    QTimer::singleShot(0, sa, [sa, ny]() {
      if (ny >= 0) {
        auto *bar = sa->verticalScrollBar();
        bar->setValue(qMax(0, ny - sa->viewport()->height() / 3));
      } else {
        sa->verticalScrollBar()->setValue(0);
      }
    });
    return body;
  }

  // Agenda
  auto *sa = new QScrollArea(body);
  sa->setWidgetResizable(true);
  sa->setFrameShape(QFrame::NoFrame);
  sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  sa->setStyleSheet(
      QStringLiteral(
          "QScrollArea { background: transparent; border: none; }") +
      (BlopTheme::instance().isDark() ? BlopStyle::darkScrollbarQss()
                                     : BlopStyle::paperScrollbarQss()));
  auto *agenda = new AgendaList(sa);
  agenda->setStart(m_calSelected, 7);
  connect(agenda, &AgendaList::eventPicked, this, openEvent);
  sa->setWidget(agenda);
  lay->addWidget(sa, 1);
  return body;
#endif
}

QWidget *DashWidget::buildRecent() {
#ifndef Q_OS_ANDROID
  auto *body = new QWidget();
  const int cs = DashboardLayoutStore::colSpanFor(m_sizeClass);
  const int maxCards = cs >= 6 ? 4 : (cs >= 3 ? 3 : 2);
  const QStringList paths = LibraryOrgStore::recentPaths(maxCards);
  if (paths.isEmpty()) {
    auto *lay = new QVBoxLayout(body);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(UiScale::dp(8));
    lay->addWidget(makeMutedLine(
        QStringLiteral("Noch keine kürzlich geöffneten Notizen."), body));
    auto *btn = new QPushButton(tr("Neue Notiz"), body);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(quietLinkQss());
    connect(btn, &QPushButton::clicked, this,
            &DashWidget::snapToNotesRequested);
    lay->addWidget(btn, 0, Qt::AlignLeft);
    lay->addStretch(1);
    return body;
  }
  auto *lay = new QHBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(10));
  for (const QString &path : paths) {
    auto *card = new NoteCard(path, body);
    connect(card, &NoteCard::openRequested, this,
            &DashWidget::openNotePath);
    lay->addWidget(card, 1);
  }
  return body;
#else
  auto *body = new QWidget();
  auto *lay = new QVBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  const bool compact = isCompact();
  // Shared list rhythm with Aufgaben — same type size and row padding.
  const int fontPx = compact ? 13 : 14;
  const int padY = compact ? 6 : 8;
  const int maxItems = maxListItems();
  const QString hoverFill =
      BlopTheme::instance().isDark()
          ? QStringLiteral("rgba(255,255,255,0.06)")
          : BlopStyle::paperHover().name(QColor::HexRgb);

  const QStringList paths = LibraryOrgStore::recentPaths(maxItems);
  if (paths.isEmpty()) {
    lay->addWidget(
        makeMutedLine(QStringLiteral("Noch keine kürzlich geöffneten Notizen."),
                      body));
    lay->addStretch(1);
    return body;
  }
  // Approximate text budget from board footprint (widget may not be laid out yet).
  const int textBudget =
      qMax(UiScale::dp(64),
           (DashboardLayoutStore::colSpanFor(m_sizeClass) * UiScale::dp(28)) -
               UiScale::dp(compact ? 16 : 24));

  for (int i = 0; i < paths.size(); ++i) {
    if (i > 0)
      addHairline(lay, body);
    const QString &path = paths.at(i);
    const QFileInfo fi(path);
    const QString fullName = fi.completeBaseName();
    const QString shown = elideForWidth(fullName, textBudget, fontPx);
    auto *btn = new QPushButton(shown, body);
    btn->setToolTip(fullName);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFlat(true);
    btn->setStyleSheet(QStringLiteral(
                           "QPushButton {"
                           "  text-align: left; padding: %1px 6px;"
                           "  color: %2; font-size: %3px; font-weight: 500;"
                           "  background: transparent; border: none;"
                           "  border-radius: %5px;"
                           "}"
                           "QPushButton:hover { background: %4; }")
                           .arg(padY)
                           .arg(ink())
                           .arg(fontPx)
                           .arg(hoverFill)
                           .arg(UiScale::dp(6)));
    connect(btn, &QPushButton::clicked, this, [this, path]() {
      emit openNotePath(path);
    });
    lay->addWidget(btn, 0);
  }
  lay->addStretch(1);
  return body;
#endif
}

QWidget *DashWidget::buildShortcuts() {
  auto *body = new QWidget();
  const bool narrow = DashboardLayoutStore::colSpanFor(m_sizeClass) <= 3;
  QBoxLayout *lay = nullptr;
  if (narrow)
    lay = new QVBoxLayout(body);
  else
    lay = new QHBoxLayout(body);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(UiScale::dp(narrow ? 6 : 10));

  struct Item {
    const char *label;
    std::function<void()> fire;
  };
  const QList<Item> items = {
      {"Neue Notiz", [this]() { emit newNoteRequested(); }},
      {"Bibliothek", [this]() { emit snapToNotesRequested(); }},
      {"Lernen", [this]() { emit studyRequested(); }},
  };

  const QString sheetBg =
      BlopTheme::instance().isDark() ? QStringLiteral("rgba(255,255,255,0.04)")
                                     : QStringLiteral("rgba(15,23,42,0.03)");
  const QString sheetHover =
      BlopTheme::instance().isDark() ? QStringLiteral("rgba(255,255,255,0.07)")
                                     : QStringLiteral("rgba(15,23,42,0.06)");

  for (const auto &it : items) {
    auto *card = new QPushButton(QString::fromUtf8(it.label), body);
    card->setCursor(Qt::PointingHandCursor);
    card->setMinimumHeight(UiScale::dp(narrow ? 36 : 52));
    card->setStyleSheet(QStringLiteral(
                            "QPushButton {"
                            "  background: %1;"
                            "  border: none;"
                            "  border-radius: %2px;"
                            "  color: %3; font-size: 14px; font-weight: 550;"
                            "  padding: %4px;"
                            "}"
                            "QPushButton:hover { background: %5; }")
                            .arg(sheetBg)
                            .arg(UiScale::dp(cardRadiusDp()))
                            .arg(ink())
                            .arg(QString::number(narrow ? 8 : 12))
                            .arg(sheetHover));
    connect(card, &QPushButton::clicked, this, it.fire);
    lay->addWidget(card, 1);
  }
  return body;
}
