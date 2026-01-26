#include "rounded_rect_noise_widget.h"
#include <QDebug>
#include <QPainter>
#include <QTimer>
#include "utils/tools.h"

RoundedRectNoiseWidget::RoundedRectNoiseWidget(QWidget *parent /*= nullptr*/)
    : QWidget(parent) {
  setWindowFlag(Qt::FramelessWindowHint);
  setAttribute(Qt::WA_TransparentForMouseEvents);
  timer_ = new QTimer(this);
  timer_->setInterval(32);
  connect(timer_, &QTimer::timeout, this,
          &RoundedRectNoiseWidget::handle_timer_timeout);
}

void RoundedRectNoiseWidget::set_radius(int radius) {
  if (radius < 0) {
    return;
  }
  radius_ = radius;
}

void RoundedRectNoiseWidget::set_margin(int margin) { margin_ = margin; }

void RoundedRectNoiseWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  Tools::config_painter(painter);
  if (index_ > 0 &&
      index_ < NoisePixResource::instance()->get_noise_pix_list().size()) {
    painter.setBrush(
        NoisePixResource::instance()->get_noise_pix_list().at(index_));
  } else {
    return;
  }
  painter.drawRoundedRect(rect().adjusted(margin_, margin_, -margin_, -margin_),
                          radius_, radius_);
}

void RoundedRectNoiseWidget::showEvent(QShowEvent *event) {
  Q_UNUSED(event)
  if (timer_ && !timer_->isActive()) {
    timer_->start();
  }
}

void RoundedRectNoiseWidget::hideEvent(QHideEvent *event) {
  Q_UNUSED(event)
  if (timer_ && timer_->isActive()) {
    timer_->stop();
  }
}

void RoundedRectNoiseWidget::handle_timer_timeout() {
  index_ = Tools::random_int(
      0, NoisePixResource::instance()->get_noise_pix_list().size() - 1);
  if (index_ < 0) index_ = 0;
  if (index_ > NoisePixResource::instance()->get_noise_pix_list().size() - 1)
    index_ = NoisePixResource::instance()->get_noise_pix_list().size() - 1;
  update();
}

NoisePixResource *NoisePixResource::instance() {
  static QMutex instance_mutex;
  QMutexLocker locker(&instance_mutex);

  static NoisePixResource obj;
  return &obj;
}

void NoisePixResource::init_resource_async() {
  QMutexLocker locker(&noise_pix_list_mutex_);

  // 防止重复初始化
  if (!noise_pix_list_.isEmpty() || is_initializing_) {
    return;
  }

  is_initializing_ = true;
  // 子线程执行耗时操作
  QFuture<void> future =
      QtConcurrent::run(this, &NoisePixResource::do_init_resource);
  init_watcher_->setFuture(future);
}

QList<QPixmap> NoisePixResource::get_noise_pix_list() const {
  return noise_pix_list_;
}

NoisePixResource::NoisePixResource(QObject *parent) : QObject(parent) {
  init_watcher_ = new QFutureWatcher<void>(this);
  connect(init_watcher_, &QFutureWatcher<void>::finished, this,
          &NoisePixResource::handle_init_finish);
  connect(this, &NoisePixResource::generated_one_pix, this,
          &NoisePixResource::handle_generated_pix);
}

void NoisePixResource::do_init_resource() {
  for (int i = 0; i < 100; ++i) {
    QPixmap pix = Tools::get_noise_pix(Tools::desktop_size(), 1, 80);
    emit generated_one_pix(pix);
  }
}

void NoisePixResource::handle_generated_pix(const QPixmap &pix) {
  QMutexLocker locker(&noise_pix_list_mutex_);
  noise_pix_list_ << pix;
}

NoisePixResource::~NoisePixResource() = default;

void NoisePixResource::handle_init_finish() {
  QMutexLocker locker(&noise_pix_list_mutex_);

  is_initializing_ = false;
}
