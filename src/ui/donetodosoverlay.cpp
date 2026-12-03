#include "donetodosoverlay.h"

#include "blop_dialogs.h"
#include "blop_theme.h"
#include "blopstyle.h"
#include "dashboardpage.h"
#include "dashwidget.h"
#include "todostore.h"
#include "uiscale.h"

#include <QEvent>
#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>

namespace {

bool dark() { return BlopTheme::instance().isDark(); }

QString ink() {
  return dark() ? QColor(255, 255, 255, 220).name(QColor::HexArgb)
                : BlopStyle::paperInk().name(QColor::HexRgb);
}
QString muted() {
  return dark() ? QColor(255, 255, 255, 150).name(QColor::HexArgb)
                : BlopStyle::paperInkMuted().name(QColor::HexRgb);
}
QString accent() { return BlopTheme::accentPrimary().name(QColor::HexRgb); }
QColor cardColor() {
  return dark() ? BlopStyle::obsidianSheet() : QColor(QStringLiteral("#FFFFFF"));
}
QColor cardBorderColor() {
  return dark() ? QColor(255, 255, 255, 22) : QColor(55, 53, 47, 28);
}

QString quietBtnQss() {
  return QStringLiteral(
             "QPushButton {"
             "  color: %1; font-size: 12px; font-weight: 450;"
             "  background: transparent; border: none; padding: 4px 6px;"
             "  border-radius: 6px;"
             "}"
             "QPushButton:hover { color: %2; background: %3; }")
      .arg(muted(), ink(),
           dark() ? QStringLiteral("rgba(255,255,255,0.06)")
                  : QStringLiteral("rgba(15,23,42,0.05)"));
}

QRect lerpRect(const QRect &a, const QRect &b, qreal t) {
  return QRect(qRound(a.x() + (b.x() - a.x()) * t),
               qRound(a.y() + (b.y() - a.y()) * t),
               qRound(a.width() + (b.width() - a.width()) * t),
               qRound(a.height() + (b.height() - a.height()) * t));
}

/// Card surface — paints its own rounded rect so the drop shadow has an
/// opaque silhouette; radius animates with the morph.
class DoneCard : public QWidget {
public:
  explicit DoneCard(QWidget *parent = nullptr) : QWidget(parent) {}
  qreal radius = 8.0;
  QWidget *content = nullptr; // always exactly the card's rect

protected:
  void resizeEvent(QResizeEvent *event) override {
    QWidget::resizeEvent(event);
    if (content)
      content->setGeometry(rect());
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(cardBorderColor(), 1));
    p.setBrush(cardColor());
    p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), radius, radius);
  }
};

} // namespace

DoneTodosOverlay *DoneTodosOverlay::open(QWidget *anchor) {
  if (!anchor)
    return nullptr;
  QWidget *page = nullptr;
  QWidget *tile = nullptr;
  for (QWidget *w = anchor->parentWidget(); w; w = w->parentWidget()) {
    if (!tile && qobject_cast<DashWidget *>(w))
      tile = w;
    if (qobject_cast<DashboardPage *>(w)) {
      page = w;
      break;
    }
  }
  if (!page)
    return nullptr;
  const QRect start(anchor->mapTo(page, QPoint(0, 0)), anchor->size());
  const QRect tileRect =
      tile ? QRect(tile->mapTo(page, QPoint(0, 0)), tile->size()) : start;
  auto *ov = new DoneTodosOverlay(page, anchor, start, tileRect);
  ov->show();
  return ov;
}

DoneTodosOverlay::DoneTodosOverlay(QWidget *page, QWidget *anchor,
                                   const QRect &startRect,
                                   const QRect &tileRect)
    : QWidget(page), m_anchor(anchor), m_start(startRect) {
  setAttribute(Qt::WA_DeleteOnClose, false);
  setGeometry(page->rect());
  page->installEventFilter(this);
  setFocusPolicy(Qt::StrongFocus);

  // --- shadow sibling ---------------------------------------------------
  // Separate widget beneath the card carrying the drop-shadow effect —
  // a nested effect (shadow on card + opacity on a child) offsets the
  // child's rendering by the blur radius.
  auto *shadowW = new DoneCard(this);
  m_shadow = shadowW;
  auto *shadow = new QGraphicsDropShadowEffect(shadowW);
  shadow->setBlurRadius(UiScale::dp(32));
  shadow->setOffset(0, UiScale::dp(4));
  shadow->setColor(QColor(0, 0, 0, dark() ? 89 : 38)); // 0.35 / 0.15
  shadowW->setGraphicsEffect(shadow);

  // --- card -------------------------------------------------------------
  auto *card = new DoneCard(this);
  m_card = card;

  m_opacity = new QGraphicsOpacityEffect(card);
  m_opacity->setOpacity(0.0);
  m_content = new QWidget(card);
  m_content->setGraphicsEffect(m_opacity);

  auto *cl = new QVBoxLayout(m_content);
  cl->setContentsMargins(UiScale::dp(16), UiScale::dp(12), UiScale::dp(16),
                         UiScale::dp(12));
  cl->setSpacing(UiScale::dp(4));

  // header
  auto *head = new QWidget(m_content);
  auto *hl = new QHBoxLayout(head);
  hl->setContentsMargins(0, 0, 0, 0);
  hl->setSpacing(UiScale::dp(6));
  auto *title = new QLabel(QStringLiteral("Erledigt"), head);
  title->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 14px; font-weight: 650; background: transparent;")
                           .arg(ink()));
  hl->addWidget(title, 0);
  m_countLabel = new QLabel(head);
  m_countLabel->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 12px; font-weight: 400; background: transparent;")
                                  .arg(muted()));
  hl->addWidget(m_countLabel, 0);
  hl->addStretch(1);
  auto *clearAll = new QPushButton(QStringLiteral("Alle löschen"), head);
  clearAll->setCursor(Qt::PointingHandCursor);
  clearAll->setFlat(true);
  clearAll->setStyleSheet(quietBtnQss());
  connect(clearAll, &QPushButton::clicked, this, [this]() {
    QVector<QString> ids;
    for (const auto &t : TodoStore::load())
      if (t.done)
        ids.append(t.id);
    if (ids.isEmpty())
      return;
    if (!BlopDialogs::confirm(
            this, QStringLiteral("Alle löschen"),
            QStringLiteral("%1 erledigte Aufgaben endgültig löschen?")
                .arg(ids.size())))
      return;
    for (const auto &id : ids)
      TodoStore::remove(id);
    m_dirty = true;
    rebuildList();
  });
  hl->addWidget(clearAll, 0);
  auto *close = new QPushButton(QStringLiteral("✕"), head);
  close->setCursor(Qt::PointingHandCursor);
  close->setFlat(true);
  close->setFixedSize(UiScale::dp(24), UiScale::dp(24));
  close->setStyleSheet(quietBtnQss());
  connect(close, &QPushButton::clicked, this,
          [this]() { startClose(); });
  hl->addWidget(close, 0);
  cl->addWidget(head, 0);

  // scrollable list
  auto *scroll = new QScrollArea(m_content);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->setStyleSheet(QStringLiteral(
      "QScrollArea { background: transparent; }"
      "QScrollBar:vertical { width: %1px; background: transparent; }"
      "QScrollBar::handle:vertical { background: %2; border-radius: %3px;"
      "  min-height: 24px; }"
      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
      "  height: 0; }")
                            .arg(UiScale::dp(6))
                            .arg(dark() ? QStringLiteral("rgba(255,255,255,0.16)")
                                        : QStringLiteral("rgba(15,23,42,0.16)"))
                            .arg(UiScale::dp(3)));
  auto *listHost = new QWidget(scroll);
  listHost->setStyleSheet(QStringLiteral("background: transparent;"));
  m_listLay = new QVBoxLayout(listHost);
  m_listLay->setContentsMargins(0, 0, 0, 0);
  m_listLay->setSpacing(0);
  m_listLay->addStretch(1);
  scroll->setWidget(listHost);
  cl->addWidget(scroll, 1);

  rebuildList();

  // --- target rect: 360dp wide, centered over the anchor tile, clamped ---
  const int w = UiScale::dp(360);
  const int contentH = UiScale::dp(52) + // header + margins
                       qMax(UiScale::dp(64),
                            m_listLay->count() * UiScale::dp(36)) +
                       UiScale::dp(16);
  const int h = qMin(contentH, UiScale::dp(440));
  const int m = UiScale::dp(16);
  QRect target(0, 0, w, h);
  target.moveCenter(tileRect.center());
  target.moveLeft(qBound(m, target.x(), page->width() - w - m));
  target.moveTop(qBound(m, target.y(), page->height() - h - m));
  m_target = target;
  m_end = m_start;

  card->content = m_content;
  m_content->setGeometry(card->rect());

  // --- morph ------------------------------------------------------------
  m_anim = new QVariantAnimation(this);
  m_anim->setStartValue(0.0);
  m_anim->setEndValue(1.0);
  m_anim->setDuration(BlopMotion::duration(240));
  m_anim->setEasingCurve(QEasingCurve::OutCubic);
  connect(m_anim, &QVariantAnimation::valueChanged, this,
          [this](const QVariant &v) { applyProgress(v.toDouble()); });
  connect(m_anim, &QVariantAnimation::finished, this, [this]() {
    if (m_closing) {
      emit finished();
      deleteLater();
    }
  });

  applyProgress(0.0);
  if (BlopMotion::reduceMotion())
    applyProgress(1.0);
  else
    m_anim->start();
  setFocus();
}

void DoneTodosOverlay::applyProgress(qreal t) {
  m_t = t;
  const QRect r = m_closing ? lerpRect(m_end, m_target, t)
                            : lerpRect(m_start, m_target, t);
  m_card->setGeometry(r);
  m_content->setGeometry(m_card->rect());
  m_shadow->setGeometry(r);
  static_cast<DoneCard *>(m_shadow)->radius = 8.0 + 8.0 * t;
  m_shadow->update(); // shadow sits beneath: created before the card
  static_cast<DoneCard *>(m_card)->radius = 8.0 + 8.0 * t;
  m_card->update();
  m_opacity->setOpacity(qBound(0.0, (t - 0.6) / 0.4, 1.0));
  update(); // scrim alpha follows t
}

void DoneTodosOverlay::rebuildList() {
  while (QLayoutItem *it = m_listLay->takeAt(0)) {
    if (it->widget())
      it->widget()->deleteLater();
    delete it;
  }
  m_listLay->addStretch(1);

  QVector<TodoItem> done;
  for (const auto &t : TodoStore::load())
    if (t.done)
      done.append(t);

  m_empty = nullptr;
  if (done.isEmpty()) {
    auto *l = new QLabel(QStringLiteral("Nichts erledigt"), m_listLay->parentWidget());
    l->setAlignment(Qt::AlignCenter);
    l->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 13px; background: transparent;")
                         .arg(muted()));
    m_listLay->insertWidget(0, l, 1);
    m_empty = l;
  } else {
    for (const auto &t : done) {
      auto *row = new QWidget(m_listLay->parentWidget());
      row->setFixedHeight(UiScale::dp(36));
      row->setStyleSheet(QStringLiteral("background: transparent;"));
      auto *rl = new QHBoxLayout(row);
      rl->setContentsMargins(UiScale::dp(4), 0, UiScale::dp(4), 0);
      rl->setSpacing(UiScale::dp(8));

      auto *check = new QLabel(QStringLiteral("✓"), row);
      check->setFixedSize(UiScale::dp(16), UiScale::dp(16));
      check->setAlignment(Qt::AlignCenter);
      check->setStyleSheet(
          QStringLiteral("color: white; font-size: 10px; font-weight: 700;"
                         "background: %1; border-radius: %2px;")
              .arg(accent())
              .arg(UiScale::dp(8)));
      rl->addWidget(check, 0);

      // Elide to the card's inner text width (360dp card − 2×16dp
      // margins − check − two hover buttons − spacings).
      const int textW = UiScale::dp(360 - 32 - 16 - 2 * 24 - 3 * 8);
      QFont f = row->font();
      const QString elided =
          QFontMetrics(f).elidedText(t.title, Qt::ElideRight, textW);
      auto *lbl = new QLabel(elided, row);
      lbl->setToolTip(t.title);
      lbl->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
      lbl->setMinimumWidth(0);
      f.setStrikeOut(true);
      lbl->setFont(f);
      lbl->setStyleSheet(QStringLiteral(
          "color: %1; font-size: 13px; background: transparent;")
                             .arg(muted()));
      rl->addWidget(lbl, 1);

      auto *reopen = new QPushButton(QStringLiteral("↺"), row);
      reopen->setToolTip(QStringLiteral("Wieder öffnen"));
      auto *del = new QPushButton(QStringLiteral("🗑"), row);
      del->setToolTip(QStringLiteral("Löschen"));
      for (auto *b : {reopen, del}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setFlat(true);
        b->setFixedSize(UiScale::dp(24), UiScale::dp(24));
        b->setStyleSheet(quietBtnQss());
        b->setVisible(false);
        rl->addWidget(b, 0);
      }
      row->installEventFilter(this);
      row->setProperty("reopenBtn", QVariant::fromValue<QWidget *>(reopen));
      row->setProperty("delBtn", QVariant::fromValue<QWidget *>(del));

      const QString id = t.id;
      connect(reopen, &QPushButton::clicked, this,
              [this, row, id]() { collapseRow(row, id, true); });
      connect(del, &QPushButton::clicked, this,
              [this, row, id]() { collapseRow(row, id, false); });
      m_listLay->insertWidget(m_listLay->count() - 1, row, 0);
    }
  }
  syncCount();
}

void DoneTodosOverlay::syncCount() {
  int n = 0;
  for (const auto &t : TodoStore::load())
    if (t.done)
      ++n;
  m_countLabel->setText(QStringLiteral("· %1").arg(n));
}

void DoneTodosOverlay::collapseRow(QWidget *row, const QString &id,
                                   bool reopen) {
  if (reopen)
    TodoStore::setDone(id, false);
  else
    TodoStore::remove(id);
  m_dirty = true;
  row->removeEventFilter(this);
  auto *anim = new QVariantAnimation(row);
  anim->setStartValue(row->height());
  anim->setEndValue(0);
  anim->setDuration(BlopMotion::duration(160));
  connect(anim, &QVariantAnimation::valueChanged, row,
          [row](const QVariant &v) {
            const int h = v.toInt();
            row->setMinimumHeight(h);
            row->setMaximumHeight(h);
          });
  connect(anim, &QVariantAnimation::finished, this, [this, row]() {
    row->deleteLater();
    syncCount();
  });
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

bool DoneTodosOverlay::eventFilter(QObject *watched, QEvent *event) {
  if (watched == parent() && event->type() == QEvent::Resize) {
    setGeometry(static_cast<QWidget *>(parent())->rect());
    return false;
  }
  // hover reveal on todo rows
  if (auto *row = qobject_cast<QWidget *>(watched)) {
    if (event->type() == QEvent::Enter || event->type() == QEvent::Leave) {
      const bool show = event->type() == QEvent::Enter;
      if (auto *a = row->property("reopenBtn").value<QWidget *>())
        a->setVisible(show);
      if (auto *b = row->property("delBtn").value<QWidget *>())
        b->setVisible(show);
    }
  }
  return QWidget::eventFilter(watched, event);
}

void DoneTodosOverlay::paintEvent(QPaintEvent *) {
  QPainter p(this);
  QColor scrim(0, 0, 0, qRound((dark() ? 64 : 31) * m_t)); // 25% / 12%
  p.fillRect(rect(), scrim);
}

void DoneTodosOverlay::mousePressEvent(QMouseEvent *event) {
  if (!m_card->geometry().contains(event->pos()))
    startClose();
  QWidget::mousePressEvent(event);
}

void DoneTodosOverlay::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape) {
    startClose();
    event->accept();
    return;
  }
  QWidget::keyPressEvent(event);
}

void DoneTodosOverlay::startClose() {
  if (m_closing)
    return;
  m_closing = true;
  // Morph back to the link rect if it still exists; else shrink to center.
  if (m_anchor) {
    m_end = QRect(m_anchor->mapTo(this, QPoint(0, 0)), m_anchor->size());
  } else {
    m_end = QRect(m_target.center() -
                      QPoint(UiScale::dp(20), UiScale::dp(12)),
                  QSize(UiScale::dp(40), UiScale::dp(24)));
  }
  if (BlopMotion::reduceMotion()) {
    emit finished();
    deleteLater();
    return;
  }
  m_anim->stop();
  m_anim->setDirection(QAbstractAnimation::Backward);
  m_anim->start();
}
