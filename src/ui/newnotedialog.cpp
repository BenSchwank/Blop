#include "newnotedialog.h"
#include "blop_modal.h"
#include "blop_theme.h"
#include "blopoverlaystyle.h"
#include "blopripple.h"
#include "blopstyle.h"
#include "editoroverlays.h"
#include "librarytagstore.h"
#include "notepreviewicon.h"
#include "uiscale.h"

#include <QAbstractAnimation>
#include <QAbstractButton>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QEasingCurve>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSettings>
#include <QShowEvent>
#include <QSizePolicy>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

constexpr int kStepCount = 4;
constexpr int kSlideDp = 56;

QRect previewSheetRect(const QRect &r, NotePreviewIcon::Kind kind)
{
    QRect sheet = r.adjusted(1, 1, -1, -1);
    if (kind == NotePreviewIcon::Kind::A4) {
        const int w = int(sheet.height() * 0.72);
        if (w > 0 && w < sheet.width())
            sheet = QRect(sheet.center().x() - w / 2, sheet.top(), w,
                          sheet.height());
        return sheet;
    }
    if (kind == NotePreviewIcon::Kind::Struktur) {
        const qreal s = r.width();
        return QRect(int(r.left() + s * 0.18), int(r.top() + s * 0.16),
                     int(s * 0.56), int(s * 0.74));
    }
    return sheet;
}

void paintThinPattern(QPainter *p, const QRectF &r, int type, const QColor &paper)
{
    const bool dark = paper.lightness() < 130;
    const QColor line =
        dark ? QColor(255, 255, 255, 70) : QColor(78, 86, 128, 95);
    const qreal w = r.width();
    const qreal h = r.height();
    if (w < 8 || h < 8)
        return;
    switch (type) {
    case 1:
    case 4: {
        p->setPen(QPen(line, 1.15, Qt::SolidLine, Qt::FlatCap));
        const int n = 12;
        for (int i = 1; i <= n; ++i) {
            const qreal y = r.top() + h * (qreal(i) / qreal(n + 1));
            p->drawLine(QPointF(r.left() + w * 0.08, y),
                        QPointF(r.right() - w * 0.06, y));
        }
        if (type == 4) {
            p->setPen(QPen(QColor(210, 68, 68, 180), 1.3));
            const qreal x = r.left() + w * 0.18;
            p->drawLine(QPointF(x, r.top() + h * 0.04),
                        QPointF(x, r.bottom() - h * 0.04));
        }
        break;
    }
    case 2: {
        p->setPen(QPen(line, 1.05));
        const qreal step = qMax<qreal>(14.0, w / 11.0);
        for (qreal x = r.left() + step; x < r.right() - 1; x += step)
            p->drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
        for (qreal y = r.top() + step; y < r.bottom() - 1; y += step)
            p->drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        break;
    }
    case 3: {
        p->setPen(Qt::NoPen);
        p->setBrush(line);
        const qreal step = qMax<qreal>(14.0, w / 11.0);
        for (qreal x = r.left() + step; x < r.right() - 1; x += step) {
            for (qreal y = r.top() + step; y < r.bottom() - 1; y += step)
                p->drawEllipse(QPointF(x, y), 1.15, 1.15);
        }
        break;
    }
    default:
        break;
    }
}

void paintDeskPreview(QPainter *p, const QRect &r, const NotePreviewIcon::Spec &spec)
{
    if (!p || r.width() < 8 || r.height() < 8)
        return;
    if (spec.kind == NotePreviewIcon::Kind::Struktur) {
        NotePreviewIcon::paintHero(p, r, spec);
        return;
    }

    const QColor paper =
        spec.paper.isValid() ? spec.paper : QColor(252, 250, 245);
    const QRect sheet = previewSheetRect(r, spec.kind);
    const int rad = qMax(10, sheet.width() / 18);

    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(0, 0, 0, 28));
    p->drawRoundedRect(sheet.translated(1, 3), rad, rad);

    p->setBrush(paper);
    p->setPen(QPen(QColor(0, 0, 0, 32), 1.0));
    p->drawRoundedRect(sheet, rad, rad);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(sheet).adjusted(0.5, 0.5, -0.5, -0.5), rad - 1,
                        rad - 1);
    p->save();
    p->setClipPath(clip);
    const int inset = qMax(10, sheet.width() / 16);
    paintThinPattern(p, QRectF(sheet).adjusted(inset, inset, -inset, -inset),
                     spec.backgroundType, paper);
    p->restore();
}

NotePreviewIcon::Spec specFor(int formatId, int backgroundType,
                              const QColor &paper)
{
    NotePreviewIcon::Spec spec;
    if (formatId == 0) {
        spec.kind = NotePreviewIcon::Kind::Infinite;
        spec.backgroundType = backgroundType;
    } else if (formatId == 2) {
        spec.kind = NotePreviewIcon::Kind::Struktur;
        spec.backgroundType = 0;
    } else {
        spec.kind = NotePreviewIcon::Kind::A4;
        spec.backgroundType = backgroundType;
    }
    spec.paper = paper.isValid() ? paper : QColor(252, 250, 245);
    return spec;
}

class FormatCard : public QPushButton {
public:
    FormatCard(const QString &title, const QString &desc, QWidget *parent)
        : QPushButton(parent)
    {
        setObjectName(QStringLiteral("NewNoteFormatCard"));
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_StyledBackground, true);
        setFocusPolicy(Qt::StrongFocus);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(UiScale::dp(68));
        auto *lay = new QHBoxLayout(this);
        lay->setContentsMargins(UiScale::dp(12), UiScale::dp(10),
                                UiScale::dp(12), UiScale::dp(10));
        lay->setSpacing(UiScale::dp(12));
        m_preview = new QLabel(this);
        m_preview->setObjectName(QStringLiteral("NewNoteFormatCardPreview"));
        m_preview->setFixedSize(UiScale::dp(56), UiScale::dp(56));
        m_preview->setAlignment(Qt::AlignCenter);
        m_preview->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        lay->addWidget(m_preview, 0, Qt::AlignVCenter);
        auto *textCol = new QVBoxLayout();
        textCol->setContentsMargins(0, 0, 0, 0);
        textCol->setSpacing(UiScale::dp(2));
        auto *titleLbl = new QLabel(title, this);
        titleLbl->setObjectName(QStringLiteral("NewNoteFormatCardTitle"));
        titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        textCol->addWidget(titleLbl);
        auto *descLbl = new QLabel(desc, this);
        descLbl->setObjectName(QStringLiteral("NewNoteFormatCardDesc"));
        descLbl->setWordWrap(true);
        descLbl->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        textCol->addWidget(descLbl);
        lay->addLayout(textCol, 1);
    }

    void setPreviewPixmap(const QPixmap &pm)
    {
        if (m_preview)
            m_preview->setPixmap(pm);
    }

private:
    QLabel *m_preview{nullptr};
};

class PreviewSheet : public QWidget {
public:
    explicit PreviewSheet(QWidget *parent = nullptr) : QWidget(parent) {}

    void setSpec(const NotePreviewIcon::Spec &spec)
    {
        m_spec = spec;
        update();
    }
    void setTitle(const QString &title)
    {
        m_title = title;
        update();
    }
    void setBody(const QString &body)
    {
        m_body = body;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const int m = UiScale::dp(8);
        const QRect r = rect().adjusted(m, m, -m, -m);
        paintDeskPreview(&p, r, m_spec);

        const QRect sheet = previewSheetRect(r, m_spec.kind);
        const int inset = qMax(8, sheet.width() / 16);
        const QRectF inner =
            QRectF(sheet).adjusted(inset, inset, -inset, -inset);
        const bool struktur = m_spec.kind == NotePreviewIcon::Kind::Struktur;
        const bool paperDark = !struktur && m_spec.paper.isValid() &&
                               m_spec.paper.lightnessF() < 0.5;
        const QColor ink =
            paperDark ? QColor(0xE8, 0xEA, 0xF0) : QColor(0x2A, 0x30, 0x3C);
        QString t = m_title.trimmed();
        if (t.isEmpty())
            t = QStringLiteral("Neue Notiz");
        QFont tf = font();
        tf.setPixelSize(qMax(12, int(inner.width() * (struktur ? 0.09 : 0.085))));
        tf.setWeight(QFont::DemiBold);
        p.setFont(tf);
        p.setPen(ink);
        const QFontMetrics fm(tf);
        const qreal titleTop =
            struktur ? inner.top() + inner.height() * 0.20
                     : inner.top() + inner.width() * 0.03;
        p.drawText(QRectF(inner.left(), titleTop, inner.width(), fm.height() * 1.4),
                   Qt::AlignLeft | Qt::AlignTop,
                   fm.elidedText(t, Qt::ElideRight, int(inner.width())));
        const QString body = m_body.trimmed();
        if (!body.isEmpty()) {
            QFont bf = font();
            bf.setPixelSize(qMax(10, int(inner.width() * 0.055)));
            p.setFont(bf);
            QColor bodyInk = ink;
            bodyInk.setAlpha(190);
            p.setPen(bodyInk);
            const QFontMetrics bfm(bf);
            p.drawText(QRectF(inner.left(), titleTop + fm.height() * 1.6,
                              inner.width(), bfm.height() * 3.2),
                       Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                       bfm.elidedText(body, Qt::ElideRight,
                                      int(inner.width() * 2.6)));
        } else if (m_spec.kind == NotePreviewIcon::Kind::A4 &&
                   m_spec.backgroundType == 0) {
            QColor faint = ink;
            faint.setAlpha(70);
            const qreal lh = qMax<qreal>(3.0, inner.width() * 0.03);
            const qreal y0 = inner.top() + fm.height() * 2.1;
            p.setPen(Qt::NoPen);
            p.setBrush(faint);
            for (int i = 0; i < 3; ++i) {
                const qreal w =
                    inner.width() * (i == 2 ? 0.58 : (i == 1 ? 0.82 : 0.92));
                p.drawRoundedRect(
                    QRectF(inner.left(), y0 + i * lh * 3.2, w, lh), lh / 2,
                    lh / 2);
            }
        }
    }

private:
    NotePreviewIcon::Spec m_spec;
    QString m_title;
    QString m_body;
};

QIcon pageTemplateIcon(int backgroundType, int w, int h, const QColor &paper)
{
    NotePreviewIcon::Spec spec;
    spec.kind = NotePreviewIcon::Kind::A4;
    spec.backgroundType = backgroundType;
    spec.paper = paper.isValid() ? paper : QColor(252, 250, 245);
    const int px = qMax(w, h);
    const QPixmap src = NotePreviewIcon::pixmap(spec, px);
    if (src.isNull())
        return {};
    if (src.size() == QSize(w, h))
        return QIcon(src);
    return QIcon(src.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

QPixmap paintSwatch(const QColor &color, bool selected, bool dark)
{
    const int s = UiScale::dp(BlopStyle::touchTargetMinDp());
    QPixmap pm(s, s);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    const qreal rad = UiScale::dp(8);
    const qreal inset = UiScale::dp(6);
    const QColor ring = dark ? QColor(255, 255, 255, 90) : QColor(0x64, 0x74, 0x8B);
    if (selected) {
        p.setBrush(QColor(0x25, 0x63, 0xEB));
        p.drawRoundedRect(QRectF(0.5, 0.5, s - 1, s - 1), rad, rad);
        p.setBrush(dark ? QColor(0x1C, 0x20, 0x28) : QColor(0xFF, 0xFF, 0xFF));
        p.drawRoundedRect(QRectF(2.5, 2.5, s - 5, s - 5), qMax<qreal>(1, rad - 1),
                          qMax<qreal>(1, rad - 1));
        p.setPen(QPen(ring, 1.2));
        p.setBrush(color);
        p.drawRoundedRect(QRectF(inset, inset, s - inset * 2, s - inset * 2),
                          qMax<qreal>(1, rad - 2), qMax<qreal>(1, rad - 2));
    } else {
        p.setPen(QPen(ring, 1.4));
        p.setBrush(color);
        p.drawRoundedRect(QRectF(inset * 0.5, inset * 0.5, s - inset, s - inset),
                          rad, rad);
    }
    return pm;
}

QString rgbaOf(const QColor &c)
{
    return QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(c.red())
        .arg(c.green())
        .arg(c.blue())
        .arg(QString::number(c.alphaF(), 'f', 3));
}

} // namespace

NewNoteDialog::SheetTokens NewNoteDialog::tokens() const
{
    SheetTokens t;
    t.dark = BlopTheme::instance().isDark();
    if (t.dark) {
        t.surface = BlopTheme::surfaceElevated();
        t.surfaceAlt = BlopTheme::surfaceMuted();
        t.ink = BlopTheme::textPrimary();
        t.muted = BlopTheme::textSecondary();
        t.border = BlopTheme::borderDefault();
        t.hover = BlopTheme::surfaceMuted();
        t.accentSoft = BlopTheme::accentSubtle();
        t.inputQss = BlopTheme::inputQss();
        t.primaryBtnQss = BlopTheme::primaryButtonQss();
        t.secondaryBtnQss = BlopTheme::secondaryButtonQss();
    } else {
        t.surface = BlopStyle::paperSurface();
        t.surfaceAlt = BlopStyle::paperBg();
        t.ink = BlopStyle::paperInk();
        t.muted = BlopStyle::paperInkMuted();
        t.border = BlopStyle::paperBorder();
        t.hover = BlopStyle::paperHover();
        t.accentSoft = BlopStyle::paperPrimaryLight();
        t.inputQss = BlopStyle::paperInputQss();
        t.primaryBtnQss = BlopStyle::paperPrimaryButtonQss();
        t.secondaryBtnQss = BlopStyle::paperSecondaryButtonQss();
    }
    return t;
}

NewNoteDialog::NewNoteDialog(QWidget *parent) : QDialog(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setProperty("blopOwnsBackground", true);
    setProperty("blopForcePaper", true);
    setProperty("blopSoftCardShadow", true);
    setProperty("blopPreventDismiss", true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet(QStringLiteral("QDialog { background: transparent; border: none; }"));
    {
        QSettings st(QStringLiteral("Blop"), QStringLiteral("BlopApp"));
        if (st.value(QStringLiteral("ui/defaultPageColor"),
                     QStringLiteral("light"))
                .toString() == QLatin1String("dark"))
            m_paperColor = QColor(0x16, 0x18, 0x1E);
        else
            m_paperColor = QColor(252, 250, 245);
        m_backgroundType =
            qBound(0, st.value(QStringLiteral("ui/defaultPaperPattern"), 2).toInt(),
                   4);
        m_selectedFormat =
            qBound(0, st.value(QStringLiteral("ui/defaultNoteFormat"), 1).toInt(),
                   2);
    }
    setProperty("blopPreferredHeightFrac", 0.42);
    setupUi();
}

BlopModal *NewNoteDialog::hostModal() const
{
    return BlopModal::hostOf(const_cast<NewNoteDialog *>(this));
}

int NewNoteDialog::stepWidthDp() const
{
    switch (m_step) {
    case 0:
        return 456;
    case 1:
        return 700;
    case 2:
        return 760;
    default:
        return 800;
    }
}

qreal NewNoteDialog::stepHeightFrac() const
{
    switch (m_step) {
    case 0:
        return 0.42;
    case 1:
        return 0.52;
    case 2:
        return 0.60;
    default:
        return 0.56;
    }
}

void NewNoteDialog::setupUi()
{
    const int touch = UiScale::dp(BlopStyle::touchTargetMinDp());

    m_root = new QWidget(this);
    m_root->setObjectName(QStringLiteral("NewNoteRoot"));
    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);
    rootLay->addWidget(m_root, 1);

    auto *stack = new QVBoxLayout(m_root);
    stack->setContentsMargins(0, 0, 0, 0);
    stack->setSpacing(0);

    m_composer = new QFrame(m_root);
    m_composer->setObjectName(QStringLiteral("NewNoteComposer"));
    m_composer->setAttribute(Qt::WA_StyledBackground, true);
    auto *composerLay = new QVBoxLayout(m_composer);
    composerLay->setContentsMargins(0, 0, 0, 0);
    composerLay->setSpacing(0);

    auto *titleBar = new QWidget(m_composer);
    titleBar->setObjectName(QStringLiteral("NewNoteTitleBar"));
    titleBar->setAttribute(Qt::WA_StyledBackground, true);
    auto *titleCol = new QVBoxLayout(titleBar);
    titleCol->setContentsMargins(UiScale::dp(20), UiScale::dp(12),
                                 UiScale::dp(12), UiScale::dp(10));
    titleCol->setSpacing(UiScale::dp(2));

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(UiScale::dp(8));
    auto *titleText = new QVBoxLayout();
    titleText->setContentsMargins(0, 0, 0, 0);
    titleText->setSpacing(UiScale::dp(2));
    m_composerTitle = new QLabel(QStringLiteral("Neue Notiz"), titleBar);
    m_composerTitle->setObjectName(QStringLiteral("NewNoteComposerTitle"));
    titleText->addWidget(m_composerTitle);
    m_composerHint = new QLabel(QStringLiteral("Zuerst die Art wählen."), titleBar);
    m_composerHint->setObjectName(QStringLiteral("NewNoteComposerHint"));
    m_composerHint->setWordWrap(true);
    titleText->addWidget(m_composerHint);
    titleRow->addLayout(titleText, 1);
    auto *btnClose = new QPushButton(QStringLiteral("\u2715"), titleBar);
    btnClose->setObjectName(QStringLiteral("NewNoteClose"));
    btnClose->setFixedSize(touch, touch);
    btnClose->setCursor(Qt::PointingHandCursor);
    btnClose->setFlat(true);
    btnClose->setAutoDefault(false);
    btnClose->setFocusPolicy(Qt::NoFocus);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::reject);
    titleRow->addWidget(btnClose, 0, Qt::AlignTop);
    titleCol->addLayout(titleRow);
    titleBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    composerLay->addWidget(titleBar);

    m_stepRail = new QWidget(m_composer);
    m_stepRail->setObjectName(QStringLiteral("NewNoteStepRail"));
    m_stepRailLay = new QHBoxLayout(m_stepRail);
    m_stepRailLay->setContentsMargins(UiScale::dp(20), UiScale::dp(8),
                                      UiScale::dp(20), UiScale::dp(4));
    m_stepRailLay->setSpacing(UiScale::dp(6));
    const char *stepNames[] = {"Art", "Papier", "Name", "Fertig"};
    for (int i = 0; i < kStepCount; ++i) {
        auto *chip = new QPushButton(
            QStringLiteral("%1  %2").arg(i + 1).arg(QString::fromUtf8(stepNames[i])),
            m_stepRail);
        chip->setObjectName(QStringLiteral("NewNoteStepChip"));
        chip->setCheckable(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setAutoDefault(false);
        chip->setFocusPolicy(Qt::NoFocus);
        chip->setMinimumHeight(UiScale::dp(32));
        chip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_stepChips[i] = chip;
        m_stepRailLay->addWidget(chip, 1);
        connect(chip, &QPushButton::clicked, this, [this, i]() {
            if (!m_typeChosen && i > 0)
                return;
            if (i <= m_step)
                goToStep(i, true);
        });
    }
    composerLay->addWidget(m_stepRail);

    auto *bodyRow = new QWidget(m_composer);
    bodyRow->setObjectName(QStringLiteral("NewNoteBodyRow"));
    auto *bodyLay = new QHBoxLayout(bodyRow);
    bodyLay->setContentsMargins(UiScale::dp(16), UiScale::dp(8),
                                UiScale::dp(16), UiScale::dp(8));
    bodyLay->setSpacing(UiScale::dp(12));

    m_summary = new QWidget(bodyRow);
    m_summary->setObjectName(QStringLiteral("NewNoteSummary"));
    m_summary->setAttribute(Qt::WA_StyledBackground, true);
    m_summary->setFixedWidth(UiScale::dp(168));
    auto *sumLay = new QVBoxLayout(m_summary);
    sumLay->setContentsMargins(UiScale::dp(12), UiScale::dp(12),
                               UiScale::dp(12), UiScale::dp(12));
    sumLay->setSpacing(UiScale::dp(8));
    auto *sumLbl = new QLabel(QStringLiteral("BISHER"), m_summary);
    sumLbl->setProperty("blopSection", true);
    sumLay->addWidget(sumLbl);
    auto *pvSheet = new PreviewSheet(m_summary);
    pvSheet->setMinimumHeight(UiScale::dp(150));
    pvSheet->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_livePreview = pvSheet;
    sumLay->addWidget(m_livePreview, 1);
    m_summaryType = new QLabel(m_summary);
    m_summaryType->setObjectName(QStringLiteral("NewNoteSummaryType"));
    m_summaryType->setWordWrap(true);
    sumLay->addWidget(m_summaryType);
    m_summaryPaper = new QLabel(m_summary);
    m_summaryPaper->setObjectName(QStringLiteral("NewNoteSummaryPaper"));
    m_summaryPaper->setWordWrap(true);
    sumLay->addWidget(m_summaryPaper);
    m_previewMeta = m_summaryPaper;
    m_summary->hide();
    bodyLay->addWidget(m_summary, 0);

    m_stepHost = new QWidget(bodyRow);
    m_stepHost->setObjectName(QStringLiteral("NewNoteStepHost"));
    m_stepHost->setAttribute(Qt::WA_StyledBackground, true);
    m_stepHost->setAutoFillBackground(true);
    m_stepHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_stepHost->installEventFilter(this);
    bodyLay->addWidget(m_stepHost, 1);
    composerLay->addWidget(bodyRow, 1);

    auto sectionLabel = [](const QString &text, QWidget *parent) {
        auto *lbl = new QLabel(text, parent);
        lbl->setProperty("blopSection", true);
        return lbl;
    };

    // Step 0 — type
    m_stepPages[0] = new QWidget(m_stepHost);
    m_stepPages[0]->setObjectName(QStringLiteral("NewNoteStepType"));
    auto *typeLay = new QVBoxLayout(m_stepPages[0]);
    typeLay->setContentsMargins(UiScale::dp(4), 0, UiScale::dp(4), 0);
    typeLay->setSpacing(UiScale::dp(8));
    typeLay->addWidget(sectionLabel(QStringLiteral("ART"), m_stepPages[0]));
    m_formatChipBar = new QWidget(m_stepPages[0]);
    m_formatChipBar->setObjectName(QStringLiteral("NewNoteFormatChips"));
    m_formatChipLay = new QVBoxLayout(m_formatChipBar);
    m_formatChipLay->setContentsMargins(0, 0, 0, 0);
    m_formatChipLay->setSpacing(UiScale::dp(8));
    m_formatChipGroup = new QButtonGroup(this);
    m_formatChipGroup->setExclusive(true);
    struct FormatOpt {
        int id;
        const char *title;
        const char *desc;
    };
    const FormatOpt fmts[] = {
        {0, "Unendlich", "Endlose Zeichenfläche"},
        {1, "DIN A4", "Klassische Papierseiten"},
        {2, "Struktur", "Blöcke, Listen, Embeds"},
    };
    for (const auto &f : fmts) {
        auto *card = new FormatCard(QString::fromUtf8(f.title),
                                    QString::fromUtf8(f.desc),
                                    m_formatChipBar);
        card->setProperty("blopFormatId", f.id);
        m_formatChipGroup->addButton(card, f.id);
        m_formatChipLay->addWidget(card);
        BlopRipple::attachPressFeedback(card, 0.97);
    }
    connect(m_formatChipGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_selectedFormat = id;
        m_typeChosen = true;
        setFormat(id);
        updateFormatChips();
        refreshFormatCardGlyphs();
        refreshLivePreview();
        goToStep(1, true);
    });
    typeLay->addWidget(m_formatChipBar);
    typeLay->addStretch(1);

    // Step 1 — template + page color
    m_stepPages[1] = new QWidget(m_stepHost);
    m_stepPages[1]->setObjectName(QStringLiteral("NewNoteStepPaper"));
    auto *paperLay = new QVBoxLayout(m_stepPages[1]);
    paperLay->setContentsMargins(UiScale::dp(4), 0, UiScale::dp(4), 0);
    paperLay->setSpacing(UiScale::dp(10));

    m_layoutSection = new QWidget(m_stepPages[1]);
    m_layoutSection->setObjectName(QStringLiteral("NewNoteLayoutSection"));
    auto *layoutSectionLay = new QVBoxLayout(m_layoutSection);
    layoutSectionLay->setContentsMargins(0, 0, 0, 0);
    layoutSectionLay->setSpacing(UiScale::dp(8));
    layoutSectionLay->addWidget(
        sectionLabel(QStringLiteral("VORLAGE"), m_layoutSection));

    m_groupLayout = new QButtonGroup(this);
    m_groupLayout->setExclusive(true);
    auto *tplRow = new QHBoxLayout();
    tplRow->setSpacing(UiScale::dp(6));
    struct LayoutOpt {
        int type;
        const char *name;
    };
    const LayoutOpt opts[] = {
        {0, "Leer"}, {1, "Liniert"}, {2, "Kariert"},
        {3, "Punktiert"}, {4, "Legal"},
    };
    constexpr int kIconW = 42;
    constexpr int kIconH = 54;
    for (const auto &opt : opts) {
        auto *tb = new QToolButton(m_layoutSection);
        tb->setText(QString::fromUtf8(opt.name));
        tb->setCheckable(true);
        tb->setAutoRaise(true);
        tb->setCursor(Qt::PointingHandCursor);
        tb->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        tb->setIconSize(QSize(UiScale::dp(kIconW), UiScale::dp(kIconH)));
        tb->setMinimumHeight(UiScale::dp(92));
        tb->setMinimumWidth(touch);
        tb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        tb->setProperty("blopBgType", opt.type);
        m_groupLayout->addButton(tb, opt.type);
        if (opt.type == m_backgroundType)
            tb->setChecked(true);
        tplRow->addWidget(tb, 1);
        BlopRipple::attachPressFeedback(tb, 0.96);
    }
    connect(m_groupLayout, &QButtonGroup::idClicked, this, [this](int id) {
        m_backgroundType = id;
        refreshTemplateIcons();
        refreshFormatCardGlyphs();
        refreshLivePreview();
    });
    layoutSectionLay->addLayout(tplRow);

    m_paperSection = new QWidget(m_layoutSection);
    auto *paperCol = new QVBoxLayout(m_paperSection);
    paperCol->setContentsMargins(0, UiScale::dp(4), 0, 0);
    paperCol->setSpacing(UiScale::dp(6));
    paperCol->addWidget(
        sectionLabel(QStringLiteral("SEITENFARBE"), m_paperSection));
    auto *paperGrid = new QGridLayout();
    paperGrid->setContentsMargins(0, 0, 0, 0);
    paperGrid->setHorizontalSpacing(UiScale::dp(6));
    paperGrid->setVerticalSpacing(UiScale::dp(6));
    m_paperSwatch = new QPushButton(m_paperSection);
    m_paperSwatch->setObjectName(QStringLiteral("NewNotePaperPreset"));
    m_paperSwatch->setProperty("blopPaperCustom", true);
    m_paperSwatch->setFixedSize(touch, touch);
    m_paperSwatch->setCursor(Qt::PointingHandCursor);
    m_paperSwatch->setIconSize(QSize(touch, touch));
    paperGrid->addWidget(m_paperSwatch, 0, 0);

    const QColor presets[] = {
        QColor(252, 250, 245), QColor(255, 255, 255), QColor(245, 248, 255),
        QColor(255, 248, 240), QColor(240, 252, 245), QColor(0x16, 0x18, 0x1E),
    };
    int presetIndex = 1;
    for (const QColor &c : presets) {
        auto *sw = new QPushButton(m_paperSection);
        sw->setObjectName(QStringLiteral("NewNotePaperPreset"));
        sw->setProperty("blopPaperColor", c);
        sw->setFixedSize(touch, touch);
        sw->setIconSize(QSize(touch, touch));
        sw->setCursor(Qt::PointingHandCursor);
        connect(sw, &QPushButton::clicked, this, [this, c]() {
            m_paperColor = c;
            refreshPaperSwatch();
            refreshTemplateIcons();
            refreshFormatCardGlyphs();
            refreshLivePreview();
        });
        paperGrid->addWidget(sw, presetIndex / 4, presetIndex % 4);
        ++presetIndex;
    }
    paperGrid->setColumnStretch(4, 1);
    paperCol->addLayout(paperGrid);
    layoutSectionLay->addWidget(m_paperSection);
    paperLay->addWidget(m_layoutSection);

    m_strukturHint = new QLabel(
        QStringLiteral(
            "Struktur nutzt Text-Blöcke und Embeds — keine Papier-Vorlage."),
        m_stepPages[1]);
    m_strukturHint->setObjectName(QStringLiteral("NewNoteStrukturHint"));
    m_strukturHint->setWordWrap(true);
    m_strukturHint->hide();
    paperLay->addWidget(m_strukturHint);
    paperLay->addStretch(1);

    connect(m_paperSwatch, &QPushButton::clicked, this, [this]() {
        QWidget *host = window() ? window() : this;
        QColor c = m_paperColor;
        if (showColorPickerOverlay(host, &c, QStringLiteral("Seitenfarbe wählen"))) {
            m_paperColor = c;
            refreshPaperSwatch();
            refreshTemplateIcons();
            refreshFormatCardGlyphs();
            refreshLivePreview();
        }
    });

    // Step 2 — name and text
    m_stepPages[2] = new QWidget(m_stepHost);
    m_stepPages[2]->setObjectName(QStringLiteral("NewNoteStepIdentity"));
    auto *idLay = new QVBoxLayout(m_stepPages[2]);
    idLay->setContentsMargins(UiScale::dp(4), 0, UiScale::dp(4), 0);
    idLay->setSpacing(UiScale::dp(8));
    idLay->addWidget(sectionLabel(QStringLiteral("NAME"), m_stepPages[2]));
    m_nameInput = new QLineEdit(m_stepPages[2]);
    m_nameInput->setObjectName(QStringLiteral("NewNoteNameInput"));
    m_nameInput->setPlaceholderText(QStringLiteral("Wie soll die Notiz heißen?"));
    m_nameInput->setFixedHeight(UiScale::dp(44));
    idLay->addWidget(m_nameInput);
    idLay->addWidget(sectionLabel(QStringLiteral("TEXT"), m_stepPages[2]));
    m_textInput = new QTextEdit(m_stepPages[2]);
    m_textInput->setObjectName(QStringLiteral("NewNoteTextInput"));
    m_textInput->setPlaceholderText(
        QStringLiteral("Optionaler Starttext für die neue Notiz"));
    m_textInput->setMinimumHeight(UiScale::dp(120));
    m_textInput->setAcceptRichText(false);
    idLay->addWidget(m_textInput, 1);
    connect(m_nameInput, &QLineEdit::returnPressed, this, [this]() {
        if (m_step == 2)
            goToStep(3, true);
    });
    connect(m_nameInput, &QLineEdit::textChanged, this,
            [this](const QString &) { refreshLivePreview(); });
    connect(m_textInput, &QTextEdit::textChanged, this,
            [this]() { refreshLivePreview(); });

    // Step 3 — tags
    m_stepPages[3] = new QWidget(m_stepHost);
    m_stepPages[3]->setObjectName(QStringLiteral("NewNoteStepFinish"));
    auto *finLay = new QVBoxLayout(m_stepPages[3]);
    finLay->setContentsMargins(UiScale::dp(4), 0, UiScale::dp(4), 0);
    finLay->setSpacing(UiScale::dp(8));
    finLay->addWidget(sectionLabel(QStringLiteral("TAGS"), m_stepPages[3]));
    m_tagChipHost = new QWidget(m_stepPages[3]);
    m_tagChipHost->setObjectName(QStringLiteral("NewNoteTagChips"));
    m_tagChipLay = new QHBoxLayout(m_tagChipHost);
    m_tagChipLay->setContentsMargins(0, 0, 0, 0);
    m_tagChipLay->setSpacing(UiScale::dp(6));
    m_tagGroup = new QButtonGroup(this);
    m_tagGroup->setExclusive(false);
    finLay->addWidget(m_tagChipHost);

    auto *tagRow = new QHBoxLayout();
    tagRow->setSpacing(UiScale::dp(8));
    m_tagInput = new QLineEdit(m_stepPages[3]);
    m_tagInput->setPlaceholderText(QStringLiteral("Neuen Tag erstellen..."));
    m_tagInput->setFixedHeight(touch);
    auto *btnAddTag = new QPushButton(QStringLiteral("+"), m_stepPages[3]);
    btnAddTag->setObjectName(QStringLiteral("NewNoteAddTag"));
    btnAddTag->setAutoDefault(false);
    btnAddTag->setFixedSize(touch, touch);
    btnAddTag->setCursor(Qt::PointingHandCursor);
    tagRow->addWidget(m_tagInput, 1);
    tagRow->addWidget(btnAddTag);
    finLay->addLayout(tagRow);
    finLay->addStretch(1);

    auto addTagFromInput = [this]() {
        const QString n = LibraryTagStore::normalize(m_tagInput->text());
        if (n.isEmpty())
            return;
        LibraryTagStore::addTagToCatalog(m_tagInput->text());
        m_tagInput->clear();
        rebuildTagList();
        if (!m_tagGroup)
            return;
        for (QAbstractButton *b : m_tagGroup->buttons()) {
            if (!b)
                continue;
            QString name = b->text();
            if (name.isEmpty()) {
                if (auto *lbl = b->findChild<QLabel *>(
                        QStringLiteral("NewNoteTagChipText")))
                    name = lbl->text();
            }
            if (name == n)
                b->setChecked(true);
        }
    };
    connect(btnAddTag, &QPushButton::clicked, this, addTagFromInput);
    connect(m_tagInput, &QLineEdit::returnPressed, this, addTagFromInput);

    for (int i = 0; i < kStepCount; ++i) {
        if (!m_stepPages[i])
            continue;
        m_stepPages[i]->setAttribute(Qt::WA_StyledBackground, true);
        m_stepPages[i]->setAutoFillBackground(true);
        m_stepPages[i]->hide();
    }

    auto *footer = new QWidget(m_composer);
    footer->setObjectName(QStringLiteral("NewNoteFooter"));
    footer->setAttribute(Qt::WA_StyledBackground, true);
    auto *actionLay = new QHBoxLayout(footer);
    actionLay->setContentsMargins(UiScale::dp(20), UiScale::dp(10),
                                  UiScale::dp(20), UiScale::dp(14));
    actionLay->setSpacing(UiScale::dp(10));
    m_btnBack = new QPushButton(QStringLiteral("Zurück"), footer);
    m_btnBack->setCursor(Qt::PointingHandCursor);
    m_btnBack->setAutoDefault(false);
    m_btnBack->setMinimumHeight(touch);
    m_btnBack->setMinimumWidth(UiScale::dp(100));
    connect(m_btnBack, &QPushButton::clicked, this, [this]() {
        if (m_step > 0)
            goToStep(m_step - 1, true);
    });
    m_btnCancel = new QPushButton(QStringLiteral("Abbrechen"), footer);
    m_btnCancel->setCursor(Qt::PointingHandCursor);
    m_btnCancel->setAutoDefault(false);
    m_btnCancel->setMinimumHeight(touch);
    m_btnCancel->setMinimumWidth(UiScale::dp(110));
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    actionLay->addWidget(m_btnBack);
    actionLay->addStretch();
    m_btnNext = new QPushButton(QStringLiteral("Weiter"), footer);
    m_btnNext->setCursor(Qt::PointingHandCursor);
    m_btnNext->setAutoDefault(true);
    m_btnNext->setDefault(true);
    m_btnNext->setMinimumHeight(touch);
    m_btnNext->setMinimumWidth(UiScale::dp(120));
    m_btnNext->setProperty("blopMagnetic", true);
    connect(m_btnNext, &QPushButton::clicked, this, [this]() {
        if (m_step == 0) {
            if (!m_typeChosen)
                return;
            goToStep(1, true);
            return;
        }
        if (m_step < kStepCount - 1)
            goToStep(m_step + 1, true);
    });
    m_btnCreate = new QPushButton(QStringLiteral("Erstellen"), footer);
    m_btnCreate->setCursor(Qt::PointingHandCursor);
    m_btnCreate->setAutoDefault(true);
    m_btnCreate->setMinimumHeight(touch);
    m_btnCreate->setMinimumWidth(UiScale::dp(120));
    m_btnCreate->setProperty("blopMagnetic", true);
    connect(m_btnCreate, &QPushButton::clicked, this, &QDialog::accept);
    BlopRipple::attachPressFeedback(m_btnBack, 0.96);
    BlopRipple::attachPressFeedback(m_btnCancel, 0.96);
    BlopRipple::attachPressFeedback(m_btnNext, 0.96);
    BlopRipple::attachPressFeedback(m_btnCreate, 0.96);
    actionLay->addWidget(m_btnCancel);
    actionLay->addWidget(m_btnNext);
    actionLay->addWidget(m_btnCreate);
    footer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    composerLay->addWidget(footer, 0);

    stack->addWidget(m_composer, 1);

    setFormat(m_selectedFormat);
    updateFormatChips();
    applyChrome();
    rebuildTagList();
    refreshTemplateIcons();
    refreshLivePreview();
    goToStep(0, false);

    connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
            [this]() { applyChrome(); });
}

void NewNoteDialog::goToStep(int step, bool animate)
{
    step = qBound(0, step, kStepCount - 1);
    if (step > 0 && !m_typeChosen)
        return;
    const int from = m_step;
    QWidget *fromPage = (from >= 0 && from < kStepCount) ? m_stepPages[from]
                                                         : nullptr;
    m_step = step;
    updateStepChrome();
    refreshSummary();
    applyHostModalSize(animate);
    QWidget *toPage = m_stepPages[m_step];
    const bool doAnim = animate && !BlopMotion::reduceMotion() && from != m_step;
    if (doAnim)
        slideStepPage(fromPage, toPage, m_step > from);
    else {
        if (fromPage && fromPage != toPage)
            fromPage->hide();
        layoutStepPages();
    }
    if (m_step == 2 && m_nameInput)
        m_nameInput->setFocus();
}

void NewNoteDialog::updateStepChrome()
{
    static const char *hints[] = {
        "Zuerst die Art wählen.",
        "Vorlage und Seitenfarbe für diese Art.",
        "Name und Text der neuen Notiz.",
        "Tags und letzte Anpassungen.",
    };
    if (m_composerHint)
        m_composerHint->setText(QString::fromUtf8(hints[qBound(0, m_step, 3)]));
    if (m_summary)
        m_summary->setVisible(m_step > 0);
    if (m_btnBack)
        m_btnBack->setVisible(m_step > 0);
    if (m_btnNext) {
        m_btnNext->setVisible(m_step < kStepCount - 1);
        m_btnNext->setEnabled(m_step > 0 || m_typeChosen);
        m_btnNext->setDefault(m_step < kStepCount - 1);
    }
    if (m_btnCreate) {
        m_btnCreate->setVisible(m_step == kStepCount - 1);
        m_btnCreate->setDefault(m_step == kStepCount - 1);
    }
    for (int i = 0; i < kStepCount; ++i) {
        if (!m_stepChips[i])
            continue;
        m_stepChips[i]->setChecked(i == m_step);
        m_stepChips[i]->setEnabled(i == 0 || (m_typeChosen && i <= m_step));
    }
}

void NewNoteDialog::layoutStepPages()
{
    if (!m_stepHost)
        return;
    const QRect r = m_stepHost->rect();
    for (int i = 0; i < kStepCount; ++i) {
        QWidget *page = m_stepPages[i];
        if (!page)
            continue;
        if (i == m_step) {
            page->setGeometry(r);
            page->show();
            page->raise();
        } else {
            page->hide();
        }
    }
}

void NewNoteDialog::applySlideFrame()
{
    if (!m_stepHost || !m_slideTo)
        return;
    const QRect r = m_stepHost->rect();
    if (r.width() < 2 || r.height() < 2)
        return;
    const int travel = qMax(UiScale::dp(kSlideDp), r.width());
    const int shift = int(qRound(m_slideT * qreal(travel)));
    if (m_slideFrom && m_slideFrom != m_slideTo) {
        const int fromX = m_slideForward ? (r.left() - shift)
                                         : (r.left() + shift);
        m_slideFrom->setGeometry(fromX, r.top(), r.width(), r.height());
        m_slideFrom->show();
    }
    const int toStart = m_slideForward ? (r.left() + travel)
                                       : (r.left() - travel);
    const int toX = m_slideForward ? (toStart - shift) : (toStart + shift);
    m_slideTo->setGeometry(toX, r.top(), r.width(), r.height());
    m_slideTo->show();
    m_slideTo->raise();
}

void NewNoteDialog::finishSlide()
{
    if (m_slideFrom && m_slideFrom != m_slideTo)
        m_slideFrom->hide();
    m_slideFrom = nullptr;
    m_slideTo = nullptr;
    m_slideT = 1.0;
    layoutStepPages();
}

void NewNoteDialog::slideStepPage(QWidget *from, QWidget *to, bool forward)
{
    if (!m_stepHost || !to)
        return;
    if (m_slideAnim) {
        m_slideAnim->stop();
        m_slideAnim->deleteLater();
        m_slideAnim = nullptr;
    }
    m_slideFrom = from;
    m_slideTo = to;
    m_slideForward = forward;
    m_slideT = 0.0;
    applySlideFrame();
    auto *anim = new QVariantAnimation(this);
    m_slideAnim = anim;
    anim->setDuration(BlopMotion::duration(BlopMotion::kEmphasis));
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(BlopMotion::kEaseStandard);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                m_slideT = value.toReal();
                applySlideFrame();
            });
    connect(anim, &QVariantAnimation::finished, this, [this, anim]() {
        if (m_slideAnim == anim)
            m_slideAnim = nullptr;
        finishSlide();
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void NewNoteDialog::refreshSummary()
{
    static const char *fmtNames[] = {"Unendlich", "DIN A4", "Struktur"};
    static const char *tplNames[] = {"Leer", "Liniert", "Kariert", "Punktiert",
                                     "Legal"};
    const int fmt = createFormat();
    if (m_summaryType)
        m_summaryType->setText(QString::fromUtf8(fmtNames[qBound(0, fmt, 2)]));
    if (m_summaryPaper) {
        if (fmt == 2)
            m_summaryPaper->setText(QStringLiteral("Ohne Papiervorlage"));
        else
            m_summaryPaper->setText(
                QString::fromUtf8(tplNames[qBound(0, m_backgroundType, 4)]));
    }
}

bool NewNoteDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_stepHost && event->type() == QEvent::Resize) {
        if (m_slideAnim)
            applySlideFrame();
        else
            layoutStepPages();
    }
    return QDialog::eventFilter(watched, event);
}

void NewNoteDialog::ensureHostModalSize(int attemptsLeft)
{
    if (hostModal()) {
        applyHostModalSize(/*animate=*/false);
        layoutStepPages();
        return;
    }
    if (attemptsLeft <= 0)
        return;
    QTimer::singleShot(16, this, [this, attemptsLeft]() {
        ensureHostModalSize(attemptsLeft - 1);
    });
}

void NewNoteDialog::applyHostModalSize(bool animate)
{
    setProperty("blopPreventDismiss", true);
    BlopModal *modal = hostModal();
    if (!modal) {
        ensureHostModalSize(12);
        return;
    }
    const int w = UiScale::dp(stepWidthDp());
    const qreal h = stepHeightFrac();
    if (animate && !BlopMotion::reduceMotion()) {
        modal->preparePreferredSize(w, h);
        modal->animateCardToPreferred(BlopMotion::duration(BlopMotion::kEmphasis));
    } else {
        modal->setPreferredCardWidth(w);
        modal->setPreferredCardHeightFrac(h);
        // Float layout ignores size updates while the enter animation runs.
        const int retryMs = BlopMotion::reduceMotion()
                                ? 0
                                : BlopMotion::duration(BlopMotion::kStandard) + 40;
        QTimer::singleShot(retryMs, this, [this, w, h]() {
            BlopModal *modal = hostModal();
            if (!modal || m_step < 0)
                return;
            if (UiScale::dp(stepWidthDp()) != w || !qFuzzyCompare(stepHeightFrac() + 1.0, h + 1.0))
                return;
            modal->setPreferredCardWidth(w);
            modal->setPreferredCardHeightFrac(h);
            if (!m_slideAnim)
                layoutStepPages();
        });
    }
}

void NewNoteDialog::applyChrome()
{
    const SheetTokens tok = tokens();
    const QString acc = BlopTheme::accentPrimary().name(QColor::HexRgb);
    const QString surface = tok.surface.name(QColor::HexRgb);
    const QString surfaceAlt = tok.surfaceAlt.name(QColor::HexRgb);
    const QString ink = tok.ink.name(QColor::HexRgb);
    const QString muted = tok.muted.name(QColor::HexRgb);
    const QString border = rgbaOf(tok.border);
    const QString hover = tok.hover.name(QColor::HexRgb);
    const QString soft = rgbaOf(tok.accentSoft);
    const int radLg = UiScale::dp(BlopStyle::radiusLgDp() + 4);
    const int radMd = UiScale::dp(BlopStyle::radiusMdDp());
    const int touch = UiScale::dp(BlopStyle::touchTargetMinDp());

    if (m_root) {
        m_root->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteRoot {"
            "  background: %1; border: 1px solid %2; border-radius: %3px;"
            "}")
                                  .arg(surface, border, QString::number(radLg)));
    }
    if (m_composer) {
        m_composer->setStyleSheet(QStringLiteral(
            "QFrame#NewNoteComposer { background: %1; border: none; }")
                                      .arg(surface));
    }
    if (auto *titleBar =
            findChild<QWidget *>(QStringLiteral("NewNoteTitleBar"))) {
        titleBar->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteTitleBar {"
            "  background: transparent; border: none;"
            "  border-bottom: 1px solid %1;"
            "}")
                                    .arg(border));
    }
    if (m_composerTitle) {
        m_composerTitle->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 18px; font-weight: 700; background: transparent;")
                                           .arg(ink));
    }
    if (m_composerHint) {
        m_composerHint->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 12px; background: transparent;")
                                          .arg(muted));
    }
    if (auto *closeBtn = findChild<QPushButton *>(QStringLiteral("NewNoteClose"))) {
        closeBtn->setStyleSheet(QStringLiteral(
            "QPushButton#NewNoteClose {"
            "  background: transparent; border: none; border-radius: 8px;"
            "  color: %1; font-size: 16px;"
            "}"
            "QPushButton#NewNoteClose:hover { background: %2; }")
                                    .arg(muted, hover));
    }
    for (int i = 0; i < kStepCount; ++i) {
        if (!m_stepChips[i])
            continue;
        m_stepChips[i]->setStyleSheet(QStringLiteral(
            "QPushButton#NewNoteStepChip {"
            "  background: %1; color: %2; border: 1px solid %3;"
            "  border-radius: %4px; font-size: 11px; font-weight: 600;"
            "  padding: 4px 8px;"
            "}"
            "QPushButton#NewNoteStepChip:checked {"
            "  background: %5; color: %6; border: 1.5px solid %6;"
            "}"
            "QPushButton#NewNoteStepChip:disabled { color: %2; }"
            "QPushButton#NewNoteStepChip:hover:!checked { background: %7; }")
                                          .arg(surfaceAlt, muted, border,
                                               QString::number(radMd), soft, acc,
                                               hover));
    }
    if (m_stepHost) {
        m_stepHost->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteStepHost { background: %1; border: none; }")
                                      .arg(surface));
    }
    for (int i = 0; i < kStepCount; ++i) {
        if (!m_stepPages[i])
            continue;
        m_stepPages[i]->setStyleSheet(QStringLiteral(
            "QWidget#%1 { background: %2; border: none; }")
                                          .arg(m_stepPages[i]->objectName(), surface));
    }
    if (m_formatChipBar) {
        const QString cardQss = QStringLiteral(
            "QPushButton#NewNoteFormatCard {"
            "  background: %1; border: 1px solid %2; border-radius: %3px;"
            "  text-align: left;"
            "}"
            "QPushButton#NewNoteFormatCard:checked {"
            "  background: %4; border: 1.5px solid %5;"
            "}"
            "QPushButton#NewNoteFormatCard:hover:!checked { background: %6; }"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardTitle {"
            "  color: %7; font-size: 14px; font-weight: 650;"
            "  background: transparent; border: none;"
            "}"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardDesc {"
            "  color: %8; font-size: 12px; background: transparent;"
            "  border: none;"
            "}"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardPreview {"
            "  background: transparent; border: none;"
            "}")
                                    .arg(surfaceAlt, border,
                                         QString::number(radMd), soft, acc,
                                         hover, ink, muted);
        for (QAbstractButton *b : m_formatChipGroup
                                      ? m_formatChipGroup->buttons()
                                      : QList<QAbstractButton *>()) {
            if (b)
                b->setStyleSheet(cardQss);
        }
        refreshFormatCardGlyphs();
    }
    if (m_summary) {
        m_summary->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteSummary {"
            "  background: %1; border: 1px solid %2;"
            "  border-radius: %3px;"
            "}")
                                     .arg(surfaceAlt, border,
                                          QString::number(radMd + 2)));
    }
    if (m_summaryType) {
        m_summaryType->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 13px; font-weight: 650; background: transparent;")
                                         .arg(ink));
    }
    if (m_summaryPaper) {
        m_summaryPaper->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 12px; background: transparent;")
                                          .arg(muted));
    }

    for (QLabel *lbl : findChildren<QLabel *>()) {
        if (lbl->property("blopSection").toBool()) {
            lbl->setStyleSheet(QStringLiteral(
                "font-size: 11px; color: %1; font-weight: 600;"
                "letter-spacing: 0.6px; background: transparent;")
                                   .arg(muted));
        }
    }

    if (m_nameInput)
        m_nameInput->setStyleSheet(tok.inputQss);
    if (m_textInput)
        m_textInput->setStyleSheet(tok.inputQss);
    if (m_tagInput)
        m_tagInput->setStyleSheet(tok.inputQss);

    if (m_groupLayout) {
        for (QAbstractButton *b : m_groupLayout->buttons()) {
            auto *tb = qobject_cast<QToolButton *>(b);
            if (!tb)
                continue;
            tb->setStyleSheet(QStringLiteral(
                "QToolButton {"
                "  background: %1; color: %2; border: 1px solid %3;"
                "  border-radius: %4px; padding: 8px 4px 6px 4px;"
                "  font-size: 11px; font-weight: 600;"
                "}"
                "QToolButton:checked {"
                "  background: %5; color: %6; border: 1.5px solid %6;"
                "}"
                "QToolButton:hover:!checked { background: %7; }")
                                  .arg(surfaceAlt, ink, border,
                                       QString::number(radMd), soft, acc,
                                       hover));
        }
    }

    if (m_strukturHint) {
        m_strukturHint->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 13px; background: transparent; padding: 8px 2px;")
                                          .arg(muted));
    }

    refreshPaperSwatch();

    if (auto *btnAdd =
            findChild<QPushButton *>(QStringLiteral("NewNoteAddTag"))) {
        btnAdd->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "  background: transparent; color: %1;"
            "  border: 1px solid %2; border-radius: 8px;"
            "  font-weight: 600; font-size: 18px;"
            "}"
            "QPushButton:hover { background: %3; }")
                                  .arg(ink, border, hover));
    }
    if (m_tagGroup) {
        for (QAbstractButton *b : m_tagGroup->buttons()) {
            if (!b)
                continue;
            b->setStyleSheet(QStringLiteral(
                "QPushButton#NewNoteTagChip {"
                "  background: %1; border: 1px solid %2;"
                "  border-radius: %3px; padding: 0 12px;"
                "  min-height: %4px; max-height: %4px;"
                "  color: transparent; font-size: 1px;"
                "}"
                "QPushButton#NewNoteTagChip QLabel#NewNoteTagChipText {"
                "  color: %5; font-size: 12px; font-weight: 500;"
                "  background: transparent; padding: 0; margin: 0;"
                "}"
                "QPushButton#NewNoteTagChip:checked {"
                "  background: %6; border: 1.5px solid %7;"
                "}"
                "QPushButton#NewNoteTagChip:checked QLabel#NewNoteTagChipText {"
                "  color: %7;"
                "}"
                "QPushButton#NewNoteTagChip:hover:!checked { background: %8; }")
                                 .arg(tok.dark ? QStringLiteral("transparent")
                                               : surfaceAlt,
                                      border,
                                      QString::number(touch / 2),
                                      QString::number(touch),
                                      tok.dark ? ink : QStringLiteral("#334155"),
                                      soft, acc, hover));
        }
    }

    if (auto *footer =
            findChild<QWidget *>(QStringLiteral("NewNoteFooter"))) {
        footer->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteFooter {"
            "  background: %1; border-top: 1px solid %2;"
            "  border-bottom-left-radius: %3px; border-bottom-right-radius: %3px;"
            "}")
                                  .arg(surfaceAlt, border, QString::number(radLg)));
    }
    if (m_btnCancel)
        m_btnCancel->setStyleSheet(tok.secondaryBtnQss);
    if (m_btnBack)
        m_btnBack->setStyleSheet(tok.secondaryBtnQss);
    if (m_btnNext)
        m_btnNext->setStyleSheet(tok.primaryBtnQss);
    if (m_btnCreate)
        m_btnCreate->setStyleSheet(tok.primaryBtnQss);

    refreshTemplateIcons();
    refreshLivePreview();
}

void NewNoteDialog::refreshLivePreview()
{
    if (!m_livePreview)
        return;
    const int fmt = createFormat();
    const NotePreviewIcon::Spec spec =
        specFor(fmt, m_backgroundType, m_paperColor);
    auto *sheet = static_cast<PreviewSheet *>(m_livePreview);
    sheet->setSpec(spec);
    sheet->setTitle(m_nameInput ? m_nameInput->text() : QString());
    sheet->setBody(m_textInput ? m_textInput->toPlainText() : QString());
    refreshSummary();
}

void NewNoteDialog::refreshFormatCardGlyphs()
{
    if (!m_formatChipGroup)
        return;
    const int px = UiScale::dp(56);
    for (QAbstractButton *b : m_formatChipGroup->buttons()) {
        auto *card = static_cast<FormatCard *>(b);
        if (!card)
            continue;
        const int id = b->property("blopFormatId").toInt();
        const NotePreviewIcon::Spec spec =
            specFor(id, m_backgroundType, m_paperColor);
        const QPixmap src = NotePreviewIcon::pixmap(spec, px);
        card->setPreviewPixmap(
            src.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void NewNoteDialog::updateFormatChips()
{
    if (!m_formatChipGroup)
        return;
    if (!m_typeChosen) {
        m_formatChipGroup->setExclusive(false);
        for (QAbstractButton *b : m_formatChipGroup->buttons()) {
            if (b)
                b->setChecked(false);
        }
        m_formatChipGroup->setExclusive(true);
        return;
    }
    if (QAbstractButton *b = m_formatChipGroup->button(m_selectedFormat))
        b->setChecked(true);
}

void NewNoteDialog::setFormat(int formatId)
{
    const bool showPaper = formatId != 2;
    setLayoutSectionVisible(showPaper);
    if (m_strukturHint)
        m_strukturHint->setVisible(!showPaper);
}

void NewNoteDialog::setLayoutSectionVisible(bool visible)
{
    if (!m_layoutSection)
        return;
    m_layoutSection->setVisible(visible);
    m_layoutSection->setMaximumHeight(visible ? QWIDGETSIZE_MAX : 0);
}

void NewNoteDialog::refreshPaperSwatch()
{
    const bool dark = BlopTheme::instance().isDark();
    const int touch = UiScale::dp(BlopStyle::touchTargetMinDp());
    bool presetMatch = false;
    const auto presets =
        findChildren<QPushButton *>(QStringLiteral("NewNotePaperPreset"));
    for (QPushButton *sw : presets) {
        if (!sw || sw->property("blopPaperCustom").toBool())
            continue;
        const QColor c = sw->property("blopPaperColor").value<QColor>();
        if (c.isValid() && c == m_paperColor)
            presetMatch = true;
    }
    auto paintBtn = [&](QPushButton *sw, const QColor &c, bool selected) {
        if (!sw || !c.isValid())
            return;
        sw->setIcon(QIcon(paintSwatch(c, selected, dark)));
        sw->setIconSize(QSize(touch, touch));
        sw->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; border: none; padding: 0; }"));
    };
    for (QPushButton *sw : presets) {
        if (!sw || sw->property("blopPaperCustom").toBool())
            continue;
        const QColor c = sw->property("blopPaperColor").value<QColor>();
        paintBtn(sw, c, c.isValid() && c == m_paperColor);
    }
    if (m_paperSwatch)
        paintBtn(m_paperSwatch, m_paperColor, !presetMatch);
}

void NewNoteDialog::refreshTemplateIcons()
{
    if (!m_groupLayout)
        return;
    constexpr int kIconW = 42;
    constexpr int kIconH = 54;
    for (QAbstractButton *b : m_groupLayout->buttons()) {
        auto *tb = qobject_cast<QToolButton *>(b);
        if (!tb)
            continue;
        const int type = tb->property("blopBgType").toInt();
        tb->setIcon(pageTemplateIcon(type, UiScale::dp(kIconW),
                                     UiScale::dp(kIconH), m_paperColor));
    }
}

void NewNoteDialog::rebuildTagList()
{
    if (!m_tagChipLay || !m_tagGroup)
        return;
    const QStringList selected = selectedTags();
    while (QLayoutItem *it = m_tagChipLay->takeAt(0)) {
        if (QWidget *w = it->widget()) {
            if (auto *b = qobject_cast<QAbstractButton *>(w))
                m_tagGroup->removeButton(b);
            delete w;
        }
        delete it;
    }
    QStringList catalog = LibraryTagStore::catalog();
    if (catalog.isEmpty()) {
        LibraryTagStore::addTagToCatalog(QStringLiteral("Projekt"));
        LibraryTagStore::addTagToCatalog(QStringLiteral("Entwurf"));
        catalog = LibraryTagStore::catalog();
    }
    QFont chipFont;
    chipFont.setPixelSize(12);
    chipFont.setWeight(QFont::Medium);
    const QFontMetrics fm(chipFont);
    const int chipH = UiScale::dp(BlopStyle::touchTargetMinDp());
    for (const QString &tag : catalog) {
        auto *chip = new QPushButton(tag, m_tagChipHost);
        chip->setObjectName(QStringLiteral("NewNoteTagChip"));
        chip->setCheckable(true);
        chip->setChecked(selected.contains(tag));
        chip->setCursor(Qt::PointingHandCursor);
        chip->setFocusPolicy(Qt::NoFocus);
        chip->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        chip->setFixedHeight(chipH);
        chip->setMinimumWidth(fm.horizontalAdvance(tag) + UiScale::dp(40));
        auto *chipLay = new QHBoxLayout(chip);
        chipLay->setContentsMargins(UiScale::dp(12), 0, UiScale::dp(12), 0);
        chipLay->setSpacing(UiScale::dp(6));
        const QColor dot = LibraryTagStore::tagColor(tag);
        auto *dotMark = new QWidget(chip);
        const int dotS = UiScale::dp(8);
        dotMark->setFixedSize(dotS, dotS);
        dotMark->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        dotMark->setStyleSheet(
            QStringLiteral("background: %1; border-radius: %2px; border: none;")
                .arg(dot.name(QColor::HexRgb))
                .arg(dotS / 2));
        auto *chipText = new QLabel(tag, chip);
        chipText->setObjectName(QStringLiteral("NewNoteTagChipText"));
        chipText->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        chipText->setAlignment(Qt::AlignVCenter);
        chipText->setFont(chipFont);
        chipLay->addWidget(dotMark, 0, Qt::AlignVCenter);
        chipLay->addWidget(chipText, 0, Qt::AlignVCenter);
        m_tagGroup->addButton(chip);
        m_tagChipLay->addWidget(chip);
        BlopRipple::attachPressFeedback(chip, 0.96);
    }
    m_tagChipLay->addStretch(1);
    applyChrome();
}

QString NewNoteDialog::getNoteName() const
{
    QString t = m_nameInput ? m_nameInput->text().trimmed() : QString();
    return t.isEmpty() ? QStringLiteral("Neue Notiz") : t;
}

QString NewNoteDialog::initialText() const
{
    return m_textInput ? m_textInput->toPlainText().trimmed() : QString();
}

bool NewNoteDialog::isInfiniteFormat() const
{
    return createFormat() == 0;
}

int NewNoteDialog::createFormat() const
{
    if (m_selectedFormat >= 0)
        return m_selectedFormat;
    return 1;
}

bool NewNoteDialog::isStrukturFormat() const
{
    return createFormat() == 2;
}

QStringList NewNoteDialog::selectedTags() const
{
    QStringList out;
    if (!m_tagGroup)
        return out;
    for (QAbstractButton *b : m_tagGroup->buttons()) {
        if (!b || !b->isChecked())
            continue;
        QString name = b->text();
        if (name.isEmpty()) {
            if (auto *lbl = b->findChild<QLabel *>(
                    QStringLiteral("NewNoteTagChipText")))
                name = lbl->text();
        }
        if (!name.isEmpty())
            out.append(name);
    }
    return out;
}

void NewNoteDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (m_slideAnim)
        applySlideFrame();
    else
        layoutStepPages();
}

void NewNoteDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    setWindowOpacity(1.0);
    QTimer::singleShot(0, this, [this]() {
        ensureHostModalSize(20);
        layoutStepPages();
        refreshLivePreview();
        if (m_formatChipGroup) {
            if (QAbstractButton *b = m_formatChipGroup->button(m_selectedFormat))
                b->setFocus();
        }
    });
    if (!isWindow() || !parentWidget() || m_dialogIntroDone)
        return;
    m_dialogIntroDone = true;
}

void NewNoteDialog::mousePressEvent(QMouseEvent *event)
{
    if (!isWindow()) {
        QDialog::mousePressEvent(event);
        return;
    }
    if (event->button() == Qt::LeftButton) {
        m_dragPos = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void NewNoteDialog::mouseMoveEvent(QMouseEvent *event)
{
    if (!isWindow()) {
        QDialog::mouseMoveEvent(event);
        return;
    }
    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - m_dragPos);
        event->accept();
        return;
    }
    QDialog::mouseMoveEvent(event);
}
