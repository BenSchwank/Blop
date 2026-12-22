#include "strukturnoteeditor.h"

#include "blopstyle.h"
#include "blop_inwindow_menu.h"
#include "blop_modal.h"
#include "blop_theme.h"
#include "notechrome.h"
#include "notemanager.h"
#include "notepagerenderer.h"
#include "uiscale.h"

#include <QApplication>
#include <QCursor>
#include <QContextMenuEvent>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFocusEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QStyle>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTimer>
#include <QGridLayout>
#include <QVBoxLayout>

#include <cmath>

/// Struktur page palette: light paper by default, follows BlopTheme dark mode.
namespace sp {
static bool dark() { return BlopTheme::instance().isDark(); }
static QString hex(const QColor &c) { return c.name(QColor::HexRgb); }
static QColor page() {
  return dark() ? QColor(0x1E, 0x1F, 0x24) : QColor(0xFF, 0xFF, 0xFF);
}
/// Word/Notion canvas behind the paper sheet — a touch darker than the page
/// so the sheet reads as a document.
static QColor canvas() {
  return dark() ? QColor(0x13, 0x14, 0x17) : QColor(0xED, 0xEF, 0xF3);
}
static QString sheetBorder() {
  return dark() ? QStringLiteral("rgba(255,255,255,0.08)")
                : QStringLiteral("rgba(15,23,42,0.10)");
}
static QColor sheetShadow() {
  return dark() ? QColor(0, 0, 0, 150) : QColor(15, 23, 42, 26);
}
static QString dividerLine() {
  return dark() ? QStringLiteral("rgba(255,255,255,0.14)")
                : QStringLiteral("rgba(15,23,42,0.14)");
}
static QColor ink() {
  return dark() ? QColor(0xF7, 0xF8, 0xFA) : BlopStyle::paperInk();
}
static QColor muted() {
  return dark() ? QColor(0x9A, 0xA1, 0xAE) : BlopStyle::paperInkMuted();
}
static QColor hover() {
  return dark() ? QColor(0x2C, 0x2E, 0x35) : BlopStyle::paperHover();
}
static QColor codeBg() {
  return dark() ? QColor(0x26, 0x28, 0x2E) : QColor(0xF8, 0xFA, 0xFC);
}
static QColor card() {
  return dark() ? QColor(0x25, 0x27, 0x2D) : QColor(0xFF, 0xFF, 0xFF);
}
static QColor previewBg() {
  return dark() ? QColor(0x1A, 0x1B, 0x1F) : QColor(0xF1, 0xF5, 0xF9);
}
static QString cardBorder() {
  return dark() ? QStringLiteral("rgba(255,255,255,0.07)")
                : QStringLiteral("rgba(15,23,42,0.06)");
}
static QString actionsBg() {
  return dark() ? QStringLiteral("rgba(37,39,45,0.96)")
                : QStringLiteral("rgba(255,255,255,0.94)");
}
static QColor checkBorder() {
  return dark() ? QColor(0x5A, 0x5F, 0x6B) : BlopStyle::paperBorder().darker(120);
}
static QColor selection() {
  if (!dark())
    return BlopStyle::paperPrimaryLight();
  QColor c = NoteChrome::accent();
  c.setAlpha(90);
  return c;
}
} // namespace sp

namespace struktur_detail {

static const QString kBodyHint = QStringLiteral("Schreiben …");

/// Notion-like text block: Enter = newline; Ctrl+Enter creates/splits blocks.
class NotionTextEdit : public QPlainTextEdit {
  Q_OBJECT
public:
  explicit NotionTextEdit(QWidget *parent = nullptr) : QPlainTextEdit(parent) {
    setObjectName(QStringLiteral("StrukturParagraph"));
    setFrameShape(QFrame::NoFrame);
    setTabChangesFocus(false);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    setPlaceholderText(kBodyHint);
    document()->setDocumentMargin(UiScale::dp(2));
    QFont f = font();
    f.setPixelSize(UiScale::dp(17));
    setFont(f);
    setStyleSheet(QStringLiteral(
        "QPlainTextEdit#StrukturParagraph {"
        "  background: transparent; color: %1; border: none;"
        "  padding: 8px 2px; selection-background-color: %2;"
        "}")
                      .arg(sp::hex(sp::ink()),
                           sp::selection().name(QColor::HexArgb)));
    connect(document(), &QTextDocument::contentsChanged, this,
            [this]() { updateHeight(); });
    applyLineSpacing();
  }

  void applyLineSpacing() {
    if (m_spacingLines)
      return;
    m_spacingLines = true;
    // Only touch blocks that do not already carry the reading rhythm.
    // Reapplying on every keystroke would clear or split the undo stack.
    QTextBlockFormat bf;
    bf.setLineHeight(172, QTextBlockFormat::ProportionalHeight);
    for (QTextBlock block = document()->begin(); block.isValid();
         block = block.next()) {
      const QTextBlockFormat cur = block.blockFormat();
      if (cur.lineHeightType() == QTextBlockFormat::ProportionalHeight &&
          qFuzzyCompare(cur.lineHeight(), 172.0))
        continue;
      QTextCursor cursor(block);
      cursor.mergeBlockFormat(bf);
    }
    m_spacingLines = false;
  }

  void updateHeight() {
    if (m_adjustingHeight)
      return;
    m_adjustingHeight = true;
    // Without an explicit text width, document()->size() stays one-line tall
    // and Enter looks like the text vanished.
    const int viewW = viewport() ? viewport()->width() : width();
    const int tw = qMax(40, viewW);
    document()->setTextWidth(tw);
    QFontMetrics fm(font());
    const QString text = toPlainText();
    const int lineCount = qMax(1, text.count(QLatin1Char('\n')) + 1);
    // QPlainTextDocumentLayout reports size() in *lines*, not pixels.
    const int docLines =
        qMax(lineCount, int(std::ceil(document()->size().height())));
    qreal lineH = fm.lineSpacing();
    const QTextBlockFormat blockFmt = document()->firstBlock().blockFormat();
    if (blockFmt.lineHeightType() == QTextBlockFormat::ProportionalHeight &&
        blockFmt.lineHeight() > 0)
      lineH = qMax(lineH, fm.height() * blockFmt.lineHeight() / 100.0);
    const int textH = int(std::ceil(docLines * lineH)) +
                      int(document()->documentMargin() * 2);
    // Stylesheet padding and the code border sit outside the viewport.
    // A fixed 20dp fudge is enough for body text and too small for a code
    // block, so the first line scrolls out of sight after Enter.
    int chrome = UiScale::dp(14);
    if (viewport() && height() > viewport()->height())
      chrome = qMax(chrome, height() - viewport()->height());
    if (m_kind == QLatin1String("code"))
      chrome = qMax(chrome, UiScale::dp(30));
    const int h = qMax(UiScale::dp(40), textH + chrome);
    if (height() != h)
      setFixedHeight(h);
    // Rendered lines can be taller than the plain font metrics, and a
    // trailing empty line still belongs to the paragraph. If the widget
    // stays short, moving the caret to the end scrolls the first line out
    // of sight. Grow until the paragraph no longer scrolls inside itself.
    if (QScrollBar *bar = verticalScrollBar()) {
      for (int guard = 0; guard < 16 && bar->maximum() > 0; ++guard)
        setFixedHeight(height() + bar->maximum() + UiScale::dp(2));
      bar->setValue(0);
    }
    m_adjustingHeight = false;
  }

  QString blockKind() const { return m_kind; }

  /// Kinds: "" text, h1, h2, bullet, todo, todo_done, quote, code.
  void setBlockKind(const QString &kind) {
    m_kind = kind;
    QFont f = font();
    f.setFamily(QStringLiteral("Segoe UI"));
    f.setWeight(QFont::Normal);
    const QString ink = sp::hex(sp::ink());
    const QString muted = sp::hex(sp::muted());
    const QString sel = sp::selection().name(QColor::HexArgb);
    QString color = ink;
    QString background = QStringLiteral("transparent");
    QString padding = QStringLiteral("8px 2px");
    QString radius = QStringLiteral("0");
    QString border = QStringLiteral("none");
    int px = 20;
    if (kind == QLatin1String("code")) {
      f.setFamily(QStringLiteral("Consolas"));
      px = 14;
      background = sp::hex(sp::codeBg());
      border = QStringLiteral("1px solid %1").arg(sp::cardBorder());
      padding = QStringLiteral("12px 14px");
      radius = QStringLiteral("10px");
      setPlaceholderText(
          QStringLiteral("Code  ·  Strg+Enter: Code-Block verlassen"));
    } else if (kind == QLatin1String("h1")) {
      px = 30;
      f.setWeight(QFont::Bold);
      padding = QStringLiteral("18px 2px 6px 2px");
      setPlaceholderText(QStringLiteral("Überschrift 1"));
    } else if (kind == QLatin1String("h2")) {
      px = 24;
      f.setWeight(QFont::DemiBold);
      padding = QStringLiteral("14px 2px 5px 2px");
      setPlaceholderText(QStringLiteral("Überschrift 2"));
    } else if (kind == QLatin1String("h3")) {
      px = 22;
      f.setWeight(QFont::DemiBold);
      padding = QStringLiteral("10px 2px 4px 2px");
      setPlaceholderText(QStringLiteral("Überschrift 3"));
    } else if (kind == QLatin1String("quote")) {
      color = muted;
      f.setItalic(true);
      setPlaceholderText(QStringLiteral("Zitat"));
    } else if (kind == QLatin1String("bullet") ||
               kind == QLatin1String("num")) {
      setPlaceholderText(
          QStringLiteral("Listenpunkt  ·  leere Zeile + Enter beendet die Liste"));
    } else if (kind == QLatin1String("todo") ||
               kind == QLatin1String("todo_done")) {
      if (kind == QLatin1String("todo_done"))
        color = muted;
      setPlaceholderText(
          QStringLiteral("To-Do  ·  leere Zeile + Enter beendet die Liste"));
    } else {
      setPlaceholderText(kBodyHint);
    }
    if (kind != QLatin1String("quote"))
      f.setItalic(false);
    f.setPixelSize(UiScale::dp(px));
    f.setStrikeOut(kind == QLatin1String("todo_done"));
    QColor hint = sp::muted();
    hint.setAlphaF(0.75);
    setStyleSheet(QStringLiteral(
        "QPlainTextEdit#StrukturParagraph {"
        "  background: %1; color: %2; border: %3; border-radius: %4;"
        "  padding: %5; selection-background-color: %6;"
        "  placeholder-text-color: %7;"
        "}")
                      .arg(background, color, border, radius, padding, sel,
                           hint.name(QColor::HexArgb)));
    QPalette pal = palette();
    pal.setColor(QPalette::PlaceholderText, hint);
    setPalette(pal);
    setFont(f);
    applyLineSpacing();
    updateHeight();
    // Stylesheet padding is applied on the next layout pass. Remeasure then
    // so a code block does not keep the body chrome height.
    QTimer::singleShot(0, this, [this]() { updateHeight(); });
  }

signals:
  void enterPressed(int cursorPos);
  void slashCommandRequested();
  void focusedChanged(bool on);
  void backspaceOnEmpty();
  /// -1 = previous block, +1 = next block. Emitted at the first/last line.
  void navigateBlock(int direction);
  /// Markdown prefix typed at the start of the block ("# ", "- ", ...).
  void kindShortcut(const QString &kind);

protected:
  void resizeEvent(QResizeEvent *e) override {
    QPlainTextEdit::resizeEvent(e);
    updateHeight();
  }

  void focusInEvent(QFocusEvent *e) override {
    QPlainTextEdit::focusInEvent(e);
    emit focusedChanged(true);
  }

  void focusOutEvent(QFocusEvent *e) override {
    QPlainTextEdit::focusOutEvent(e);
    emit focusedChanged(false);
  }

  void keyPressEvent(QKeyEvent *e) override {
    const bool plainKey = e->modifiers() == Qt::NoModifier;
    if (plainKey && e->key() == Qt::Key_Backspace && toPlainText().isEmpty()) {
      emit backspaceOnEmpty();
      e->accept();
      return;
    }
    if (plainKey && e->key() == Qt::Key_Up && textCursor().blockNumber() == 0) {
      emit navigateBlock(-1);
      e->accept();
      return;
    }
    if (plainKey && e->key() == Qt::Key_Down &&
        textCursor().blockNumber() >= document()->blockCount() - 1) {
      emit navigateBlock(1);
      e->accept();
      return;
    }
    if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
      const bool ctrl = e->modifiers() & Qt::ControlModifier;
      const bool listKind = m_kind == QLatin1String("bullet") ||
                            m_kind == QLatin1String("num") ||
                            m_kind == QLatin1String("todo") ||
                            m_kind == QLatin1String("todo_done");
      // Ctrl+Enter always starts a new block (also leaves code).
      if (ctrl) {
        emit enterPressed(textCursor().position());
        e->accept();
        return;
      }
      // Lists: Enter with text → next item; empty → end list.
      if (listKind) {
        emit enterPressed(textCursor().position());
        e->accept();
        return;
      }
      // Body / heading / quote / code: Enter = soft newline.
      QPlainTextEdit::keyPressEvent(e);
      applyLineSpacing();
      return;
    }
    if (e->key() == Qt::Key_Slash) {
      // Befehle oeffnen auf einer leeren Zeile, nicht nur im leeren Block.
      // Nach Enter liegt der Cursor auf einer neuen Zeile desselben Blocks.
      const QTextCursor c = textCursor();
      if (c.block().text().trimmed().isEmpty()) {
        emit slashCommandRequested();
        e->accept();
        return;
      }
    }
    if (e->key() == Qt::Key_Space && m_kind.isEmpty()) {
      const QString kind = shortcutKindFor(toPlainText());
      if (!kind.isEmpty()) {
        clear();
        emit kindShortcut(kind);
        e->accept();
        return;
      }
    }
    QPlainTextEdit::keyPressEvent(e);
    if (m_kind.isEmpty() && toPlainText() == QLatin1String("```")) {
      clear();
      emit kindShortcut(QStringLiteral("code"));
    }
  }

private:
  bool m_adjustingHeight = false;
  bool m_spacingLines = false;

  static QString shortcutKindFor(const QString &text) {
    if (text == QLatin1String("#"))
      return QStringLiteral("h1");
    if (text == QLatin1String("##"))
      return QStringLiteral("h2");
    if (text == QLatin1String("###"))
      return QStringLiteral("h3");
    if (text == QLatin1String("-") || text == QLatin1String("*"))
      return QStringLiteral("bullet");
    if (text == QLatin1String("1.") || text == QLatin1String("1)"))
      return QStringLiteral("num");
    if (text == QLatin1String("[]") || text == QLatin1String("[ ]"))
      return QStringLiteral("todo");
    if (text == QLatin1String(">"))
      return QStringLiteral("quote");
    return QString();
  }

  QString m_kind;
};

void fadeGutterButton(QWidget *w, bool show) {
  if (!w)
    return;
  auto *eff = qobject_cast<QGraphicsOpacityEffect *>(w->graphicsEffect());
  if (!eff) {
    eff = new QGraphicsOpacityEffect(w);
    w->setGraphicsEffect(eff);
    eff->setOpacity(show ? 1.0 : 0.0);
  }
  const qreal target = show ? 1.0 : 0.0;
  w->setAttribute(Qt::WA_TransparentForMouseEvents, !show);
  const auto olds = w->findChildren<QPropertyAnimation *>(
      QStringLiteral("gutterFade"), Qt::FindDirectChildrenOnly);
  for (QPropertyAnimation *a : olds) {
    a->stop();
    a->deleteLater();
  }
  if (qAbs(eff->opacity() - target) < 0.01)
    return;
  auto *anim = new QPropertyAnimation(eff, "opacity", w);
  anim->setObjectName(QStringLiteral("gutterFade"));
  anim->setDuration(BlopMotion::kFast);
  anim->setEasingCurve(BlopMotion::kEaseStandard);
  anim->setStartValue(eff->opacity());
  anim->setEndValue(target);
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void fadeOverlay(QWidget *w, bool show) {
  if (!w)
    return;
  auto *eff = qobject_cast<QGraphicsOpacityEffect *>(w->graphicsEffect());
  if (!eff) {
    eff = new QGraphicsOpacityEffect(w);
    w->setGraphicsEffect(eff);
    eff->setOpacity(0.0);
  }
  if (show) {
    w->setVisible(true);
    w->raise();
  }
  const auto olds = w->findChildren<QPropertyAnimation *>(
      QStringLiteral("overlayFade"), Qt::FindDirectChildrenOnly);
  for (QPropertyAnimation *a : olds) {
    a->stop();
    a->deleteLater();
  }
  auto *anim = new QPropertyAnimation(eff, "opacity", w);
  anim->setObjectName(QStringLiteral("overlayFade"));
  anim->setDuration(BlopMotion::kFast);
  anim->setEasingCurve(BlopMotion::kEaseStandard);
  anim->setStartValue(eff->opacity());
  anim->setEndValue(show ? 1.0 : 0.0);
  if (!show) {
    QObject::connect(anim, &QPropertyAnimation::finished, w, [w]() {
      auto *live = qobject_cast<QGraphicsOpacityEffect *>(w->graphicsEffect());
      if (live && live->opacity() < 0.05)
        w->hide();
    });
  }
  anim->start(QAbstractAnimation::DeleteWhenStopped);
}

class RowHoverWatch : public QObject {
public:
  RowHoverWatch(QWidget *row, const QList<QWidget *> &btns, QObject *parent)
      : QObject(parent), m_row(row) {
    for (QWidget *b : btns)
      m_btns.append(QPointer<QWidget>(b));
  }

  void watch(QWidget *w) {
    if (w)
      w->installEventFilter(this);
  }

protected:
  bool eventFilter(QObject *, QEvent *e) override {
    if (e->type() == QEvent::Enter || e->type() == QEvent::Leave)
      QTimer::singleShot(0, this, [this]() { sync(); });
    return false;
  }

private:
  void sync() {
    if (!m_row)
      return;
    const bool inside =
        m_row->rect().contains(m_row->mapFromGlobal(QCursor::pos()));
    if (m_row->property("hover").toBool() != inside) {
      m_row->setProperty("hover", inside);
      m_row->style()->unpolish(m_row);
      m_row->style()->polish(m_row);
    }
    for (QWidget *b : m_btns) {
      if (!b || b->property("rowHover").toBool() == inside)
        continue;
      b->setProperty("rowHover", inside);
      // Keep the written line calm: block controls appear on hover, not
      // for the whole time the caret sits in the paragraph.
      fadeGutterButton(b, inside);
    }
  }

  QPointer<QWidget> m_row;
  QList<QPointer<QWidget>> m_btns;
};

/// Notion-style ⋮⋮ block handle: click opens the block menu, dragging beyond
/// the threshold reorders the block (emits drag* signals like GridGrip).
class BlockGrip : public QPushButton {
  Q_OBJECT
public:
  explicit BlockGrip(QWidget *parent) : QPushButton(parent) {
    setObjectName(QStringLiteral("StrukturBlockGrip"));
    setFixedSize(UiScale::dp(40), UiScale::dp(40));
    setCursor(Qt::OpenHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setToolTip(QStringLiteral("Ziehen zum Verschieben · Klick für Block-Aktionen"));
    setProperty("editFocus", false);
    setProperty("rowHover", false);
  }

signals:
  void dragStarted();
  void dragMoved(const QPoint &globalPos);
  void dragFinished(const QPoint &globalPos);

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (underMouse() || m_dragging) {
      p.setPen(Qt::NoPen);
      p.setBrush(sp::hover());
      p.drawRoundedRect(rect(), UiScale::dp(5), UiScale::dp(5));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(underMouse() || m_dragging ? sp::ink() : sp::muted());
    const qreal cx = width() / 2.0;
    const qreal cy = height() / 2.0;
    const qreal r = qMax(1.3, UiScale::dp(1) * 1.0);
    const qreal dx = UiScale::dp(4);
    const qreal dy = UiScale::dp(5);
    for (int c = -1; c <= 1; c += 2)
      for (int row = -1; row <= 1; ++row)
        p.drawEllipse(QPointF(cx + c * dx, cy + row * dy), r, r);
  }

  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() == Qt::LeftButton) {
      m_down = true;
      m_dragging = false;
      m_pressPos = e->globalPosition().toPoint();
      e->accept();
      return;
    }
    QPushButton::mousePressEvent(e);
  }

  void mouseMoveEvent(QMouseEvent *e) override {
    if (m_down) {
      const QPoint g = e->globalPosition().toPoint();
      if (!m_dragging &&
          (g - m_pressPos).manhattanLength() > UiScale::dp(7)) {
        m_dragging = true;
        setCursor(Qt::ClosedHandCursor);
        update();
        emit dragStarted();
      }
      if (m_dragging)
        emit dragMoved(g);
      e->accept();
      return;
    }
    QPushButton::mouseMoveEvent(e);
  }

  void mouseReleaseEvent(QMouseEvent *e) override {
    if (e->button() == Qt::LeftButton && m_down) {
      m_down = false;
      const QPoint g = e->globalPosition().toPoint();
      if (m_dragging) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
        update();
        emit dragFinished(g);
      } else if (rect().contains(e->pos())) {
        emit clicked();
      }
      e->accept();
      return;
    }
    QPushButton::mouseReleaseEvent(e);
  }

private:
  bool m_down{false};
  bool m_dragging{false};
  QPoint m_pressPos;
};

class EmbedCropOverlay : public QWidget {
  Q_OBJECT
public:
  explicit EmbedCropOverlay(QWidget *parent = nullptr) : QWidget(parent) {
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);

    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("CropBar"));
    bar->setAttribute(Qt::WA_StyledBackground, true);
    bar->setStyleSheet(QStringLiteral(
        "QWidget#CropBar { background: rgba(15,23,42,0.92); border-radius: 10px; }"));
    auto *lay = new QHBoxLayout(bar);
    lay->setContentsMargins(UiScale::dp(12), UiScale::dp(8), UiScale::dp(12),
                            UiScale::dp(8));
    auto *hint = new QLabel(QStringLiteral("Ausschnitt ziehen"), bar);
    hint->setStyleSheet(QStringLiteral("color: #E2E8F0; font-size: 12px;"));
    lay->addWidget(hint);
    lay->addStretch(1);
    auto *btnCancel = new QPushButton(QStringLiteral("Abbrechen"), bar);
    auto *btnOk = new QPushButton(QStringLiteral("Übernehmen"), bar);
    btnCancel->setCursor(Qt::PointingHandCursor);
    btnOk->setCursor(Qt::PointingHandCursor);
    btnCancel->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; color: #CBD5E1; border: 1px solid "
        "#475569; border-radius: 8px; padding: 8px 14px; font-weight: 600; }"));
    btnOk->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: white; border: none;"
        "  border-radius: 8px; padding: 8px 14px; font-weight: 700; }")
                             .arg(NoteChrome::accent().name(QColor::HexRgb)));
    connect(btnCancel, &QPushButton::clicked, this, &EmbedCropOverlay::cancelled);
    connect(btnOk, &QPushButton::clicked, this, [this]() {
      const QRectF n = normalizedCrop();
      if (n.width() > 0.03 && n.height() > 0.03)
        emit confirmed(n);
      else
        emit cancelled();
    });
    lay->addWidget(btnCancel);
    lay->addWidget(btnOk);
    m_bar = bar;
  }

  void setSourcePixmap(const QPixmap &pm) {
    m_full = pm;
    update();
  }

  QRectF normalizedCrop() const {
    if (m_full.isNull() || width() <= 0 || height() <= 0)
      return QRectF();
    const QRectF img = fittedImageRect();
    if (img.isEmpty())
      return QRectF();
    QRectF sel = m_sel.isNull() ? img : m_sel;
    sel = sel.intersected(img);
    if (sel.width() < 4 || sel.height() < 4)
      return QRectF();
    return QRectF((sel.x() - img.x()) / img.width(),
                  (sel.y() - img.y()) / img.height(),
                  sel.width() / img.width(), sel.height() / img.height());
  }

signals:
  void confirmed(const QRectF &cropNorm);
  void cancelled();

protected:
  void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);
    if (m_bar) {
      const int bw = qMin(width() - UiScale::dp(32), UiScale::dp(420));
      m_bar->setFixedWidth(bw);
      m_bar->adjustSize();
      m_bar->move((width() - m_bar->width()) / 2,
                  height() - m_bar->height() - UiScale::dp(24));
      m_bar->raise();
    }
  }

  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor(15, 23, 42, 168));
    const QRectF img = fittedImageRect();
    if (!m_full.isNull())
      p.drawPixmap(img.toRect(), m_full);
    QRectF sel = m_sel.isNull() ? img : m_sel.intersected(img);
    if (!sel.isEmpty() && sel != img) {
      QPainterPath outer;
      outer.addRect(img);
      QPainterPath hole;
      hole.addRect(sel);
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(15, 23, 42, 120));
      p.drawPath(outer.subtracted(hole));
    }
    p.setPen(QPen(NoteChrome::accent(), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(sel);
  }

  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    if (m_bar && m_bar->geometry().contains(e->pos()))
      return;
    m_drag = true;
    m_origin = e->position();
    m_sel = QRectF(m_origin, m_origin);
    update();
  }

  void mouseMoveEvent(QMouseEvent *e) override {
    if (!m_drag)
      return;
    m_sel = QRectF(m_origin, e->position()).normalized();
    update();
  }

  void mouseReleaseEvent(QMouseEvent *e) override {
    if (!m_drag || e->button() != Qt::LeftButton)
      return;
    m_drag = false;
    update();
  }

  void keyPressEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Escape)
      emit cancelled();
    else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
      const QRectF n = normalizedCrop();
      if (n.width() > 0.03 && n.height() > 0.03)
        emit confirmed(n);
      else
        emit cancelled();
    } else
      QWidget::keyPressEvent(e);
  }

private:
  QRectF fittedImageRect() const {
    if (m_full.isNull())
      return QRectF();
    QSize s = m_full.size();
    const int maxH = height() - UiScale::dp(100);
    s.scale(QSize(width() - UiScale::dp(48), maxH), Qt::KeepAspectRatio);
    const int x = (width() - s.width()) / 2;
    const int y = (maxH - s.height()) / 2 + UiScale::dp(16);
    return QRectF(x, y, s.width(), s.height());
  }

  QPixmap m_full;
  QRectF m_sel;
  QPointF m_origin;
  bool m_drag{false};
  QWidget *m_bar{nullptr};
};

class StrukturEmbedWidget : public QWidget {
  Q_OBJECT
public:
  StrukturEmbedWidget(const QString &strukturPath, StrukturEmbedBlock embed,
                      QWidget *parent = nullptr)
      : QWidget(parent), m_strukturPath(strukturPath), m_embed(embed) {
    setObjectName(QStringLiteral("StrukturEmbed"));
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

    auto *card = new QFrame(this);
    m_card = card;
    card->setObjectName(QStringLiteral("StrukturEmbedCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    applyCardStyle(false);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(card);

    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(UiScale::dp(12), UiScale::dp(10), UiScale::dp(12),
                            UiScale::dp(12));
    lay->setSpacing(UiScale::dp(8));

    m_caption = new QLabel(card);
    m_caption->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_caption->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 12px; font-weight: 600; letter-spacing: 0.2px;"
        " background: transparent; border: none; padding-left: %2px;")
                                 .arg(sp::hex(sp::muted()))
                                 .arg(UiScale::dp(22)));
    lay->addWidget(m_caption);

    m_preview = new QLabel(card);
    m_preview->setAlignment(Qt::AlignCenter);
    // Card size is owned by the grid; the pixmap must never push it larger.
    m_preview->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_preview->setMinimumSize(1, 1);
    m_preview->setCursor(Qt::PointingHandCursor);
    m_preview->setStyleSheet(QStringLiteral(
        "QLabel { background: %1; border: none; border-radius: %2px; }")
                                 .arg(sp::hex(sp::previewBg()),
                                      QString::number(UiScale::dp(10))));
    lay->addWidget(m_preview, 1);

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setSingleShot(true);
    m_refreshTimer->setInterval(140);
    connect(m_refreshTimer, &QTimer::timeout, this,
            [this]() { refreshPreview(); });

    auto *bar = new QWidget(card);
    m_actions = bar;
    bar->setObjectName(QStringLiteral("StrukturEmbedActions"));
    bar->setAttribute(Qt::WA_StyledBackground, true);
    bar->setStyleSheet(QStringLiteral(
        "QWidget#StrukturEmbedActions {"
        "  background: %1; border: none;"
        "  border-radius: %2px;"
        "}")
                           .arg(sp::actionsBg())
                           .arg(UiScale::dp(10)));
    auto *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(UiScale::dp(6), UiScale::dp(6), UiScale::dp(6),
                              UiScale::dp(6));
    barLay->setSpacing(UiScale::dp(4));

    auto makeGhost = [bar](const QString &text) {
      auto *b = new QPushButton(text, bar);
      b->setCursor(Qt::PointingHandCursor);
      b->setMinimumHeight(UiScale::dp(30));
      b->setStyleSheet(QStringLiteral(
          "QPushButton {"
          "  background: transparent; border: none; border-radius: 8px;"
          "  color: %1; font-size: 12px; font-weight: 600; padding: 4px 10px;"
          "}"
          "QPushButton:hover { background: %2; color: %3; }")
                           .arg(sp::hex(sp::ink()), sp::hex(sp::hover()),
                                sp::hex(sp::ink())));
      return b;
    };

    auto *btnOpen = makeGhost(QStringLiteral("Öffnen"));
    m_btnCrop = makeGhost(QStringLiteral("Zuschneiden"));
    m_btnPage = makeGhost(QStringLiteral("Ganzseite"));
    m_btnRemove = makeGhost(QStringLiteral("Entfernen"));
    barLay->addWidget(btnOpen);
    barLay->addWidget(m_btnCrop);
    barLay->addWidget(m_btnPage);
    barLay->addWidget(m_btnRemove);
    bar->hide();
    bar->raise();

    // Quick sizes (top-right): Viertel / Halb / Dreiviertel / Voll.
    auto *sizes = new QWidget(card);
    m_sizes = sizes;
    sizes->setObjectName(QStringLiteral("StrukturEmbedSizes"));
    sizes->setAttribute(Qt::WA_StyledBackground, true);
    sizes->setStyleSheet(QStringLiteral(
        "QWidget#StrukturEmbedSizes { background: %1; border: none;"
        "  border-radius: %2px; }")
                             .arg(sp::actionsBg())
                             .arg(UiScale::dp(9)));
    auto *sizesLay = new QHBoxLayout(sizes);
    sizesLay->setContentsMargins(UiScale::dp(4), UiScale::dp(4), UiScale::dp(4),
                                 UiScale::dp(4));
    sizesLay->setSpacing(UiScale::dp(2));
    const struct {
      const char *glyph;
      const char *tip;
      int span;
    } kSizes[] = {{"\u00BC", "Viertel", 1},
                  {"\u00BD", "Halb", 2},
                  {"\u00BE", "Dreiviertel", 3},
                  {"1", "Voll", 4}};
    for (const auto &s : kSizes) {
      auto *b = new QPushButton(QString::fromUtf8(s.glyph), sizes);
      b->setToolTip(QString::fromUtf8(s.tip));
      b->setCursor(Qt::PointingHandCursor);
      b->setFixedSize(UiScale::dp(28), UiScale::dp(26));
      b->setCheckable(true);
      b->setProperty("span", s.span);
      b->setStyleSheet(QStringLiteral(
          "QPushButton { background: transparent; border: none;"
          "  border-radius: 7px; color: %1; font-size: 13px; font-weight: 700; }"
          "QPushButton:hover { background: %2; }"
          "QPushButton:checked { background: %3; color: #FFFFFF; }")
                           .arg(sp::hex(sp::ink()), sp::hex(sp::hover()),
                                sp::hex(NoteChrome::accent())));
      connect(b, &QPushButton::clicked, this,
              [this, span = s.span]() { emit spanRequested(span); });
      sizesLay->addWidget(b);
      m_sizeButtons.append(b);
    }
    sizes->hide();

    installEventFilter(this);
    card->installEventFilter(this);
    m_preview->installEventFilter(this);
    m_caption->installEventFilter(this);
    bar->installEventFilter(this);
    sizes->installEventFilter(this);

    connect(btnOpen, &QPushButton::clicked, this,
            [this]() { emit openRequested(); });
    connect(m_btnCrop, &QPushButton::clicked, this,
            &StrukturEmbedWidget::beginCrop);
    connect(m_btnPage, &QPushButton::clicked, this, [this]() {
      m_embed.cropRect = std::nullopt;
      refreshPreview();
      emit embedChanged(m_embed);
    });
    connect(m_btnRemove, &QPushButton::clicked, this,
            [this]() { emit removeRequested(); });
  }

  StrukturEmbedBlock embed() const { return m_embed; }

  /// Highlights the quick-size chip matching the card's column span.
  void setActiveSpan(int span) {
    for (QPushButton *b : m_sizeButtons)
      b->setChecked(b->property("span").toInt() == span);
  }

  /// Accent frame for ~1.2s after returning from the opened A4 page.
  void flashHighlight() {
    if (!m_card)
      return;
    applyCardStyle(true);
    QPointer<StrukturEmbedWidget> self(this);
    QTimer::singleShot(1200, this, [self]() {
      if (self)
        self->applyCardStyle(false);
    });
  }

  void refreshPreview() {
    Note note;
    const QString abs = StrukturDocument::absoluteNotePath(m_strukturPath,
                                                           m_embed.notePath);
    const QString label = QFileInfo(abs).completeBaseName();
    if (m_caption) {
      m_caption->setText(
          m_embed.cropRect
              ? QStringLiteral("%1 · Seite %2 · Ausschnitt")
                    .arg(label)
                    .arg(m_embed.pageIndex + 1)
              : QStringLiteral("%1 · Seite %2")
                    .arg(label)
                    .arg(m_embed.pageIndex + 1));
    }
    if (!NoteManager::loadNote(abs, note) || note.pages.isEmpty()) {
      m_preview->setText(QStringLiteral("Notiz nicht gefunden"));
      m_preview->setPixmap(QPixmap());
      m_fullPm = QPixmap();
      return;
    }
    const int idx = qBound(0, m_embed.pageIndex, note.pages.size() - 1);
    m_embed.pageIndex = idx;
    // Fill the card: cover-scale into the preview area (no empty letterbox).
    const QSize area = m_preview->size();
    const int w = qMax(UiScale::dp(60), area.width());
    const int h = qMax(UiScale::dp(40), area.height());
    const QSize fit(w, h);
    const QRectF crop = m_embed.cropRect ? *m_embed.cropRect : QRectF();
    // Render larger than the cell, then cover-crop so the page fills the card.
    const QSize renderAt(w * 2, h * 2);
    QImage img = NotePageRenderer::renderPreview(note.pages[idx], renderAt, crop);
    if (!img.isNull()) {
      const QSize cover =
          img.size().scaled(fit, Qt::KeepAspectRatioByExpanding);
      img = img.scaled(cover, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
      const int x = qMax(0, (img.width() - w) / 2);
      const int y = qMax(0, (img.height() - h) / 2);
      img = img.copy(x, y, qMin(w, img.width()), qMin(h, img.height()));
    }
    m_fullPm = QPixmap::fromImage(
        NotePageRenderer::renderFullPage(note.pages[idx]));
    m_preview->setText(QString());
    m_preview->setPixmap(QPixmap::fromImage(img));
  }

  void schedulePreviewRefresh() {
    if (m_refreshTimer)
      m_refreshTimer->start();
  }

signals:
  void openRequested();
  void embedChanged(const StrukturEmbedBlock &embed);
  void spanRequested(int colSpan);
  void removeRequested();

protected:
  bool eventFilter(QObject *obj, QEvent *ev) override {
    if (ev->type() == QEvent::Enter || ev->type() == QEvent::Leave)
      QTimer::singleShot(0, this, [this]() { syncActionHover(); });
    // QLabel ignores mouse presses, so a release never comes back and the
    // card stays a gallery. Accept the press on the preview, caption, and
    // card padding, then open on release if it was not a drag.
    const bool openSurface =
        obj == m_preview || obj == m_caption || obj == m_card || obj == this;
    if (openSurface && !m_cropping) {
      if (ev->type() == QEvent::MouseButtonPress ||
          ev->type() == QEvent::MouseButtonDblClick) {
        auto *me = static_cast<QMouseEvent *>(ev);
        if (me->button() == Qt::LeftButton) {
          m_openPress = true;
          m_openPressPos = me->globalPosition().toPoint();
          if (ev->type() == QEvent::MouseButtonDblClick)
            emit openRequested();
          return true;
        }
      }
      if (ev->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(ev);
        if (me->button() == Qt::LeftButton && m_openPress) {
          m_openPress = false;
          const int moved =
              (me->globalPosition().toPoint() - m_openPressPos).manhattanLength();
          if (moved < 18)
            emit openRequested();
          return true;
        }
      }
    }
    if (ev->type() == QEvent::ContextMenu) {
      auto *ce = static_cast<QContextMenuEvent *>(ev);
      QList<BlopInWindowMenu::Item> items;
      BlopInWindowMenu::Item open;
      open.label = QStringLiteral("Öffnen");
      open.glyph = QStringLiteral("open");
      open.handler = [this]() { emit openRequested(); };
      items.push_back(open);
      BlopInWindowMenu::Item rem;
      rem.label = QStringLiteral("Entfernen");
      rem.glyph = QStringLiteral("trash");
      rem.destructive = true;
      rem.handler = [this]() { emit removeRequested(); };
      items.push_back(rem);
      BlopInWindowMenu::show(this, ce->globalPos(), items,
                             BlopOverlay::Context::Editor);
      return true;
    }
    return QWidget::eventFilter(obj, ev);
  }

  void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);
    positionActions();
    schedulePreviewRefresh();
  }

private:
  void applyCardStyle(bool accent) {
    if (!m_card)
      return;
    const int rad = UiScale::dp(14);
    if (accent) {
      m_card->setStyleSheet(QStringLiteral(
          "QFrame#StrukturEmbedCard {"
          "  background: %1; border: 2px solid %2; border-radius: %3px;"
          "}")
                                .arg(sp::hex(sp::card()),
                                     sp::hex(NoteChrome::accent()),
                                     QString::number(rad)));
    } else {
      m_card->setStyleSheet(QStringLiteral(
          "QFrame#StrukturEmbedCard {"
          "  background: %1; border: 1px solid %2; border-radius: %3px;"
          "}")
                                .arg(sp::hex(sp::card()), sp::cardBorder(),
                                     QString::number(rad)));
    }
  }

  void beginCrop() {
    if (m_fullPm.isNull())
      refreshPreview();
    if (m_fullPm.isNull())
      return;
    m_cropping = true;
    QWidget *host = window();
    auto *overlay = new EmbedCropOverlay(host);
    overlay->setGeometry(host->rect());
    overlay->setSourcePixmap(m_fullPm);
    overlay->show();
    overlay->raise();
    overlay->setFocus(Qt::OtherFocusReason);
    connect(overlay, &EmbedCropOverlay::confirmed, this,
            [this, overlay](const QRectF &n) {
              m_embed.cropRect = n;
              m_cropping = false;
              overlay->close();
              refreshPreview();
              emit embedChanged(m_embed);
            });
    connect(overlay, &EmbedCropOverlay::cancelled, this, [this, overlay]() {
      m_cropping = false;
      overlay->close();
    });
  }

  void syncActionHover() {
    if (!m_card || !m_actions)
      return;
    const bool inside =
        m_card->rect().contains(m_card->mapFromGlobal(QCursor::pos()));
    if (inside == m_actionsShown)
      return;
    m_actionsShown = inside;
    if (inside)
      positionActions();
    fadeOverlay(m_actions, inside);
    if (m_sizes)
      fadeOverlay(m_sizes, inside);
  }

  void positionActions() {
    if (!m_actions || !m_card)
      return;
    const bool narrow = m_card->width() < UiScale::dp(300);
    if (m_btnCrop)
      m_btnCrop->setVisible(!narrow);
    if (m_btnPage)
      m_btnPage->setVisible(!narrow);
    if (m_btnRemove)
      m_btnRemove->setVisible(true);
    m_actions->adjustSize();
    const int margin = UiScale::dp(10);
    const int maxW = qMax(UiScale::dp(40), m_card->width() - 2 * margin);
    const int w = qMin(m_actions->sizeHint().width(), maxW);
    const int h = m_actions->sizeHint().height();
    m_actions->setGeometry(m_card->width() - w - margin,
                           qMax(margin, m_card->height() - h - margin), w, h);
    m_actions->raise();
    if (m_sizes) {
      m_sizes->adjustSize();
      const QSize s = m_sizes->sizeHint();
      m_sizes->setGeometry(m_card->width() - s.width() - UiScale::dp(8),
                           UiScale::dp(6), s.width(), s.height());
      m_sizes->raise();
    }
  }

  QString m_strukturPath;
  StrukturEmbedBlock m_embed;
  QFrame *m_card{nullptr};
  QWidget *m_actions{nullptr};
  QWidget *m_sizes{nullptr};
  QList<QPushButton *> m_sizeButtons;
  QPushButton *m_btnCrop{nullptr};
  QPushButton *m_btnPage{nullptr};
  QPushButton *m_btnRemove{nullptr};
  QTimer *m_refreshTimer{nullptr};
  QLabel *m_preview{nullptr};
  QLabel *m_caption{nullptr};
  QPixmap m_fullPm;
  bool m_cropping{false};
  bool m_actionsShown{false};
  bool m_openPress{false};
  QPoint m_openPressPos;
};

/// Hover handle on a grid card: 6-dot move grip or bottom-right resize corner.
class GridGrip : public QWidget {
  Q_OBJECT
public:
  enum class Kind { Move, Resize };
  GridGrip(Kind kind, QWidget *parent) : QWidget(parent), m_kind(kind) {
    setAttribute(Qt::WA_TranslucentBackground, true);
    setCursor(kind == Kind::Move ? Qt::OpenHandCursor : Qt::SizeFDiagCursor);
    setFixedSize(kind == Kind::Move ? QSize(UiScale::dp(22), UiScale::dp(26))
                                    : QSize(UiScale::dp(20), UiScale::dp(20)));
    setToolTip(kind == Kind::Move ? QStringLiteral("Ziehen zum Verschieben")
                                  : QStringLiteral("Ziehen für Größe"));
    hide();
  }

signals:
  void dragStarted(const QPoint &globalPos);
  void dragMoved(const QPoint &globalPos);
  void dragFinished(const QPoint &globalPos);

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor ink = m_hover || m_down ? sp::ink() : sp::muted();
    if (m_kind == Kind::Move) {
      QPainterPath bg;
      bg.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5),
                        UiScale::dp(6), UiScale::dp(6));
      QColor fill = sp::card();
      if (m_hover || m_down)
        fill = sp::hover();
      p.fillPath(bg, fill);
      p.setPen(Qt::NoPen);
      p.setBrush(ink);
      const qreal unit = UiScale::dp(10) / 10.0;
      const qreal r = 1.6 * unit;
      const qreal cx = width() / 2.0;
      const qreal cy = height() / 2.0;
      const qreal dx = 3.5 * unit;
      const qreal dy = 5.0 * unit;
      for (int c = -1; c <= 1; c += 2)
        for (int row = -1; row <= 1; ++row)
          p.drawEllipse(QPointF(cx + c * dx, cy + row * dy), r, r);
    } else {
      QPen pen(ink, UiScale::dp(2), Qt::SolidLine, Qt::RoundCap);
      p.setPen(pen);
      const qreal w = width();
      const qreal h = height();
      const qreal pad = UiScale::dp(5);
      p.drawLine(QPointF(w - pad, h - pad - UiScale::dp(9)),
                 QPointF(w - pad - UiScale::dp(9), h - pad));
      p.drawLine(QPointF(w - pad, h - pad - UiScale::dp(4)),
                 QPointF(w - pad - UiScale::dp(4), h - pad));
    }
  }
  void enterEvent(QEnterEvent *) override {
    m_hover = true;
    update();
  }
  void leaveEvent(QEvent *) override {
    m_hover = false;
    update();
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    m_down = true;
    if (m_kind == Kind::Move)
      setCursor(Qt::ClosedHandCursor);
    emit dragStarted(e->globalPosition().toPoint());
    e->accept();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (m_down)
      emit dragMoved(e->globalPosition().toPoint());
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (!m_down || e->button() != Qt::LeftButton)
      return;
    m_down = false;
    if (m_kind == Kind::Move)
      setCursor(Qt::OpenHandCursor);
    update();
    emit dragFinished(e->globalPosition().toPoint());
  }

private:
  Kind m_kind;
  bool m_hover{false};
  bool m_down{false};
};

/// Soft snap target — same language as DashSnapGhost (solid fill + accent rim).
class StrukturSnapGhost : public QWidget {
public:
  explicit StrukturSnapGhost(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    hide();
  }
  void showAt(const QRect &r) {
    setGeometry(r);
    show();
    raise();
    update();
  }
  void clear() { hide(); }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QColor pen = NoteChrome::accent();
    pen.setAlpha(170);
    QColor brush = NoteChrome::accent();
    brush.setAlpha(42);
    p.setPen(QPen(pen, 2));
    p.setBrush(brush);
    p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), UiScale::dp(14),
                      UiScale::dp(14));
  }
};

/// Notion/Dashboard-style embed board: 4 columns across the page, cards snap
/// to cells, dragging pushes colliding cards down, the grid grows as needed.
class StrukturEmbedGrid : public QWidget {
  Q_OBJECT
public:
  explicit StrukturEmbedGrid(QWidget *parent = nullptr) : QWidget(parent) {
    setObjectName(QStringLiteral("StrukturEmbedGrid"));
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_ghost = new StrukturSnapGhost(this);

    m_longPress = new QTimer(this);
    m_longPress->setSingleShot(true);
    m_longPress->setInterval(380);
    connect(m_longPress, &QTimer::timeout, this, [this]() {
      if (m_pressIndex < 0 || m_pressIndex >= m_cards.size())
        return;
      m_hover = m_pressIndex;
      m_gripsPinned = true;
      showGripsFor(m_hover);
    });

    m_moveGrip = new GridGrip(GridGrip::Kind::Move, this);
    m_sizeGrip = new GridGrip(GridGrip::Kind::Resize, this);
    connect(m_moveGrip, &GridGrip::dragStarted, this,
            [this](const QPoint &g) { beginInteraction(false, g); });
    connect(m_moveGrip, &GridGrip::dragMoved, this,
            [this](const QPoint &g) { updateInteraction(g); });
    connect(m_moveGrip, &GridGrip::dragFinished, this,
            [this](const QPoint &) { endInteraction(); });
    connect(m_sizeGrip, &GridGrip::dragStarted, this,
            [this](const QPoint &g) { beginInteraction(true, g); });
    connect(m_sizeGrip, &GridGrip::dragMoved, this,
            [this](const QPoint &g) { updateInteraction(g); });
    connect(m_sizeGrip, &GridGrip::dragFinished, this,
            [this](const QPoint &) { endInteraction(); });
    setMouseTracking(true);
  }

  static int gap() { return UiScale::dp(12); }
  static int rowHeight() { return UiScale::dp(150); }

  QList<StrukturEmbedWidget *> embeds() const {
    QList<StrukturEmbedWidget *> out;
    for (const Card &c : m_cards)
      out.append(c.widget);
    return out;
  }

  int count() const { return m_cards.size(); }

  QVector<StrukturGridItem> items() const {
    QVector<StrukturGridItem> out;
    for (const Card &c : m_cards) {
      StrukturGridItem it = c.item;
      if (c.widget)
        it.embed = c.widget->embed();
      out.append(it);
    }
    return out;
  }

  int indexOf(const StrukturEmbedWidget *w) const {
    for (int i = 0; i < m_cards.size(); ++i)
      if (m_cards[i].widget == w)
        return i;
    return -1;
  }

  StrukturEmbedWidget *embedAt(int index) const {
    return (index >= 0 && index < m_cards.size()) ? m_cards[index].widget
                                                  : nullptr;
  }

  /// Adds a card; the grid takes ownership of the widget.
  void addCard(StrukturEmbedWidget *w, const StrukturGridItem &item) {
    if (!w)
      return;
    w->setParent(this);
    Card c;
    c.widget = w;
    c.item = item;
    StrukturGrid::clampItem(c.item);
    m_cards.append(c);
    w->installEventFilter(this);
    connect(w, &StrukturEmbedWidget::spanRequested, this,
            [this, w](int span) { setSpan(indexOf(w), span); });
    connect(w, &StrukturEmbedWidget::removeRequested, this,
            [this, w]() { removeCard(indexOf(w)); });
    w->setActiveSpan(c.item.colSpan);
    w->show();
    QVector<StrukturGridItem> its = currentItems();
    StrukturGrid::resolve(its, m_cards.size() - 1);
    applyItems(its, false);
    m_moveGrip->raise();
    m_sizeGrip->raise();
  }

  /// First free cell for a new card of `colSpan` (fills holes before growing).
  StrukturGridItem suggestSlot(int colSpan, int rowSpan) const {
    StrukturGridItem probe;
    probe.colSpan = colSpan;
    probe.rowSpan = rowSpan;
    const QVector<StrukturGridItem> its = currentItems();
    const int rows = StrukturGrid::rowCount(its);
    for (int r = 0; r <= rows; ++r) {
      for (int c = 0; c + colSpan <= StrukturGrid::kColumns; ++c) {
        probe.row = r;
        probe.col = c;
        bool free = true;
        for (const StrukturGridItem &o : its)
          if (StrukturGrid::overlaps(probe, o)) {
            free = false;
            break;
          }
        if (free)
          return probe;
      }
    }
    probe.row = rows;
    probe.col = 0;
    return probe;
  }

  void flash(int index) {
    if (auto *w = embedAt(index))
      w->flashHighlight();
  }

  void refreshPreviews() {
    for (const Card &c : m_cards)
      if (c.widget)
        c.widget->refreshPreview();
  }

  void removeCard(int index) {
    if (index < 0 || index >= m_cards.size())
      return;
    StrukturEmbedWidget *w = m_cards[index].widget;
    m_cards.removeAt(index);
    if (w) {
      w->hide();
      w->deleteLater();
    }
    m_hover = -1;
    m_moveGrip->hide();
    m_sizeGrip->hide();
    if (m_cards.isEmpty()) {
      setFixedHeight(0);
      hide();
      emit emptied();
      emit layoutChanged();
      return;
    }
    QVector<StrukturGridItem> its = currentItems();
    StrukturGrid::resolve(its);
    applyItems(its, true);
    emit layoutChanged();
  }

signals:
  void layoutChanged();
  void emptied();

protected:
  void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);
    if (!m_active)
      applyItems(currentItems(), false);
  }

  void paintEvent(QPaintEvent *e) override {
    QWidget::paintEvent(e);
    if (!m_active)
      return;
    // Dotted cell raster while moving/resizing.
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QColor dot = sp::muted();
    dot.setAlpha(110);
    QPen pen(dot, 1, Qt::DotLine);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const int rows = qMax(1, (height() + gap()) / (rowHeight() + gap()));
    for (int r = 0; r < rows; ++r)
      for (int c = 0; c < StrukturGrid::kColumns; ++c) {
        StrukturGridItem cell;
        cell.col = c;
        cell.row = r;
        cell.colSpan = 1;
        cell.rowSpan = 1;
        p.drawRoundedRect(QRectF(cellRect(cell)).adjusted(0.5, 0.5, -0.5, -0.5),
                          UiScale::dp(10), UiScale::dp(10));
      }
  }

  void leaveEvent(QEvent *e) override {
    QWidget::leaveEvent(e);
    if (!m_active) {
      m_gripsPinned = false;
      QTimer::singleShot(0, this, [this]() { syncHover(); });
    }
  }

  void mousePressEvent(QMouseEvent *e) override {
    // Empty cell tap clears touch-pinned grips.
    if (e->button() == Qt::LeftButton && m_gripsPinned) {
      m_gripsPinned = false;
      m_hover = -1;
      showGripsFor(-1);
    }
    QWidget::mousePressEvent(e);
  }

  bool eventFilter(QObject *obj, QEvent *ev) override {
    auto *card = qobject_cast<StrukturEmbedWidget *>(obj);
    if (!card)
      return QWidget::eventFilter(obj, ev);

    if (ev->type() == QEvent::Enter || ev->type() == QEvent::Leave) {
      if (!m_active)
        QTimer::singleShot(0, this, [this]() { syncHover(); });
    } else if (ev->type() == QEvent::MouseButtonPress) {
      auto *me = static_cast<QMouseEvent *>(ev);
      if (me->button() == Qt::LeftButton) {
        m_pressIndex = indexOf(card);
        m_pressPos = me->globalPosition().toPoint();
        if (m_longPress)
          m_longPress->start();
      }
    } else if (ev->type() == QEvent::MouseMove) {
      auto *me = static_cast<QMouseEvent *>(ev);
      if (m_longPress && m_longPress->isActive()) {
        const QPoint d = me->globalPosition().toPoint() - m_pressPos;
        if (d.manhattanLength() > UiScale::dp(10))
          m_longPress->stop();
      }
    } else if (ev->type() == QEvent::MouseButtonRelease) {
      if (m_longPress)
        m_longPress->stop();
      // Tap elsewhere clears a touch-pinned grip so the card stays openable.
      if (!m_active && m_gripsPinned) {
        const int idx = indexOf(card);
        if (idx != m_hover)
          m_gripsPinned = false;
      }
    }
    return QWidget::eventFilter(obj, ev);
  }

private:
  struct Card {
    StrukturEmbedWidget *widget{nullptr};
    StrukturGridItem item;
  };

  int columnWidth() const {
    return qMax(UiScale::dp(40),
                (width() - (StrukturGrid::kColumns - 1) * gap()) /
                    StrukturGrid::kColumns);
  }

  QRect cellRect(const StrukturGridItem &it) const {
    const int cw = columnWidth();
    const int x = it.col * (cw + gap());
    const int y = it.row * (rowHeight() + gap());
    int w = it.colSpan * cw + (it.colSpan - 1) * gap();
    if (it.col + it.colSpan >= StrukturGrid::kColumns)
      w = width() - x; // absorb rounding at the right edge
    const int h = it.rowSpan * rowHeight() + (it.rowSpan - 1) * gap();
    return QRect(x, y, qMax(1, w), h);
  }

  QVector<StrukturGridItem> currentItems() const {
    QVector<StrukturGridItem> out;
    for (const Card &c : m_cards)
      out.append(c.item);
    return out;
  }

  int heightForRows(int rows) const {
    return rows <= 0 ? 0 : rows * rowHeight() + (rows - 1) * gap();
  }

  /// Moves every card (except the one under the pointer) to `its`.
  void applyItems(const QVector<StrukturGridItem> &its, bool animate,
                  int skip = -1) {
    for (int i = 0; i < m_cards.size() && i < its.size(); ++i) {
      m_cards[i].item = its[i];
      StrukturEmbedWidget *w = m_cards[i].widget;
      if (!w || i == skip)
        continue;
      const QRect target = cellRect(its[i]);
      QPropertyAnimation *running = nullptr;
      const auto anims = w->findChildren<QPropertyAnimation *>(
          QStringLiteral("gridMove"), Qt::FindDirectChildrenOnly);
      for (QPropertyAnimation *a : anims)
        if (a->state() == QAbstractAnimation::Running)
          running = a;
      if (running && running->endValue().toRect() == target && animate)
        continue;
      if (running) {
        running->setObjectName(QString());
        running->stop();
      }
      if (!animate || !isVisible()) {
        w->setGeometry(target);
        continue;
      }
      if (w->geometry() == target)
        continue;
      auto *anim = new QPropertyAnimation(w, "geometry", w);
      anim->setObjectName(QStringLiteral("gridMove"));
      anim->setDuration(BlopMotion::kFast);
      anim->setEasingCurve(BlopMotion::kEaseStandard);
      anim->setStartValue(w->geometry());
      anim->setEndValue(target);
      anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
    int rows = StrukturGrid::rowCount(its);
    if (m_active)
      rows += 1; // room to drop below the last row
    setFixedHeight(qMax(heightForRows(1), heightForRows(rows)));
  }

  void showGripsFor(int hit) {
    if (hit < 0 || hit >= m_cards.size() || !m_cards[hit].widget) {
      m_moveGrip->hide();
      m_sizeGrip->hide();
      return;
    }
    const QRect r = m_cards[hit].widget->geometry();
    m_moveGrip->move(r.left() + UiScale::dp(8), r.top() + UiScale::dp(7));
    m_sizeGrip->move(r.right() - m_sizeGrip->width() - UiScale::dp(2),
                     r.bottom() - m_sizeGrip->height() - UiScale::dp(2));
    m_moveGrip->show();
    m_sizeGrip->show();
    m_moveGrip->raise();
    m_sizeGrip->raise();
  }

  void syncHover() {
    if (m_active)
      return;
    if (m_gripsPinned && m_hover >= 0 && m_hover < m_cards.size()) {
      showGripsFor(m_hover);
      return;
    }
    const QPoint local = mapFromGlobal(QCursor::pos());
    int hit = -1;
    if (rect().contains(local)) {
      for (int i = 0; i < m_cards.size(); ++i)
        if (m_cards[i].widget &&
            m_cards[i].widget->geometry().adjusted(-4, -4, 4, 4).contains(local)) {
          hit = i;
          break;
        }
    }
    m_hover = hit;
    if (hit < 0) {
      m_moveGrip->hide();
      m_sizeGrip->hide();
      return;
    }
    showGripsFor(hit);
  }

  QScrollArea *scrollArea() const {
    for (QWidget *p = parentWidget(); p; p = p->parentWidget())
      if (auto *sa = qobject_cast<QScrollArea *>(p))
        return sa;
    return nullptr;
  }

  void autoScroll(const QPoint &globalPos) {
    QScrollArea *sa = scrollArea();
    if (!sa)
      return;
    const QPoint vp = sa->viewport()->mapFromGlobal(globalPos);
    const int edge = UiScale::dp(48);
    QScrollBar *bar = sa->verticalScrollBar();
    if (vp.y() < edge)
      bar->setValue(bar->value() - UiScale::dp(14));
    else if (vp.y() > sa->viewport()->height() - edge)
      bar->setValue(bar->value() + UiScale::dp(14));
  }

  void beginInteraction(bool resize, const QPoint &globalPos) {
    if (m_hover < 0 || m_hover >= m_cards.size())
      return;
    if (m_longPress)
      m_longPress->stop();
    m_gripsPinned = false;
    m_active = true;
    m_resizing = resize;
    m_dragIndex = m_hover;
    StrukturEmbedWidget *w = m_cards[m_dragIndex].widget;
    m_pressOffset = w->mapFromGlobal(globalPos);
    m_preview = currentItems();
    w->raise();
    m_ghost->showAt(cellRect(m_cards[m_dragIndex].item));
    m_ghost->stackUnder(w);
    (m_resizing ? m_moveGrip : m_sizeGrip)->hide();
    applyItems(m_preview, false, m_dragIndex);
    update();
  }

  void updateInteraction(const QPoint &globalPos) {
    if (!m_active || m_dragIndex < 0)
      return;
    autoScroll(globalPos);
    StrukturEmbedWidget *w = m_cards[m_dragIndex].widget;
    const QPoint local = mapFromGlobal(globalPos);
    const int cw = columnWidth();
    const int stepX = cw + gap();
    const int stepY = rowHeight() + gap();
    QVector<StrukturGridItem> its = currentItemsFrom(m_preview);
    StrukturGridItem &it = its[m_dragIndex];

    if (!m_resizing) {
      QPoint topLeft = local - m_pressOffset;
      topLeft.setX(qBound(0, topLeft.x(), qMax(0, width() - w->width())));
      topLeft.setY(qMax(0, topLeft.y()));
      w->move(topLeft);
      it.col = qBound(0, qRound(double(topLeft.x()) / stepX),
                      StrukturGrid::kColumns - it.colSpan);
      it.row = qMax(0, qRound(double(topLeft.y()) / stepY));
      m_moveGrip->move(topLeft + QPoint(UiScale::dp(8), UiScale::dp(7)));
    } else {
      const QRect base = cellRect(it);
      const int freeW = qBound(cw / 2, local.x() - base.left(),
                               width() - base.left());
      const int freeH = qBound(rowHeight() / 2, local.y() - base.top(),
                               heightForRows(StrukturGrid::kMaxRowSpan));
      w->resize(freeW, freeH);
      it.colSpan = qBound(1, qRound(double(freeW + gap()) / stepX),
                          StrukturGrid::kColumns - it.col);
      it.rowSpan = qBound(1, qRound(double(freeH + gap()) / stepY),
                          StrukturGrid::kMaxRowSpan);
      m_sizeGrip->move(base.left() + freeW - m_sizeGrip->width() - UiScale::dp(2),
                       base.top() + freeH - m_sizeGrip->height() - UiScale::dp(2));
    }
    StrukturGrid::resolve(its, m_dragIndex);
    m_pending = its;
    const QRect ghost = cellRect(its[m_dragIndex]);
    if (m_ghost->geometry() != ghost)
      m_ghost->showAt(ghost);
    m_ghost->stackUnder(w);
    applyItems(its, true, m_dragIndex);
    // Keep the grid tall enough for the card following the pointer.
    const int needed = w->geometry().bottom() + gap();
    if (needed > height())
      setFixedHeight(needed);
    update();
  }

  QVector<StrukturGridItem> currentItemsFrom(
      const QVector<StrukturGridItem> &base) const {
    QVector<StrukturGridItem> its = base;
    if (its.size() != m_cards.size())
      its = currentItems();
    return its;
  }

  void endInteraction() {
    if (!m_active)
      return;
    const int idx = m_dragIndex;
    const QVector<StrukturGridItem> finalItems =
        m_pending.size() == m_cards.size() ? m_pending : currentItems();
    m_active = false;
    m_resizing = false;
    m_dragIndex = -1;
    m_pending.clear();
    m_preview.clear();
    m_ghost->clear();
    applyItems(finalItems, true);
    if (StrukturEmbedWidget *w = embedAt(idx))
      w->setActiveSpan(m_cards[idx].item.colSpan);
    update();
    QTimer::singleShot(BlopMotion::kFast + 20, this, [this]() { syncHover(); });
    emit layoutChanged();
  }

  void setSpan(int index, int span) {
    if (index < 0 || index >= m_cards.size())
      return;
    QVector<StrukturGridItem> its = currentItems();
    StrukturGridItem &it = its[index];
    it.colSpan = qBound(1, span, StrukturGrid::kColumns);
    if (it.col + it.colSpan > StrukturGrid::kColumns)
      it.col = StrukturGrid::kColumns - it.colSpan;
    StrukturGrid::resolve(its, index);
    applyItems(its, true);
    if (StrukturEmbedWidget *w = embedAt(index))
      w->setActiveSpan(its[index].colSpan);
    QTimer::singleShot(BlopMotion::kFast + 20, this, [this]() { syncHover(); });
    emit layoutChanged();
  }

  QVector<Card> m_cards;
  StrukturSnapGhost *m_ghost{nullptr};
  GridGrip *m_moveGrip{nullptr};
  GridGrip *m_sizeGrip{nullptr};
  QTimer *m_longPress{nullptr};
  int m_hover{-1};
  int m_pressIndex{-1};
  QPoint m_pressPos;
  bool m_gripsPinned{false};
  bool m_active{false};
  bool m_resizing{false};
  int m_dragIndex{-1};
  QPoint m_pressOffset;
  QVector<StrukturGridItem> m_preview;
  QVector<StrukturGridItem> m_pending;
};

} // namespace struktur_detail

using struktur_detail::BlockGrip;
using struktur_detail::NotionTextEdit;
using struktur_detail::RowHoverWatch;
using struktur_detail::StrukturEmbedGrid;
using struktur_detail::StrukturEmbedWidget;
using struktur_detail::fadeGutterButton;

static NotionTextEdit *paragraphEdit(QWidget *row) {
  if (!row)
    return nullptr;
  if (auto *edit = qobject_cast<NotionTextEdit *>(row))
    return edit;
  return row->findChild<NotionTextEdit *>(QStringLiteral("StrukturParagraph"),
                                          Qt::FindDirectChildrenOnly);
}

static bool focusEdit(NotionTextEdit *edit, bool cursorAtEnd) {
  if (!edit || edit->isHidden())
    return false;
  edit->setFocus(Qt::OtherFocusReason);
  QTextCursor c = edit->textCursor();
  c.movePosition(cursorAtEnd ? QTextCursor::End : QTextCursor::Start);
  edit->setTextCursor(c);
  return true;
}

StrukturNoteEditor::StrukturNoteEditor(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("StrukturNoteEditor"));
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  m_scroll = new QScrollArea(this);
  m_scroll->setWidgetResizable(true);
  m_scroll->setFrameShape(QFrame::NoFrame);

  auto *pageWrap = new QWidget;
  pageWrap->setObjectName(QStringLiteral("StrukturPageWrap"));
  pageWrap->setAttribute(Qt::WA_StyledBackground, true);
  auto *wrapLay = new QHBoxLayout(pageWrap);
  // Word/Notion look: the document floats as a centered paper sheet on a
  // slightly darker canvas instead of filling the window edge to edge.
  wrapLay->setContentsMargins(UiScale::dp(28), UiScale::dp(36), UiScale::dp(28),
                              UiScale::dp(140));
  wrapLay->addStretch(1);

  m_sheet = new QFrame(pageWrap);
  m_sheet->setObjectName(QStringLiteral("StrukturSheet"));
  m_sheet->setAttribute(Qt::WA_StyledBackground, true);
  m_sheet->setMaximumWidth(UiScale::dp(960));
  m_sheet->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  auto *sheetLay = new QVBoxLayout(m_sheet);
  sheetLay->setContentsMargins(UiScale::dp(76), UiScale::dp(56),
                               UiScale::dp(76), UiScale::dp(110));
  sheetLay->setSpacing(0);

  m_host = new QWidget(m_sheet);
  m_host->setObjectName(QStringLiteral("StrukturHost"));
  m_host->setAttribute(Qt::WA_StyledBackground, true);
  auto *column = new QVBoxLayout(m_host);
  column->setContentsMargins(0, 0, 0, UiScale::dp(24));
  column->setSpacing(UiScale::dp(2));

  const int titlePadLeft =
      UiScale::dp(40) + UiScale::dp(4) + UiScale::dp(40) + UiScale::dp(4);
  m_titleEdit = new QLineEdit(m_host);
  m_titleEdit->setObjectName(QStringLiteral("StrukturDocTitle"));
  m_titleEdit->setFrame(false);
  m_titleEdit->setPlaceholderText(QStringLiteral("Ohne Titel"));
  QFont titleFont = m_titleEdit->font();
  titleFont.setPixelSize(UiScale::dp(34));
  titleFont.setWeight(QFont::Bold);
  m_titleEdit->setFont(titleFont);
  m_titleEdit->setMinimumHeight(UiScale::dp(58));
  m_titleEdit->setProperty("titlePadLeft", titlePadLeft);
  column->addWidget(m_titleEdit);
  connect(m_titleEdit, &QLineEdit::textChanged, this,
          [this](const QString &) { scheduleSave(); });
  connect(m_titleEdit, &QLineEdit::returnPressed, this,
          [this]() { focusFirstParagraph(); });

  auto *blocksHost = new QWidget(m_host);
  blocksHost->setObjectName(QStringLiteral("StrukturBlocks"));
  blocksHost->setAttribute(Qt::WA_StyledBackground, true);
  m_blocksLay = new QVBoxLayout(blocksHost);
  m_blocksLay->setContentsMargins(0, UiScale::dp(28), 0, 0);
  m_blocksLay->setSpacing(UiScale::dp(10));
  m_blocksLay->addStretch(1);
  column->addWidget(blocksHost);
  sheetLay->addWidget(m_host);
  // Stretch factor ≫ side spacers: the sheet fills free space up to its
  // maximum width, the spacers only split what is left (keeps it centered).
  wrapLay->addWidget(m_sheet, 20);
  wrapLay->addStretch(1);

  m_scroll->setWidget(pageWrap);
  root->addWidget(m_scroll, 1);

  // When the sheet width changes, wrapped paragraphs need fresh heights.
  m_sheet->installEventFilter(this);
  m_host->installEventFilter(this);
  pageWrap->installEventFilter(this);
  if (m_scroll && m_scroll->viewport())
    m_scroll->viewport()->installEventFilter(this);

  m_saveTimer = new QTimer(this);
  m_saveTimer->setSingleShot(true);
  m_saveTimer->setInterval(500);
  connect(m_saveTimer, &QTimer::timeout, this, &StrukturNoteEditor::saveNow);

  applyThemeStyles();
  connect(&BlopTheme::instance(), &BlopTheme::themeChanged, this, [this]() {
    applyThemeStyles();
    if (m_path.isEmpty())
      return;
    // Block widgets bake colors into their QSS — rebuild from the saved doc.
    saveNow();
    const bool wasLoading = m_loading;
    m_loading = true;
    rebuildUiFromDoc();
    m_loading = wasLoading;
  });
}

void StrukturNoteEditor::applyThemeStyles() {
  const QString page = sp::hex(sp::page());
  const QString canvas = sp::hex(sp::canvas());
  setStyleSheet(
      QStringLiteral("QWidget#StrukturNoteEditor { background: %1; }")
          .arg(canvas));
  if (m_scroll) {
    QColor thumb = sp::muted();
    thumb.setAlpha(70);
    QColor thumbHover = sp::muted();
    thumbHover.setAlpha(140);
    m_scroll->setStyleSheet(QStringLiteral(
        "QScrollArea { background: %1; border: none; }"
        "QScrollArea > QWidget > QWidget { background: %1; }"
        "QScrollBar:vertical {"
        "  background: transparent; width: 10px; margin: 4px 2px 4px 2px;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: %2; border-radius: 4px; min-height: 40px;"
        "}"
        "QScrollBar::handle:vertical:hover { background: %3; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "  height: 0; border: none; background: none;"
        "}"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
        "  background: none;"
        "}")
                                .arg(canvas, thumb.name(QColor::HexArgb),
                                     thumbHover.name(QColor::HexArgb)));
  }
  if (auto *wrap = findChild<QWidget *>(QStringLiteral("StrukturPageWrap")))
    wrap->setStyleSheet(
        QStringLiteral("QWidget#StrukturPageWrap { background: %1; }")
            .arg(canvas));
  if (m_sheet) {
    m_sheet->setStyleSheet(QStringLiteral(
        "QFrame#StrukturSheet {"
        "  background: %1; border: 1px solid %2; border-radius: 16px;"
        "}")
                               .arg(page, sp::sheetBorder()));
    auto *shadow = new QGraphicsDropShadowEffect(m_sheet);
    shadow->setBlurRadius(UiScale::dp(34));
    shadow->setOffset(0, UiScale::dp(5));
    shadow->setColor(sp::sheetShadow());
    m_sheet->setGraphicsEffect(shadow);
  }
  if (m_host)
    m_host->setStyleSheet(QStringLiteral(
        "QWidget#StrukturHost { background: transparent; border: none; }"));
  if (auto *blocks = findChild<QWidget *>(QStringLiteral("StrukturBlocks")))
    blocks->setStyleSheet(QStringLiteral(
        "QWidget#StrukturBlocks, QWidget#StrukturParagraphRow,"
        "QWidget#StrukturKindGutter, QWidget#StrukturGutterBtns,"
        "QWidget#StrukturDivider,"
        "QWidget#StrukturEmbed,"
        "QWidget#StrukturEmbedGrid { background: transparent; }"
        "QWidget#StrukturParagraphRow[hover=\"true\"] {"
        "  background: %1; border-radius: %2px;"
        "}")
                              .arg([&]() {
                                QColor wash = sp::hover();
                                wash.setAlpha(sp::dark() ? 120 : 70);
                                return wash.name(QColor::HexArgb);
                              }())
                              .arg(UiScale::dp(8)));
  if (m_titleEdit) {
    m_titleEdit->setStyleSheet(
        QStringLiteral("QLineEdit#StrukturDocTitle {"
                       "  background: transparent; border: none; color: %1;"
                       "  padding: 2px 2px 10px %2px;"
                       "  selection-background-color: %3;"
                       "}"
                       "QLineEdit#StrukturDocTitle:focus { border: none; }")
            .arg(sp::hex(sp::ink()),
                 QString::number(m_titleEdit->property("titlePadLeft").toInt()),
                 sp::selection().name(QColor::HexArgb)));
  }
}

QString StrukturNoteEditor::displayTitle() const {
  const QString t = m_titleEdit ? m_titleEdit->text().trimmed() : QString();
  if (!t.isEmpty())
    return t;
  return QFileInfo(m_path).completeBaseName();
}

void StrukturNoteEditor::loadDocument(const QString &path) {
  m_path = path;
  m_loading = true;
  if (!StrukturDocument::load(path, m_doc))
    m_doc = StrukturDocument::createEmpty(QFileInfo(path).completeBaseName());
  if (m_titleEdit) {
    m_titleEdit->blockSignals(true);
    m_titleEdit->setText(m_doc.title.isEmpty()
                             ? QFileInfo(path).completeBaseName()
                             : m_doc.title);
    // QLineEdit scrolls horizontally to the end on overflow — pin it back to
    // the start so the document title reads from the left.
    m_titleEdit->setCursorPosition(0);
    m_titleEdit->blockSignals(false);
  }
  rebuildUiFromDoc();
  m_loading = false;
  QTimer::singleShot(0, this, [this]() { focusForEditing(); });
}

void StrukturNoteEditor::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  refreshAllEmbeds();
  QTimer::singleShot(0, this, [this]() {
    QWidget *f = QApplication::focusWidget();
    if (!f || (f != this && !isAncestorOf(f)))
      focusForEditing();
  });
}

bool StrukturNoteEditor::eventFilter(QObject *watched, QEvent *event) {
  if (watched == m_sheet && event->type() == QEvent::Resize && m_blocksLay) {
    // Width change → wrapped paragraphs need fresh heights.
    for (int i = 0; i < m_blocksLay->count(); ++i)
      if (auto *edit = paragraphEdit(blockWidgetAt(i)))
        edit->updateHeight();
  }
  if (event->type() == QEvent::MouseButtonPress) {
    auto *me = static_cast<QMouseEvent *>(event);
    if (me->button() == Qt::LeftButton) {
      QWidget *hit = QApplication::widgetAt(me->globalPosition().toPoint());
      const bool typingTarget =
          hit && (qobject_cast<QPlainTextEdit *>(hit) ||
                  qobject_cast<QLineEdit *>(hit) ||
                  qobject_cast<QPushButton *>(hit));
      if (!typingTarget && hit && (hit == this || isAncestorOf(hit)))
        focusLastParagraph();
    }
  }
  return QWidget::eventFilter(watched, event);
}

void StrukturNoteEditor::revealBlock(int blockIndex) {
  QWidget *w = blockWidgetAt(blockIndex);
  if (!w || !m_scroll)
    return;
  QPointer<QWidget> target = w;
  const int item = (blockIndex == m_lastOpenedEmbed) ? m_lastOpenedGridItem : -1;
  QTimer::singleShot(0, this, [this, target, item]() {
    if (!target || !m_scroll)
      return;
    auto *grid = qobject_cast<StrukturEmbedGrid *>(target.data());
    if (!grid) {
      m_scroll->ensureWidgetVisible(target, 0, UiScale::dp(48));
      return;
    }
    if (StrukturEmbedWidget *card = grid->embedAt(item)) {
      m_scroll->ensureWidgetVisible(card, 0, UiScale::dp(48));
      grid->flash(item);
      return;
    }
    m_scroll->ensureWidgetVisible(grid, 0, UiScale::dp(48));
    for (int i = 0; i < grid->count(); ++i)
      grid->flash(i);
  });
}

void StrukturNoteEditor::revealLastOpenedEmbed() {
  if (m_lastOpenedEmbed >= 0)
    revealBlock(m_lastOpenedEmbed);
}

void StrukturNoteEditor::refreshAllEmbeds() {
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QLayoutItem *it = m_blocksLay->itemAt(i);
    if (!it || !it->widget())
      continue;
    if (auto *grid = qobject_cast<StrukturEmbedGrid *>(it->widget()))
      grid->refreshPreviews();
  }
}

void StrukturNoteEditor::scheduleSave() {
  if (m_loading)
    return;
  emit documentModified();
  m_saveTimer->start();
}

void StrukturNoteEditor::harvestIntoDoc() {
  if (m_titleEdit)
    m_doc.title = m_titleEdit->text();
  QVector<StrukturBlock> blocks;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QLayoutItem *it = m_blocksLay->itemAt(i);
    if (!it || !it->widget())
      continue;
    QWidget *w = it->widget();
    if (auto *grid = qobject_cast<StrukturEmbedGrid *>(w)) {
      StrukturBlock b;
      b.type = StrukturBlock::Type::EmbedGrid;
      b.items = grid->items();
      if (!b.items.isEmpty())
        blocks.append(b);
      continue;
    }
    if (NotionTextEdit *edit = paragraphEdit(w)) {
      StrukturBlock b;
      b.type = StrukturBlock::Type::Paragraph;
      b.paragraph.text = edit->toPlainText();
      b.paragraph.kind = w->property("blockKind").toString();
      blocks.append(b);
    }
  }
  if (blocks.isEmpty()) {
    StrukturBlock b;
    b.type = StrukturBlock::Type::Paragraph;
    blocks.append(b);
  }
  m_doc.blocks = blocks;
}

void StrukturNoteEditor::saveNow() {
  if (m_path.isEmpty())
    return;
  harvestIntoDoc();
  StrukturDocument::save(m_doc, m_path);
}

int StrukturNoteEditor::blockIndexOfWidget(QWidget *w) const {
  if (!w || !m_blocksLay)
    return -1;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QLayoutItem *it = m_blocksLay->itemAt(i);
    if (it && it->widget() == w)
      return i;
  }
  return -1;
}

QWidget *StrukturNoteEditor::blockWidgetAt(int index) const {
  if (!m_blocksLay || index < 0 || index >= m_blocksLay->count())
    return nullptr;
  QLayoutItem *it = m_blocksLay->itemAt(index);
  return it ? it->widget() : nullptr;
}

int StrukturNoteEditor::insertIndex(int desired) const {
  if (!m_blocksLay)
    return 0;
  int stretchAt = m_blocksLay->count();
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QLayoutItem *it = m_blocksLay->itemAt(i);
    if (it && it->spacerItem() && !it->widget()) {
      stretchAt = i;
      break;
    }
  }
  if (desired < 0)
    desired = stretchAt;
  return qBound(0, desired, stretchAt);
}

void StrukturNoteEditor::wireParagraphRow(QWidget *row, QPlainTextEdit *plain) {
  auto *edit = static_cast<NotionTextEdit *>(plain);
  connect(edit, &QPlainTextEdit::textChanged, this, [this, row, edit]() {
    edit->updateHeight();
    scheduleSave();
    if (auto *chips =
            row->findChild<QWidget *>(QStringLiteral("StrukturEmptyActions")))
      chips->hide();
  });
  connect(edit, &NotionTextEdit::enterPressed, this,
          [this, row, edit](int cursorPos) {
            const QString full = edit->toPlainText();
            const QString kind = edit->blockKind();
            const bool listKind = kind == QLatin1String("bullet") ||
                                  kind == QLatin1String("num") ||
                                  kind == QLatin1String("todo") ||
                                  kind == QLatin1String("todo_done");
            // Enter on an empty list item ends the list (Notion).
            if (listKind && full.trimmed().isEmpty()) {
              applyRowKind(row, QString());
              return;
            }
            const int pos = qBound(0, cursorPos, full.size());
            const QString before = full.left(pos);
            const QString after = full.mid(pos);
            edit->setPlainText(before);
            edit->applyLineSpacing();
            edit->updateHeight();
            const int idx = blockIndexOfWidget(row);
            QString nextKind;
            if (kind == QLatin1String("bullet") ||
                kind == QLatin1String("num"))
              nextKind = kind;
            else if (listKind)
              nextKind = QStringLiteral("todo");
            insertParagraphAfter(idx, after, nextKind);
          });
  connect(edit, &NotionTextEdit::backspaceOnEmpty, this, [this, row, edit]() {
    // First Backspace strips the block style, the second removes the row.
    if (!edit->blockKind().isEmpty()) {
      applyRowKind(row, QString());
      return;
    }
    removeEmptyParagraph(row);
  });
  connect(edit, &NotionTextEdit::kindShortcut, this,
          [this, row](const QString &kind) { applyRowKind(row, kind); });
  connect(edit, &NotionTextEdit::navigateBlock, this,
          [this, row](int direction) { focusSiblingParagraph(row, direction); });
  connect(edit, &NotionTextEdit::slashCommandRequested, this, [this, row, edit]() {
    // Enter has just opened a new line. Measure that line before placing
    // the menu, otherwise the caret rect still describes the previous line
    // and the menu covers the line being edited.
    edit->updateHeight();
    edit->ensureCursorVisible();
    const QRect caret = edit->cursorRect();
    const QRect lineLocal(0, caret.top() - UiScale::dp(3), edit->width(),
                          caret.height() + UiScale::dp(6));
    const QRect line =
        QRect(edit->mapToGlobal(lineLocal.topLeft()), lineLocal.size());
    const QPoint anchor = edit->mapToGlobal(
        QPoint(caret.left(), lineLocal.bottom() + UiScale::dp(8)));
    showInsertMenuAt(blockIndexOfWidget(row), anchor, line);
  });
  if (auto *btn =
          row->findChild<QPushButton *>(QStringLiteral("StrukturLinePlus"))) {
    connect(btn, &QPushButton::clicked, this, [this, row, btn]() {
      showInsertMenuAt(blockIndexOfWidget(row),
                       btn->mapToGlobal(QPoint(0, btn->height())));
    });
    connect(edit, &NotionTextEdit::focusedChanged, btn, [btn](bool on) {
      btn->setProperty("editFocus", on);
      fadeGutterButton(btn, btn->property("rowHover").toBool());
    });
  }
  if (auto *grip =
          row->findChild<BlockGrip *>(QStringLiteral("StrukturBlockGrip"))) {
    connect(grip, &BlockGrip::clicked, this, [this, row, grip]() {
      showBlockMenu(row, grip->mapToGlobal(QPoint(0, grip->height() + 4)));
    });
    connect(grip, &BlockGrip::dragStarted, this,
            [this, row]() { beginBlockDrag(row); });
    connect(grip, &BlockGrip::dragMoved, this,
            [this](const QPoint &g) { updateBlockDrag(g); });
    connect(grip, &BlockGrip::dragFinished, this,
            [this](const QPoint &) { finishBlockDrag(); });
    connect(edit, &NotionTextEdit::focusedChanged, grip, [grip](bool on) {
      grip->setProperty("editFocus", on);
      fadeGutterButton(grip, grip->property("rowHover").toBool());
    });
  }
  if (auto *btnEmbed = row->findChild<QPushButton *>(
          QStringLiteral("StrukturEmbedNote"))) {
    connect(btnEmbed, &QPushButton::clicked, this, [this, row]() {
      promptLinkedNoteTitle(blockIndexOfWidget(row), false);
    });
  }
  if (auto *btnGrid =
          row->findChild<QPushButton *>(QStringLiteral("StrukturNewGrid"))) {
    connect(btnGrid, &QPushButton::clicked, this, [this, row]() {
      promptLinkedNoteTitle(blockIndexOfWidget(row), true);
    });
  }
}

QWidget *StrukturNoteEditor::makeParagraphRow(const QString &text,
                                             const QString &kind) {
  QWidget *parent =
      m_blocksLay && m_blocksLay->parentWidget() ? m_blocksLay->parentWidget()
                                                 : m_host;
  auto *row = new QWidget(parent);
  row->setObjectName(QStringLiteral("StrukturParagraphRow"));
  row->setAttribute(Qt::WA_StyledBackground, true);
  row->setProperty("blockKind", kind);
  row->setProperty("hover", false);
  auto *lay = new QGridLayout(row);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setHorizontalSpacing(UiScale::dp(4));
  lay->setVerticalSpacing(UiScale::dp(2));

  // Gutter: Notion-style ⋮⋮ grip (drag to reorder / click for block menu)
  // + the insert "+" — both revealed on row hover or edit focus.
  auto *gutterBtns = new QWidget(row);
  gutterBtns->setObjectName(QStringLiteral("StrukturGutterBtns"));
  auto *btnsLay = new QHBoxLayout(gutterBtns);
  btnsLay->setContentsMargins(0, UiScale::dp(1), 0, 0);
  btnsLay->setSpacing(UiScale::dp(2));

  auto *grip = new BlockGrip(gutterBtns);
  auto *btnPlus = new QPushButton(QStringLiteral("+"), gutterBtns);
  btnPlus->setObjectName(QStringLiteral("StrukturLinePlus"));
  btnPlus->setFixedSize(UiScale::dp(40), UiScale::dp(40));
  btnPlus->setCursor(Qt::PointingHandCursor);
  btnPlus->setFocusPolicy(Qt::NoFocus);
  btnPlus->setToolTip(QStringLiteral("Block darunter einfügen"));
  btnPlus->setProperty("editFocus", false);
  btnPlus->setProperty("rowHover", false);
  btnPlus->setStyleSheet(QStringLiteral(
      "QPushButton#StrukturLinePlus {"
      "  background: transparent; border: none; border-radius: 6px;"
      "  color: %1; font-size: 17px; font-weight: 600; padding-bottom: 2px;"
      "}"
      "QPushButton#StrukturLinePlus:hover { background: %2; color: %3; }")
                             .arg(sp::hex(sp::muted()), sp::hex(sp::hover()),
                                  sp::hex(sp::ink())));
  btnsLay->addWidget(grip);
  btnsLay->addWidget(btnPlus);
  for (QWidget *b : {static_cast<QWidget *>(grip), static_cast<QWidget *>(btnPlus)}) {
    auto *eff = new QGraphicsOpacityEffect(b);
    eff->setOpacity(0);
    b->setGraphicsEffect(eff);
    b->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  }
  lay->addWidget(gutterBtns, 0, 0, Qt::AlignTop);

  // Kind gutter (bullet, checkbox, quote bar); rebuilt by applyRowKind.
  auto *gutter = new QWidget(row);
  gutter->setObjectName(QStringLiteral("StrukturKindGutter"));
  gutter->setFixedWidth(0);
  gutter->hide();
  lay->addWidget(gutter, 0, 1);

  auto *edit = new NotionTextEdit(row);
  QString initial = text;
  // Older documents stored the checkbox glyph inside the text.
  if ((kind == QLatin1String("todo") || kind == QLatin1String("todo_done")) &&
      initial.startsWith(QStringLiteral("☐ ")))
    initial.remove(0, 2);
  edit->setPlainText(initial);
  edit->applyLineSpacing();
  QTimer::singleShot(0, edit, [edit]() {
    edit->applyLineSpacing();
    edit->updateHeight();
  });
  lay->addWidget(edit, 0, 2);
  lay->setColumnStretch(2, 1);

  auto *chips = new QWidget(row);
  chips->setObjectName(QStringLiteral("StrukturEmptyActions"));
  auto *chipLay = new QHBoxLayout(chips);
  chipLay->setContentsMargins(UiScale::dp(54), 0, 0, UiScale::dp(6));
  chipLay->setSpacing(UiScale::dp(8));
  auto styleChip = [](QPushButton *b) {
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    b->setMinimumHeight(UiScale::dp(40));
    b->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background: transparent; color: %1;"
        "  border: 1px solid %2; border-radius: 8px;"
        "  padding: 4px 12px; font-size: 12px; font-weight: 600;"
        "}"
        "QPushButton:hover { background: %3; color: %4; }")
                         .arg(sp::hex(sp::muted()), sp::cardBorder(),
                              sp::hex(sp::hover()), sp::hex(sp::ink())));
  };
  auto *btnEmbed = new QPushButton(QStringLiteral("Notiz einbetten"), chips);
  btnEmbed->setObjectName(QStringLiteral("StrukturEmbedNote"));
  auto *btnGrid = new QPushButton(QStringLiteral("Neues Raster"), chips);
  btnGrid->setObjectName(QStringLiteral("StrukturNewGrid"));
  styleChip(btnEmbed);
  styleChip(btnGrid);
  chipLay->addWidget(btnEmbed);
  chipLay->addWidget(btnGrid);
  chipLay->addStretch(1);
  // The empty page stays a writing surface. Embed and grid stay on the
  // slash menu and the row plus button.
  chips->hide();
  lay->addWidget(chips, 1, 0, 1, 3);

  auto *hover = new RowHoverWatch(row, {grip, btnPlus}, row);
  hover->watch(row);
  hover->watch(gutterBtns);
  hover->watch(grip);
  hover->watch(btnPlus);
  hover->watch(edit);

  wireParagraphRow(row, edit);
  applyRowKind(row, kind);
  return row;
}

void StrukturNoteEditor::applyRowKind(QWidget *row, const QString &kind) {
  if (!row)
    return;
  NotionTextEdit *edit = paragraphEdit(row);
  auto *gutter =
      row->findChild<QWidget *>(QStringLiteral("StrukturKindGutter"),
                                Qt::FindDirectChildrenOnly);
  if (!edit || !gutter)
    return;
  row->setProperty("blockKind", kind);
  edit->setBlockKind(kind);

  // Divider rows show a centered hairline instead of the text surface.
  if (auto *oldDiv = row->findChild<QWidget *>(
          QStringLiteral("StrukturDivider"), Qt::FindDirectChildrenOnly))
    oldDiv->deleteLater();
  edit->setVisible(kind != QLatin1String("divider"));
  if (kind == QLatin1String("divider")) {
    auto *box = new QWidget(row);
    box->setObjectName(QStringLiteral("StrukturDivider"));
    box->setAttribute(Qt::WA_StyledBackground, true);
    box->setStyleSheet(
        QStringLiteral("QWidget#StrukturDivider { background: transparent; }"));
    box->setFixedHeight(UiScale::dp(24));
    auto *bl = new QVBoxLayout(box);
    bl->setContentsMargins(UiScale::dp(2), 0, 0, 0);
    auto *line = new QFrame(box);
    line->setFixedHeight(1);
    line->setStyleSheet(
        QStringLiteral("background: %1; border: none;").arg(sp::dividerLine()));
    bl->addStretch(1);
    bl->addWidget(line);
    bl->addStretch(1);
    if (auto *lay = qobject_cast<QGridLayout *>(row->layout()))
      lay->addWidget(box, 0, 1, 1, 2);
  }

  const auto old = gutter->findChildren<QWidget *>(QString(),
                                                   Qt::FindDirectChildrenOnly);
  for (QWidget *w : old)
    w->deleteLater();
  delete gutter->layout();

  auto *glay = new QHBoxLayout(gutter);
  glay->setContentsMargins(0, 0, 0, 0);
  glay->setSpacing(0);
  const QString ink = sp::hex(sp::ink());

  if (kind == QLatin1String("bullet")) {
    auto *dot = new QLabel(QStringLiteral("•"), gutter);
    dot->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    dot->setFixedWidth(UiScale::dp(22));
    dot->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 20px; background: transparent; padding-top: 4px;")
                           .arg(ink));
    glay->addWidget(dot, 0, Qt::AlignTop);
    gutter->setFixedWidth(UiScale::dp(22));
    gutter->show();
  } else if (kind == QLatin1String("num")) {
    // Nummer steht rechtsbuendig, Zahl kommt per renumberLists().
    auto *nl = new QLabel(gutter);
    nl->setObjectName(QStringLiteral("StrukturNumLabel"));
    nl->setAlignment(Qt::AlignRight | Qt::AlignTop);
    nl->setFixedWidth(UiScale::dp(26));
    nl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: 15px; font-weight: 500;"
        "background: transparent; padding-top: 7px; padding-right: 6px;")
                          .arg(ink));
    glay->addWidget(nl, 0, Qt::AlignTop);
    gutter->setFixedWidth(UiScale::dp(30));
    gutter->show();
  } else if (kind == QLatin1String("todo") ||
             kind == QLatin1String("todo_done")) {
    const bool done = kind == QLatin1String("todo_done");
    auto *box = new QPushButton(gutter);
    box->setCursor(Qt::PointingHandCursor);
    box->setFocusPolicy(Qt::NoFocus);
    box->setFixedSize(UiScale::dp(18), UiScale::dp(18));
    box->setText(done ? QStringLiteral("✓") : QString());
    box->setStyleSheet(
        QStringLiteral(
            "QPushButton { background: %1; color: white; border: 1.5px solid %2;"
            "  border-radius: 4px; font-size: 12px; font-weight: 700; padding: 0; }"
            "QPushButton:hover { border-color: %3; }")
            .arg(done ? NoteChrome::accent().name(QColor::HexRgb)
                      : QStringLiteral("transparent"),
                 done ? NoteChrome::accent().name(QColor::HexRgb)
                      : sp::hex(sp::checkBorder()),
                 NoteChrome::accent().name(QColor::HexRgb)));
    connect(box, &QPushButton::clicked, this, [this, row, done]() {
      applyRowKind(row, done ? QStringLiteral("todo")
                             : QStringLiteral("todo_done"));
      scheduleSave();
    });
    auto *wrap = new QVBoxLayout;
    wrap->setContentsMargins(0, UiScale::dp(9), UiScale::dp(6), 0);
    wrap->addWidget(box, 0, Qt::AlignTop);
    wrap->addStretch(1);
    glay->addLayout(wrap);
    gutter->setFixedWidth(UiScale::dp(26));
    gutter->show();
  } else if (kind == QLatin1String("quote")) {
    auto *bar = new QFrame(gutter);
    bar->setFixedWidth(UiScale::dp(3));
    bar->setStyleSheet(QStringLiteral(
        "background: %1; border-radius: 1px;")
                           .arg(sp::hex(sp::muted())));
    glay->addWidget(bar);
    glay->addSpacing(UiScale::dp(12));
    gutter->setFixedWidth(UiScale::dp(15));
    gutter->show();
  } else {
    gutter->setFixedWidth(0);
    gutter->hide();
  }
  if (auto *chips =
          row->findChild<QWidget *>(QStringLiteral("StrukturEmptyActions")))
    chips->hide();
  renumberLists();
}

void StrukturNoteEditor::renumberLists() {
  if (!m_blocksLay)
    return;
  // Nummerierte Listen zaehlen nur aufeinanderfolgende num-Bloecke —
  // jeder andere Blocktyp startet den Zaehler neu (Notion-Verhalten).
  int n = 0;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QWidget *row = blockWidgetAt(i);
    if (!row)
      continue;
    if (row->property("blockKind").toString() != QLatin1String("num")) {
      n = 0;
      continue;
    }
    ++n;
    if (auto *lbl =
            row->findChild<QLabel *>(QStringLiteral("StrukturNumLabel")))
      lbl->setText(QString::number(n) + QStringLiteral("."));
  }
}

StrukturEmbedWidget *
StrukturNoteEditor::makeEmbedWidget(const StrukturEmbedBlock &embed,
                                    QWidget *parent) {
  if (!parent) {
    parent = m_blocksLay && m_blocksLay->parentWidget()
                 ? m_blocksLay->parentWidget()
                 : m_host;
  }
  auto *emb = new StrukturEmbedWidget(m_path, embed, parent);
  wireEmbed(emb);
  return emb;
}

void StrukturNoteEditor::wireEmbed(StrukturEmbedWidget *emb) {
  if (!emb)
    return;
  connect(emb, &StrukturEmbedWidget::openRequested, this, [this, emb]() {
    if (!onOpenEmbed)
      return;
    saveNow();
    auto *grid = qobject_cast<StrukturEmbedGrid *>(emb->parentWidget());
    m_lastOpenedEmbed = blockIndexOfWidget(grid ? static_cast<QWidget *>(grid)
                                                : emb);
    m_lastOpenedGridItem = grid ? grid->indexOf(emb) : -1;
    const auto e = emb->embed();
    onOpenEmbed(StrukturDocument::absoluteNotePath(m_path, e.notePath),
                e.pageIndex);
  });
  connect(emb, &StrukturEmbedWidget::embedChanged, this,
          [this](const StrukturEmbedBlock &) { scheduleSave(); });
}

QWidget *
StrukturNoteEditor::makeEmbedGrid(const QVector<StrukturGridItem> &items) {
  QWidget *parent =
      m_blocksLay && m_blocksLay->parentWidget() ? m_blocksLay->parentWidget()
                                                 : m_host;
  auto *grid = new StrukturEmbedGrid(parent);
  for (const StrukturGridItem &it : items)
    grid->addCard(makeEmbedWidget(it.embed, grid), it);
  connect(grid, &StrukturEmbedGrid::layoutChanged, this,
          [this]() { scheduleSave(); });
  connect(grid, &StrukturEmbedGrid::emptied, this, [this, grid]() {
    if (!m_blocksLay)
      return;
    m_blocksLay->removeWidget(grid);
    grid->deleteLater();
    scheduleSave();
  });
  return grid;
}

void StrukturNoteEditor::rebuildUiFromDoc() {
  while (QLayoutItem *it = m_blocksLay->takeAt(0)) {
    if (it->widget())
      it->widget()->deleteLater();
    delete it;
  }

  for (int i = 0; i < m_doc.blocks.size(); ++i) {
    const StrukturBlock &b = m_doc.blocks[i];
    if (b.type == StrukturBlock::Type::EmbedGrid)
      m_blocksLay->addWidget(makeEmbedGrid(b.items));
    else if (b.type == StrukturBlock::Type::Embed) {
      StrukturGridItem it;
      it.embed = b.embed;
      m_blocksLay->addWidget(makeEmbedGrid({it}));
    } else
      m_blocksLay->addWidget(makeParagraphRow(b.paragraph.text, b.paragraph.kind));
  }
  m_blocksLay->addStretch(1);
  // Row heights were measured before the sheet reached its final width —
  // re-measure once the layout has settled (otherwise wrapped lines clip).
  QTimer::singleShot(350, this, [this]() {
    if (!m_blocksLay)
      return;
    for (int i = 0; i < m_blocksLay->count(); ++i)
      if (auto *edit = paragraphEdit(blockWidgetAt(i)))
        edit->updateHeight();
  });
}

void StrukturNoteEditor::insertParagraphAfter(int blockIndex,
                                              const QString &initialText,
                                              const QString &kind) {
  const int insertAt =
      blockIndex < 0 ? insertIndex(-1) : insertIndex(blockIndex + 1);
  auto *row = makeParagraphRow(initialText, kind);
  m_blocksLay->insertWidget(insertAt, row);
  scheduleSave();
  focusEdit(paragraphEdit(row), false);
}

void StrukturNoteEditor::insertEmbed(const StrukturEmbedBlock &embed,
                                     int afterIndex, bool forceNewGrid) {
  StrukturEmbedBlock e = embed;
  e.halfWidth = false;

  // Land in the grid right before the slash line (or the grid itself) so
  // several embeds build one board instead of stacking separate blocks.
  int anchor = afterIndex < 0 ? insertIndex(-1) - 1 : afterIndex;
  QWidget *anchorW = blockWidgetAt(anchor);
  NotionTextEdit *anchorEdit = paragraphEdit(anchorW);
  const bool anchorEmptyPara =
      anchorEdit && anchorEdit->toPlainText().trimmed().isEmpty();
  StrukturEmbedGrid *grid = nullptr;
  if (!forceNewGrid) {
    grid = qobject_cast<StrukturEmbedGrid *>(anchorW);
    if (!grid && anchorEmptyPara)
      grid = qobject_cast<StrukturEmbedGrid *>(blockWidgetAt(anchor - 1));
  }
  if (grid) {
    StrukturGridItem it = grid->suggestSlot(2, 2);
    if (it.row >= StrukturGrid::rowCount(grid->items()))
      it.colSpan = StrukturGrid::kColumns; // new row: start full width
    it.embed = e;
    grid->addCard(makeEmbedWidget(e, grid), it);
    m_lastOpenedEmbed = blockIndexOfWidget(grid);
    m_lastOpenedGridItem = grid->count() - 1;
    scheduleSave();
    revealBlock(m_lastOpenedEmbed);
    return;
  }

  const int insertAt =
      afterIndex < 0 ? insertIndex(-1) : insertIndex(afterIndex + 1);
  StrukturGridItem it;
  it.embed = e;
  m_blocksLay->insertWidget(insertAt, makeEmbedGrid({it}));
  auto *row = makeParagraphRow(QString());
  m_blocksLay->insertWidget(insertAt + 1, row);
  scheduleSave();
  focusEdit(paragraphEdit(row), false);
}

void StrukturNoteEditor::removeEmptyParagraph(QWidget *row) {
  if (!row || !paragraphEdit(row) || !m_blocksLay)
    return;
  int paras = 0;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    if (paragraphEdit(blockWidgetAt(i)))
      ++paras;
  }
  if (paras <= 1)
    return;

  const int idx = blockIndexOfWidget(row);
  QWidget *prev = nullptr;
  QWidget *next = nullptr;
  for (int i = idx - 1; i >= 0; --i) {
    if (paragraphEdit(blockWidgetAt(i))) {
      prev = blockWidgetAt(i);
      break;
    }
  }
  for (int i = idx + 1; i < m_blocksLay->count(); ++i) {
    if (paragraphEdit(blockWidgetAt(i))) {
      next = blockWidgetAt(i);
      break;
    }
  }
  m_blocksLay->removeWidget(row);
  if (prev)
    focusEdit(paragraphEdit(prev), true);
  else if (next)
    focusEdit(paragraphEdit(next), false);
  row->deleteLater();
  scheduleSave();
}

void StrukturNoteEditor::focusSiblingParagraph(QWidget *row, int direction) {
  if (!m_blocksLay)
    return;
  const int idx = blockIndexOfWidget(row);
  if (idx < 0)
    return;
  if (direction < 0) {
    for (int i = idx - 1; i >= 0; --i) {
      if (auto *edit = paragraphEdit(blockWidgetAt(i)))
        if (focusEdit(edit, true))
          return;
    }
  } else {
    for (int i = idx + 1; i < m_blocksLay->count(); ++i) {
      if (auto *edit = paragraphEdit(blockWidgetAt(i)))
        if (focusEdit(edit, false))
          return;
    }
  }
}

void StrukturNoteEditor::focusForEditing() { focusLastParagraph(); }

void StrukturNoteEditor::focusFirstParagraph() {
  if (!m_blocksLay)
    return;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    if (auto *edit = paragraphEdit(blockWidgetAt(i))) {
      focusEdit(edit, false);
      return;
    }
  }
}

void StrukturNoteEditor::focusLastParagraph() {
  if (!m_blocksLay)
    return;
  for (int i = m_blocksLay->count() - 1; i >= 0; --i) {
    if (auto *edit = paragraphEdit(blockWidgetAt(i))) {
      focusEdit(edit, true);
      return;
    }
  }
}

void StrukturNoteEditor::showBlockMenu(QWidget *row,
                                        const QPoint &globalPos) {
  if (!row || !m_blocksLay)
    return;
  const QString kind = row->property("blockKind").toString();
  const bool isGrid =
      qobject_cast<StrukturEmbedGrid *>(row) != nullptr;

  QList<BlopInWindowMenu::Item> items;
  if (!isGrid) {
    BlopInWindowMenu::Item head;
    head.header = true;
    head.label = QStringLiteral("Umwandeln in");
    items.push_back(head);
    auto mkKind = [this, row, kind](const QString &label, const QString &glyph,
                                    const QString &k) {
      BlopInWindowMenu::Item it;
      it.label = label;
      it.glyph = glyph;
      it.checkable = true;
      it.checked = kind == k;
      it.handler = [this, row, k]() {
        applyRowKind(row, k);
        scheduleSave();
      };
      return it;
    };
    items.push_back(mkKind(QStringLiteral("Text"), QStringLiteral("text"),
                           QString()));
    items.push_back(mkKind(QStringLiteral("Überschrift 1"),
                           QStringLiteral("heading_1"), QStringLiteral("h1")));
    items.push_back(mkKind(QStringLiteral("Überschrift 2"),
                           QStringLiteral("heading_2"), QStringLiteral("h2")));
    items.push_back(mkKind(QStringLiteral("Überschrift 3"),
                           QStringLiteral("heading_3"), QStringLiteral("h3")));
    items.push_back(mkKind(QStringLiteral("Aufzählung"),
                           QStringLiteral("list_lines"),
                           QStringLiteral("bullet")));
    items.push_back(mkKind(QStringLiteral("Nummerierte Liste"),
                           QStringLiteral("num_list"),
                           QStringLiteral("num")));
    items.push_back(mkKind(QStringLiteral("To-Do"), QStringLiteral("todo"),
                           QStringLiteral("todo")));
    items.push_back(mkKind(QStringLiteral("Zitat"), QStringLiteral("quote"),
                           QStringLiteral("quote")));
    items.push_back(mkKind(QStringLiteral("Code"), QStringLiteral("code"),
                           QStringLiteral("code")));
    items.push_back(mkKind(QStringLiteral("Trennlinie"),
                           QStringLiteral("divider"),
                           QStringLiteral("divider")));
    BlopInWindowMenu::Item sep;
    sep.separator = true;
    items.push_back(sep);
  }

  if (!isGrid) {
    BlopInWindowMenu::Item dup;
    dup.label = QStringLiteral("Duplizieren");
    dup.glyph = QStringLiteral("copy");
    dup.handler = [this, row]() { duplicateBlock(row); };
    items.push_back(dup);
  }
  BlopInWindowMenu::Item up;
  up.label = QStringLiteral("Nach oben");
  up.glyph = QStringLiteral("arrow_up");
  up.handler = [this, row]() { moveBlock(row, -1); };
  items.push_back(up);
  BlopInWindowMenu::Item down;
  down.label = QStringLiteral("Nach unten");
  down.glyph = QStringLiteral("arrow_down");
  down.handler = [this, row]() { moveBlock(row, +1); };
  items.push_back(down);
  BlopInWindowMenu::Item sep2;
  sep2.separator = true;
  items.push_back(sep2);
  BlopInWindowMenu::Item del;
  del.label = QStringLiteral("Löschen");
  del.glyph = QStringLiteral("trash");
  del.destructive = true;
  del.handler = [this, row]() { deleteBlock(row); };
  items.push_back(del);

  BlopInWindowMenu::show(row, globalPos, items,
                         BlopOverlay::Context::Editor);
}

void StrukturNoteEditor::moveBlock(QWidget *row, int direction) {
  if (!row || !m_blocksLay)
    return;
  const int idx = blockIndexOfWidget(row);
  if (idx < 0)
    return;
  // insertIndex(-1) means "before the stretch" — a negative delta must not be
  // routed through it (block 0 would jump to the end).
  const int target = qBound(0, idx + direction, insertIndex(-1));
  if (target == idx)
    return;
  m_blocksLay->insertWidget(target, row);
  renumberLists();
  scheduleSave();
}

void StrukturNoteEditor::duplicateBlock(QWidget *row) {
  if (!row || !m_blocksLay)
    return;
  NotionTextEdit *edit = paragraphEdit(row);
  if (!edit)
    return;
  insertParagraphAfter(blockIndexOfWidget(row), edit->toPlainText(),
                       row->property("blockKind").toString());
}

void StrukturNoteEditor::deleteBlock(QWidget *row) {
  if (!row || !m_blocksLay)
    return;
  const int idx = blockIndexOfWidget(row);
  QWidget *focusNext = nullptr;
  for (int i = idx + 1; i < m_blocksLay->count(); ++i)
    if (paragraphEdit(blockWidgetAt(i))) {
      focusNext = blockWidgetAt(i);
      break;
    }
  if (!focusNext)
    for (int i = idx - 1; i >= 0; --i)
      if (paragraphEdit(blockWidgetAt(i))) {
        focusNext = blockWidgetAt(i);
        break;
      }
  m_blocksLay->removeWidget(row);
  row->deleteLater();
  // Never leave the document without an editable paragraph.
  bool anyPara = false;
  for (int i = 0; i < m_blocksLay->count(); ++i)
    if (paragraphEdit(blockWidgetAt(i))) {
      anyPara = true;
      break;
    }
  if (!anyPara) {
    auto *fresh = makeParagraphRow(QString());
    m_blocksLay->insertWidget(insertIndex(-1), fresh);
    focusNext = fresh;
  }
  if (focusNext)
    focusEdit(paragraphEdit(focusNext), true);
  renumberLists();
  scheduleSave();
}

void StrukturNoteEditor::beginBlockDrag(QWidget *row) {
  if (!row || !m_blocksLay)
    return;
  m_dragRow = row;
  m_dropIndex = -1;
  if (!m_dropLine) {
    QWidget *host = m_blocksLay->parentWidget();
    m_dropLine = new QWidget(host ? host : this);
    m_dropLine->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_dropLine->setFixedHeight(UiScale::dp(3));
    m_dropLine->setStyleSheet(QStringLiteral(
        "background: %1; border-radius: 1px;")
        .arg(NoteChrome::accent().name(QColor::HexArgb)));
  }
  m_dropLine->show();
  m_dropLine->raise();
}

void StrukturNoteEditor::updateBlockDrag(const QPoint &globalPos) {
  if (!m_dragRow || !m_blocksLay || !m_dropLine)
    return;
  QWidget *host = m_blocksLay->parentWidget();
  if (!host)
    return;
  const int y = host->mapFromGlobal(globalPos).y();
  // Insertion index in dragRow-free coordinates: first block whose center is
  // below the pointer, else after the last block (before the stretch).
  int target = -1;
  QWidget *lineBefore = nullptr;
  int filtered = 0;
  int lineY = -1;
  for (int i = 0; i < m_blocksLay->count(); ++i) {
    QLayoutItem *it = m_blocksLay->itemAt(i);
    QWidget *w = it ? it->widget() : nullptr;
    if (!w)
      continue;
    if (w == m_dragRow)
      continue;
    if (target < 0 && y < w->geometry().center().y()) {
      target = filtered;
      lineBefore = w;
    }
    if (target < 0)
      lineY = w->geometry().bottom() + 1;
    ++filtered;
  }
  if (target < 0)
    target = filtered;
  const int stretchAt = insertIndex(-1);
  m_dropIndex = qMin(target, stretchAt);
  if (lineBefore)
    lineY = lineBefore->geometry().top() - 1;
  const int margin = UiScale::dp(56);
  m_dropLine->setGeometry(margin, qMax(0, lineY - 1),
                          qMax(40, host->width() - 2 * margin),
                          UiScale::dp(3));
  m_dropLine->raise();
}

void StrukturNoteEditor::finishBlockDrag() {
  if (m_dropLine)
    m_dropLine->hide();
  if (!m_dragRow || !m_blocksLay) {
    m_dragRow = nullptr;
    m_dropIndex = -1;
    return;
  }
  QWidget *row = m_dragRow;
  const int from = blockIndexOfWidget(row);
  // m_dropIndex is already in dragRow-free coordinates: it is the insertion
  // index once the row is removed — no shift adjustment needed.
  const int to = m_dropIndex;
  m_dragRow = nullptr;
  m_dropIndex = -1;
  if (from >= 0 && to >= 0 && to != from) {
    m_blocksLay->removeWidget(row);
    m_blocksLay->insertWidget(qBound(0, to, insertIndex(-1)), row);
    scheduleSave();
  }
  renumberLists();
}

void StrukturNoteEditor::showInsertMenu() {
  showInsertMenuAt(-1, QCursor::pos());
}

void StrukturNoteEditor::showInsertMenuAt(int afterBlockIndex,
                                          const QPoint &globalPos,
                                          const QRect &avoidGlobal,
                                          bool more) {
  const int after = afterBlockIndex;
  BlopInWindowMenu::Item sep;
  sep.separator = true;
  // If the current block is still empty, the command restyles it in place
  // instead of leaving an empty line behind (Notion behaviour).
  auto place = [this, after](const QString &kind) {
    QWidget *row = blockWidgetAt(after);
    NotionTextEdit *edit = paragraphEdit(row);
    if (edit && edit->toPlainText().trimmed().isEmpty()) {
      applyRowKind(row, kind);
      focusEdit(edit, true);
      scheduleSave();
      return;
    }
    insertParagraphAfter(after, QString(), kind);
  };
  auto mk = [&place](const QString &label, const QString &glyph,
                     const QString &kind) {
    BlopInWindowMenu::Item it;
    it.label = label;
    it.glyph = glyph;
    it.handler = [place, kind]() { place(kind); };
    return it;
  };
  QList<BlopInWindowMenu::Item> items;
  if (!more) {
    items.push_back(mk(QStringLiteral("Text"), QStringLiteral("text"),
                       QString()));
    items.push_back(mk(QStringLiteral("Überschrift"),
                       QStringLiteral("heading_1"), QStringLiteral("h1")));
    items.push_back(mk(QStringLiteral("Aufzählung"),
                       QStringLiteral("list_lines"), QStringLiteral("bullet")));
    items.push_back(mk(QStringLiteral("To-Do"), QStringLiteral("todo"),
                       QStringLiteral("todo")));
    items.push_back(mk(QStringLiteral("Zitat"), QStringLiteral("quote"),
                       QStringLiteral("quote")));
    items.push_back(sep);
    BlopInWindowMenu::Item moreItem;
    moreItem.label = QStringLiteral("Weitere Befehle");
    moreItem.glyph = QStringLiteral("chevron_right");
    moreItem.submenu = true;
    moreItem.handler = [this, after, globalPos, avoidGlobal]() {
      showInsertMenuAt(after, globalPos, avoidGlobal, true);
    };
    items.push_back(moreItem);
  } else {
  items.push_back(mk(QStringLiteral("Überschrift 2"),
                     QStringLiteral("heading_2"), QStringLiteral("h2")));
  items.push_back(mk(QStringLiteral("Überschrift 3"),
                     QStringLiteral("heading_3"), QStringLiteral("h3")));
  items.push_back(mk(QStringLiteral("Nummerierte Liste"),
                     QStringLiteral("num_list"), QStringLiteral("num")));
  items.push_back(mk(QStringLiteral("Code"), QStringLiteral("code"),
                     QStringLiteral("code")));
  BlopInWindowMenu::Item div;
  div.label = QStringLiteral("Trennlinie");
  div.glyph = QStringLiteral("divider");
  div.handler = [this, after]() {
    // Divider in place of the empty line, then a fresh paragraph below.
    QWidget *row = blockWidgetAt(after);
    int divIdx = after;
    NotionTextEdit *edit = paragraphEdit(row);
    if (edit && edit->toPlainText().trimmed().isEmpty()) {
      applyRowKind(row, QStringLiteral("divider"));
    } else {
      insertParagraphAfter(after, QString(), QStringLiteral("divider"));
      divIdx = after + 1;
    }
    insertParagraphAfter(divIdx, QString());
    scheduleSave();
  };
  items.push_back(div);
  items.push_back(sep);
  BlopInWindowMenu::Item embed;
  embed.label = QStringLiteral("Notiz einbetten");
  embed.glyph = QStringLiteral("edit_note");
  embed.handler = [this, after]() { promptLinkedNoteTitle(after, false); };
  items.push_back(embed);
  BlopInWindowMenu::Item grid;
  grid.label = QStringLiteral("Neues Raster");
  grid.glyph = QStringLiteral("grid_tiles");
  grid.handler = [this, after]() { promptLinkedNoteTitle(after, true); };
  items.push_back(grid);
  BlopInWindowMenu::Item pick;
  pick.label = QStringLiteral("Notiz wählen");
  pick.glyph = QStringLiteral("pages");
  pick.handler = [this, after]() { pickExistingNote(after, false); };
  items.push_back(pick);
  BlopInWindowMenu::Item page;
  page.label = QStringLiteral("Neue Seite");
  page.glyph = QStringLiteral("file_output");
  page.handler = [this, after]() { pickExistingNote(after, true); };
  items.push_back(page);
  }
  QPointer<NotionTextEdit> keepEdit;
  if (QWidget *row = blockWidgetAt(after))
    keepEdit = paragraphEdit(row);
  BlopInWindowMenu::show(this, globalPos, items, BlopOverlay::Context::Editor,
                         avoidGlobal);
  // The menu backdrop takes the keyboard. When it closes, put the caret
  // back so typing, a new line, and undo continue on the same line.
  if (keepEdit) {
    QTimer::singleShot(0, this, [this, keepEdit]() {
      if (!keepEdit || !window())
        return;
      QWidget *backdrop = window()->findChild<QWidget *>(
          QStringLiteral("BlopInWindowMenuBackdrop"));
      if (!backdrop)
        return;
      connect(backdrop, &QObject::destroyed, this, [this, keepEdit]() {
        // "Weitere Befehle" öffnet dieselbe Menüfläche erneut. Dann bleibt
        // der Fokus im Menü, bis Escape oder ein Klick daneben schließt.
        QTimer::singleShot(0, this, [this, keepEdit]() {
          if (!keepEdit || !window())
            return;
          if (window()->findChild<QWidget *>(
                  QStringLiteral("BlopInWindowMenuBackdrop")))
            return;
          keepEdit->setFocus(Qt::OtherFocusReason);
        });
      });
    });
  }
}

void StrukturNoteEditor::promptLinkedNoteTitle(int afterBlockIndex,
                                                bool forceNewGrid) {
  auto *form = new QWidget;
  auto *lay = new QVBoxLayout(form);
  lay->setContentsMargins(UiScale::dp(18), UiScale::dp(16), UiScale::dp(18),
                          UiScale::dp(16));
  lay->setSpacing(UiScale::dp(12));

  auto *hint = new QLabel(
      forceNewGrid ? QStringLiteral("Erste Notiz im neuen Raster")
                   : QStringLiteral("Titel der eingebetteten A4-Notiz"),
      form);
  // The modal card follows BlopTheme surfaces (dark in dark mode), not the
  // paper palette of the Struktur sheet.
  hint->setStyleSheet(QStringLiteral(
      "color: %1; font-size: 14px; font-weight: 600; background: transparent;")
                          .arg(BlopTheme::textPrimary().name(QColor::HexRgb)));
  auto *edit = new QLineEdit(form);
  edit->setText(QStringLiteral("Eingebettete Notiz"));
  edit->setMinimumHeight(UiScale::dp(40));
  edit->setStyleSheet(QStringLiteral(
      "QLineEdit {"
      "  background: %1; color: %2; border: 1px solid %3;"
      "  border-radius: %4px; padding: 6px 10px;"
      "  selection-background-color: %5;"
      "}")
                          .arg(BlopTheme::surfaceMuted().name(QColor::HexRgb),
                               BlopTheme::textPrimary().name(QColor::HexRgb),
                               BlopTheme::borderDefault().name(QColor::HexRgb),
                               QString::number(
                                   UiScale::dp(BlopStyle::radiusMdDp())),
                               BlopTheme::accentSubtle().name(QColor::HexRgb)));
  auto *cancel = new QPushButton(QStringLiteral("Abbrechen"), form);
  auto *ok = new QPushButton(QStringLiteral("Anlegen"), form);
  cancel->setCursor(Qt::PointingHandCursor);
  ok->setCursor(Qt::PointingHandCursor);
  cancel->setStyleSheet(BlopTheme::secondaryButtonQss());
  ok->setStyleSheet(BlopTheme::primaryButtonQss());
  cancel->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp()));
  ok->setMinimumHeight(UiScale::dp(BlopStyle::touchTargetMinDp()));
  auto *row = new QHBoxLayout;
  row->setSpacing(UiScale::dp(8));
  row->addStretch(1);
  row->addWidget(cancel);
  row->addWidget(ok);

  lay->addWidget(hint);
  lay->addWidget(edit);
  lay->addLayout(row);

  auto *modal = BlopModal::present(
      this, form, BlopModal::Mode::Card,
      forceNewGrid ? QStringLiteral("Neues Raster")
                   : QStringLiteral("Neue Notiz"),
      UiScale::dp(380));
  if (!modal) {
    form->deleteLater();
    return;
  }
  connect(modal, &BlopModal::dismissed, form, &QObject::deleteLater);
  connect(cancel, &QPushButton::clicked, modal, &BlopModal::dismiss);

  auto submit = [this, form, edit, modal, afterBlockIndex, forceNewGrid]() {
    if (form->property("submitted").toBool())
      return;
    form->setProperty("submitted", true);
    QString title = edit->text().trimmed();
    if (title.isEmpty())
      title = QStringLiteral("Eingebettete Notiz");
    modal->dismiss();
    if (!onCreateLinkedNote)
      return;
    const QString path = onCreateLinkedNote(title);
    if (path.isEmpty())
      return;
    StrukturEmbedBlock emb;
    emb.notePath = StrukturDocument::storeNotePath(m_path, path);
    emb.pageIndex = 0;
    insertEmbed(emb, afterBlockIndex, forceNewGrid);
  };
  connect(ok, &QPushButton::clicked, form, submit);
  connect(edit, &QLineEdit::returnPressed, form, submit);
  QTimer::singleShot(0, edit, [edit]() {
    edit->setFocus();
    edit->selectAll();
  });
}

void StrukturNoteEditor::pickExistingNote(int afterBlockIndex, bool appendPage) {
  const QString startDir = QFileInfo(m_path).absolutePath();
  const QString path = QFileDialog::getOpenFileName(
      this, QStringLiteral("Notiz wählen"), startDir,
      QStringLiteral("Blop A4 (*.bnote)"));
  if (path.isEmpty())
    return;
  int pageIndex = 0;
  if (appendPage) {
    if (!onAppendPage)
      return;
    pageIndex = onAppendPage(path);
    if (pageIndex < 0)
      return;
  }
  StrukturEmbedBlock emb;
  emb.notePath = StrukturDocument::storeNotePath(m_path, path);
  emb.pageIndex = pageIndex;
  insertEmbed(emb, afterBlockIndex);
}

#include "strukturnoteeditor.moc"
