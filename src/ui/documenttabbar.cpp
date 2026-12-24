#include "documenttabbar.h"

#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
#include <QResizeEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QWheelEvent>

#include "blop_theme.h"
#include "blop_scroll.h"
#include "blopstyle.h"
#include "moderntoolbar.h"
#include "notechrome.h"
#include "uiscale.h"

namespace {
QIcon makeTabIcon(const QString &name, const QColor &color, int size) {
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing);
  const qreal g = size / 64.0;
  p.scale(g, g);
  blopDrawToolbarGlyph64(&p, name, color);
  return QIcon(pm);
}

int tabMaxWidthPx() {
  // Narrow phones: leave room for home/menu/overflow in the Android header.
  if (UiScale::isAndroidPhoneUi())
    return UiScale::dp(120);
  return UiScale::dp(360);
}

bool readingMarkUsesDarkBar() {
  // Library title bar can be charcoal in Light Mode — follow its luminance.
  return BlopStyle::libraryTitleBar().lightness() < 148;
}

/// Chrome-style tab: rounded top, concave bottom ears that morph into the bar.
QPainterPath chromeTabPath(const QRectF &r, qreal topR, qreal earR) {
  const qreal tr = qMin(topR, qMin(r.width() * 0.25, r.height() * 0.45));
  const qreal er = qMin(earR, qMin(r.width() * 0.22, r.height() * 0.55));
  const qreal left = r.left() + er;
  const qreal right = r.right() - er;
  QPainterPath path;
  // Start at bottom-left ear tip (flush with the bar below).
  path.moveTo(r.left(), r.bottom());
  // Concave scoop up into the tab body (left ear).
  path.cubicTo(r.left() + er * 0.15, r.bottom(), left - er * 0.05,
               r.bottom() - er, left, r.bottom() - er);
  // Left side up to the top radius.
  path.lineTo(left, r.top() + tr);
  path.quadTo(left, r.top(), left + tr, r.top());
  // Top edge.
  path.lineTo(right - tr, r.top());
  path.quadTo(right, r.top(), right, r.top() + tr);
  // Right side down to the ear.
  path.lineTo(right, r.bottom() - er);
  // Concave scoop out to the bottom-right ear tip.
  path.cubicTo(right + er * 0.05, r.bottom() - er, r.right() - er * 0.15,
               r.bottom(), r.right(), r.bottom());
  path.closeSubpath();
  return path;
}

QColor readingMarkActiveFill(bool noteChrome) {
  if (!readingMarkUsesDarkBar())
    return QColor(0xFF, 0xFF, 0xFF);
  // Studio Canvas: raised dark pill on charcoal title — never match
  // toolbarFill (same luminance) or text goes dark-on-dark.
  if (noteChrome)
    return QColor(0x2C, 0x2C, 0x2E);
  // One step lighter than the charcoal title bar.
  const QColor bar = BlopStyle::libraryTitleBar();
  return QColor(qMin(255, bar.red() + 28), qMin(255, bar.green() + 30),
                qMin(255, bar.blue() + 36));
}

QColor readingMarkIdleFill(bool hovered) {
  if (!readingMarkUsesDarkBar())
    return hovered ? QColor(0xF3, 0xF4, 0xF7) : QColor(0xF8, 0xF9, 0xFB);
  return hovered ? QColor(255, 255, 255, 28) : QColor(255, 255, 255, 14);
}
} // namespace

// -----------------------------------------------------------------------------
// DocumentTab
// -----------------------------------------------------------------------------
DocumentTab::DocumentTab(const QString &title, const QString &iconName,
                         bool closable, QWidget *parent)
    : QWidget(parent), m_title(title), m_iconName(iconName),
      m_closable(closable) {
  setAttribute(Qt::WA_TranslucentBackground, true);
  setCursor(Qt::PointingHandCursor);
  setFixedHeight(UiScale::dp(36));
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

  QHBoxLayout *lay = new QHBoxLayout(this);
  lay->setContentsMargins(UiScale::dp(12), 0, UiScale::dp(8), 0);
  lay->setSpacing(UiScale::dp(8));

  QLabel *iconLbl = new QLabel(this);
  iconLbl->setObjectName(QStringLiteral("DocumentTabIcon"));
  iconLbl->setPixmap(makeTabIcon(m_iconName, BlopTheme::textPrimary(), UiScale::dp(18))
                         .pixmap(UiScale::dp(18), UiScale::dp(18)));
  lay->addWidget(iconLbl);

  m_textLbl = new QLabel(this);
  m_textLbl->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  m_textLbl->setCursor(Qt::IBeamCursor);
  m_textLbl->setStyleSheet(
      QStringLiteral("QLabel { color: #E8E8FF; font-size: 13px; font-weight: 600; }"));
  if (m_title.isEmpty() && !m_closable) {
    m_textLbl->hide();
  } else {
    refreshTitleLabel();
    lay->addWidget(m_textLbl);
  }

  if (m_closable) {
    QPushButton *closeBtn = new QPushButton(QStringLiteral("\u2715"), this);
    closeBtn->setObjectName(QStringLiteral("DocumentTabClose"));
    closeBtn->setFixedSize(UiScale::dp(18), UiScale::dp(18));
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setFocusPolicy(Qt::NoFocus);
    closeBtn->setStyleSheet(
        QStringLiteral("QPushButton {"
                       "  background-color: transparent;"
                       "  border: none;"
                       "  color: rgba(255,255,255,0.45);"
                       "  font-size: 11px;"
                       "  border-radius: 9px;"
                       "}"
                       "QPushButton:hover {"
                       "  background-color: rgba(255,255,255,0.12);"
                       "  color: white;"
                       "}"));
    connect(closeBtn, &QPushButton::clicked, this, [this]() { emit closeClicked(); });
    // Quiet title bar: close only on tab hover (less X next to window close).
    closeBtn->hide();
    closeBtn->installEventFilter(this);
    lay->addWidget(closeBtn);
  }

  setMouseTracking(true);
  setFixedWidth(sizeHint().width());
  refreshChromeStyle();
}

void DocumentTab::syncJoinedHeight() {
  if (m_readingMarkMode && m_noteChromeMode)
    setFixedHeight(UiScale::dp(44));
  else if (m_readingMarkMode)
    setFixedHeight(UiScale::dp(32));
  else
    setFixedHeight(UiScale::dp(36));
  if (QLayout *lay = layout()) {
    const bool joined = m_readingMarkMode && m_noteChromeMode && m_active;
    const int ear = joined ? UiScale::dp(8) : 0;
    lay->setContentsMargins(UiScale::dp(12) + ear, 0, UiScale::dp(8) + ear, 0);
  }
}

void DocumentTab::setNoteChromeMode(bool on) {
  if (m_noteChromeMode == on)
    return;
  m_noteChromeMode = on;
  syncJoinedHeight();
  refreshChromeStyle();
  update();
}

void DocumentTab::setReadingMarkMode(bool on) {
  if (m_readingMarkMode == on)
    return;
  m_readingMarkMode = on;
  // Joined note tabs fill the title bar so the active bookmark meets the note.
  syncJoinedHeight();
  if (auto *iconLbl = findChild<QLabel *>(QStringLiteral("DocumentTabIcon"))) {
    if (on) {
      iconLbl->show();
      iconLbl->setPixmap(
          makeTabIcon(m_iconName, readingMarkUsesDarkBar()
                                        ? QColor(0xC8, 0xCC, 0xD4)
                                        : QColor(0x6B, 0x72, 0x80),
                      UiScale::dp(14))
              .pixmap(UiScale::dp(14), UiScale::dp(14)));
    } else {
      iconLbl->show();
      setFixedHeight(UiScale::dp(36));
    }
  }
  refreshChromeStyle();
  setFixedWidth(sizeHint().width());
  update();
}

void DocumentTab::refreshChromeStyle() {
  const bool darkBar = m_readingMarkMode && readingMarkUsesDarkBar();
  const bool joined = m_readingMarkMode && m_noteChromeMode && m_active;
  const bool joinedDark = joined && NoteChrome::canvasBg().lightness() < 148;
  const bool studioActive =
      m_readingMarkMode && m_noteChromeMode && m_active && darkBar;
  const QColor fg =
      joined ? (joinedDark ? QColor(0xF8, 0xFA, 0xFC) : QColor(0x1C, 0x1E, 0x24))
             : m_readingMarkMode
                   ? (m_active ? (studioActive || darkBar ? QColor(0xF8, 0xFA, 0xFC)
                                                          : QColor(0x1C, 0x1E, 0x24))
                               : (darkBar ? QColor(0xB0, 0xB6, 0xC2)
                                          : QColor(0x6B, 0x72, 0x80)))
                   : (m_noteChromeMode ? NoteChrome::textPrimary()
                                       : BlopTheme::textPrimary());
  if (auto *iconLbl = findChild<QLabel *>(QStringLiteral("DocumentTabIcon"))) {
    const QColor accent =
        m_accentColor.isValid()
            ? m_accentColor
            : (m_noteChromeMode ? NoteChrome::accent()
                                : BlopTheme::accentPrimary());
    const QColor iconFg =
        m_readingMarkMode
            ? (m_active ? accent
                        : (darkBar ? QColor(0x8A, 0x90, 0x9C)
                                   : QColor(0x9C, 0xA3, 0xAF)))
            : fg;
    iconLbl->setPixmap(
        makeTabIcon(m_iconName, iconFg, m_readingMarkMode ? UiScale::dp(14)
                                                          : UiScale::dp(18))
            .pixmap(m_readingMarkMode ? UiScale::dp(14) : UiScale::dp(18),
                    m_readingMarkMode ? UiScale::dp(14) : UiScale::dp(18)));
  }
  if (m_textLbl) {
    m_textLbl->setStyleSheet(
        QStringLiteral(
            "QLabel { color: %1; font-size: %2px; font-weight: %3; }")
            .arg(fg.name(QColor::HexRgb))
            .arg(m_readingMarkMode ? (studioActive ? 13 : 12) : 13)
            .arg(m_active && m_readingMarkMode ? 600 : 500));
  }
  if (auto *closeBtn =
          findChild<QPushButton *>(QStringLiteral("DocumentTabClose"))) {
    const QString idle =
        joined && !joinedDark
            ? QStringLiteral("#5C6370")
            : (m_readingMarkMode
                   ? QStringLiteral("#9CA3AF")
                   : (m_noteChromeMode
                          ? NoteChrome::textSecondary().name(QColor::HexRgb)
                          : BlopTheme::textTertiary().name(QColor::HexRgb)));
    const QString hoverFg =
        m_readingMarkMode
            ? QStringLiteral("#F87171")
            : (m_noteChromeMode ? NoteChrome::textPrimary().name(QColor::HexRgb)
                                : BlopTheme::textPrimary().name(QColor::HexRgb));
    const QString hoverBg = m_readingMarkMode
                                ? QStringLiteral("rgba(248,113,113,0.16)")
                                : (BlopTheme::instance().isDark()
                                       ? QStringLiteral("rgba(255,255,255,0.10)")
                                       : QStringLiteral("rgba(0,0,0,0.08)"));
    closeBtn->setFixedSize(UiScale::dp(16), UiScale::dp(16));
    closeBtn->setStyleSheet(
        QStringLiteral("QPushButton {"
                       "  background-color: transparent; border: none;"
                       "  color: %1; font-size: 11px; border-radius: 4px;"
                       "  min-width: 16px; max-width: 16px;"
                       "  min-height: 16px; max-height: 16px;"
                       "}"
                       "QPushButton:hover {"
                       "  background-color: %3; color: %2;"
                       "}")
            .arg(idle, hoverFg, hoverBg));
    // Drawboard keeps the close mark on every document tab.
    closeBtn->setVisible(m_noteChromeMode || m_hovered ||
                         closeBtn->underMouse() ||
                         (m_noteChromeMode && m_active));
    // Close visibility changes layout width — always re-fit so ✕ never
    // overlaps the trailing title glyphs (e.g. "3)").
    setFixedWidth(sizeHint().width());
  }
}

void DocumentTab::refreshTitleLabel() {
  if (!m_textLbl)
    return;
  // Colors/weight come from refreshChromeStyle (active vs idle bookmark).
  refreshChromeStyle();
  QFont f = m_textLbl->font();
  f.setPixelSize(m_readingMarkMode ? 12 : 13);
  f.setWeight(m_active ? QFont::DemiBold : QFont::Medium);
  m_textLbl->setFont(f);
  QFontMetrics fm(f);
  // Reserve close-button chrome whenever note-chrome tabs can show ✕ on
  // the active tab — otherwise sizeHint collapses and ✕ overlaps "3)".
  const bool reserveClose =
      m_closable && (m_noteChromeMode || m_hovered);
  const int chromeW = UiScale::dp(12) + UiScale::dp(18) + UiScale::dp(8) +
                      (reserveClose ? UiScale::dp(26) : 0) + UiScale::dp(12);
  const int maxTextW = qMax(UiScale::dp(40), tabMaxWidthPx() - chromeW);
  const QString shown = fm.elidedText(m_title, Qt::ElideRight, maxTextW);
  m_textLbl->setText(shown);
  m_textLbl->setToolTip(shown == m_title ? QString() : m_title);
  m_textLbl->setMinimumWidth(fm.horizontalAdvance(shown) + 4);
  setFixedWidth(sizeHint().width());
}

void DocumentTab::setTitle(const QString &title) {
  if (m_title == title)
    return;
  m_title = title;
  refreshTitleLabel();
}

void DocumentTab::setActive(bool active, const QColor &accent) {
  if (m_active == active && m_accentColor == accent)
    return;
  m_active = active;
  m_accentColor = accent;
  syncJoinedHeight();
  refreshChromeStyle();
  setFixedWidth(sizeHint().width());
  update();
}

void DocumentTab::setAccentColor(const QColor &color) {
  if (m_accentColor == color)
    return;
  m_accentColor = color;
  if (m_active)
    update();
}

QSize DocumentTab::iconTextSize() const {
  return sizeHint();
}

QSize DocumentTab::sizeHint() const {
  const bool reserveClose = m_closable && (m_noteChromeMode || m_hovered ||
                                           m_active);
  if (m_readingMarkMode) {
    int w = layout() ? layout()->sizeHint().width() : UiScale::dp(120);
    if (m_title.isEmpty() && !m_closable)
      w = UiScale::dp(28);
    // Layout ignores hidden close — pad when note-chrome will show it.
    if (reserveClose) {
      if (auto *closeBtn =
              findChild<QPushButton *>(QStringLiteral("DocumentTabClose"))) {
        if (!closeBtn->isVisible())
          w += UiScale::dp(8) + UiScale::dp(16);
      }
    }
    const int h = m_noteChromeMode ? UiScale::dp(44) : UiScale::dp(32);
    return QSize(qMin(w, tabMaxWidthPx()), h);
  }
  QFontMetrics fm(font());
  const QString shown = m_textLbl ? m_textLbl->text() : m_title;
  int textW = fm.horizontalAdvance(shown.isEmpty() ? QStringLiteral("W") : shown);
  int w = UiScale::dp(12) + UiScale::dp(18) + UiScale::dp(8) + textW +
          (reserveClose ? UiScale::dp(24) : 0) + UiScale::dp(8);
  if (m_title.isEmpty() && !m_closable) {
    // Home squircle: icon-only compact chip.
    w = UiScale::dp(36);
  }
  return QSize(qMin(w, tabMaxWidthPx()), UiScale::dp(36));
}

QSize DocumentTab::minimumSizeHint() const { return sizeHint(); }

void DocumentTab::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);

  if (m_readingMarkMode && m_noteChromeMode) {
    const bool darkBar = readingMarkUsesDarkBar();
    p.setPen(Qt::NoPen);
    if (m_active) {
      // Bookmark of the open note: same fill as the canvas, flush to the
      // bottom so the tab joins the note with no title-bar gap.
      const QRectF r = QRectF(rect());
      p.fillPath(chromeTabPath(r, UiScale::dp(8), UiScale::dp(9)),
                 NoteChrome::canvasBg());
    } else {
      // Inactive notes stay Drawboard pills, inset above the canvas join.
      const QRectF r =
          QRectF(rect()).adjusted(0.5, UiScale::dp(7), -0.5, -UiScale::dp(7));
      QPainterPath path;
      path.addRoundedRect(r, 7, 7);
      p.setBrush(m_hovered ? (darkBar ? QColor(255, 255, 255, 22)
                                      : QColor(0xF3, 0xF4, 0xF6))
                           : (darkBar ? QColor(255, 255, 255, 10)
                                      : QColor(0xF7, 0xF8, 0xFA)));
      p.drawPath(path);
    }
    return;
  }

  if (m_readingMarkMode) {
    // Chrome-style morph tab: active fill matches the strip below; concave
    // bottom ears blend into that bar. Idle tabs stay quieter with a hairline.
    const QRectF r = QRectF(rect());
    const qreal topR = UiScale::dp(8);
    const qreal earR = UiScale::dp(9);
    const bool darkBar = readingMarkUsesDarkBar();

    if (m_active) {
      const QPainterPath path = chromeTabPath(r, topR, earR);
      p.setPen(Qt::NoPen);
      p.fillPath(path, readingMarkActiveFill(m_noteChromeMode));
    } else {
      // Idle / hover: top-rounded body inset for ear gutter, flush bottom.
      QRectF body = r.adjusted(earR * 0.35, UiScale::dp(3), -earR * 0.35, 0);
      QPainterPath path;
      path.moveTo(body.left(), body.bottom());
      path.lineTo(body.left(), body.top() + topR * 0.7);
      path.quadTo(body.left(), body.top(), body.left() + topR * 0.7, body.top());
      path.lineTo(body.right() - topR * 0.7, body.top());
      path.quadTo(body.right(), body.top(), body.right(),
                  body.top() + topR * 0.7);
      path.lineTo(body.right(), body.bottom());
      path.closeSubpath();
      p.setPen(Qt::NoPen);
      p.fillPath(path, readingMarkIdleFill(m_hovered));
      // Quiet vertical hairline between idle tabs (Chrome separator).
      p.setPen(QPen(darkBar ? QColor(255, 255, 255, 36) : QColor(0, 0, 0, 28),
                    1));
      const qreal midX = r.right() - 0.5;
      p.drawLine(QPointF(midX, r.top() + UiScale::dp(10)),
                 QPointF(midX, r.bottom() - UiScale::dp(8)));
    }
    return;
  }

  const qreal rad = m_noteChromeMode ? UiScale::dp(8) : UiScale::dp(14);
  QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
  QPainterPath path;
  path.addRoundedRect(r, rad, rad);

  if (m_noteChromeMode) {
    const QColor accent =
        m_accentColor.isValid() ? m_accentColor : NoteChrome::accent();
    if (m_active) {
      p.fillPath(path, QColor(0xFF, 0xFF, 0xFF));
      p.setPen(QPen(accent, 2.0));
      p.drawPath(path);
    } else if (m_hovered) {
      p.fillPath(path, QColor(0xF8, 0xF9, 0xFB));
      p.setPen(QPen(QColor(0xE4, 0xE7, 0xEE), 1.0));
      p.drawPath(path);
    } else {
      p.fillPath(path, QColor(0xFF, 0xFF, 0xFF));
      p.setPen(QPen(QColor(0xE4, 0xE7, 0xEE), 1.0));
      p.drawPath(path);
    }
    return;
  }

  if (m_active) {
    // Active tab as a raised bookmark pill with subtle accent border.
    p.fillPath(path, BlopTheme::surfaceBase());
    QColor border = m_accentColor.isValid()
                        ? m_accentColor
                        : BlopTheme::accentPrimary();
    border.setAlphaF(BlopTheme::instance().isDark() ? 0.70 : 0.85);
    p.setPen(QPen(border, 1.5));
    p.drawPath(path);

    // Soft accent under-stroke like a bookmark ribbon.
    const int ribbonW = UiScale::dp(3);
    QRectF ribbon(r.left() + UiScale::dp(8), r.bottom() - UiScale::dp(3),
                  r.width() - UiScale::dp(16), UiScale::dp(3));
    p.setPen(Qt::NoPen);
    p.setBrush(m_accentColor.isValid() ? m_accentColor
                                       : BlopTheme::accentPrimary());
    p.drawRoundedRect(ribbon, UiScale::dp(1), UiScale::dp(1));
  } else if (m_hovered) {
    QColor bg = BlopTheme::instance().isDark() ? QColor(255, 255, 255, 18)
                                               : QColor(0, 0, 0, 18);
    p.fillPath(path, bg);
  } else {
    QColor bg = BlopTheme::instance().isDark() ? QColor(255, 255, 255, 8)
                                               : QColor(0, 0, 0, 10);
    p.fillPath(path, bg);
  }
}

void DocumentTab::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton)
    emit clicked();
}

void DocumentTab::mouseDoubleClickEvent(QMouseEvent *event) {
  if (!m_closable || !m_textLbl || event->button() != Qt::LeftButton) {
    QWidget::mouseDoubleClickEvent(event);
    return;
  }
  auto *edit = new QLineEdit(this);
  edit->setText(m_title);
  edit->selectAll();
  edit->setGeometry(m_textLbl->geometry());
  const bool darkBar = m_readingMarkMode && readingMarkUsesDarkBar();
  edit->setStyleSheet(
      QStringLiteral("QLineEdit { background: %1; color: %2;"
                     " border: 1px solid rgba(255,255,255,0.18);"
                     " border-radius: 4px; padding: 0 4px;"
                     " font-size: 13px; font-weight: 600; }")
          .arg(darkBar ? QStringLiteral("rgba(255,255,255,0.10)")
                       : QStringLiteral("rgba(0,0,0,0.06)"),
               darkBar ? QStringLiteral("#F8FAFC")
                       : QStringLiteral("#1C1E24")));
  edit->show();
  edit->setFocus();
  connect(edit, &QLineEdit::editingFinished, this, [this, edit]() {
    if (!edit || edit->property("blopDone").toBool())
      return;
    edit->setProperty("blopDone", true);
    const QString next = edit->text().trimmed();
    edit->deleteLater();
    if (next.isEmpty() || next == m_title)
      return;
    setTitle(next);
    emit titleCommitted(next);
  });
}

void DocumentTab::syncCloseButtonVisibility() {
  auto *closeBtn = findChild<QPushButton *>(QStringLiteral("DocumentTabClose"));
  if (!closeBtn)
    return;
  const bool show = m_noteChromeMode || m_hovered || closeBtn->underMouse() ||
                    (m_noteChromeMode && m_active);
  if (closeBtn->isVisible() == show)
    return;
  closeBtn->setVisible(show);
  setFixedWidth(sizeHint().width());
}

void DocumentTab::enterEvent(QEnterEvent *event) {
  Q_UNUSED(event)
  m_hovered = true;
  syncCloseButtonVisibility();
  update();
}

void DocumentTab::leaveEvent(QEvent *event) {
  Q_UNUSED(event)
  m_hovered = false;
  refreshChromeStyle();
  syncCloseButtonVisibility();
  update();
}

bool DocumentTab::eventFilter(QObject *watched, QEvent *event) {
  if (watched && watched->objectName() == QLatin1String("DocumentTabClose") &&
      (event->type() == QEvent::Enter || event->type() == QEvent::Leave)) {
    syncCloseButtonVisibility();
  }
  return QWidget::eventFilter(watched, event);
}

// -----------------------------------------------------------------------------
// DocumentTabBar
// -----------------------------------------------------------------------------
DocumentTabBar::DocumentTabBar(QWidget *parent) : QWidget(parent) {
  setAttribute(Qt::WA_TranslucentBackground, true);
  // Preferred (not Expanding): title-bar stretch lives after "+" so the
  // new-tab button stays beside the tabs instead of sliding into the
  // right chrome cluster.
  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  setFixedHeight(UiScale::dp(40));

  m_outerLayout = new QHBoxLayout(this);
  m_outerLayout->setContentsMargins(0, 0, 0, 0);
  m_outerLayout->setSpacing(UiScale::dp(8));

  m_homeTab = new DocumentTab(QString(), QStringLiteral("home"), false, this);
  m_homeTab->setActive(true, m_accentColor);
  connect(m_homeTab, &DocumentTab::clicked, this, [this]() { emit homeClicked(); });
  m_outerLayout->addWidget(m_homeTab, 0);

  m_scroll = new QScrollArea(this);
  m_scroll->setWidgetResizable(false);
  m_scroll->setFrameShape(QFrame::NoFrame);
  m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scroll->setAttribute(Qt::WA_TranslucentBackground, true);
  m_scroll->viewport()->setAttribute(Qt::WA_TranslucentBackground, true);
  m_scroll->setStyleSheet(QStringLiteral(
      "QScrollArea { background: transparent; border: none; }"
      "QScrollArea > QWidget > QWidget { background: transparent; }"));
  m_scroll->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  m_scroll->setFixedHeight(UiScale::dp(40));

  m_scrollContent = new QWidget(m_scroll);
  m_scrollContent->setAttribute(Qt::WA_TranslucentBackground, true);
  m_tabsLayout = new QHBoxLayout(m_scrollContent);
  m_tabsLayout->setContentsMargins(0, 2, 0, 2);
  m_tabsLayout->setSpacing(UiScale::dp(6));
  m_tabsLayout->addStretch(1);
  m_scrollContent->setFixedHeight(UiScale::dp(40));
  m_scroll->setWidget(m_scrollContent);

  BlopScroll::enableFingerScroll(m_scroll);

  // Stretch 0: keep tabs + title-bar "+" packed; parent layout stretch pushes
  // theme/overflow to the right.
  m_outerLayout->addWidget(m_scroll, 0);

  m_indicator = new QWidget(m_scrollContent);
  m_indicator->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  m_indicator->setAttribute(Qt::WA_StyledBackground, true);
  m_indicator->resize(UiScale::dp(28), UiScale::dp(3));
  m_indicator->setStyleSheet(
      QStringLiteral("background-color: %1; border-radius: 2px;")
          .arg(m_accentColor.name(QColor::HexRgb)));
  m_indicator->hide();
}

void DocumentTabBar::rebindTabSignals() {
  for (int i = 0; i < m_tabs.size(); ++i) {
    disconnect(m_tabs[i], &DocumentTab::clicked, nullptr, nullptr);
    disconnect(m_tabs[i], &DocumentTab::closeClicked, nullptr, nullptr);
    disconnect(m_tabs[i], &DocumentTab::titleCommitted, nullptr, nullptr);
    connect(m_tabs[i], &DocumentTab::clicked, this, [this, i]() { setCurrentIndex(i); });
    connect(m_tabs[i], &DocumentTab::closeClicked, this,
            [this, i]() { emit tabCloseRequested(i); });
    connect(m_tabs[i], &DocumentTab::titleCommitted, this,
            [this, i](const QString &title) { emit tabTitleEdited(i, title); });
  }
}

int DocumentTabBar::addTab(const QString &title, const QString &iconName) {
  DocumentTab *tab = new DocumentTab(title, iconName, true, m_scrollContent);
  tab->setNoteChromeMode(m_noteChromeMode);
  tab->setReadingMarkMode(m_readingMarkMode);
  int idx = m_tabs.size();
  m_tabs.append(tab);

  // Insert before the trailing stretch.
  m_tabsLayout->insertWidget(m_tabsLayout->count() - 1, tab);
  rebindTabSignals();

  syncScrollToContent();

  if (m_currentIndex < 0)
    setCurrentIndex(idx);
  else
    updateIndicator(false);

  ensureTabVisible(idx);
  return idx;
}

void DocumentTabBar::removeTab(int index) {
  if (index < 0 || index >= m_tabs.size())
    return;
  DocumentTab *tab = m_tabs.takeAt(index);
  m_tabsLayout->removeWidget(tab);
  tab->deleteLater();
  rebindTabSignals();

  syncScrollToContent();

  if (m_currentIndex == index) {
    m_currentIndex = m_tabs.isEmpty() ? -1 : qMin(index, m_tabs.size() - 1);
    if (m_currentIndex >= 0)
      m_tabs[m_currentIndex]->setActive(true, m_accentColor);
  } else if (m_currentIndex > index) {
    --m_currentIndex;
  }
  updateIndicator(false);
  emit currentChanged(m_currentIndex);
}

void DocumentTabBar::setTabText(int index, const QString &title) {
  if (index < 0 || index >= m_tabs.size())
    return;
  m_tabs[index]->setTitle(title);
  syncScrollToContent();
  updateIndicator(false);
  updateGeometry();
}

void DocumentTabBar::syncScrollToContent() {
  if (!m_scroll || !m_scrollContent)
    return;
  if (m_paperSlipMode) {
    const int w = paperSlipWidth();
    if (m_homeTab)
      m_homeTab->hide();
    if (m_scroll)
      m_scroll->hide();
    setFixedWidth(w);
    return;
  }
  if (m_scroll)
    m_scroll->show();
  int contentW = 0;
  for (DocumentTab *t : m_tabs)
    contentW += t->sizeHint().width() + UiScale::dp(6);
  contentW = qMax(UiScale::dp(40), contentW);
  m_scrollContent->setFixedWidth(contentW);
  // Cap the viewport to content so Preferred layout packs against "+".
  m_scroll->setFixedWidth(contentW);
}

QString DocumentTabBar::tabTitle(int index) const {
  if (index < 0 || index >= m_tabs.size() || !m_tabs[index])
    return {};
  return m_tabs[index]->title();
}

namespace {
int paperSlipOuterWidth(const QString &title) {
  QFont f;
  f.setPixelSize(UiScale::dp(13));
  f.setWeight(QFont::DemiBold);
  const QString shown =
      title.isEmpty() ? QStringLiteral("Notiz") : title;
  const int textW =
      qMin(QFontMetrics(f).horizontalAdvance(shown), UiScale::dp(180));
  // Spine plus a book wider than the slip, so the page block stays visible
  // on both sides of the hanging paper.
  // Book stays wider than the slip. The slip itself must still fit the
  // title, the close mark, and the folded corner.
  return qBound(UiScale::dp(176),
                UiScale::dp(28) + UiScale::dp(16) + textW + UiScale::dp(56),
                UiScale::dp(280));
}
} // namespace

int DocumentTabBar::paperSlipWidth() const {
  QString title = QStringLiteral("Notiz");
  if (m_currentIndex >= 0 && m_currentIndex < m_tabs.size() && m_tabs[m_currentIndex])
    title = m_tabs[m_currentIndex]->title();
  return paperSlipOuterWidth(title);
}

void DocumentTabBar::setPaperSlipMode(bool on) {
  if (m_paperSlipMode == on)
    return;
  m_paperSlipMode = on;
  syncScrollToContent();
  updateGeometry();
}

int DocumentTabBar::currentIndex() const { return m_currentIndex; }

int DocumentTabBar::count() const { return m_tabs.size(); }

void DocumentTabBar::setAccentColor(const QColor &color) {
  if (m_accentColor == color)
    return;
  m_accentColor = color;
  for (DocumentTab *tab : m_tabs)
    tab->setAccentColor(color);
  m_homeTab->setAccentColor(color);
  if (m_homeActive)
    m_homeTab->setActive(true, color);
  if (m_indicator)
    m_indicator->setStyleSheet(
        QStringLiteral("background-color: %1; border-radius: 2px;")
            .arg(m_accentColor.name(QColor::HexRgb)));
  updateIndicator(false);
}

void DocumentTabBar::setHomeActive(bool active) {
  if (m_homeActive == active)
    return;
  m_homeActive = active;
  m_homeTab->setActive(active, m_accentColor);
  for (DocumentTab *tab : m_tabs)
    tab->setActive(!active && (m_currentIndex >= 0 && m_tabs[m_currentIndex] == tab),
                   m_accentColor);
  updateIndicator(false);
}

void DocumentTabBar::setHomeVisible(bool visible) {
  if (!m_homeTab)
    return;
  m_homeTab->setVisible(visible);
  if (!visible)
    m_homeActive = false;
  updateIndicator(false);
}

void DocumentTabBar::setTabTitle(int index, const QString &title) {
  if (index < 0 || index >= m_tabs.size() || !m_tabs[index])
    return;
  m_tabs[index]->setTitle(title);
  if (m_paperSlipMode)
    syncScrollToContent();
}

void DocumentTabBar::syncJoinedChrome() {
  const int h = UiScale::dp((m_readingMarkMode && m_noteChromeMode) ? 44 : 40);
  setFixedHeight(h);
  if (m_scroll)
    m_scroll->setFixedHeight(h);
  if (m_scrollContent)
    m_scrollContent->setFixedHeight(h);
  if (m_homeTab)
    m_homeTab->syncJoinedHeight();
  for (DocumentTab *tab : m_tabs) {
    if (tab)
      tab->syncJoinedHeight();
  }
  if (m_tabsLayout) {
    if (m_readingMarkMode && m_noteChromeMode) {
      // Active bookmark reaches the bar bottom; inactive pills stay inset.
      m_tabsLayout->setContentsMargins(UiScale::dp(2), 0, UiScale::dp(2), 0);
      m_tabsLayout->setSpacing(UiScale::dp(4));
      m_tabsLayout->setAlignment(Qt::AlignBottom);
    } else {
      m_tabsLayout->setContentsMargins(0, UiScale::dp(m_readingMarkMode ? 4 : 2),
                                       0, UiScale::dp(m_readingMarkMode ? 4 : 2));
      m_tabsLayout->setSpacing(UiScale::dp(m_readingMarkMode ? 8 : 6));
      m_tabsLayout->setAlignment(Qt::Alignment());
    }
  }
  syncScrollToContent();
}

void DocumentTabBar::setNoteChromeMode(bool on) {
  if (m_noteChromeMode == on)
    return;
  m_noteChromeMode = on;
  if (on)
    setAccentColor(NoteChrome::accent());
  if (m_homeTab)
    m_homeTab->setNoteChromeMode(on);
  for (DocumentTab *tab : m_tabs)
    tab->setNoteChromeMode(on);
  syncJoinedChrome();
  updateIndicator(false);
}

void DocumentTabBar::setReadingMarkMode(bool on) {
  if (m_readingMarkMode == on)
    return;
  m_readingMarkMode = on;
  if (m_homeTab)
    m_homeTab->setReadingMarkMode(on);
  for (DocumentTab *tab : m_tabs)
    tab->setReadingMarkMode(on);
  syncJoinedChrome();
  if (m_indicator)
    m_indicator->setVisible(!on);
  updateIndicator(false);
}

void DocumentTabBar::refreshTheme() {
  if (m_homeTab)
    m_homeTab->refreshChromeStyle();
  for (DocumentTab *tab : m_tabs) {
    if (tab)
      tab->refreshChromeStyle();
  }
  update();
}

void DocumentTabBar::setCurrentIndex(int index) {
  if (index < -1 || index >= m_tabs.size())
    return;
  const bool leavingHome = m_homeActive;
  if (index == m_currentIndex && !leavingHome)
    return;

  m_homeActive = false;
  m_homeTab->setActive(false, m_accentColor);

  if (m_currentIndex >= 0 && m_currentIndex < m_tabs.size())
    m_tabs[m_currentIndex]->setActive(false, m_accentColor);
  m_currentIndex = index;
  if (m_currentIndex >= 0)
    m_tabs[m_currentIndex]->setActive(true, m_accentColor);
  syncScrollToContent();
  updateIndicator(true);
  ensureTabVisible(m_currentIndex);
  if (m_paperSlipMode)
    syncScrollToContent();
  emit currentChanged(m_currentIndex);
}

void DocumentTabBar::ensureTabVisible(int index) {
  if (!m_scroll || index < 0 || index >= m_tabs.size())
    return;
  DocumentTab *tab = m_tabs[index];
  if (!tab)
    return;
  m_scroll->ensureWidgetVisible(tab, UiScale::dp(24), 0);
}

void DocumentTabBar::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  syncScrollToContent();
  updateIndicator(false);
}

void DocumentTabBar::wheelEvent(QWheelEvent *event) {
  if (!m_scroll)
    return;
  QScrollBar *bar = m_scroll->horizontalScrollBar();
  if (!bar)
    return;
  // Prefer horizontal wheel; map vertical trackpad deltas to tab strip scroll.
  const int delta = event->angleDelta().x() != 0 ? event->angleDelta().x()
                                                 : event->angleDelta().y();
  bar->setValue(bar->value() - delta);
  event->accept();
}

void DocumentTabBar::updateIndicator(bool animate) {
  if (!m_indicator)
    return;

  // NoteChrome chips already encode selection via fill/stroke — no underline.
  if (m_noteChromeMode) {
    m_indicator->hide();
    return;
  }

  DocumentTab *activeTab =
      m_homeActive ? m_homeTab
                   : (m_currentIndex >= 0 ? m_tabs.value(m_currentIndex) : nullptr);
  if (!activeTab || !activeTab->isVisible()) {
    m_indicator->hide();
    return;
  }

  // Home lives outside the scroll content — underline sits under home in outer bar.
  if (activeTab == m_homeTab) {
    if (m_indicator->parentWidget() != this) {
      m_indicator->setParent(this);
      m_indicator->show();
    }
    const int indW = qMax(UiScale::dp(16), activeTab->width() - UiScale::dp(12));
    const int indH = UiScale::dp(3);
    const QPoint target(activeTab->x() + (activeTab->width() - indW) / 2,
                        activeTab->y() + activeTab->height() - UiScale::dp(4));
    m_indicator->resize(indW, indH);
    if (!animate || !m_indicator->isVisible()) {
      m_indicator->move(target);
      m_indicator->show();
      m_indicator->raise();
      return;
    }
    if (!m_indicatorAnim)
      m_indicatorAnim = new QPropertyAnimation(m_indicator, "pos", this);
    else
      m_indicatorAnim->stop();
    m_indicatorAnim->setDuration(BlopMotion::kStandard);
    m_indicatorAnim->setEasingCurve(BlopMotion::kEaseStandard);
    m_indicatorAnim->setStartValue(m_indicator->pos());
    m_indicatorAnim->setEndValue(target);
    m_indicatorAnim->start();
    m_indicator->raise();
    return;
  }

  // Note tabs: indicator lives in the scroll content so it scrolls with them.
  if (m_indicator->parentWidget() != m_scrollContent) {
    m_indicator->setParent(m_scrollContent);
  }

  const int indW = qMax(UiScale::dp(16), activeTab->width() - UiScale::dp(16));
  const int indH = UiScale::dp(3);
  const QPoint target(activeTab->x() + (activeTab->width() - indW) / 2,
                      activeTab->y() + activeTab->height() - UiScale::dp(5));

  m_indicator->resize(indW, indH);

  if (!m_indicator->isVisible()) {
    m_indicator->move(target);
    m_indicator->show();
    m_indicator->raise();
    return;
  }

  if (!animate) {
    m_indicator->move(target);
    m_indicator->raise();
    return;
  }

  if (!m_indicatorAnim) {
    m_indicatorAnim = new QPropertyAnimation(m_indicator, "pos", this);
  } else {
    m_indicatorAnim->stop();
  }
  m_indicatorAnim->setDuration(BlopMotion::kStandard);
  m_indicatorAnim->setEasingCurve(BlopMotion::kEaseStandard);
  m_indicatorAnim->setStartValue(m_indicator->pos());
  m_indicatorAnim->setEndValue(target);
  m_indicatorAnim->start();
  m_indicator->raise();
}

DocumentTab *DocumentTabBar::tabAt(int index) const {
  if (index < 0 || index >= m_tabs.size())
    return nullptr;
  return m_tabs[index];
}

NotePaperSlip::NotePaperSlip(QWidget *parent) : QWidget(parent) {
  // A shaped mask keeps the hanging paper visible on opaque X11 surfaces.
  // WA_TranslucentBackground stayed blank there until a modal forced a repaint.
  setAttribute(Qt::WA_NoSystemBackground, true);
  setAttribute(Qt::WA_OpaquePaintEvent, false);
  setAutoFillBackground(false);
  setMouseTracking(true);
  setCursor(Qt::ArrowCursor);
}

void NotePaperSlip::setTitle(const QString &title) {
  if (m_title == title)
    return;
  m_title = title;
  updateGeometry();
  updateSlipMask();
  update();
}

void NotePaperSlip::setOpenCount(int count) {
  m_openCount = qMax(1, count);
  updateSlipMask();
  update();
}

int NotePaperSlip::bookHeight() const { return UiScale::dp(28); }

int NotePaperSlip::hangHeight() const { return UiScale::dp(78); }

QSize NotePaperSlip::slipSize() const {
  return QSize(paperSlipOuterWidth(m_title), bookHeight() + hangHeight());
}

QRectF NotePaperSlip::bookRect() const {
  return QRectF(0.5, 0.5, width() - UiScale::dp(2), bookHeight() - 1);
}

QRectF NotePaperSlip::slipRect() const {
  // Narrower than the book, pulled out of the page block and hanging
  // straight down like a paper slip rather than a rounded tag.
  const qreal left = UiScale::dp(28);
  const qreal right = width() - UiScale::dp(16);
  return QRectF(left, UiScale::dp(14), right - left,
                height() - UiScale::dp(14) - UiScale::dp(1));
}

QRect NotePaperSlip::closeRect() const {
  const QRectF slip = slipRect();
  const int s = UiScale::dp(18);
  const int hangTop = bookHeight() + UiScale::dp(4);
  return QRect(int(slip.right()) - s - UiScale::dp(8),
               hangTop + (height() - hangTop - s) / 2, s, s);
}

QPainterPath NotePaperSlip::slipPath() const {
  const QRectF body = slipRect();
  const qreal fold = UiScale::dp(16);
  QPainterPath slip;
  slip.moveTo(body.left(), body.top());
  slip.lineTo(body.right(), body.top());
  slip.lineTo(body.right(), body.bottom() - fold);
  // Dog-ear: the free corner folds back, so the hang reads as paper.
  slip.lineTo(body.right() - fold, body.bottom());
  slip.lineTo(body.left() + UiScale::dp(1), body.bottom() - UiScale::dp(1));
  slip.closeSubpath();
  return slip;
}

QPainterPath NotePaperSlip::maskPath() const {
  QPainterPath mask;
  mask.addRoundedRect(bookRect(), UiScale::dp(3), UiScale::dp(3));
  mask.addPath(slipPath());
  // Soft shadow falls just outside the paper.
  mask.addRect(slipRect().adjusted(UiScale::dp(2), UiScale::dp(2),
                                   UiScale::dp(4), UiScale::dp(4)));
  return mask;
}

void NotePaperSlip::updateSlipMask() {
  if (width() <= 0 || height() <= 0)
    return;
  // Unite the shapes as regions. A single fill polygon of several subpaths
  // can drop the slip interior, which left only an empty outline.
  QRegion mask(bookRect().toAlignedRect());
  mask += QRegion(slipPath().toFillPolygon().toPolygon());
  // Shadow only, kept inside the folded corner so the hang stays cut paper.
  mask += QRegion(slipPath().translated(UiScale::dp(2), UiScale::dp(3))
                      .toFillPolygon()
                      .toPolygon());
  setMask(mask);
}

void NotePaperSlip::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  updateSlipMask();
}

void NotePaperSlip::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);

  const QColor paper(0xF7, 0xF1, 0xE4);
  const QColor ink(0x2A, 0x28, 0x24);
  const QColor edge(0xC4, 0xB6, 0xA2);
  const QRectF book = bookRect();
  const QRectF slip = slipRect();
  const QPainterPath paperPath = slipPath();

  // Shadow on the note surface, under the hanging paper.
  p.setPen(Qt::NoPen);
  p.setBrush(QColor(0, 0, 0, 60));
  p.drawPath(paperPath.translated(UiScale::dp(2), UiScale::dp(3)));

  p.setBrush(paper);
  p.setPen(QPen(edge, 1));
  p.drawPath(paperPath);

  // Folded corner, slightly darker than the slip face.
  const qreal fold = UiScale::dp(16);
  QPainterPath ear;
  ear.moveTo(slip.right(), slip.bottom() - fold);
  ear.lineTo(slip.right() - fold, slip.bottom());
  ear.lineTo(slip.right() - fold, slip.bottom() - fold);
  ear.closeSubpath();
  p.setPen(QPen(QColor(0xB7, 0xAB, 0x98), 1));
  p.setBrush(QColor(0xE7, 0xDC, 0xC8));
  p.drawPath(ear);

  // Book seen from the fore-edge. Cover and spine stay lighter than the
  // charcoal title bar so the book still reads at idle.
  const qreal spineW = UiScale::dp(10);
  p.setPen(QPen(QColor(0xC4, 0x96, 0x6A), 1));
  p.setBrush(QColor(0x8A, 0x58, 0x38));
  p.drawRoundedRect(book, UiScale::dp(3), UiScale::dp(3));
  p.setPen(Qt::NoPen);
  p.setBrush(QColor(0xA8, 0x6C, 0x44));
  p.drawRoundedRect(QRectF(book.left() + 1, book.top() + 1, spineW,
                           book.height() - 2),
                    UiScale::dp(2), UiScale::dp(2));
  p.setPen(QPen(QColor(0xE2, 0xC4, 0x96), 1));
  p.drawLine(QPointF(book.left() + spineW + 1, book.top() + 3),
             QPointF(book.left() + spineW + 1, book.bottom() - 3));

  const QRectF pages(book.left() + spineW + UiScale::dp(4),
                     book.top() + UiScale::dp(4),
                     book.width() - spineW - UiScale::dp(9),
                     book.height() - UiScale::dp(7));
  p.setPen(QPen(QColor(0xC8, 0xB8, 0x9E), 1));
  p.setBrush(QColor(0xF0, 0xE6, 0xD4));
  p.drawRoundedRect(pages, UiScale::dp(2), UiScale::dp(2));
  p.setPen(QPen(QColor(0xC2, 0xB3, 0x9A), 1));
  for (int i = 1; i <= 3; ++i) {
    const qreal y = pages.top() + pages.height() * i / 4.0;
    p.drawLine(QPointF(pages.left() + 3, y), QPointF(pages.right() - 3, y));
  }

  // The slip stays visible where it leaves the page block.
  p.setClipPath(paperPath);
  p.setPen(Qt::NoPen);
  p.setBrush(paper);
  const qreal emerge = book.bottom() - UiScale::dp(6);
  p.drawRect(QRectF(slip.left(), emerge, slip.width(), book.bottom() - emerge + 1));
  p.setClipping(false);

  // Fold where the paper clears the book and hangs into the note.
  p.setPen(QPen(QColor(0xB7, 0xAB, 0x98), 1));
  p.drawLine(QPointF(slip.left() + 1, book.bottom()),
             QPointF(slip.right() - 1, book.bottom()));

  QFont f = font();
  f.setPixelSize(UiScale::dp(13));
  f.setWeight(QFont::DemiBold);
  p.setFont(f);
  p.setPen(ink);
  const QRect cr = closeRect();
  const QRect textR(int(slip.left()) + UiScale::dp(10),
                    bookHeight() + UiScale::dp(2),
                    cr.left() - int(slip.left()) - UiScale::dp(14),
                    height() - bookHeight() - UiScale::dp(16));
  const QString shown = QFontMetrics(f).elidedText(
      m_title.isEmpty() ? QStringLiteral("Notiz") : m_title, Qt::ElideRight,
      textR.width());
  p.drawText(textR, Qt::AlignVCenter | Qt::AlignLeft, shown);

  if (m_closeHot) {
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 22));
    p.drawEllipse(cr);
  }
  p.setPen(QPen(m_closeHot ? QColor(0x8A, 0x32, 0x32) : QColor(0x6A, 0x62, 0x58),
                1.4, Qt::SolidLine, Qt::RoundCap));
  const QPoint c = cr.center();
  p.drawLine(c + QPoint(-4, -4), c + QPoint(4, 4));
  p.drawLine(c + QPoint(4, -4), c + QPoint(-4, 4));
}

void NotePaperSlip::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && closeRect().contains(event->pos())) {
    emit closeRequested();
    event->accept();
    return;
  }
  QWidget::mousePressEvent(event);
}

void NotePaperSlip::mouseMoveEvent(QMouseEvent *event) {
  const bool hot = closeRect().contains(event->pos());
  if (hot != m_closeHot) {
    m_closeHot = hot;
    setCursor(hot ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
  }
}

void NotePaperSlip::leaveEvent(QEvent *event) {
  QWidget::leaveEvent(event);
  if (m_closeHot) {
    m_closeHot = false;
    setCursor(Qt::ArrowCursor);
    update();
  }
}
