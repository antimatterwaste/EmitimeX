#include "movie_widget.h"
#include <QDebug>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPainter>
#include <QVideoWidget>

MovieWidget::MovieWidget(QWidget* parent) : QWidget(parent) { init(); }

void MovieWidget::start() {
  if (media_player_) {
    media_player_->play();
  }
}

void MovieWidget::paintEvent(QPaintEvent* event) {
  Q_UNUSED(event)
  QPainter painter(this);
  painter.fillRect(rect(), Qt::green);
}

void MovieWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setFixedSize(800, 600);

  {
    video_widget_ = new QVideoWidget(this);
    video_widget_->setFixedSize(size());
  }
  {
    play_list_ = new QMediaPlaylist(this);
    play_list_->setPlaybackMode(QMediaPlaylist::Loop);
    play_list_->clear();
    play_list_->addMedia(
        QUrl("D:/Projects/z_debug/Emitime/build-Emitime-Release/release/"
             "resources/media/notice_panel/video.mp4"));
  }
  {
    media_player_ = new QMediaPlayer(this);
    media_player_->setVideoOutput(video_widget_);
    media_player_->setPlaylist(play_list_);
  }
}
