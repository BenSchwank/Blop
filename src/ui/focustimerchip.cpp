#include "focustimerchip.h"

#include "blop_theme.h"
#include "blopstyle.h"
#include "focustimer.h"
#include "uiscale.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>

namespace {

/// Small painted label: phase dot + tabular mm:ss.
class FocusTimeLabel : public QWidget {
public:
  explicit FocusTimeLabel(QWidget *parent = nullptr) : QWidget(parent) {
    // Clicks land on the chip (which emits openDashboardRequested).
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
  }
  QSize sizeHint() const override {
    return QSize(UiScale::dp(64), UiScale::dp(26));
  }
  QSize minimumSizeHint() const override { return sizeHint(); }

protected:
  void paintEvent(QPaintEvent *) override {
    auto &svc = FocusTimerService::instance();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const bool work = svc.phase() == FocusTimerService::Phase::Work;
    const QColor dot = work ? BlopTheme::accentPrimary()
                            : QColor(0x10, 0xB9, 0x81);
    const int d = UiScale::dp(8);
    int x = UiScale::dp(6);
    p.setPen(Qt::NoPen);
    p.setBrush(dot);
    p.drawEllipse(x, (height() - d) / 2, d, d);
    x += d + UiScale::dp(6);
    const int s = svc.remainingSecs();
    const QString text =
        QStringLiteral("%1:%2")
            .arg(s / 60, 2, 10, QLatin1Char('0'))
            .arg(s % 60, 2, 10, QLatin1Char('0'));
    QFont f = font();
    f.setPixelSize(12);
    f.setWeight(QFont::DemiBold);
    f.setStyleHint(QFont::Monospace);
    p.setFont(f);
    p.setPen(BlopTheme::instance().isDark() ? QColor(0xF4, 0xF5, 0xF7)
                                          : QColor(0x1B, 0x1B, 0x1B));
    p.drawText(QRect(x, 0, width() - x, height()),
               Qt::AlignVCenter | Qt::AlignLeft, text);
  }
};

} // namespace

FocusTimerChip::FocusTimerChip(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("FocusTimerChip"));
  setProperty("blopTitleInteractive", true);
  setAttribute(Qt::WA_StyledBackground, true);
  setFixedHeight(UiScale::dp(26));
  setCursor(Qt::PointingHandCursor);

  auto *lay = new QHBoxLayout(this);
  lay->setContentsMargins(UiScale::dp(2), 0, UiScale::dp(2), 0);
  lay->setSpacing(0);

  m_label = new FocusTimeLabel(this);
  lay->addWidget(m_label, 0);

  m_toggle = new QToolButton(this);
  m_toggle->setCursor(Qt::PointingHandCursor);
  m_toggle->setFixedSize(UiScale::dp(22), UiScale::dp(22));
  connect(m_toggle, &QToolButton::clicked, this, []() {
    FocusTimerService::instance().toggle();
  });
  lay->addWidget(m_toggle, 0);

  auto &svc = FocusTimerService::instance();
  connect(&svc, &FocusTimerService::changed, this, &FocusTimerChip::refresh);
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
          &FocusTimerChip::refresh);
  refresh();
}

void FocusTimerChip::refresh() {
  auto &svc = FocusTimerService::instance();
  const bool show = (svc.running() || svc.paused()) && !svc.dashboardVisible();
  setVisible(show);
  const bool dark = BlopTheme::instance().isDark();
  setStyleSheet(QStringLiteral(
      "QWidget#FocusTimerChip {"
      "  background: %1; border: 1px solid %2; border-radius: %3px;"
      "}")
      .arg(dark ? QStringLiteral("#262626") : QStringLiteral("#FFFFFF"),
           dark ? QStringLiteral("rgba(255,255,255,0.10)")
                : QStringLiteral("rgba(15,23,42,0.10)"),
           QString::number(UiScale::dp(13))));
  const bool running = svc.running();
  m_toggle->setText(running ? QStringLiteral("⏸") : QStringLiteral("▶"));
  m_toggle->setStyleSheet(QStringLiteral(
      "QToolButton { color: %1; background: transparent; border: none;"
      "  font-size: 11px; border-radius: %2px; }"
      "QToolButton:hover { background: %3; }")
      .arg(dark ? QStringLiteral("#F4F5F7") : QStringLiteral("#1B1B1B"),
           QString::number(UiScale::dp(11)),
           dark ? QStringLiteral("rgba(255,255,255,0.08)")
                : QStringLiteral("rgba(15,23,42,0.06)")));
  m_label->update();
}

void FocusTimerChip::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton)
    emit openDashboardRequested();
  QWidget::mouseReleaseEvent(event);
}
