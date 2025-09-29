#ifndef ROUNDEDRECTNOISEWIDGET_H
#define ROUNDEDRECTNOISEWIDGET_H

//////////////////////////////////////////////////////////////////////////////

#include <QFutureWatcher>
#include <QMutex>
#include <QWidget>
#include <QtConcurrent/QtConcurrent>

//////////////////////////////////////////////////////////////////////////////

class NoisePixResource : public QObject {
  Q_OBJECT
 public:
  static NoisePixResource* instance();
  void init_resource_async();
  QList<QPixmap> get_noise_pix_list() const;

 signals:
  void generated_one_pix(const QPixmap& pix);

 private:
  explicit NoisePixResource(QObject* parent = nullptr);
  ~NoisePixResource();
  void do_init_resource();

 private slots:
  void handle_generated_pix(const QPixmap& pix);
  void handle_init_finish();

 private:
  QList<QPixmap> noise_pix_list_;
  QFutureWatcher<void>* init_watcher_{nullptr};
  bool is_initializing_{false};
  QMutex noise_pix_list_mutex_;
};

//////////////////////////////////////////////////////////////////////////////

class RoundedRectNoiseWidget : public QWidget {
  Q_OBJECT

 public:
  explicit RoundedRectNoiseWidget(QWidget* parent = nullptr);
  void set_radius(int radius);
  void set_margin(int margin);

 protected:
  void paintEvent(QPaintEvent* event);
  void showEvent(QShowEvent* event);
  void hideEvent(QHideEvent* event);

 private:
  void handle_timer_timeout();

 private:
  int radius_{0};
  int margin_{0};
  int index_{-1};
  QTimer* timer_{nullptr};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // ROUNDEDRECTNOISEWIDGET_H
