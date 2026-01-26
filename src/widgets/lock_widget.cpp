#include "lock_widget.h"
#include <QDebug>
#include <QPainter>
#include <QTimer>
#include <cmath>
#include "utils/tools.h"

LockWidget::LockWidget(QWidget *parent) : QWidget(parent) {}

void LockWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  Tools::config_painter(painter);
  painter.drawPixmap(0, 0, pix_);
}

void LockWidget::showEvent(QShowEvent *event) {
  Q_UNUSED(event)
  cursor_pos_before_lock_ = QCursor::pos();
  //  gradual_black_screen();
  black_screen();
  Tools::move_cursor(
      QPoint(Tools::desktop_size().width(), Tools::desktop_size().height()));
}

void LockWidget::hideEvent(QHideEvent *event) {
  Q_UNUSED(event)
  if (timer_ && timer_->isActive()) {
    timer_->stop();
  }
  Tools::move_cursor(cursor_pos_before_lock_);
}

void LockWidget::handle_timer_timeout() {
  do {
    if (GRADUAL_BLACK_SCREEN != mode_) {
      break;
    }
    if (gradual_black_step_ >= 0) {
      gradual_black_screen();
      break;
    }
    if (timer_ && timer_->isActive() && gradual_black_step_ <= 0) {
      timer_->stop();
    }
  } while (0);
}

void LockWidget::black_screen() {
  if (pix_.isNull()) {
    pix_ = Tools::rounded_shaded_rect_pix(0, 0, Qt::black, Qt::black,
                                          Tools::desktop_size());
  }
  update();
}

void LockWidget::gradual_black_screen() {
  if (mode_ != GRADUAL_BLACK_SCREEN) {
    mode_ = GRADUAL_BLACK_SCREEN;
  }
  const int k_steps = 10;
  if (gradual_black_step_ < 0) {
    gradual_black_step_ = k_steps;
  }
  int base = std::abs(gradual_black_step_ - k_steps);
  double alpha = base * (255. / k_steps);
  if (alpha < 0) {
    alpha = 0;
  }
  if (alpha > 240) {
    alpha = 255;
  }
  QColor color(0, 0, 0, static_cast<int>(alpha));
  pix_ = Tools::pure_color_pix(Tools::desktop_size(), color);
  if (!timer_) {
    timer_ = new QTimer(this);
    timer_->setInterval(16);
    connect(timer_, &QTimer::timeout, this, &LockWidget::handle_timer_timeout);
  }
  if (!timer_->isActive()) {
    timer_->start();
  }
  update();
  --gradual_black_step_;
}
