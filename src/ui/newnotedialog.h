#ifndef NEWNOTEDIALOG_H
#define NEWNOTEDIALOG_H

#include <QButtonGroup>
#include <QColor>
#include <QDialog>
#include <QFrame>
#include <QLineEdit>
#include <QPoint>
#include <QPushButton>
#include <QStringList>

class QBoxLayout;
class QEvent;
class QHBoxLayout;
class QLabel;
class QMouseEvent;
class QVariantAnimation;
class QResizeEvent;
class QShowEvent;
class QTextEdit;
class QVBoxLayout;
class BlopModal;

/// Slim stepped Neue-Notiz composer: type, paper, name/text, then tags.
class NewNoteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit NewNoteDialog(QWidget *parent = nullptr);

    QString getNoteName() const;
    QString initialText() const;
    /// 0 = Unendlich, 1 = DIN A4, 2 = Struktur
    int createFormat() const;
    bool isInfiniteFormat() const;
    bool isStrukturFormat() const;
    int backgroundType() const { return m_backgroundType; }
    QColor paperColor() const { return m_paperColor; }
    QStringList selectedTags() const;

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct SheetTokens {
        QColor surface;
        QColor surfaceAlt;
        QColor ink;
        QColor muted;
        QColor border;
        QColor hover;
        QColor accentSoft;
        QString inputQss;
        QString primaryBtnQss;
        QString secondaryBtnQss;
        bool dark{false};
    };

    void setupUi();
    SheetTokens tokens() const;
    void applyChrome();
    void rebuildTagList();
    void refreshTemplateIcons();
    void refreshPaperSwatch();
    void refreshLivePreview();
    void refreshFormatCardGlyphs();
    void setFormat(int formatId);
    void applyHostModalSize(bool animate);
    void ensureHostModalSize(int attemptsLeft);
    void updateFormatChips();
    void setLayoutSectionVisible(bool visible);
    void goToStep(int step, bool animate);
    void updateStepChrome();
    void layoutStepPages();
    void applySlideFrame();
    void finishSlide();
    void slideStepPage(QWidget *from, QWidget *to, bool forward);
    void refreshSummary();
    int stepWidthDp() const;
    qreal stepHeightFrac() const;
    BlopModal *hostModal() const;

    QWidget *m_root{nullptr};
    QFrame *m_composer{nullptr};
    QWidget *m_formatChipBar{nullptr};
    QVBoxLayout *m_formatChipLay{nullptr};
    QLabel *m_composerTitle{nullptr};
    QLabel *m_composerHint{nullptr};
    QWidget *m_stepRail{nullptr};
    QHBoxLayout *m_stepRailLay{nullptr};
    QWidget *m_summary{nullptr};
    QLabel *m_summaryType{nullptr};
    QLabel *m_summaryPaper{nullptr};
    QWidget *m_livePreview{nullptr};
    QLabel *m_previewMeta{nullptr};
    QWidget *m_stepHost{nullptr};
    QWidget *m_stepPages[4]{nullptr, nullptr, nullptr, nullptr};
    QPushButton *m_stepChips[4]{nullptr, nullptr, nullptr, nullptr};

    QLineEdit *m_nameInput{nullptr};
    QTextEdit *m_textInput{nullptr};
    QPushButton *m_btnCreate{nullptr};
    QPushButton *m_btnCancel{nullptr};
    QPushButton *m_btnBack{nullptr};
    QPushButton *m_btnNext{nullptr};

    QWidget *m_layoutSection{nullptr};
    QWidget *m_paperSection{nullptr};
    QLabel *m_strukturHint{nullptr};
    QButtonGroup *m_groupLayout{nullptr};
    QButtonGroup *m_formatChipGroup{nullptr};
    QButtonGroup *m_tagGroup{nullptr};
    QWidget *m_tagChipHost{nullptr};
    QHBoxLayout *m_tagChipLay{nullptr};
    QLineEdit *m_tagInput{nullptr};
    QPushButton *m_paperSwatch{nullptr};

    int m_backgroundType{2};
    QColor m_paperColor{QColor(252, 250, 245)};
    int m_selectedFormat{1};
    int m_step{0};
    bool m_typeChosen{false};

    QVariantAnimation *m_slideAnim{nullptr};
    QWidget *m_slideFrom{nullptr};
    QWidget *m_slideTo{nullptr};
    bool m_slideForward{true};
    qreal m_slideT{1.0};
    QPoint m_dragPos;
    bool m_dialogIntroDone{false};
};

#endif // NEWNOTEDIALOG_H
