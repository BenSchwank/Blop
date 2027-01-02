#ifndef BLOPSHELL_H
#define BLOPSHELL_H

#include <QColor>
#include <QObject>
#include <QWidget>

/// Desktop "shell" chrome: the dark title bar + sidebar form one continuous
/// L-frame, and the content area floats inside it as a rounded sheet.
/// Desktop-only helpers; nothing here is used on Android.
namespace BlopShell {

QColor frameColor();
/// Gutter behind the floating sheets. Dark mode keeps the charcoal L-frame;
/// light mode uses a quiet gray so the sidebar is not cut by a black seam.
QColor gapColor();
/// Nav panel body card — the library "well" tone in both modes.
QColor navCardColor();
int sheetGapDp();
int sheetRadiusDp();

/// Paints the four concave fillets that make a square-cornered `sheet` look
/// rounded against the shell gutter. The corners are child widgets of the
/// sheet's parent; they track the sheet's geometry via an event filter and
/// repaint on theme changes.
class SheetCorners : public QObject {
public:
  static SheetCorners *install(QWidget *sheet);
  void refresh();

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  explicit SheetCorners(QWidget *sheet);
  class Corner;

  QWidget *m_sheet = nullptr;
  Corner *m_corners[4] = {};
};

} // namespace BlopShell

#endif // BLOPSHELL_H
