#pragma once

#include "dashboardlayoutstore.h"

#include <QDate>
#include <QFrame>
#include <QString>

class QTimer;
class QVariantAnimation;

class QLabel;
class QPushButton;
class QVBoxLayout;
class QWidget;
class QHBoxLayout;

/// Soft card chrome for a dashboard board widget.
class DashWidget : public QFrame {
  Q_OBJECT
public:
  explicit DashWidget(const QString &id, QWidget *parent = nullptr);

  QString blockId() const { return m_id; }
  void setEditMode(bool on);
  void setPhoneMode(bool phone);
  void setBody(QWidget *body);
  void refreshContent();
  void setLifted(bool lifted);
  void setSizeClass(DashSizeClass sizeClass);
  DashSizeClass sizeClass() const { return m_sizeClass; }
  void applyChromePrefs(bool bgEnabled, bool borderEnabled,
                        const QString &bgColor, const QString &borderColor);

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

  static DashWidget *create(const QString &id, QWidget *parent = nullptr);

signals:
  void openNotePath(const QString &path);
  void newNoteRequested();
  void snapToNotesRequested();
  void studyRequested();
  void searchLibrary(const QString &text);
  void maximizeCalendarRequested();
  void editModeRequested();
  void overflowMenuRequested();
  void contentChanged();
  void dragHandlePressed(const QPoint &globalPos);
  void resizeHandlePressed(const QPoint &globalPos);
  void sizeClassPicked(DashSizeClass sizeClass);
  void removeBannerRequested(const QString &id);
  void chromePrefsChanged(bool bgEnabled, bool borderEnabled,
                          const QString &bgColor, const QString &borderColor);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

private:
  void rebuildBody();
  QWidget *buildStats();
  QWidget *buildToday();
  QWidget *buildFocus();
  QWidget *buildStudy();
  void tickFocus();
  void creditFocusMinutes();
  QWidget *buildTodos();
  QWidget *buildCalendar();
  QWidget *buildRecent();
  QWidget *buildShortcuts();
  QWidget *buildBanner();
  QWidget *buildIntro();
  void applyChrome();
  void layoutResizeHandle();
  void updateEditAffordances();
  void adaptHeaderDensity();
  void showStyleMenu();
  bool isCompact() const;
  int maxListItems() const;
  QString elideForWidth(const QString &text, int widthPx, int fontPx) const;
  static int cardRadiusDp();

  QString m_id;
  bool m_editMode{false};
  bool m_phone{false};
  bool m_lifted{false};
  bool m_bgEnabled{true};
  bool m_borderEnabled{true};
  QString m_bgColor;
  QString m_borderColor;
  DashSizeClass m_sizeClass{DashSizeClass::M};
  QVBoxLayout *m_root{nullptr};
  QWidget *m_header{nullptr};
  QLabel *m_title{nullptr};
  QLabel *m_badge{nullptr};
  QLabel *m_grip{nullptr};
  QPushButton *m_btnStyle{nullptr};
  QWidget *m_resizeHandle{nullptr};
  QWidget *m_bodyHost{nullptr};
  QVBoxLayout *m_bodyLay{nullptr};
  // Calendar block header controls (week nav) + optional header link.
  QLabel *m_calRange{nullptr};
  QPushButton *m_calPrev{nullptr};
  QPushButton *m_calNext{nullptr};
  QPushButton *m_calAdd{nullptr};
  QPushButton *m_headerLink{nullptr};
  QDate m_calSelected{QDate::currentDate()};
  // Pomodoro state for the "focus" board block.
  bool m_focusRunning{false};
  int m_focusSecsLeft{25 * 60};
  int m_focusAccountedSecs{0};
  QTimer *m_focusTick{nullptr};
  // 0→1 animated card hover (desktop; bg/border lerp in applyChrome).
  qreal m_hoverT{0.0};
  QVariantAnimation *m_hoverAnim{nullptr};
  void animateHover(qreal target);
};
