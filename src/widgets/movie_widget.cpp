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
  if (tip_label_) {
    tip_label_->hide();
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
  constexpr qint64 k_interval = 3000;

  // 数据异常;
  if (current_msec < mouse_wheel_cmd_activate_msec_) {
    mouse_wheel_cmd_activate_msec_ = 0;
    return;
  }

  do {  // 处理超时情况;
    if (current_msec - mouse_wheel_cmd_activate_msec_ <= k_interval) {
      break;
    }
    // 超时非激活按钮忽略;
    if (wParam != WM_MBUTTONDOWN) {
      return;
    }
    mouse_wheel_cmd_activate_msec_ = current_msec;
    set_tip("Listen");
    return;
  } while (0);

  //有效时间内, 允许操作;
  bool valid_cmd = false;

  if (WM_LBUTTONDOWN == wParam) {
    set_tip("Left");
  }
  if (WM_RBUTTONDOWN == wParam) {
    set_tip("Right");
  }

  //  // 已经操作过, 重置激活时间;
  //  if (valid_cmd) {
  //    mouse_wheel_cmd_activate_msec_ = 0;
  //  }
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
  if (cover_label_) {
    cover_label_->show();
    cover_label_->setStyleSheet("background-color:black");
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
    tip_label_ = new QLabel(this);
    tip_label_->setFixedSize(size());
  }
  {
    cover_label_ = new QLabel(this);
    cover_label_->setFixedSize(size());
    cover_label_->setStyleSheet("background-color:rgba(0, 0, 0, 255)");
  }
  {
    cursor_hide_timer_ = new QTimer(this);
    connect(cursor_hide_timer_, &QTimer::timeout, this,
            &MovieWidget::handle_timer_timeout);
  }

  gl_widget_->show();
  tip_label_->show();
  tip_label_->raise();
  cover_label_->show();
  cover_label_->raise();
  set_tip("Locked");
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

void MovieWidget::set_tip(const QString& tip) {
  if (!tip_label_) {
    return;
  }
  QPixmap pix(tip_label_->size());
  pix.fill(Qt::transparent);

  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::white);
  QFont font;
  font.setFamily("microsoft yahei");
  font.setPixelSize(50);
  painter.setFont(font);
  painter.drawText(pix.rect(), Qt::AlignCenter, tip);
  tip_label_->setPixmap(pix);
}

void MovieWidget::handle_timer_timeout() {
  if (hide_cursor_ && QCursor::pos() != QPoint(width(), height())) {
    QCursor::setPos(width(), height());
  }
  if (fade_step_ >= 0) {
    --fade_step_;
  }
  if (fade_step_ < 0 && cover_label_) {
    cover_label_->hide();
  }
  if (fade_step_ >= 0 && cover_label_) {
    int alpha = fade_step_ * 255. / fade_total_steps_;
    QString style = QString("background-color:rgba(0, 0, 0, %1)").arg(alpha);
    cover_label_->setStyleSheet(style);
  }
  qint64 current = QDateTime::currentDateTime().toMSecsSinceEpoch();
  bool locked = current - mouse_wheel_cmd_activate_msec_ > 3000;
  if (locked) {
    set_tip("Locked");
  }
}
