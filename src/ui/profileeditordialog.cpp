#include "profileeditordialog.h"
#include "blop_theme.h"
#include "blopoverlaystyle.h"
#include "blop_scroll.h"
#include "blopripple.h"
#include "blopstyle.h"
#include "moderntoolbar.h"
#include "uiscale.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QCheckBox>
#include <QGroupBox>
#include <QMouseEvent>
#include <QButtonGroup>
#include <cmath>
#include <QScrollArea>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QShowEvent>
#include <QScreen>
#include <QGuiApplication>

ProfileEditorDialog::ProfileEditorDialog(UiProfile profile, QWidget *parent)
    : QDialog(parent), m_profile(profile), m_previewToolbar(nullptr)
{
    setWindowTitle("Profil bearbeiten");
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, false);

    if (parent) {
        const bool phone = UiScale::isAndroidPhoneUi(parent);
        if (phone) {
            // Phone: fill most of the screen, leaving a small margin.
            const int w = UiScale::androidContentWidthPx(parent);
            const int h = UiScale::androidScreenHeightPx(parent)
                              - UiScale::androidTopInsetPx(parent)
                              - UiScale::androidBottomInsetPx(parent)
                              - UiScale::dp(24);
            resize(qMin(w, UiScale::dp(420)), qMin(h, UiScale::dp(640)));
        } else {
            resize(650, 600);
        }
        QPoint parentCenter = parent->mapToGlobal(parent->rect().center());
        move(parentCenter.x() - width() / 2, parentCenter.y() - height() / 2);
    }

    // Oberflaeche + Controls komplett aus den BlopOverlay-Tokens.
    setObjectName(QStringLiteral("ProfileEditorDialog"));
    const QString acc = BlopOverlay::css(BlopOverlay::accent());
    setStyleSheet(
        BlopOverlay::cardQss(QStringLiteral("#ProfileEditorDialog")) +
        QStringLiteral(
            "QLabel { color: %1; font-size: 13px; border: none;"
            "  background: transparent; }"
            "QSlider::groove:horizontal { height: 6px; background: %2;"
            "  border-radius: 3px; }"
            "QSlider::handle:horizontal { background: %3; width: 16px;"
            "  height: 16px; margin: -5px 0; border-radius: 8px; }"
            "QPushButton { background: transparent; color: %1;"
            "  border: 1px solid %4; padding: 8px 16px; border-radius: 10px;"
            "  font-size: 13px; font-weight: 600; }"
            "QPushButton:hover { background: %5; }"
            "QCheckBox { color: %1; font-size: 13px; background: transparent; }"
            "QGroupBox { border: 1px solid %4; border-radius: 10px;"
            "  margin-top: 10px; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 10px;"
            "  padding: 0 3px; color: %6; font-size: 10px; font-weight: 700; }")
            .arg(BlopOverlay::css(BlopOverlay::textPrimary()),
                 BlopOverlay::css(BlopOverlay::trackColor()), acc,
                 BlopOverlay::css(BlopOverlay::borderColor()),
                 BlopOverlay::css(BlopOverlay::hoverFill()),
                 BlopOverlay::css(BlopOverlay::textMuted())));

    setupUi();

    if (m_previewToolbar) {
        m_previewToolbar->setScale(m_profile.toolbarScale);
    }

    updateSimpleFromComplex();
}

void ProfileEditorDialog::setupUi() {
    // Layout Struktur ändern: Alles in eine ScrollArea packen
    QVBoxLayout *dialogLayout = new QVBoxLayout(this);
    dialogLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(
        QStringLiteral(
            "QScrollArea { background: transparent; border: none; }") +
        (BlopTheme::instance().isDark() ? BlopStyle::darkScrollbarQss()
                                       : BlopStyle::paperScrollbarQss()));
    // QAbstractScrollArea::sizeHint() ist ohne das winzig (Default-
    // Viewport) — der BlopModal-Messpfad wuerde die Karte zu klein
    // anlegen und Scrollbars zeigen. AdjustToContents meldet die
    // volle Inhaltshoehe; scrollen bleibt als Fallback moeglich.
    scroll->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    BlopScroll::enableFingerScroll(scroll);

    QWidget *contentWidget = new QWidget(scroll);
    contentWidget->setStyleSheet("background: transparent;");

    // Das ursprüngliche Layout kommt jetzt in das contentWidget
    QVBoxLayout *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(20, 18, 20, 16);
    mainLayout->setSpacing(14);

    // --- LINKE SEITE ---
    QWidget *leftWidget = new QWidget(contentWidget);
    leftWidget->setStyleSheet("background: transparent; border: none;");
    QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(10);

    // Header
    QHBoxLayout *header = new QHBoxLayout;
    QLabel *title = new QLabel("Profil bearbeiten: " + m_profile.name, this);
    title->setStyleSheet(BlopOverlay::titleQss());

    m_btnToggleMode = new QPushButton("Experten-Modus", this);
    m_btnToggleMode->setCursor(Qt::PointingHandCursor);
    m_btnToggleMode->setStyleSheet(QStringLiteral(
        "QPushButton { font-size: 12px; padding: 4px 10px; background: %1;"
        "  color: %2; border: none; border-radius: 12px; }"
        "QPushButton:hover { color: %3; background: %4; }")
        .arg(BlopOverlay::css(BlopOverlay::inputBg()),
             BlopOverlay::css(BlopOverlay::textSecondary()),
             BlopOverlay::css(BlopOverlay::textPrimary()),
             BlopOverlay::css(BlopOverlay::hoverFill())));
    connect(m_btnToggleMode, &QPushButton::clicked, this, &ProfileEditorDialog::toggleMode);

    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_btnToggleMode);
    leftLayout->addLayout(header);

    // ---------------------------------------------------------
    // CONTAINER 1: Einfacher Modus (5 Buttons)
    // ---------------------------------------------------------
    m_simpleContainer = new QWidget(contentWidget);
    QVBoxLayout *simpleLay = new QVBoxLayout(m_simpleContainer);
    simpleLay->setContentsMargins(0, 20, 0, 0);
    simpleLay->setSpacing(20);

    QLabel *lblInfo = new QLabel("Wähle eine Größe für die Benutzeroberfläche:", m_simpleContainer);
    lblInfo->setStyleSheet(
        QStringLiteral("color: %1; font-size: 13px;")
            .arg(BlopOverlay::css(BlopOverlay::textSecondary())));
    simpleLay->addWidget(lblInfo);

    simpleLay->addStretch();

    // Button Group
    m_btnGroupSimple = new QButtonGroup(this);
    m_btnGroupSimple->setExclusive(true);
    connect(m_btnGroupSimple, &QButtonGroup::idClicked, this, &ProfileEditorDialog::onSimpleStepClicked);

    QHBoxLayout *hSteps = new QHBoxLayout;
    hSteps->setSpacing(10);

    // Labels für die 5 Schritte
    QStringList labels = {"Sehr Klein", "Klein", "Normal", "Groß", "Sehr Groß"};

    for(int i=0; i<5; ++i) {
        QPushButton *b = new QPushButton(labels[i]);
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(50);

        b->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: %2; border: 1px solid %3;"
            "  border-radius: 10px; font-weight: 600; }"
            "QPushButton:checked { background: %4; color: %5;"
            "  border: 1px solid %4; }"
            "QPushButton:hover:!checked { background: %6;"
            "  border: 1px solid %3; }")
            .arg(BlopOverlay::css(BlopOverlay::inputBg()),
                 BlopOverlay::css(BlopOverlay::textSecondary()),
                 BlopOverlay::css(BlopOverlay::borderColor()),
                 BlopOverlay::css(BlopOverlay::accent()),
                 BlopOverlay::css(BlopOverlay::accentText()),
                 BlopOverlay::css(BlopOverlay::hoverFill())));

        m_btnGroupSimple->addButton(b, i);
        hSteps->addWidget(b);
    }
    simpleLay->addLayout(hSteps);

    QLabel *lblHint = new QLabel("Dies passt Icons, Buttons und Abstände automatisch an.", m_simpleContainer);
    lblHint->setStyleSheet(
        QStringLiteral("color: %1; font-size: 12px; margin-top: 10px;")
            .arg(BlopOverlay::css(BlopOverlay::textMuted())));
    lblHint->setAlignment(Qt::AlignCenter);
    simpleLay->addWidget(lblHint);

    simpleLay->addStretch();

    // ---------------------------------------------------------
    // CONTAINER 2: Komplexer Modus
    // ---------------------------------------------------------
    m_complexContainer = new QWidget(contentWidget);
    QVBoxLayout *complexLay = new QVBoxLayout(m_complexContainer);
    complexLay->setContentsMargins(0, 10, 0, 0);
    complexLay->setSpacing(15);

    auto addSlider = [this, complexLay](QString text, int min, int max, int val, QSlider*& outSl, QLabel*& outLbl) {
        complexLay->addWidget(new QLabel(text));
        QHBoxLayout *h = new QHBoxLayout;
        outSl = new QSlider(Qt::Horizontal);
        outSl->setRange(min, max);
        outSl->setValue(val);
        outLbl = new QLabel(QString::number(val));
        outLbl->setFixedWidth(50);
        outLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        h->addWidget(outSl);
        h->addWidget(outLbl);
        complexLay->addLayout(h);
        connect(outSl, &QSlider::valueChanged, this, &ProfileEditorDialog::onValuesChanged);
    };

    addSlider("Element Größe (px)", 40, 500, m_profile.iconSize, m_slIconSize, m_lblIconVal);
    addSlider("Button / Touch Target (px)", 24, 80, m_profile.buttonSize, m_slButtonSize, m_lblBtnVal);
    addSlider("Toolbar Skalierung (%)", 50, 200, (int)(m_profile.toolbarScale * 100), m_slToolbarScale, m_lblToolbarVal);
    m_lblToolbarVal->setText(QString::number(m_slToolbarScale->value()) + "%");
    addSlider("Raster Abstand (px)", 0, 100, m_profile.gridSpacing, m_slGridSpace, m_lblGridVal);

    m_chkSnap = new QCheckBox("Am Raster ausrichten", this);
    m_chkSnap->setChecked(m_profile.snapToGrid);
    connect(m_chkSnap, &QCheckBox::toggled, this, &ProfileEditorDialog::onValuesChanged);
    complexLay->addWidget(m_chkSnap);

    complexLay->addStretch();

    leftLayout->addWidget(m_simpleContainer);
    leftLayout->addWidget(m_complexContainer);
    leftLayout->addStretch(1);

    // --- VORSCHAU (unter dem Inhalt gestapelt, damit die Karte kompakt
    //     bleibt und nichts horizontal scrollt/clippt) ---
    m_previewBox = new QGroupBox("Vorschau (Radial)", contentWidget);
    m_previewBox->setMinimumHeight(UiScale::dp(170));
    m_previewBox->setMaximumHeight(UiScale::dp(190));
    m_previewBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_previewBox->setStyleSheet(QStringLiteral(
        "QGroupBox { background: %1; border: 1px solid %2; }")
        .arg(BlopOverlay::css(BlopOverlay::inputBg()),
             BlopOverlay::css(BlopOverlay::borderColor())));

    m_previewToolbar = new ModernToolbar(m_previewBox);
    m_previewToolbar->setPreviewMode(true);
    m_previewToolbar->setStyle(ModernToolbar::Radial);
    m_previewToolbar->setRadialType(ModernToolbar::FullCircle);
    m_previewToolbar->setDraggable(false);
    m_previewToolbar->show();

    mainLayout->addWidget(leftWidget, 1);
    // On phone, hide the radial preview box — it takes too much horizontal
    // space and the live toolbar preview is not essential on a small screen.
    if (UiScale::isAndroidPhoneUi(this)) {
        m_previewBox->hide();
    } else {
        mainLayout->addWidget(m_previewBox, 0);
    }

    // Standard-Buttonzeile ganz unten (secondary links, primary rechts).
    QHBoxLayout *btns = new QHBoxLayout;
    QPushButton *btnCancel = new QPushButton("Abbrechen", this);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    QPushButton *btnSave = new QPushButton("Speichern", this);
    btnSave->setStyleSheet(BlopOverlay::buttonPrimaryQss());
    BlopRipple::attachPressFeedback(btnSave, 0.92);
    BlopRipple::attachPressFeedback(btnCancel, 0.92);
    connect(btnSave, &QPushButton::clicked, this, &QDialog::accept);
    btnCancel->setStyleSheet(BlopOverlay::buttonSecondaryQss());
    btnCancel->setCursor(Qt::PointingHandCursor);
    btnSave->setCursor(Qt::PointingHandCursor);
    btns->addStretch(1);
    btns->addWidget(btnCancel);
    btns->addWidget(btnSave);
    mainLayout->addLayout(btns);

    // Sichtbaren Modus VOR dem Messen setzen — sonst zaehlt der versteckte
    // Container noch in den sizeHint und die Karte wird zu gross.
    m_simpleContainer->setVisible(m_isSimpleMode);
    m_complexContainer->setVisible(!m_isSimpleMode);

    // ScrollArea fertigstellen
    scroll->setWidget(contentWidget);
    dialogLayout->addWidget(scroll);

    // Groesse an den Inhalt anpassen — keine Scrollbars im Standardfall.
    contentWidget->adjustSize();
    const QSize hint = contentWidget->sizeHint();
    // Dem ScrollArea die gemessene Inhaltshoehe als Minimum geben: der
    // BlopModal-Messpfad nimmt den sizeHint des Dialogs, und ohne Minimum
    // bleibt der Viewport knapp zu klein (Buttons unten abgeschnitten).
    scroll->setMinimumHeight(hint.height());
    if (!UiScale::isAndroidPhoneUi(this)) {
        const int maxW = parentWidget() ? parentWidget()->width() - 40
                                        : hint.width();
        const int maxH = parentWidget() ? parentWidget()->height() - 60
                                        : hint.height();
        resize(qMin(hint.width() + UiScale::dp(2), maxW),
               qMin(hint.height() + UiScale::dp(2), maxH));
    }
}

void ProfileEditorDialog::toggleMode() {
    m_isSimpleMode = !m_isSimpleMode;
    m_simpleContainer->setVisible(m_isSimpleMode);
    m_complexContainer->setVisible(!m_isSimpleMode);

    if (m_isSimpleMode) {
        m_btnToggleMode->setText("Experten-Modus");
        updateSimpleFromComplex();
    } else {
        m_btnToggleMode->setText("Einfacher Modus");
    }
}

void ProfileEditorDialog::onSimpleStepClicked(int id) {
    if (id < 0 || id >= m_stepFactors.size()) return;

    double factor = m_stepFactors[id];

    const int baseIcon = 100;
    const int baseButton = 40;
    const int baseGrid = 20;
    const double baseToolbar = 1.0;

    m_profile.iconSize = (int)(baseIcon * factor);
    m_profile.buttonSize = (int)(baseButton * factor);
    m_profile.gridSpacing = (int)(baseGrid * factor);
    m_profile.toolbarScale = baseToolbar * factor;

    bool oldBlock = m_slIconSize->blockSignals(true);
    m_slIconSize->setValue(m_profile.iconSize);
    m_slButtonSize->setValue(m_profile.buttonSize);
    m_slGridSpace->setValue(m_profile.gridSpacing);
    m_slToolbarScale->setValue((int)(m_profile.toolbarScale * 100));
    m_slIconSize->blockSignals(oldBlock);

    m_lblIconVal->setText(QString::number(m_profile.iconSize));
    m_lblBtnVal->setText(QString::number(m_profile.buttonSize));
    m_lblGridVal->setText(QString::number(m_profile.gridSpacing));
    m_lblToolbarVal->setText(QString::number((int)(m_profile.toolbarScale * 100)) + "%");

    if (m_previewToolbar) {
        m_previewToolbar->setScale(m_profile.toolbarScale);
        int cx = m_previewBox->width() / 2;
        int cy = m_previewBox->height() / 2;
        m_previewToolbar->move(cx - m_previewToolbar->width()/2, cy - m_previewToolbar->height()/2);
    }

    emit previewRequested(m_profile);
}

void ProfileEditorDialog::updateSimpleFromComplex() {
    double currentScale = m_profile.toolbarScale;

    int bestIdx = 2;
    double minDiff = 100.0;

    for(int i=0; i<m_stepFactors.size(); ++i) {
        double diff = std::abs(currentScale - m_stepFactors[i]);
        if (diff < minDiff) {
            minDiff = diff;
            bestIdx = i;
        }
    }

    m_btnGroupSimple->blockSignals(true);
    if(auto btn = m_btnGroupSimple->button(bestIdx)) {
        btn->setChecked(true);
    }
    m_btnGroupSimple->blockSignals(false);
}

void ProfileEditorDialog::onValuesChanged() {
    m_profile.iconSize = m_slIconSize->value();
    m_profile.buttonSize = m_slButtonSize->value();
    m_profile.gridSpacing = m_slGridSpace->value();
    m_profile.toolbarScale = m_slToolbarScale->value() / 100.0;
    m_profile.snapToGrid = m_chkSnap->isChecked();

    m_lblIconVal->setText(QString::number(m_profile.iconSize));
    m_lblBtnVal->setText(QString::number(m_profile.buttonSize));
    m_lblGridVal->setText(QString::number(m_profile.gridSpacing));
    m_lblToolbarVal->setText(QString::number(m_slToolbarScale->value()) + "%");

    if (m_previewToolbar) {
        m_previewToolbar->setScale(m_profile.toolbarScale);
        int cx = m_previewBox->width() / 2;
        int cy = m_previewBox->height() / 2;
        m_previewToolbar->move(cx - m_previewToolbar->width()/2, cy - m_previewToolbar->height()/2);
    }

    emit previewRequested(m_profile);
}

// Window Dragging bleibt erhalten (wenn man nicht auf scrollbaren Inhalt klickt)
void ProfileEditorDialog::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragPos = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void ProfileEditorDialog::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - m_dragPos);
        event->accept();
    }
}

void ProfileEditorDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    setWindowOpacity(1.0);
    if (!isWindow())
        return;
    if (!parentWidget())
        return;
    if (m_dialogIntroDone)
        return;
    m_dialogIntroDone = true;
    // v3.16.1: unified slide-in (280ms OutCubic + 220ms opacity).
    const QPoint dest = pos();
#ifndef Q_OS_ANDROID
    setWindowOpacity(0.0);
    auto *opAnim = new QPropertyAnimation(this, "windowOpacity", this);
    opAnim->setDuration(BlopMotion::kStandard);
    opAnim->setStartValue(0.0);
    opAnim->setEndValue(1.0);
    opAnim->setEasingCurve(BlopMotion::kEaseStandard);
    opAnim->start(QAbstractAnimation::DeleteWhenStopped);
#endif
    move(dest.x(), dest.y() + 24);
    auto *posAnim = new QPropertyAnimation(this, "pos", this);
    posAnim->setDuration(BlopMotion::kEmphasis);
    posAnim->setStartValue(QPoint(dest.x(), dest.y() + 24));
    posAnim->setEndValue(dest);
    posAnim->setEasingCurve(BlopMotion::kEaseStandard);
    posAnim->start(QAbstractAnimation::DeleteWhenStopped);
}
