#include "movie_indicator_widget.h"
#include <QDebug>
#include <QPainter>
#include <QTimer>
#include "utils/tools.h"

//////////////////////////////////////////////////////////////////////////////

IndicatorWidget::IndicatorWidget(QWidget* parent) : QWidget(parent) {
  init(parent->size());
}

IndicatorWidget::~IndicatorWidget() {}

void IndicatorWidget::init(const QSize& size) {
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_TranslucentBackground);
  setFixedSize(size);
  if (!timer_) {
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &IndicatorWidget::handle_timeout);
  }
  if (!op_label_) {
    op_label_ = new QLabel(this);
    op_label_->setFixedSize(Tools::desktop_size());
    op_label_->move((width() - op_label_->width()) / 2,
                    (height() - op_label_->height()) / 2);
    op_label_->setAlignment(Qt::AlignCenter);
  }

  op_label_->show();
}

void IndicatorWidget::handle_timeout() {
  if (operate_type_ == NONE) {
    return;
  }
  if (op_fade_step_ < 0) {
    if (timer_ && timer_->isActive()) {
      timer_->stop();
    }
    return;
  }
  paint_op_label();
  --op_fade_step_;
}

void IndicatorWidget::paint_op_label() {
  QPixmap pix(Tools::desktop_size());
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  double alpha =
      static_cast<double>(op_fade_step_) / op_fade_total_steps_ * 255;
  QColor color = QColor(255, 255, 255, static_cast<int>(alpha));
  painter.setBrush(color);

  if (operate_type_ == PAUSE) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawRect(30, 0, 30, 150);
    painter.drawRect(90, 0, 30, 150);
  }
  if (operate_type_ == PLAY) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(40, 0, 100, 150)));
  }
  if (operate_type_ == FORWARD) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(0, 20, 70, 110)));
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(80, 22, 70, 106)));
  }
  if (operate_type_ == BACKWARDS) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(0, 22, 70, 106)));
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(80, 20, 70, 110)));
  }
  if (operate_type_ == NEXT) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawPolygon(get_rectangle_polygon(RIGHT, QRect(25, 0, 90, 150)));
    painter.drawRect(115, 0, 10, 150);
  }
  if (operate_type_ == PREVIOUS) {
    painter.translate((pix.width() - 150) / 2, (pix.height() - 150) / 2);
    painter.drawRect(25, 0, 10, 150);
    painter.drawPolygon(get_rectangle_polygon(LEFT, QRect(35, 0, 90, 150)));
  }
  if (operate_type_ == VOLUME) {
    QPixmap pix(250, 120);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, static_cast<int>(alpha)));
    int points[] = {0, 40, 10, 40, 50, 0, 50, 120, 10, 80, 0, 80};
    QPolygon polygon;
    polygon.setPoints(6, points);
    painter.drawPolygon(polygon);
    painter.setPen(QColor(255, 255, 255, static_cast<int>(alpha)));
    QFont font;
    font.setFamily("microsoft yahei");
    font.setPixelSize(110);
    painter.setFont(font);
    painter.setBrush(Qt::NoBrush);
    QString text = QString::number(volume_);
    painter.drawText(60, 0, 190, 120, Qt::AlignCenter, text);
    op_label_->setPixmap(pix);
    return;
  }
  if (operate_type_ == LOCK) {
    QPixmap temp_pix(200, 200);
    temp_pix.fill(Qt::transparent);
    QPainter temp_painter(&temp_pix);
    temp_painter.setRenderHint(QPainter::Antialiasing);
    QPen pen;
    pen.setWidth(20);
    pen.setColor(Qt::red);
    temp_painter.setPen(pen);
    temp_painter.setBrush(Qt::NoBrush);
    temp_painter.drawEllipse(10, 10, 180, 180);
    temp_painter.drawLine(39, 39, 161, 161);
    painter.setOpacity(alpha / 255);
    painter.drawPixmap(pix.width() - temp_pix.width() - 20,
                       pix.height() - temp_pix.height() - 20, temp_pix);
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

void IndicatorWidget::operate(IndicatorWidget::OperateType type, int volume) {
  if (!op_label_) {
    return;
  }
  op_fade_step_ = op_fade_total_steps_;

  operate_type_ = type;
  volume_ = volume;

  if (timer_ && !timer_->isActive()) {
    timer_->start(16);
  }
}

void IndicatorWidget::tip(const QString& text) {
  if (!op_label_) {
    return;
  }
  QPixmap pix(600, 90);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::white);
  QFont font;
  font.setFamily("microsoft yahei");
  font.setPixelSize(90);
  painter.setFont(font);
  painter.drawText(pix.rect(), Qt::AlignCenter, text);
  op_label_->setPixmap(pix);
}
