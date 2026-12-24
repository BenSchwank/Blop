#pragma once

// DocumentTabBar - open-note tabs in the title bar.
//
// Home stays pinned; open-note tabs scroll horizontally. Reading-mark mode
// paints Chrome-style morph tabs (active flush into the strip below).

#include <QColor>
#include <QList>
#include <QPainterPath>
#include <QSize>
#include <QWidget>

class QMouseEvent;
class QPaintEvent;

class QHBoxLayout;
class QPropertyAnimation;
class QScrollArea;
class DocumentTab;

class DocumentTabBar : public QWidget {
  Q_OBJECT
public:
  explicit DocumentTabBar(QWidget *parent = nullptr);

  int addTab(const QString &title, const QString &iconName = QStringLiteral("note_bnote"));
  void removeTab(int index);
  void setTabText(int index, const QString &title);

  int currentIndex() const;
  int count() const;

  void setAccentColor(const QColor &color);
  void setHomeActive(bool active);
  /// Hide the built-in home squircle when the host already has a Home button.
  void setHomeVisible(bool visible);
  void setTabTitle(int index, const QString &title);
  /// Charcoal NoteChrome look while the note editor is active.
  void setNoteChromeMode(bool on);
  bool noteChromeMode() const { return m_noteChromeMode; }
  /// Desktop: inline pill tabs (Cursor-style) in the title bar.
  void setReadingMarkMode(bool on);
  bool readingMarkMode() const { return m_readingMarkMode; }
  void refreshTheme();
  /// Desktop note: optional legacy slip slot. Off keeps Drawboard-style tabs
  /// visible in the title bar. The active tab joins the note surface.
  void setPaperSlipMode(bool on);
  bool paperSlipMode() const { return m_paperSlipMode; }
  QString tabTitle(int index) const;
  int paperSlipWidth() const;

signals:
  void currentChanged(int index);
  void tabCloseRequested(int index);
  void tabTitleEdited(int index, const QString &title);
  void homeClicked();

public slots:
  void setCurrentIndex(int index);

protected:
  void resizeEvent(QResizeEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;

private:
  void updateIndicator(bool animate = true);
  void ensureTabVisible(int index);
  void rebindTabSignals();
  void syncScrollToContent();
  void syncJoinedChrome();
  DocumentTab *tabAt(int index) const;

  QHBoxLayout *m_outerLayout{nullptr};
  QScrollArea *m_scroll{nullptr};
  QWidget *m_scrollContent{nullptr};
  QHBoxLayout *m_tabsLayout{nullptr};
  QList<DocumentTab *> m_tabs;
  int m_currentIndex{-1};
  QColor m_accentColor{QColor(QStringLiteral("#5B9DFF"))};
  bool m_noteChromeMode{false};
  bool m_readingMarkMode{false};
  bool m_paperSlipMode{false};

  QWidget *m_indicator{nullptr};
  QPropertyAnimation *m_indicatorAnim{nullptr};

  DocumentTab *m_homeTab{nullptr};
  bool m_homeActive{true};
};

// -----------------------------------------------------------------------------
// DocumentTab - one floating squircle tab button.
// -----------------------------------------------------------------------------
/// Paper slip for the active note: sits in the title bar and hangs into the
/// note well, like a bookmark pulled out of a book.
class NotePaperSlip : public QWidget {
  Q_OBJECT
public:
  explicit NotePaperSlip(QWidget *parent = nullptr);
  void setTitle(const QString &title);
  void setOpenCount(int count);
  QSize slipSize() const;
  int bookHeight() const;

signals:
  void closeRequested();

protected:
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;

private:
  int hangHeight() const;
  QRectF bookRect() const;
  QRectF slipRect() const;
  QRect closeRect() const;
  QPainterPath slipPath() const;
  QPainterPath maskPath() const;
  void updateSlipMask();
  QString m_title;
  int m_openCount{1};
  bool m_closeHot{false};
};

class DocumentTab : public QWidget {
  Q_OBJECT
public:
  explicit DocumentTab(const QString &title, const QString &iconName,
                       bool closable, QWidget *parent = nullptr);

  void setActive(bool active, const QColor &accent);
  void setAccentColor(const QColor &color);
  void setTitle(const QString &title);
  QString title() const { return m_title; }
  void setNoteChromeMode(bool on);
  void setReadingMarkMode(bool on);
  void refreshChromeStyle();
  bool isActive() const { return m_active; }
  void syncJoinedHeight();

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;
  QSize iconTextSize() const;

signals:
  void clicked();
  void closeClicked();
  void titleCommitted(const QString &title);

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseDoubleClickEvent(QMouseEvent *event) override;
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  void refreshTitleLabel();
  void syncCloseButtonVisibility();

  QString m_title;
  QString m_iconName;
  QColor m_accentColor{QColor(QStringLiteral("#5B9DFF"))};
  bool m_active{false};
  bool m_hovered{false};
  bool m_closable{true};
  bool m_noteChromeMode{false};
  bool m_readingMarkMode{false};
  class QLabel *m_textLbl{nullptr};
};
