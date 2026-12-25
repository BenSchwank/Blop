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

#include <QAbstractButton>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSettings>
#include <QShowEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

constexpr int kSheetWidthDp = 980;
constexpr qreal kSheetHeightFrac = 0.94;
constexpr int kStackBelowDp = 740;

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

/// Visual format tile: miniature of the actual sheet, then title + hint.
class FormatCard : public QPushButton {
public:
    FormatCard(const QString &title, const QString &desc, QWidget *parent)
        : QPushButton(parent)
    {
        setObjectName(QStringLiteral("NewNoteFormatCard"));
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_StyledBackground, true);
        setFocusPolicy(Qt::NoFocus);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(UiScale::dp(132));
        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(UiScale::dp(10), UiScale::dp(10),
                                UiScale::dp(10), UiScale::dp(10));
        lay->setSpacing(UiScale::dp(4));
        m_preview = new QLabel(this);
        m_preview->setObjectName(QStringLiteral("NewNoteFormatCardPreview"));
        m_preview->setFixedHeight(UiScale::dp(68));
        m_preview->setAlignment(Qt::AlignCenter);
        m_preview->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        lay->addWidget(m_preview);
        auto *titleLbl = new QLabel(title, this);
        titleLbl->setObjectName(QStringLiteral("NewNoteFormatCardTitle"));
        titleLbl->setAlignment(Qt::AlignHCenter);
        titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        lay->addWidget(titleLbl);
        auto *descLbl = new QLabel(desc, this);
        descLbl->setObjectName(QStringLiteral("NewNoteFormatCardDesc"));
        descLbl->setAlignment(Qt::AlignHCenter);
        descLbl->setWordWrap(true);
        descLbl->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        lay->addWidget(descLbl);
    }

    void setPreviewPixmap(const QPixmap &pm)
    {
        if (m_preview)
            m_preview->setPixmap(pm);
    }

private:
    QLabel *m_preview{nullptr};
};

/// Large sheet on the desk: real paper preview plus the typed title.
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

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const int m = UiScale::dp(10);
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
        if (m_spec.kind == NotePreviewIcon::Kind::A4 &&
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
    setupUi();
}

BlopModal *NewNoteDialog::hostModal() const
{
    return BlopModal::hostOf(const_cast<NewNoteDialog *>(this));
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

    // ── Title bar ──────────────────────────────────────────────────────────
    auto *titleBar = new QWidget(m_composer);
    titleBar->setObjectName(QStringLiteral("NewNoteTitleBar"));
    titleBar->setAttribute(Qt::WA_StyledBackground, true);
    auto *titleCol = new QVBoxLayout(titleBar);
    titleCol->setContentsMargins(UiScale::dp(24), UiScale::dp(12),
                                 UiScale::dp(16), UiScale::dp(10));
    titleCol->setSpacing(UiScale::dp(2));

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(UiScale::dp(8));
    auto *titleText = new QVBoxLayout();
    titleText->setContentsMargins(0, 0, 0, 0);
    titleText->setSpacing(UiScale::dp(2));
    m_composerTitle = new QLabel(QStringLiteral("Neue Notiz erstellen"), titleBar);
    m_composerTitle->setObjectName(QStringLiteral("NewNoteComposerTitle"));
    titleText->addWidget(m_composerTitle);
    m_composerHint = new QLabel(
        QStringLiteral("Name, Format und Papier — die Vorschau zeigt das Blatt."),
        titleBar);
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

    // ── Identity: untitled-page name field ─────────────────────────────────
    auto *identity = new QWidget(m_composer);
    identity->setObjectName(QStringLiteral("NewNoteIdentity"));
    auto *idLay = new QVBoxLayout(identity);
    idLay->setContentsMargins(UiScale::dp(24), UiScale::dp(14),
                              UiScale::dp(24), UiScale::dp(8));
    idLay->setSpacing(UiScale::dp(6));
    auto *titleLbl = new QLabel(QStringLiteral("NAME"), identity);
    titleLbl->setObjectName(QStringLiteral("NewNoteNameLabel"));
    titleLbl->setProperty("blopSection", true);
    idLay->addWidget(titleLbl);
    m_nameInput = new QLineEdit(identity);
    m_nameInput->setObjectName(QStringLiteral("NewNoteNameInput"));
    m_nameInput->setPlaceholderText(QStringLiteral("Wie soll die Notiz heißen?"));
    m_nameInput->setFixedHeight(UiScale::dp(44));
    idLay->addWidget(m_nameInput);
    connect(m_nameInput, &QLineEdit::returnPressed, this, &QDialog::accept);
    connect(m_nameInput, &QLineEdit::textChanged, this,
            [this](const QString &) { refreshLivePreview(); });
    composerLay->addWidget(identity);

    // ── Format gallery: three visual type tiles ────────────────────────────
    auto *formatWrap = new QWidget(m_composer);
    formatWrap->setObjectName(QStringLiteral("NewNoteFormatWrap"));
    auto *formatWrapLay = new QVBoxLayout(formatWrap);
    formatWrapLay->setContentsMargins(UiScale::dp(24), UiScale::dp(4),
                                      UiScale::dp(24), UiScale::dp(10));
    formatWrapLay->setSpacing(UiScale::dp(8));
    auto *formatLbl = new QLabel(QStringLiteral("FORMAT"), formatWrap);
    formatLbl->setProperty("blopSection", true);
    formatWrapLay->addWidget(formatLbl);

    m_formatChipBar = new QWidget(formatWrap);
    m_formatChipBar->setObjectName(QStringLiteral("NewNoteFormatChips"));
    m_formatChipLay = new QHBoxLayout(m_formatChipBar);
    m_formatChipLay->setContentsMargins(0, 0, 0, 0);
    m_formatChipLay->setSpacing(UiScale::dp(10));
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
        m_formatChipLay->addWidget(card, 1);
        BlopRipple::attachPressFeedback(card, 0.97);
    }
    connect(m_formatChipGroup, &QButtonGroup::idClicked, this,
            [this](int id) {
                if (id == m_selectedFormat)
                    return;
                m_selectedFormat = id;
                setFormat(id);
                updateFormatChips();
                refreshFormatCardGlyphs();
                refreshLivePreview();
            });
    formatWrapLay->addWidget(m_formatChipBar);
    composerLay->addWidget(formatWrap);

    // ── Stage: paper desk + inspector ──────────────────────────────────────
    m_stage = new QWidget(m_composer);
    m_stage->setObjectName(QStringLiteral("NewNoteStage"));
    m_stageLay = new QBoxLayout(QBoxLayout::LeftToRight, m_stage);
    m_stageLay->setContentsMargins(UiScale::dp(16), 0, UiScale::dp(16),
                                   UiScale::dp(8));
    m_stageLay->setSpacing(UiScale::dp(12));

    m_desk = new QWidget(m_stage);
    m_desk->setObjectName(QStringLiteral("NewNoteDesk"));
    m_desk->setAttribute(Qt::WA_StyledBackground, true);
    auto *deskLay = new QVBoxLayout(m_desk);
    deskLay->setContentsMargins(UiScale::dp(16), UiScale::dp(12),
                                UiScale::dp(16), UiScale::dp(12));
    deskLay->setSpacing(UiScale::dp(8));
    auto *deskLbl = new QLabel(QStringLiteral("VORSCHAU"), m_desk);
    deskLbl->setProperty("blopSection", true);
    deskLay->addWidget(deskLbl);
    auto *pvSheet = new PreviewSheet(m_desk);
    pvSheet->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    pvSheet->setMinimumHeight(UiScale::dp(220));
    m_livePreview = pvSheet;
    deskLay->addWidget(m_livePreview, 1);
    m_previewMeta = new QLabel(m_desk);
    m_previewMeta->setObjectName(QStringLiteral("NewNotePreviewMeta"));
    m_previewMeta->setAlignment(Qt::AlignCenter);
    m_previewMeta->setWordWrap(true);
    deskLay->addWidget(m_previewMeta);

    m_inspector = new QWidget(m_stage);
    m_inspector->setObjectName(QStringLiteral("NewNoteInspector"));
    m_inspector->setAttribute(Qt::WA_StyledBackground, true);
    m_inspector->setMinimumWidth(UiScale::dp(280));
    auto *inspOuter = new QVBoxLayout(m_inspector);
    inspOuter->setContentsMargins(0, 0, 0, 0);
    inspOuter->setSpacing(0);

    auto *scroll = new QScrollArea(m_inspector);
    scroll->setObjectName(QStringLiteral("NewNoteScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *body = new QWidget(scroll);
    body->setObjectName(QStringLiteral("NewNoteBody"));
    body->setAttribute(Qt::WA_StyledBackground, true);
    auto *bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(UiScale::dp(14), UiScale::dp(12),
                                UiScale::dp(14), UiScale::dp(12));
    bodyLay->setSpacing(UiScale::dp(10));

    auto sectionLabel = [](const QString &text, QWidget *parent) {
        auto *lbl = new QLabel(text, parent);
        lbl->setProperty("blopSection", true);
        return lbl;
    };

    m_layoutSection = new QWidget(body);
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
    bodyLay->addWidget(m_layoutSection);

    m_strukturHint = new QLabel(
        QStringLiteral(
            "Struktur nutzt Text-Blöcke und Embeds — keine Papier-Vorlage."),
        body);
    m_strukturHint->setObjectName(QStringLiteral("NewNoteStrukturHint"));
    m_strukturHint->setWordWrap(true);
    m_strukturHint->hide();
    bodyLay->addWidget(m_strukturHint);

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

    auto *tagBlock = new QWidget(body);
    auto *tagBlockLay = new QVBoxLayout(tagBlock);
    tagBlockLay->setContentsMargins(0, 0, 0, 0);
    tagBlockLay->setSpacing(UiScale::dp(8));
    tagBlockLay->addWidget(sectionLabel(QStringLiteral("TAGS"), tagBlock));
    m_tagChipHost = new QWidget(tagBlock);
    m_tagChipHost->setObjectName(QStringLiteral("NewNoteTagChips"));
    m_tagChipLay = new QHBoxLayout(m_tagChipHost);
    m_tagChipLay->setContentsMargins(0, 0, 0, 0);
    m_tagChipLay->setSpacing(UiScale::dp(6));
    m_tagGroup = new QButtonGroup(this);
    m_tagGroup->setExclusive(false);
    tagBlockLay->addWidget(m_tagChipHost);
    bodyLay->addWidget(tagBlock);

    auto *tagRow = new QHBoxLayout();
    tagRow->setSpacing(UiScale::dp(8));
    m_tagInput = new QLineEdit(body);
    m_tagInput->setPlaceholderText(QStringLiteral("Neuen Tag erstellen..."));
    m_tagInput->setFixedHeight(touch);
    auto *btnAddTag = new QPushButton(QStringLiteral("+"), body);
    btnAddTag->setObjectName(QStringLiteral("NewNoteAddTag"));
    btnAddTag->setAutoDefault(false);
    btnAddTag->setFixedSize(touch, touch);
    btnAddTag->setCursor(Qt::PointingHandCursor);
    tagRow->addWidget(m_tagInput, 1);
    tagRow->addWidget(btnAddTag);
    bodyLay->addLayout(tagRow);
    bodyLay->addStretch(1);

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

    scroll->setWidget(body);
    inspOuter->addWidget(scroll, 1);

    m_stageLay->addWidget(m_desk, 3);
    m_stageLay->addWidget(m_inspector, 2);
    composerLay->addWidget(m_stage, 1);

    // ── Footer ─────────────────────────────────────────────────────────────
    auto *footer = new QWidget(m_composer);
    footer->setObjectName(QStringLiteral("NewNoteFooter"));
    footer->setAttribute(Qt::WA_StyledBackground, true);
    auto *actionLay = new QHBoxLayout(footer);
    actionLay->setContentsMargins(UiScale::dp(24), UiScale::dp(10),
                                  UiScale::dp(24), UiScale::dp(14));
    actionLay->setSpacing(UiScale::dp(10));
    actionLay->addStretch();
    m_btnCancel = new QPushButton(QStringLiteral("Abbrechen"), footer);
    m_btnCancel->setCursor(Qt::PointingHandCursor);
    m_btnCancel->setAutoDefault(false);
    m_btnCancel->setMinimumHeight(touch);
    m_btnCancel->setMinimumWidth(UiScale::dp(110));
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    m_btnCreate = new QPushButton(QStringLiteral("Erstellen"), footer);
    m_btnCreate->setCursor(Qt::PointingHandCursor);
    m_btnCreate->setAutoDefault(true);
    m_btnCreate->setDefault(true);
    m_btnCreate->setMinimumHeight(touch);
    m_btnCreate->setMinimumWidth(UiScale::dp(120));
    m_btnCreate->setProperty("blopMagnetic", true);
    connect(m_btnCreate, &QPushButton::clicked, this, &QDialog::accept);
    BlopRipple::attachPressFeedback(m_btnCancel, 0.96);
    BlopRipple::attachPressFeedback(m_btnCreate, 0.96);
    actionLay->addWidget(m_btnCancel);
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

    connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this,
            [this]() { applyChrome(); });
}

void NewNoteDialog::applyHostModalSize(bool animate)
{
    setProperty("blopPreventDismiss", true);
    BlopModal *modal = hostModal();
    if (!modal)
        return;
    const int w = UiScale::dp(kSheetWidthDp);
    const qreal h = kSheetHeightFrac;
    if (animate) {
        modal->preparePreferredSize(w, h);
        modal->animateCardToPreferred(140);
    } else {
        modal->setPreferredCardWidth(w);
        modal->setPreferredCardHeightFrac(h);
    }
}

void NewNoteDialog::updateStageLayout()
{
    if (!m_stageLay || !m_desk || !m_inspector)
        return;
    const bool stack = width() > 0 && width() < UiScale::dp(kStackBelowDp);
    m_stageLay->setDirection(stack ? QBoxLayout::TopToBottom
                                   : QBoxLayout::LeftToRight);
    m_desk->setMinimumHeight(stack ? UiScale::dp(200) : 0);
    m_inspector->setMinimumWidth(stack ? 0 : UiScale::dp(280));
    m_inspector->setMinimumHeight(stack ? UiScale::dp(220) : 0);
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
    if (m_formatChipBar) {
        const QString cardQss = QStringLiteral(
            "QPushButton#NewNoteFormatCard {"
            "  background: %1; border: 1px solid %2; border-radius: %3px;"
            "  text-align: center;"
            "}"
            "QPushButton#NewNoteFormatCard:checked {"
            "  background: %4; border: 1.5px solid %5;"
            "}"
            "QPushButton#NewNoteFormatCard:hover:!checked { background: %6; }"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardTitle {"
            "  color: %7; font-size: 13px; font-weight: 650;"
            "  background: transparent; border: none;"
            "}"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardDesc {"
            "  color: %8; font-size: 11px; background: transparent;"
            "  border: none;"
            "}"
            "QPushButton#NewNoteFormatCard QLabel#NewNoteFormatCardPreview {"
            "  background: transparent; border: none;"
            "}")
                                    .arg(surface, border,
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
    if (m_desk) {
        m_desk->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteDesk {"
            "  background: %1; border: 1px solid %2;"
            "  border-radius: %3px;"
            "}")
                                  .arg(surfaceAlt, border,
                                       QString::number(radMd + 2)));
    }
    if (m_inspector) {
        m_inspector->setStyleSheet(QStringLiteral(
            "QWidget#NewNoteInspector {"
            "  background: %1; border: 1px solid %2;"
            "  border-radius: %3px;"
            "}")
                                       .arg(surface, border,
                                            QString::number(radMd + 2)));
    }
    if (m_previewMeta) {
        m_previewMeta->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 12px; background: transparent; border: none;")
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
    if (auto *nameLbl = findChild<QLabel *>(QStringLiteral("NewNoteNameLabel"))) {
        nameLbl->setStyleSheet(QStringLiteral(
            "font-size: 11px; font-weight: 600; color: %1;"
            "letter-spacing: 0.6px; background: transparent;")
                                   .arg(muted));
    }

    if (m_nameInput)
        m_nameInput->setStyleSheet(tok.inputQss);
    if (m_tagInput)
        m_tagInput->setStyleSheet(tok.inputQss);

    if (auto *scroll = findChild<QScrollArea *>(QStringLiteral("NewNoteScroll"))) {
        scroll->setStyleSheet(QStringLiteral(
            "QScrollArea#NewNoteScroll { background: transparent; border: none; }"
            "QScrollBar:vertical {"
            "  background: transparent; width: 8px; margin: 4px 2px; border: none;"
            "}"
            "QScrollBar::handle:vertical {"
            "  background: %1; border-radius: 4px; min-height: 24px;"
            "}"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
            "  height: 0; width: 0;"
            "}")
                                  .arg(tok.dark ? QStringLiteral("rgba(255,255,255,0.22)")
                                                : QStringLiteral("rgba(15,23,42,0.18)")));
        if (QWidget *w = scroll->widget())
            w->setStyleSheet(QStringLiteral("background: transparent;"));
    }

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
    if (m_previewMeta) {
        static const char *fmtNames[] = {"Unendlich", "DIN A4", "Struktur"};
        static const char *tplNames[] = {"Leer", "Liniert", "Kariert",
                                         "Punktiert", "Legal"};
        QString meta =
            QString::fromUtf8(fmtNames[qBound(0, fmt, 2)]);
        if (fmt != 2)
            meta += QStringLiteral(" · ") +
                    QString::fromUtf8(tplNames[qBound(0, m_backgroundType, 4)]);
        m_previewMeta->setText(meta);
    }
}

void NewNoteDialog::refreshFormatCardGlyphs()
{
    if (!m_formatChipGroup)
        return;
    const int px = UiScale::dp(68);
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
    updateStageLayout();
}

void NewNoteDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    setWindowOpacity(1.0);
    QTimer::singleShot(0, this, [this]() {
        applyHostModalSize(/*animate=*/true);
        updateStageLayout();
        if (m_nameInput)
            m_nameInput->setFocus();
        refreshLivePreview();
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
