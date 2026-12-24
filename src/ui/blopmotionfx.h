#ifndef BLOPMOTIONFX_H
#define BLOPMOTIONFX_H

// BlopMotionFx — app-weite Micro-Transitions (BLOP_UI_MOTION dev hook).
// Alle Komponenten respektieren BlopMotion::reduceMotion() (BlopMotion::
// duration() liefert dann 0 -> sofortiger Sprung zum Endzustand).
//
// WICHTIG (historische Bugfixes):
//  * Keine Geometrie-Animationen auf Buttons — Transform nur als
//    Paint-Effekt (BlopTransformEffect), sonst bricht Hit-Testing.
//  * QGraphicsEffect nur TRANSIENT und nur auf kleinen Widgets:
//    installieren wenn die Animation startet, bei Ende/Hide wieder
//    setGraphicsEffect(nullptr). Nie auf Widgets mit bestehendem Effekt.

#include <QColor>
#include <QGraphicsEffect>
#include <QPointer>
#include <QPointF>
#include <QPushButton>
#include <QWidget>
#include <functional>

class QApplication;
class QLineEdit;
class QVariantAnimation;

/// Paint-only Transform (Skalierung um Pivot + Translate + Rotation +
/// Opacity). Wird fuer Press-Squash, Magnetic und Menu-Enter benutzt.
class BlopTransformEffect : public QGraphicsEffect {
  Q_OBJECT
  Q_PROPERTY(qreal scale READ scale WRITE setScale)
  Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)
  Q_PROPERTY(qreal rotation READ rotation WRITE setRotation)
  Q_PROPERTY(QPointF translate READ translate WRITE setTranslate)
public:
  explicit BlopTransformEffect(QObject *parent = nullptr);

  qreal scale() const { return m_scale; }
  void setScale(qreal s);
  qreal opacity() const { return m_opacity; }
  void setOpacity(qreal o);
  qreal rotation() const { return m_rotation; }
  void setRotation(qreal r);
  QPointF translate() const { return m_translate; }
  void setTranslate(const QPointF &t);

  /// Pivot in Widget-Koordinaten (Default: Mitte beim ersten draw).
  void setPivot(const QPointF &p) { m_pivot = p; m_hasPivot = true; }
  /// Rolle fuer den globalen Filter: "press" | "magnetic" | "menu".
  void setRole(const QByteArray &r) { m_role = r; }
  QByteArray role() const { return m_role; }

protected:
  void draw(QPainter *painter) override;
  QRectF boundingRectFor(const QRectF &sourceRect) const override;

private:
  qreal m_scale{1.0};
  qreal m_opacity{1.0};
  qreal m_rotation{0.0};
  QPointF m_translate;
  QPointF m_pivot;
  bool m_hasPivot{false};
  QByteArray m_role;
};

/// An/Aus-Schalter: 40x40dp Trefferflaeche (UiScale), gezeichnete Spur 40x22dp,
/// vertikal zentriert. Squash/Stretch-Knob und Track-Crossfade.
class BlopToggleSwitch : public QPushButton {
  Q_OBJECT
public:
  explicit BlopToggleSwitch(QWidget *parent = nullptr);

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;
  /// Dev-Hook: Knob-Position direkt setzen (0..1), Animation stoppen.
  void setProgressForTest(qreal t);

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  qreal m_t{0.0};
  QVariantAnimation *m_anim{nullptr};
};

/// Halten-zum-Bestaetigen (850ms Fill-Sweep). `confirmed` erst nach
/// vollem Halten; `clicked` bestaetigt NICHT.
class BlopHoldButton : public QPushButton {
  Q_OBJECT
public:
  explicit BlopHoldButton(const QString &text, QWidget *parent = nullptr);

signals:
  void confirmed();

public slots:
  /// Dev-/Automations-Pfad: sofort als bestaetigt behandeln.
  void confirmNow();
  /// Dev-Hook: Fill-Stand direkt setzen (0..1).
  void setProgressForTest(qreal t);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void keyReleaseEvent(QKeyEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  void startHold();
  void cancelHold(bool animate);
  void completeHold();

  qreal m_progress{0.0};
  qreal m_shakeX{0.0};
  bool m_holding{false};
  bool m_done{false};
  bool m_hintText{false};
  QString m_origText;
  class QElapsedTimer *m_elapsed{nullptr};
  class QTimer *m_tick{nullptr};
  QVariantAnimation *m_releaseAnim{nullptr};
};

/// Gleitender Indikator hinter Segment-Buttons (Tap-Pill-Glide).
class BlopSegmentGlide : public QObject {
  Q_OBJECT
public:
  /// track: Container mit checkable QAbstractButton-Kindern (Segment).
  /// fill: Farbe der Pill (z.B. segmentCheckedFill); wird pro Frame neu
  /// gelesen -> Theme-Wechsel automatisch.
  static void attach(QWidget *track, std::function<QColor()> fill,
                     int radiusPx);

  /// Dev-Hook: Animation auf Fortschritt t (0..1) setzen.
  void setProgressForTest(qreal t);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  explicit BlopSegmentGlide(QWidget *track, std::function<QColor()> fill,
                            int radiusPx);
  void discover();
  void animateTo(const QRect &target);
  void snapTo(const QRect &target);

  QWidget *m_track;
  QWidget *m_indicator;
  std::function<QColor()> m_fill;
  int m_radiusPx;
  QRect m_from, m_to;
  // DeleteWhenStopped frees the animation when it ends; QPointer goes null
  // so the next segment click cannot stop a dangling animation.
  QPointer<QVariantAnimation> m_anim;
};

/// Skeleton-Placeholder mit Shimmer-Sweep (nur solange sichtbar).
class BlopSkeleton : public QWidget {
  Q_OBJECT
public:
  /// Form der Platzhalter: Textzeilen, Kachelraster (Bibliothek) oder
  /// Dokument (Werkzeugleiste + Blatt, beim Oeffnen einer Notiz).
  enum class Kind { Rows, Tiles, Page };
  explicit BlopSkeleton(QWidget *parent = nullptr);
  void setKind(Kind k) { m_kind = k; update(); }
  /// Deckender Hintergrund (fuer Overlays ueber bestehendem Inhalt).
  void setBackdrop(const QColor &c) { m_backdrop = c; update(); }
  QSize sizeHint() const override;
  /// Dev-Hook: Shimmer-Phase (0..1).
  void setPhaseForTest(qreal p) { m_phase = p; update(); }
  /// Desvanecimiento paint-only (opacity propia, sin QGraphicsEffect).
  void fadeOut(int ms);
  void setFadeOpacity(qreal o) { m_fadeOpacity = o; update(); }

protected:
  void paintEvent(QPaintEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  qreal m_phase{0.0};
  qreal m_fadeOpacity{1.0};
  Kind m_kind{Kind::Rows};
  QColor m_backdrop;
  class QTimer *m_timer{nullptr};
};

/// Velocity-Tilt-Drag-Ghost (Drawboard-Stil): grab-Pixmap folgt dem
/// Pointer und kippt mit horizontaler Geschwindigkeit.
class BlopTiltGhost : public QWidget {
  Q_OBJECT
public:
  /// host = Overlay-Parent (Widget-Koordinaten), pm = grab des Items,
  /// grabOffset = Pointer-Position im Pixmap.
  BlopTiltGhost(QWidget *host, const QPixmap &pm, const QPoint &grabOffset);

  void moveTo(const QPoint &hostPos);
  /// Anim in den Ziel-Rect + Rotation 0 (180ms), dann deleteLater.
  void release(const QRect &target);
  void cancel();
  /// Dev-Hook.
  void setRotationForTest(qreal deg) { m_rotation = deg; update(); }

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  QPixmap m_pm;
  QPoint m_grabOff;
  QPointF m_pos; // Top-Left im Host
  qreal m_rotation{0.0};
  qreal m_opacity{0.92};
  qreal m_vx{0.0};
  QPointF m_lastPos;
  qint64 m_lastMs{0};
  class QTimer *m_decay{nullptr};
  bool m_finishing{false};
};

namespace BlopMotionFx {

/// Globaler Filter: Press-Squash (#1b) + Magnetic (#3). Desktop only.
void installGlobal(QApplication *app);

/// Paint-only Ueberblendung: Schnappschuss von `rect` in `host`, dann
/// `change()` ausfuehren, der alte Stand blendet darueber aus. Fuer
/// Oeffnen/Schliessen/Umschalten grosser Flaechen ohne QGraphicsEffect.
void crossfade(QWidget *host, const QRect &rect,
               const std::function<void()> &change);

/// Top-Level-Popup (Qt::Popup) weich einblenden: Fensterdeckkraft 0->1
/// und kurzer Slide aus Ankerrichtung. Nach show() aufrufen.
void popupIn(QWidget *popup);

/// Skeleton -> Content Crossfade (220ms), dann skeleton versteckt.
void handoff(QWidget *skeleton, QWidget *content);

/// Button -> Fortschrittspill (Pill shrink -> Spinner -> Haken/Kreuz ->
/// Rueckmorph). Keine Geometrie-Aenderung am Button.
void beginProgress(QPushButton *btn);
void endProgress(QPushButton *btn, bool ok);
/// Sicherheits-Timeout (20s): endProgress(false).
constexpr int kProgressTimeoutMs = 20000;

/// Suchfeld: collapsedW (Icon-Pill) <-> expandedW animiert.
void attachSearchExpand(QWidget *frame, QLineEdit *edit, int collapsedW,
                        int expandedW);

} // namespace BlopMotionFx

#endif // BLOPMOTIONFX_H
