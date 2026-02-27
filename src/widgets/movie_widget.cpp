#include "movie_widget.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPainter>
#include <QVideoWidget>
#include "fade_widget.h"
#include "file_dialog.h"
#include "glwidgets/galaxy/galaxywidget.h"
#include "glwidgets/prismaticburstwidget.h"
#include "movie_indicator_widget.h"
#include "utils/tools.h"

MovieWidget::MovieWidget(QWidget* parent) : QWidget(parent) { init(); }

void MovieWidget::start() {
  if (!play_list_ || play_list_->isEmpty()) {
    return;
  }
  if (media_player_) {
    media_player_->play();
  }
}

void MovieWidget::handle_user_input(WPARAM wParam, LPARAM lParam) {
  if (!isVisible() || WM_MOUSEMOVE == wParam || !indicator_widget_) {
    return;
  }
  qint64 current_msec = QDateTime::currentDateTime().toMSecsSinceEpoch();

  if (current_msec < mouse_wheel_cmd_activate_msec_) {
    mouse_wheel_cmd_activate_msec_ = 0;
    return;
  }

  do {
    if (current_msec - mouse_wheel_cmd_activate_msec_ <= valid_op_interval_) {
      break;
    }
    if (wParam != WM_MBUTTONDOWN) {
      if (hide_cursor_) {
        indicator_widget_->operate(IndicatorWidget::LOCK);
      }
      return;
    }
    mouse_wheel_cmd_activate_msec_ = current_msec;
    return;
  } while (0);

  bool valid_cmd = false;

  do {
    if (WM_LBUTTONDOWN != wParam) {
      break;
    }
    if (has_media_) {
      if (media_player_->state() == QMediaPlayer::PlayingState) {
        media_player_->pause();
        indicator_widget_->operate(IndicatorWidget::PAUSE);
      } else {
        media_player_->play();
        indicator_widget_->operate(IndicatorWidget::PLAY);
      }
      valid_cmd = true;
      break;
    }

    if (file_dialog_ && !file_dialog_->isVisible()) {
      file_dialog_->show();
      file_dialog_->raise();
      file_dialog_->open("");
      QCursor::setPos(width() / 2, height() / 2);
      hide_cursor_ = false;
    }
    if(file_dialog_ && file_dialog_->isVisible() && !file_dialog_->geometry().contains(QCursor::pos())){
        file_dialog_->hide();
        hide_cursor_ = true;
    }
    valid_cmd = true;
    break;

  } while (0);

  if(!has_media_){
      return;
  }

  if (WM_RBUTTONDOWN == wParam) {
    if (media_player_) {
      media_player_->pause();
    }
    valid_cmd = true;
  }
  if(wParam == WM_XBUTTONDOWN){
      MSLLHOOKSTRUCT* pMouseStruct = (MSLLHOOKSTRUCT*)lParam;
      UINT x_button = GET_XBUTTON_WPARAM(pMouseStruct->mouseData);
      if(x_button == XBUTTON2){
          qDebug() << "forward";
      }
      if(x_button == XBUTTON1
              ){
          qDebug() << "backwards";
      }
  }
  if (wParam == WM_MOUSEWHEEL) {
    MSLLHOOKSTRUCT* pMouseStruct = (MSLLHOOKSTRUCT*)lParam;

    int wheelDelta = GET_WHEEL_DELTA_WPARAM(pMouseStruct->mouseData);
    int volume_delta = 0;
    if (wheelDelta > 0) {
      volume_delta = 5;
    } else if (wheelDelta < 0) {
      volume_delta = -5;
    } else {
    }

    int volume = media_player_ ? media_player_->volume() + volume_delta : 0;
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    media_player_ ? media_player_->setVolume(volume) : void();

    indicator_widget_->operate(IndicatorWidget::VOLUME, volume);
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
  if (indicator_widget_ &&
      (!media_player_ || media_player_->media().isNull())) {
    indicator_widget_->tip("Click to open.");
  }
  if (indicator_widget_ && !indicator_widget_->isVisible()) {
    indicator_widget_->show();
    indicator_widget_->raise();
  }
  if (fade_widget_) {
    if (!fade_widget_->isVisible()) {
      fade_widget_->show();
      fade_widget_->raise();
    }
    fade_widget_->start();
  }
  start();
}

void MovieWidget::hideEvent(QHideEvent* event) {
  Q_UNUSED(event)
  if (cursor_hide_timer_ && cursor_hide_timer_->isActive()) {
    cursor_hide_timer_->stop();
  }
  QCursor::setPos(cursor_pos_before_hide_);
  if (media_player_) {
    media_player_->pause();
  }
  hide_cursor_ = true;
  if (indicator_widget_ && indicator_widget_->isVisible()) {
    indicator_widget_->hide();
  }
  if (fade_widget_ && fade_widget_->isVisible()) {
    fade_widget_->hide();
    fade_widget_->stop();
  }
  if (file_dialog_ && file_dialog_->isVisible()) {
    file_dialog_->hide();
  }
}

void MovieWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setFixedSize(Tools::desktop_size());
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);

  if (!video_widget_) {
    video_widget_ = new QVideoWidget(this);
    video_widget_->setFixedSize(size());
  }

  if (!play_list_) {
    play_list_ = new QMediaPlaylist(this);
    play_list_->setPlaybackMode(QMediaPlaylist::Loop);
    play_list_->clear();
    QUrl video_path = QUrl(QCoreApplication::applicationDirPath() +
                           "/resources/videos/vocano_1.mp4");
    if (QFile::exists(video_path.path())) {
      play_list_->addMedia(video_path);
    }
  }

  if (!media_player_) {
    media_player_ = new QMediaPlayer(this);
    connect(media_player_,
            QOverload<QMediaPlayer::Error>::of(&QMediaPlayer::error), this,
            &MovieWidget::handle_playback_error);
    media_player_->setVideoOutput(video_widget_);
    media_player_->setPlaylist(play_list_);
  }

  if (!indicator_widget_) {
    indicator_widget_ = new IndicatorWidget(this);
    indicator_widget_->setFixedSize(size());
    indicator_widget_->hide();
  }

  if (!cursor_hide_timer_) {
    cursor_hide_timer_ = new QTimer(this);
    connect(cursor_hide_timer_, &QTimer::timeout, this,
            &MovieWidget::handle_timer_timeout);
  }

  if (!file_dialog_) {
    file_dialog_ = new FileDialog(this);
    file_dialog_->move((width() - file_dialog_->width()) / 2,
                       (height() - file_dialog_->height()) / 2);
    file_dialog_->hide();
  }

  if (!fade_widget_) {
    fade_widget_ = new FadeWidget(this);
    fade_widget_->setFixedSize(size());
    fade_widget_->set_steps(80);
  }
}

void MovieWidget::handle_timer_timeout() {
  if (hide_cursor_ && QCursor::pos() != QPoint(width(), height())) {
    QCursor::setPos(width(), height());
  }
}

void MovieWidget::handle_playback_error(QMediaPlayer::Error error) {
  qDebug() << error;
  if (media_player_) {
    media_player_->stop();
  }
}
