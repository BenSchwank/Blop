#include "graphaxissettingsdialog.h"
#include "blop_dialogs.h"
#include "blopoverlaystyle.h"
#include "tools/GraphCanvasItem.h"
#include "uiscale.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

namespace {
constexpr int kTickAuto = 0;
constexpr int kTickStep = 1;
constexpr int kTickCount = 2;
constexpr BlopOverlay::Context kCtx = BlopOverlay::Context::Editor;

QLabel *formLabel(const QString &text, QWidget *parent) {
  auto *l = new QLabel(text, parent);
  l->setStyleSheet(
      QStringLiteral("color: %1; font-size: 12px; background: transparent;")
          .arg(BlopOverlay::css(BlopOverlay::textSecondary())));
  return l;
}
} // namespace

GraphAxisSettingsDialog::GraphAxisSettingsDialog(GraphCanvasItem *graph, QWidget *parent)
    : QDialog(parent), m_graph(graph) {
    setWindowTitle(tr("Koordinatensystem"));
    setModal(true);
    setMinimumWidth(UiScale::dp(380));
    // Weiche Karte wie die anderen Editor-Dialoge (BlopModal nutzt ownedSheetFill).
    setProperty("blopOwnsBackground", true);
    setProperty("blopSoftCardShadow", true);
    setStyleSheet(QStringLiteral("QDialog { background: transparent; }"));

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(UiScale::dp(20), UiScale::dp(18), UiScale::dp(20),
                          UiScale::dp(18));
    v->setSpacing(UiScale::dp(12));

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(UiScale::dp(8));
    auto *title = new QLabel(tr("Koordinatensystem"), this);
    title->setStyleSheet(BlopOverlay::titleQss());
    titleRow->addWidget(title, 1);
    auto *btnClose = new QPushButton(this);
    btnClose->setCursor(Qt::PointingHandCursor);
    btnClose->setFocusPolicy(Qt::NoFocus);
    btnClose->setFixedSize(UiScale::dp(28), UiScale::dp(28));
    btnClose->setIcon(BlopOverlay::glyphIcon(QStringLiteral("close"),
                                             BlopOverlay::textSecondary(),
                                             UiScale::dp(13)));
    btnClose->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none;"
        "  border-radius: %1px; }"
        "QPushButton:hover { background: %2; }")
                                .arg(QString::number(UiScale::dp(8)),
                                     BlopOverlay::css(BlopOverlay::hoverFill())));
    connect(btnClose, &QPushButton::clicked, this, &QDialog::reject);
    titleRow->addWidget(btnClose);
    v->addLayout(titleRow);

    auto *head = new QLabel(tr("Achsenbereich (Datenkoordinaten):"), this);
    head->setStyleSheet(BlopOverlay::sectionLabelQss());
    v->addWidget(head);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft);
    form->setHorizontalSpacing(UiScale::dp(10));
    form->setVerticalSpacing(UiScale::dp(6));
    m_xMin = new QDoubleSpinBox(this);
    m_xMax = new QDoubleSpinBox(this);
    m_yMin = new QDoubleSpinBox(this);
    m_yMax = new QDoubleSpinBox(this);
    const QString inQss = BlopOverlay::inputQss(kCtx);
    for (auto *s : {m_xMin, m_xMax, m_yMin, m_yMax}) {
        s->setDecimals(4);
        s->setRange(-1e6, 1e6);
        s->setSingleStep(0.5);
        s->setStyleSheet(inQss);
    }

    if (m_graph) {
        const GraphObject d = m_graph->data();
        m_xMin->setValue(d.xMin);
        m_xMax->setValue(d.xMax);
        m_yMin->setValue(d.yMin);
        m_yMax->setValue(d.yMax);
    }

    form->addRow(formLabel(tr("x min"), this), m_xMin);
    form->addRow(formLabel(tr("x max"), this), m_xMax);
    form->addRow(formLabel(tr("y min"), this), m_yMin);
    form->addRow(formLabel(tr("y max"), this), m_yMax);
    v->addLayout(form);

    auto *tickHead = new QLabel(tr("TEILSTRICHE / SKALA"), this);
    tickHead->setStyleSheet(BlopOverlay::sectionLabelQss());
    v->addWidget(tickHead);
    auto *tickGrp = new QWidget(this);
    auto *tickLay = new QFormLayout(tickGrp);
    tickLay->setLabelAlignment(Qt::AlignLeft);
    tickLay->setContentsMargins(0, 0, 0, 0);
    tickLay->setHorizontalSpacing(UiScale::dp(10));
    tickLay->setVerticalSpacing(UiScale::dp(6));

    auto addModeCombo = [](QComboBox *cb) {
        cb->addItem(tr("Automatisch"), kTickAuto);
        cb->addItem(tr("Fester Abstand"), kTickStep);
        cb->addItem(tr("Anzahl Intervalle"), kTickCount);
    };

    m_xTickMode = new QComboBox(this);
    addModeCombo(m_xTickMode);
    m_yTickMode = new QComboBox(this);
    addModeCombo(m_yTickMode);

    m_xTickStep = new QDoubleSpinBox(this);
    m_xTickStep->setDecimals(6);
    m_xTickStep->setRange(1e-9, 1e6);
    m_xTickStep->setSingleStep(0.1);
    m_yTickStep = new QDoubleSpinBox(this);
    m_yTickStep->setDecimals(6);
    m_yTickStep->setRange(1e-9, 1e6);
    m_yTickStep->setSingleStep(0.1);

    m_xTickCount = new QSpinBox(this);
    m_xTickCount->setRange(2, 32);
    m_yTickCount = new QSpinBox(this);
    m_yTickCount->setRange(2, 32);

    for (QWidget *w : std::initializer_list<QWidget *>{
             m_xTickMode, m_yTickMode, m_xTickStep, m_yTickStep, m_xTickCount,
             m_yTickCount})
        w->setStyleSheet(inQss);

    m_xStepRow = new QWidget(this);
    auto *xStepL = new QHBoxLayout(m_xStepRow);
    xStepL->setContentsMargins(0, 0, 0, 0);
    xStepL->addWidget(formLabel(tr("Abstand x:"), this));
    xStepL->addWidget(m_xTickStep, 1);

    m_xCountRow = new QWidget(this);
    auto *xCountL = new QHBoxLayout(m_xCountRow);
    xCountL->setContentsMargins(0, 0, 0, 0);
    xCountL->addWidget(formLabel(tr("Intervalle x:"), this));
    xCountL->addWidget(m_xTickCount, 1);

    m_yStepRow = new QWidget(this);
    auto *yStepL = new QHBoxLayout(m_yStepRow);
    yStepL->setContentsMargins(0, 0, 0, 0);
    yStepL->addWidget(formLabel(tr("Abstand y:"), this));
    yStepL->addWidget(m_yTickStep, 1);

    m_yCountRow = new QWidget(this);
    auto *yCountL = new QHBoxLayout(m_yCountRow);
    yCountL->setContentsMargins(0, 0, 0, 0);
    yCountL->addWidget(formLabel(tr("Intervalle y:"), this));
    yCountL->addWidget(m_yTickCount, 1);

    tickLay->addRow(formLabel(tr("x-Achse"), this), m_xTickMode);
    tickLay->addRow(QString(), m_xStepRow);
    tickLay->addRow(QString(), m_xCountRow);
    tickLay->addRow(formLabel(tr("y-Achse"), this), m_yTickMode);
    tickLay->addRow(QString(), m_yStepRow);
    tickLay->addRow(QString(), m_yCountRow);
    v->addWidget(tickGrp);

    if (m_graph) {
        const GraphObject d = m_graph->data();
        const int xm = qBound(0, d.xTickMode, 2);
        const int ym = qBound(0, d.yTickMode, 2);
        m_xTickMode->setCurrentIndex(xm);
        m_yTickMode->setCurrentIndex(ym);
        m_xTickStep->setValue(d.xTickStep > 0 ? d.xTickStep : 1.0);
        m_yTickStep->setValue(d.yTickStep > 0 ? d.yTickStep : 1.0);
        m_xTickCount->setValue(qBound(2, d.xTickCount, 32));
        m_yTickCount->setValue(qBound(2, d.yTickCount, 32));
    }

    connect(m_xTickMode, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &GraphAxisSettingsDialog::onXTickModeChanged);
    connect(m_yTickMode, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &GraphAxisSettingsDialog::onYTickModeChanged);
    onXTickModeChanged(m_xTickMode->currentIndex());
    onYTickModeChanged(m_yTickMode->currentIndex());

    auto *btnRow = new QHBoxLayout();
    const auto m = BlopOverlay::buttonRowMetrics();
    btnRow->setSpacing(m.spacing);
    btnRow->setContentsMargins(0, m.marginTop, 0, 0);
    btnRow->addStretch(1);
    auto *cancel = new QPushButton(tr("Abbrechen"), this);
    cancel->setStyleSheet(BlopOverlay::buttonSecondaryQss());
    cancel->setCursor(Qt::PointingHandCursor);
    auto *applyBtn = new QPushButton(tr("Übernehmen"), this);
    applyBtn->setStyleSheet(BlopOverlay::buttonPrimaryQss(kCtx));
    applyBtn->setDefault(true);
    applyBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(cancel);
    btnRow->addWidget(applyBtn);
    v->addLayout(btnRow);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(applyBtn, &QPushButton::clicked, this,
            &GraphAxisSettingsDialog::apply);
}

void GraphAxisSettingsDialog::onXTickModeChanged(int index) {
    Q_UNUSED(index);
    const int m = m_xTickMode->currentIndex();
    m_xStepRow->setVisible(m == kTickStep);
    m_xCountRow->setVisible(m == kTickCount);
}

void GraphAxisSettingsDialog::onYTickModeChanged(int index) {
    Q_UNUSED(index);
    const int m = m_yTickMode->currentIndex();
    m_yStepRow->setVisible(m == kTickStep);
    m_yCountRow->setVisible(m == kTickCount);
}

void GraphAxisSettingsDialog::apply() {
    if (!m_graph) {
        reject();
        return;
    }
    const double xmin = m_xMin->value();
    const double xmax = m_xMax->value();
    const double ymin = m_yMin->value();
    const double ymax = m_yMax->value();
    if (xmin >= xmax || ymin >= ymax) {
        BlopDialogs::notify(this, tr("Ungültiger Bereich"),
                            tr("Es muss gelten: x min < x max und y min < y max."));
        return;
    }
    GraphObject d = m_graph->toData();
    d.xMin = xmin;
    d.xMax = xmax;
    d.yMin = ymin;
    d.yMax = ymax;
    d.xTickMode = qBound(0, m_xTickMode->currentIndex(), 2);
    d.yTickMode = qBound(0, m_yTickMode->currentIndex(), 2);
    d.xTickStep = m_xTickStep->value();
    d.yTickStep = m_yTickStep->value();
    d.xTickCount = qBound(2, m_xTickCount->value(), 32);
    d.yTickCount = qBound(2, m_yTickCount->value(), 32);
    if (d.xTickMode == kTickStep && d.xTickStep <= 0.0) {
        BlopDialogs::notify(this, tr("Ungültig"),
                            tr("x-Schrittweite muss größer 0 sein."));
        return;
    }
    if (d.yTickMode == kTickStep && d.yTickStep <= 0.0) {
        BlopDialogs::notify(this, tr("Ungültig"),
                            tr("y-Schrittweite muss größer 0 sein."));
        return;
    }
    m_graph->fromData(d);
    m_graph->notifyGraphChanged();
    accept();
}
