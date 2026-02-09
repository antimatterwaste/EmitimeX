#include "movie_widget.h"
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
#include "file_dialog.h"
#include "glwidgets/galaxy/galaxywidget.h"
#include "glwidgets/prismaticburstwidget.h"
#include "movie_indicator_widget.h"
#include "utils/tools.h"

MovieWidget::MovieWidget(QWidget* parent) : QWidget(parent) { init(); }

void MovieWidget::start() {
  if (video_widget_) {
    video_widget_->show();
  }
  if (gl_widget_) {
    gl_widget_->hide();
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
  constexpr qint64 valid_op_interval_ = 1000;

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
    if (!media_player_ || media_player_->media().isNull()) {
      if (gl_widget_) {
        gl_widget_->hide();
      }
      //      bool ok = select_file();
      //      if (ok) {
      //        start();
      //        indicator_widget_->operate(IndicatorWidget::PLAY);
      //        Tools::raise_window(indicator_widget_->winId());
      //      }
      if (file_dialog_) {
        file_dialog_->show();
        file_dialog_->raise();
        file_dialog_->open("");
        hide_cursor_ = false;
      }
      valid_cmd = true;
      break;
    }
    if (media_player_->state() == QMediaPlayer::PlayingState) {
      media_player_->pause();
      indicator_widget_->operate(IndicatorWidget::PAUSE);
    } else {
      media_player_->play();
      indicator_widget_->operate(IndicatorWidget::PLAY);
    }
    valid_cmd = true;
  } while (0);

  if (WM_RBUTTONDOWN == wParam) {
    if (media_player_) {
      media_player_->pause();
    }
    indicator_widget_->operate(IndicatorWidget::PAUSE);
    valid_cmd = true;
  }
  if (WM_XBUTTONUP == wParam) {
    int volume = 0;
    if (media_player_) {
      volume = media_player_->volume();
    }
    volume += 5;
    if (volume < 0) {
      volume = 0;
    }
    if (volume > 100) {
      volume = 100;
    }
    if (media_player_) {
      media_player_->setVolume(volume);
    }
    valid_cmd = true;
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
  fade_step_ = fade_total_steps_;
  if (fade_label_) {
    fade_label_->show();
    fade_label_->setStyleSheet("background-color:black");
  }
  if (indicator_widget_ && !indicator_widget_->isVisible()) {
    indicator_widget_->show();
  }
  if (indicator_widget_ &&
      (!media_player_ || media_player_->media().isNull())) {
    indicator_widget_->tip("Click to open.");
  }
  indicator_widget_->raise();
}

void MovieWidget::hideEvent(QHideEvent* event) {
  Q_UNUSED(event)
  if (cursor_hide_timer_ && cursor_hide_timer_->isActive()) {
    cursor_hide_timer_->stop();
  }
  QCursor::setPos(cursor_pos_before_hide_);
  if (indicator_widget_ && indicator_widget_->isVisible()) {
    indicator_widget_->hide();
  }
  if (media_player_) {
    media_player_->pause();
  }
}

void MovieWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setFixedSize(Tools::desktop_size());
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);

  //  {
  //    gl_widget_ = new PrismaticBurstWidget(this);
  //    gl_widget_->setFixedSize(size());
  //    gl_widget_->move((width() - gl_widget_->width()) / 2,
  //                     (height() - gl_widget_->height()) / 2);
  //    gl_widget_->setSpeed(.7f);
  //  }
  {
    gl_widget_ = new QWidget(this);
    gl_widget_->setFixedSize(size());
  }
  {
    indicator_widget_ = new IndicatorWidget(this);
    indicator_widget_->setFixedSize(size());
    indicator_widget_->hide();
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
  {
    file_dialog_ = new FileDialog(this);
    file_dialog_->move((width() - file_dialog_->width()) / 2,
                       (height() - file_dialog_->height()) / 2);
    file_dialog_->hide();
  }

  gl_widget_->show();

  fade_label_->show();
  fade_label_->raise();
}

bool MovieWidget::select_file() {
  if (!video_widget_) {
    video_widget_ = new QVideoWidget(this);
    video_widget_->setFixedSize(size());
  }
  if (!play_list_) {
    play_list_ = new QMediaPlaylist(this);
    play_list_->setPlaybackMode(QMediaPlaylist::Loop);
    play_list_->clear();
    //    play_list_->addMedia(QUrl("C:/Users/Administrator/Videos/test_video.mp4"));
  }
  if (!media_player_) {
    media_player_ = new QMediaPlayer(this);
    media_player_->setVideoOutput(video_widget_);
    media_player_->setPlaylist(play_list_);
  }
  QString videoFilter =
      "视频文件 (*.mp4 *.avi *.mov *.mkv *.flv *.wmv *.mpeg *.mpg *.m4v "
      "*.webm);;";
  videoFilter += "所有文件 (*.*)";

  // 打开文件选择对话框
  // 参数说明：
  // parent: 父窗口指针
  // caption: 对话框标题
  // dir: 默认打开的目录（"."表示当前目录）
  // filter: 文件过滤器
  hide_cursor_ = false;
  QString filePath = QFileDialog::getOpenFileName(
      nullptr, "选择视频文件",
      ".",  // 默认当前目录，也可以设置为QDir::homePath()（用户主目录）
      videoFilter);
  hide_cursor_ = true;

  // 判断用户是否选择了文件（取消选择时返回空字符串）
  if (filePath.isEmpty()) {
    qDebug() << "用户取消了文件选择";
    return false;
  } else {
    qDebug() << "选择的视频文件路径：" << filePath;
    play_list_->addMedia(QUrl(filePath));
  }
  return true;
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
    double alpha = static_cast<double>(fade_step_) * 255. / fade_total_steps_;
    QString style = QString("background-color:rgba(0, 0, 0, %1)")
                        .arg(static_cast<int>(alpha));
    fade_label_->setStyleSheet(style);
  }
  qint64 current = QDateTime::currentDateTime().toMSecsSinceEpoch();
}
