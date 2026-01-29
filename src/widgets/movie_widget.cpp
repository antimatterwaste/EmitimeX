#include "movie_widget.h"
#include <QDebug>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPainter>
#include <QVideoWidget>
#include "utils/tools.h"

MovieWidget::MovieWidget(QWidget* parent) : QWidget(parent) { init(); }

void MovieWidget::start() {
  if (video_widget_) {
    video_widget_->show();
  }
  if (media_player_) {
    media_player_->play();
  }
}

void MovieWidget::paintEvent(QPaintEvent* event) {
  Q_UNUSED(event)
  QPainter painter(this);
  painter.fillRect(rect(), QColor("#011911"));
  painter.setPen(QColor("#2DFF90"));
  QFont font;
  font.setFamily("Microsoft Yahei");
  font.setPixelSize(27);
  font.setLetterSpacing(QFont::AbsoluteSpacing, 1);
  painter.setFont(font);
  painter.drawText(rect(), Qt::AlignCenter, "Click to open.");
}

void MovieWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setFixedSize(Tools::desktop_size());
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);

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

  video_widget_->hide();
}
