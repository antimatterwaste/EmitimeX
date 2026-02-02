#include "movie_widget.h"
#include <QDebug>
#include <QDir>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPainter>
#include <QVideoWidget>
#include "glwidgets/prismaticburstwidget.h"
#include "utils/tools.h"

MovieWidget::MovieWidget(QWidget* parent) : QWidget(parent) { init(); }

void MovieWidget::start() {
  if (video_widget_) {
    video_widget_->show();
  }
  if (gl_widget_) {
    gl_widget_->hide();
  }
  if (indicator_widget_) {
    indicator_widget_->hide();
  }

  if (media_player_) {
    media_player_->play();
  }
}

void MovieWidget::handle_user_input(WPARAM wParam) {
  if (!isVisible() || WM_MOUSEMOVE == wParam) {
    return;
  }
  qint64 current_msec = QDateTime::currentDateTime().toMSecsSinceEpoch();
  constexpr qint64 valid_op_interval_ = 1000;

  // 数据异常;
  if (current_msec < mouse_wheel_cmd_activate_msec_) {
    mouse_wheel_cmd_activate_msec_ = 0;
    return;
  }

  do {  // 处理超时情况;
    if (current_msec - mouse_wheel_cmd_activate_msec_ <= valid_op_interval_) {
      break;
    }
    // 超时非激活按钮忽略;
    if (wParam != WM_MBUTTONDOWN) {
      return;
    }
    mouse_wheel_cmd_activate_msec_ = current_msec;
    update_lock_indicator(false);
    return;
  } while (0);

  //有效时间内, 允许操作;
  bool valid_cmd = false;

  if (WM_LBUTTONDOWN == wParam) {
    valid_cmd = true;
  }
  if (WM_RBUTTONDOWN == wParam) {
    valid_cmd = true;
  }

  if (valid_cmd) {
    mouse_wheel_cmd_activate_msec_ = current_msec;
  }
}

void MovieWidget::paintEvent(QPaintEvent* event) {
  Q_UNUSED(event)
  QPainter painter(this);
  painter.fillRect(rect(), Qt::black);
}

void MovieWidget::showEvent(QShowEvent* event) {
  Q_UNUSED(event)
  if (cursor_hide_timer_ && !cursor_hide_timer_->isActive()) {
    cursor_hide_timer_->start(16);
  }
  cursor_pos_before_hide_ = QCursor::pos();
  fade_step_ = fade_total_steps_;
  if (fade_label_) {
    fade_label_->show();
    fade_label_->setStyleSheet("background-color:black");
  }
}

void MovieWidget::hideEvent(QHideEvent* event) {
  Q_UNUSED(event)
  if (cursor_hide_timer_ && cursor_hide_timer_->isActive()) {
    cursor_hide_timer_->stop();
  }
  QCursor::setPos(cursor_pos_before_hide_);
}

void MovieWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setFixedSize(Tools::desktop_size());
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);

  {
    gl_widget_ = new PrismaticBurstWidget(this);
    gl_widget_->setFixedSize(size());
    gl_widget_->move((width() - gl_widget_->width()) / 2,
                     (height() - gl_widget_->height()) / 2);
    gl_widget_->setSpeed(.7f);
  }
  {
    indicator_widget_ = new IndicatorWidget(this);
    indicator_widget_->setFixedSize(size());
  }
  {
    lock_indicator_label_ = new QLabel(indicator_widget_);
    lock_indicator_label_->setFixedSize(20, 20);
    lock_indicator_label_->move(
        width() - lock_indicator_label_->width() - 10,
        height() - lock_indicator_label_->height() - 10);
  }
  {
    fade_label_ = new QLabel(this);
    fade_label_->setFixedSize(size());
    fade_label_->setStyleSheet("background-color:rgba(0, 0, 0, 255)");
  }
  {
    cursor_hide_timer_ = new QTimer(this);
    connect(cursor_hide_timer_, &QTimer::timeout, this,
            &MovieWidget::handle_timer_timeout);
  }

  gl_widget_->show();

  indicator_widget_->show();
  indicator_widget_->raise();

  fade_label_->show();
  fade_label_->raise();

  lock_indicator_label_->show();
  update_lock_indicator(true);
}

void MovieWidget::handle_click() {
  if (!video_widget_) {
    video_widget_ = new QVideoWidget(this);
    video_widget_->setFixedSize(size());
  }
  if (!play_list_) {
    play_list_ = new QMediaPlaylist(this);
    play_list_->setPlaybackMode(QMediaPlaylist::Loop);
    play_list_->clear();
    play_list_->addMedia(
        QUrl("D:/Projects/z_debug/Emitime/build-Emitime-Release/release/"
             "resources/media/notice_panel/video.mp4"));
  }
  if (!media_player_) {
    media_player_ = new QMediaPlayer(this);
    media_player_->setVideoOutput(video_widget_);
    media_player_->setPlaylist(play_list_);
  }
}

void MovieWidget::handle_timer_timeout() {
  if (hide_cursor_ && QCursor::pos() != QPoint(width(), height())) {
    QCursor::setPos(width(), height());
  }
  if (fade_step_ >= 0) {
    --fade_step_;
  }
  if (fade_step_ < 0 && fade_label_) {
    fade_label_->hide();
  }
  if (fade_step_ >= 0 && fade_label_) {
    int alpha = fade_step_ * 255. / fade_total_steps_;
    QString style = QString("background-color:rgba(0, 0, 0, %1)").arg(alpha);
    fade_label_->setStyleSheet(style);
  }
  qint64 current = QDateTime::currentDateTime().toMSecsSinceEpoch();
  bool locked = current - mouse_wheel_cmd_activate_msec_ > valid_op_interval_;
  if (locked) {
    update_lock_indicator(true);
  }
}

void MovieWidget::update_lock_indicator(bool locked) {
  if (!lock_indicator_label_) {
    return;
  }
  QPixmap pix(lock_indicator_label_->size());
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(locked ? Qt::red : Qt::green);
  painter.drawRoundedRect(pix.rect(), pix.width() / 2, pix.height() / 2);
  lock_indicator_label_->setPixmap(pix);
}

IndicatorWidget::IndicatorWidget(QWidget* parent) : QWidget(parent) {
  init(parent->size());
}

IndicatorWidget::~IndicatorWidget() {}

void IndicatorWidget::init(const QSize& size) {
  setFixedSize(size);
  if (timer_) {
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
  bool show_op_label = fade_step_ >= 0;
  if (op_label_ && (show_op_label ^ op_label_->isVisible())) {
    op_label_->setVisible(show_op_label);
  }
  if (!show_op_label) {
    return;
  }
  double alpha = fade_step_ / total_fade_steps_ * 1.;
  op_label_->setWindowOpacity(alpha);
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
  fade_step_ = total_fade_steps_;

  QPixmap pix(150, 150);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(Qt::white);

  if (type == PAUSE) {
    painter.drawRect(30, 0, 30, 150);
    painter.drawRect(90, 0, 30, 150);
  }
  if (type == PLAY) {
    QPolygon polygon;
    int points[] = {30, 0, 120, 75, 30, 150};
    polygon.setPoints(3, points);
    painter.drawPolygon(polygon);
  }

  op_label_->setPixmap(pix);
}
