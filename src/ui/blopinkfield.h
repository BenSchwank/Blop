#ifndef BLOPINKFIELD_H
#define BLOPINKFIELD_H

#include <QElapsedTimer>
#include <QImage>
#include <QObject>

class QPaintEvent;
class QPainter;
class QTimer;
class QWidget;
class QRectF;

/// Slow "ink" backdrop: large soft accent-colored blobs drifting behind a
/// host widget (dashboard desk). Renders at quarter resolution into a cached
/// image and scales up — cheap enough for a ~12 fps drift.
/// Desktop-only look; Android never instantiates this.
class BlopInkField : public QObject {
  Q_OBJECT
public:
  explicit BlopInkField(QWidget *host);

  /// Draws the blobs into `area` in host coordinates.
  void paint(QPainter &p, const QRectF &area);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  QWidget *m_host{nullptr};
  QTimer *m_timer{nullptr};
  QElapsedTimer m_elapsed;
  QImage m_cache;
};

#endif // BLOPINKFIELD_H
