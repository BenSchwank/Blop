#pragma once

#include "ToolMode.h"
#include "notetoolsettings.h"

#include <QPoint>
#include <QRectF>
#include <QVector>
#include <QWidget>

class QFont;
class QFontMetrics;
class QVariantAnimation;

/// Kontextabhaengiges Schnell-Einstellungen-Panel: zeigt genau die Gruppen des
/// aktiven Werkzeugs (NoteToolSettings::modelFor) als Chip-Zeilen. Wird von
/// allen Leisten-Skins (Leiste, Schwebend, Science) gemeinsam genutzt; das Rad
/// nutzt stattdessen seine Ringe.
class NoteSettingsPopup : public QWidget {
  Q_OBJECT
public:
  explicit NoteSettingsPopup(QWidget *parent = nullptr);

  void openFor(ToolMode mode, const QPoint &globalAnchor);
  void closePopup();
  bool open() const { return m_open; }
  ToolMode mode() const { return m_mode; }
  bool moreOpen() const { return m_moreOpen; }

  /// Dev harness: Chips zaehlen/lesen/klicken.
  int debugChipCount() const;
  QString debugChipInfo(int index) const;
  bool debugClickChip(int index);

signals:
  void fullEditorRequested();
  /// Rest-Einstellungen gehoeren ins "Seite & Notiz"-Overlay (Werkzeuge-Tab).
  void settingsOverlayRequested();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  struct Chip {
    QRectF rect;
    int group{-1};
    int opt{-1};
    bool close{false};
    bool editor{false};
  };
  void rebuild();
  void placeAtAnchor();
  int chipAt(const QPointF &pos) const;
  void ensureChipVisible(int index);
  qreal maxScroll() const;
  qreal chipWidth(const NoteToolSettings::Group &g,
                  const NoteToolSettings::Opt &o,
                  const QFontMetrics &fm, qreal s) const;
  double sliderFrac(const Chip &c, const QPointF &pos) const;
  QString fmElide(const QFont &f, const QString &text, qreal width) const;

  ToolMode m_mode{ToolMode::Pen};
  NoteToolSettings::Model m_model;
  NoteToolSettings::Model m_more;
  bool m_moreOpen{false};
  QPoint m_anchorGlobal;
  QVector<Chip> m_chips;
  bool m_open{false};
  int m_hover{-1};
  int m_pressed{-1};
  qreal m_progress{1.0};
  QVariantAnimation *m_anim{nullptr};
  QPoint m_anchor;
  qreal m_contentH{0.0}; // natuerliche Inhaltshoehe aller Chips
  qreal m_scrollY{0.0};  // Scroll-Offset im Inhaltsbereich
  qreal m_maxH{0.0};     // Hoehenkappe (Bildschirm), 0 = unbegrenzt
};
