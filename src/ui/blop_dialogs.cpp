#include "blop_dialogs.h"

#include "blop_modal.h"
#include "blopmotionfx.h"
#include "blop_theme.h"
#include "blopoverlaystyle.h"
#include "uiscale.h"

#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSizePolicy>
#include <QSpinBox>
#include <QVBoxLayout>

namespace BlopDialogs {
namespace {

constexpr BlopOverlay::Context kCtx = BlopOverlay::Context::Shell;

int execDialog(QWidget *parent, QDialog *dlg) {
#ifdef Q_OS_ANDROID
  return BlopModal::execBlocking(parent ? parent->window() : nullptr, dlg,
                                 BlopModal::Mode::Card, UiScale::dp(360));
#else
  return BlopModal::execBlocking(parent ? parent->window() : nullptr, dlg);
#endif
}

QLabel *titleLabel(const QString &text, QWidget *parent) {
  auto *l = new QLabel(text, parent);
  l->setStyleSheet(QStringLiteral(
                       "color: %1; font-size: 15px; font-weight: 600;"
                       "background: transparent; border: none;")
                       .arg(BlopOverlay::css(BlopOverlay::textPrimary())));
  return l;
}

QLabel *bodyLabel(const QString &text, QWidget *parent, bool secondary) {
  auto *l = new QLabel(text, parent);
  l->setStyleSheet(QStringLiteral(
                       "color: %1; font-size: %2px; background: transparent;"
                       "border: none;")
                       .arg(BlopOverlay::css(secondary
                                                 ? BlopOverlay::textSecondary()
                                                 : BlopOverlay::textPrimary()),
                            QString::number(secondary ? 12 : 13)));
  return l;
}

/// Bestaetigungs-Buttons: rechtsbuendig, sekundaer zuerst, primaer rechts.
/// Destruktive Primaer-Buttons (Loeschen etc.) bekommen die rote Fuellung.
/// withReject=false fuer reine Info-Dialoge (nur OK).
QHBoxLayout *buttonRow(QDialog *dlg, const QString &rejectLabel,
                       const QString &acceptLabel, bool withReject = true) {
  auto *row = new QHBoxLayout();
  const auto m = BlopOverlay::buttonRowMetrics();
  row->setSpacing(m.spacing);
  row->setContentsMargins(0, m.marginTop, 0, 0);
  row->addStretch(1);

  if (withReject) {
    auto *no = new QPushButton(
        rejectLabel.isEmpty() ? QObject::tr("Abbrechen") : rejectLabel, dlg);
    no->setStyleSheet(BlopOverlay::buttonSecondaryQss());
    no->setCursor(Qt::PointingHandCursor);
    row->addWidget(no);
    QObject::connect(no, &QPushButton::clicked, dlg, &QDialog::reject);
  }

  static const QRegularExpression kDestructive(
      QStringLiteral("löschen|entfernen|zurücksetzen|leeren|verwerfen|"
                     "delete|remove"),
      QRegularExpression::CaseInsensitiveOption);
  const bool destructive = kDestructive.match(acceptLabel).hasMatch();
  QPushButton *yes = nullptr;
  if (destructive) {
    // Destruktive Aktionen: Halten-zum-Bestaetigen statt Klick.
    auto *hold = new BlopHoldButton(
        acceptLabel.isEmpty() ? QObject::tr("OK") : acceptLabel, dlg);
    QObject::connect(hold, &BlopHoldButton::confirmed, dlg,
                     &QDialog::accept);
    yes = hold;
  } else {
    yes = new QPushButton(
        acceptLabel.isEmpty() ? QObject::tr("OK") : acceptLabel, dlg);
    yes->setProperty("blopMagnetic", true);
    QObject::connect(yes, &QPushButton::clicked, dlg, &QDialog::accept);
  }
  yes->setStyleSheet(destructive ? BlopOverlay::buttonDestructiveQss()
                                 : BlopOverlay::buttonPrimaryQss(kCtx));
  yes->setDefault(true);
  yes->setCursor(Qt::PointingHandCursor);
  row->addWidget(yes);
  return row;
}

QVBoxLayout *dialogLayout(QDialog *dlg) {
  auto *lay = new QVBoxLayout(dlg);
  lay->setContentsMargins(UiScale::dp(18), UiScale::dp(16), UiScale::dp(18),
                          UiScale::dp(14));
  lay->setSpacing(UiScale::dp(10));
  return lay;
}

} // namespace

bool confirm(QWidget *parent, const QString &title, const QString &message,
             const QString &acceptLabel, const QString &rejectLabel) {
  QDialog dlg(parent);
  dlg.setWindowTitle(title);
  dlg.setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto *lay = dialogLayout(&dlg);
  lay->addWidget(titleLabel(title, &dlg));
  auto *lbl = bodyLabel(message, &dlg, false);
  lbl->setWordWrap(true);
  lbl->setMaximumWidth(UiScale::dp(340));
  lbl->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  lay->addWidget(lbl);
  lay->addLayout(buttonRow(&dlg, rejectLabel,
                           acceptLabel.isEmpty() ? QObject::tr("Ja")
                                                 : acceptLabel));
  return execDialog(parent, &dlg) == QDialog::Accepted;
}

QString promptText(QWidget *parent, const QString &title, const QString &label,
                   const QString &initial) {
  QDialog dlg(parent);
  dlg.setWindowTitle(title);
  dlg.setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto *lay = dialogLayout(&dlg);
  lay->addWidget(titleLabel(title, &dlg));
  if (!label.isEmpty())
    lay->addWidget(bodyLabel(label, &dlg, true));

  auto *edit = new QLineEdit(initial, &dlg);
  edit->setStyleSheet(BlopOverlay::inputQss(kCtx));
  lay->addWidget(edit);

  lay->addLayout(buttonRow(&dlg, QString(), QString()));
  QObject::connect(edit, &QLineEdit::returnPressed, &dlg, &QDialog::accept);

  if (execDialog(parent, &dlg) != QDialog::Accepted)
    return {};
  return edit->text().trimmed();
}

QString promptChoice(QWidget *parent, const QString &title,
                     const QString &label, const QStringList &options,
                     int currentIndex) {
  if (options.isEmpty())
    return {};
  QDialog dlg(parent);
  dlg.setWindowTitle(title);
  auto *lay = dialogLayout(&dlg);
  lay->addWidget(titleLabel(title, &dlg));
  if (!label.isEmpty())
    lay->addWidget(bodyLabel(label, &dlg, true));

  auto *list = new QListWidget(&dlg);
  list->addItems(options);
  list->setCurrentRow(qBound(0, currentIndex, options.size() - 1));
  list->setStyleSheet(QStringLiteral(
                          "QListWidget { background: %1; color: %2;"
                          "  border: 1px solid %3; border-radius: %4px;"
                          "  padding: 4px; font-size: 13px; outline: none; }"
                          "QListWidget::item { padding: 8px 12px;"
                          "  border-radius: 8px; }"
                          "QListWidget::item:hover { background: %5; }"
                          "QListWidget::item:selected {"
                          "  background: %6; color: %7; font-weight: 600; }")
                          .arg(BlopOverlay::css(BlopOverlay::inputBg()),
                               BlopOverlay::css(BlopOverlay::textPrimary()),
                               BlopOverlay::css(BlopOverlay::borderColor()),
                               QString::number(UiScale::dp(
                                   BlopOverlay::kInputRadiusDp)),
                               BlopOverlay::css(BlopOverlay::hoverFill()),
                               BlopOverlay::css(BlopOverlay::accentSoft(kCtx)),
                               BlopOverlay::css(BlopOverlay::accent(kCtx))));
  list->setMinimumHeight(UiScale::dp(160));
  lay->addWidget(list);

  lay->addLayout(buttonRow(&dlg, QString(), QString()));
  QObject::connect(list, &QListWidget::itemDoubleClicked, &dlg,
                   &QDialog::accept);

  if (execDialog(parent, &dlg) != QDialog::Accepted)
    return {};
  if (auto *it = list->currentItem())
    return it->text();
  return {};
}

int promptInt(QWidget *parent, const QString &title, const QString &label,
              int value, int min, int max, bool *ok) {
  if (ok)
    *ok = false;
  QDialog dlg(parent);
  dlg.setWindowTitle(title);
  auto *lay = dialogLayout(&dlg);
  lay->addWidget(titleLabel(title, &dlg));
  if (!label.isEmpty())
    lay->addWidget(bodyLabel(label, &dlg, true));

  auto *spin = new QSpinBox(&dlg);
  spin->setRange(min, max);
  spin->setValue(qBound(min, value, max));
  spin->setStyleSheet(BlopOverlay::inputQss(kCtx));
  lay->addWidget(spin);

  lay->addLayout(buttonRow(&dlg, QString(), QString()));

  if (execDialog(parent, &dlg) != QDialog::Accepted)
    return value;
  if (ok)
    *ok = true;
  return spin->value();
}

void notify(QWidget *parent, const QString &title, const QString &message) {
  QDialog dlg(parent);
  dlg.setWindowTitle(title);
  dlg.setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto *lay = dialogLayout(&dlg);
  lay->addWidget(titleLabel(title, &dlg));
  auto *lbl = bodyLabel(message, &dlg, false);
  lbl->setWordWrap(true);
  lbl->setMaximumWidth(UiScale::dp(340));
  lbl->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  lay->addWidget(lbl);
  lay->addLayout(buttonRow(&dlg, QString(), QObject::tr("OK"), false));
  execDialog(parent, &dlg);
}

void ProgressSession::setMessage(const QString &text) {
  if (label)
    label->setText(text);
}

void ProgressSession::setRange(int minimum, int maximum) {
  if (bar)
    bar->setRange(minimum, maximum);
}

void ProgressSession::setValue(int value) {
  if (bar)
    bar->setValue(value);
}

void ProgressSession::close() {
  if (modal)
    modal->dismiss();
  modal.clear();
  label.clear();
  bar.clear();
}

ProgressSession presentProgress(QWidget *parent, const QString &title,
                                const QString &message) {
  ProgressSession session;
  auto *form = new QWidget;
  form->setMinimumWidth(UiScale::dp(300));
  auto *lay = new QVBoxLayout(form);
  lay->setContentsMargins(UiScale::dp(8), UiScale::dp(4), UiScale::dp(8),
                          UiScale::dp(8));
  lay->setSpacing(UiScale::dp(10));
  // Titelzeile im Modal-Header; hier nur Meldung + 6dp-Akzentbalken.
  auto *lbl = new QLabel(
      message.isEmpty() ? QObject::tr("Bitte warten…") : message, form);
  lbl->setWordWrap(true);
  lbl->setStyleSheet(
      QStringLiteral("color: %1; background: transparent; font-size: 13px;")
          .arg(BlopOverlay::css(BlopOverlay::textPrimary())));
  auto *bar = new QProgressBar(form);
  bar->setRange(0, 0); // indeterminate until caller sets a range
  bar->setTextVisible(false);
  bar->setFixedHeight(UiScale::dp(6));
  bar->setStyleSheet(QStringLiteral(
                         "QProgressBar {"
                         "  background: %1; border: none; border-radius: %2px;"
                         "}"
                         "QProgressBar::chunk {"
                         "  background: %3; border-radius: %2px;"
                         "}")
                         .arg(BlopOverlay::css(BlopOverlay::trackColor()),
                              QString::number(UiScale::dp(3)),
                              BlopOverlay::css(BlopOverlay::accent(kCtx))));
  lay->addWidget(lbl);
  lay->addWidget(bar);

  BlopModal *modal =
      BlopModal::present(parent ? parent->window() : parent, form,
                         BlopModal::Mode::Card, title);
  if (modal)
    modal->setPreferredCardWidth(420);

  session.modal = modal;
  session.label = lbl;
  session.bar = bar;
  return session;
}

} // namespace BlopDialogs
