#include "nah_widget.h"
#include <QPainter>
#include <QTimer>
#include "utils/hook.h"
#include "utils/tools.h"

//////////////////////////////////////////////////////////////////////////////

NahWidget::NahWidget(QWidget *parent) : QWidget(parent) {
  setFixedSize(Tools::desktop_size());
  user_input_cb_uuid_ =
      register_user_input_cb(std::bind(&NahWidget::trigger, this));
}

NahWidget::~NahWidget() {
  if (!user_input_cb_uuid_.isEmpty()) {
    unregister_user_input_cb(user_input_cb_uuid_);
  }
}

void NahWidget::trigger() {
  trigger_step_ = trigger_total_steps_;
  if (!trigger_timer_) {
    trigger_timer_ = new QTimer(this);
    connect(trigger_timer_, &QTimer::timeout, this,
            &NahWidget::handle_trigger_timer_timeout);
  }
  if (!trigger_timer_->isActive()) {
    trigger_timer_->start(16);
  }
  trigger_ = true;
  update();
}

void NahWidget::paintEvent(QPaintEvent *event) {
  (void)event;
  //  if (trigger_step_ <= 0) {
  //    return;
  //  }
  //  if (!trigger_) {
  //    return;
  //  }
  //  trigger_ = false;
  int alpha = 255 - static_cast<double>(trigger_total_steps_ - trigger_step_) /
                        trigger_total_steps_ * 255;
  QColor pen_color = QColor(255, 0, 0, alpha);
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setBrush(Qt::NoBrush);
  painter.setPen(pen_color);
  //  painter.setPen(Qt::red);
  QFont font;
  font.setBold(true);
  font.setPixelSize(300);
  font.setFamily("Microsoft Yahei");
  painter.setFont(font);
  painter.drawText(rect(), Qt::AlignCenter, "LOCKED");
}

void NahWidget::handle_trigger_timer_timeout() {
  if (trigger_step_ > 0) {
    --trigger_step_;
  }
  if (trigger_step_ <= 0) {
    if (trigger_timer_ && trigger_timer_->isActive()) {
      trigger_timer_->stop();
    }
  }
  //  trigger_ = false;
  //  if (trigger_timer_->isActive()) {
  //    trigger_timer_->stop();
  //  }
  update();
}
