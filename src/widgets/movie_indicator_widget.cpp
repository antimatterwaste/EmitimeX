#include "movie_indicator_widget.h"
#include <QPainter>
#include <QTimer>

//////////////////////////////////////////////////////////////////////////////

IndicatorWidget::IndicatorWidget(QWidget* parent) : QWidget(parent) {
  init(parent->size());
}

IndicatorWidget::~IndicatorWidget() {}

void IndicatorWidget::init(const QSize& size) {
  setFixedSize(size);
  if (!timer_) {
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &IndicatorWidget::handle_timeout);
  }
  if (!op_label_) {
    op_label_ = new QLabel(this);
    op_label_->setFixedSize(600, 300);
    op_label_->move((width() - op_label_->width()) / 2,
                    (height() - op_label_->height()) / 2);
    op_label_->setAlignment(Qt::AlignCenter);
  }
  if (!lock_label_) {
    lock_label_ = new QLabel(this);
    lock_label_->setFixedSize(20, 20);
    lock_label_->move(width() - lock_label_->width() - 10,
                      height() - lock_label_->height() - 10);
  }
  set_lock_status(true);

  op_label_->show();
  lock_label_->show();

  timer_->start(16);
}

void IndicatorWidget::handle_timeout() {
  bool show_op_label = op_fade_step_ >= 0;
  if (op_label_ && (show_op_label ^ op_label_->isVisible())) {
    op_label_->setVisible(show_op_label);
  }
  if (!show_op_label) {
    if (timer_ && timer_->isActive()) {
      timer_->stop();
    }
    return;
  }
  paint_op_label();
  --op_fade_step_;
}

void IndicatorWidget::paint_op_label() {
  QPixmap pix(150, 150);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  double alpha =
      static_cast<double>(op_fade_step_) / op_fade_total_steps_ * 255;
  QColor color = QColor(255, 255, 255, static_cast<int>(alpha));
  painter.setBrush(color);

  if (operate_type_ == PAUSE) {
    painter.drawRect(30, 0, 30, 150);
    painter.drawRect(90, 0, 30, 150);
  }
  if (operate_type_ == PLAY) {
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(40, 0, 100, 150)));
  }
  if (operate_type_ == FORWARD) {
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(0, 20, 70, 110)));
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(80, 22, 70, 106)));
  }
  if (operate_type_ == BACKWARDS) {
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(0, 22, 70, 106)));
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(80, 20, 70, 110)));
  }
  if (operate_type_ == NEXT) {
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(25, 0, 90, 150)));
    painter.drawRect(115, 0, 10, 150);
  }
  if (operate_type_ == PREVIOUS) {
    painter.drawRect(25, 0, 10, 150);
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(35, 0, 90, 150)));
  }

  op_label_->setPixmap(pix);
}

QPolygon IndicatorWidget::get_rectangle_polygon(
    IndicatorWidget::RectangleDirection direction, const QRect& rect) {
  QPolygon polygon;
  int points[6];
  if (RIGHT == direction) {
    points[0] = rect.x();
    points[1] = rect.y();
    points[2] = rect.right();
    points[3] = rect.y() + rect.height() / 2;
    points[4] = rect.x();
    points[5] = rect.bottom();
  }
  if (LEFT == direction) {
    points[0] = rect.left();
    points[1] = rect.top() + rect.height() / 2;
    points[2] = rect.right();
    points[3] = rect.top();
    points[4] = rect.right();
    points[5] = rect.bottom();
  }
  if (TOP == direction) {
    points[0] = rect.left();
    points[1] = rect.bottom();
    points[2] = rect.left() + rect.width() / 2;
    points[3] = rect.top();
    points[4] = rect.right();
    points[5] = rect.bottom();
  }
  if (BOTTOM == direction) {
    points[0] = rect.left();
    points[1] = rect.top();
    points[2] = rect.right();
    points[3] = rect.top();
    points[4] = rect.left() + rect.width() / 2;
    points[5] = rect.bottom();
  }
  polygon.setPoints(3, points);
  return polygon;
}

void IndicatorWidget::set_lock_status(bool locked) {
  if (!lock_label_) {
    return;
  }
  QPixmap pix(lock_label_->size());
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(locked ? Qt::red : Qt::green);
  painter.drawRoundedRect(pix.rect(), pix.width() / 2, pix.height() / 2);
  lock_label_->setPixmap(pix);
}

void IndicatorWidget::operate(IndicatorWidget::OperateType type) {
  if (!op_label_) {
    return;
  }
  op_fade_step_ = op_fade_total_steps_;

  operate_type_ = type;

  if (timer_ && !timer_->isActive()) {
    timer_->start(16);
  }
}
