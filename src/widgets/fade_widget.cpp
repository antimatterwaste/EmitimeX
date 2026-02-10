#include "fade_widget.h"
#include <QPainter>
#include <QTimer>

//////////////////////////////////////////////////////////////////////////////

FadeWidget::FadeWidget(QWidget* parent) : QWidget(parent) {
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_TranslucentBackground);
  hide();
}

void FadeWidget::set_rgb(int r, int g, int b) {
  r_ = qBound(0, r, 255);
  g_ = qBound(0, g, 255);
  b_ = qBound(0, b, 255);
}

void FadeWidget::set_steps(int steps) {
  if (steps < 0) {
    return;
  }
  total_steps_ = steps;
  step_ = steps;
}

void FadeWidget::start() {
  step_ = total_steps_;
  if (!timer_) {
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &FadeWidget::handle_timeout);
  }
  if (!timer_->isActive()) {
    timer_->start(16);
  }
  show();
}

void FadeWidget::stop() {
  step_ = total_steps_;
  if (timer_ && timer_->isActive()) {
    timer_->stop();
  }
  hide();
}

void FadeWidget::paintEvent(QPaintEvent* event) {
  Q_UNUSED(event)
  if (step_ < 0) {
    return;
  }
  int alpha = static_cast<int>(static_cast<double>(step_) / total_steps_ * 255);
  QColor color{r_, g_, b_, alpha};

  QPainter painter(this);
  painter.fillRect(rect(), color);
}

void FadeWidget::handle_timeout() {
  if (step_ < 0) {
    stop();
    return;
  }

  update();
  --step_;
}
