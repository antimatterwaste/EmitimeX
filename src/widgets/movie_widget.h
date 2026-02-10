#ifndef MOVIE_WIDGET_
#define MOVIE_WIDGET_
//////////////////////////////////////////////////////////////////////////////

#include <QMediaPlayer>
#include <QWidget>
#include "utils/hook.h"

//////////////////////////////////////////////////////////////////////////////

class QVideoWidget;
class QMediaPlayer;
class QGraphicsView;
class QMediaPlaylist;
class QLabel;
class PrismaticBurstWidget;
class QHBoxLayout;
class IndicatorWidget;
class GalaxyWidget;
class FileDialog;
class FadeWidget;

//////////////////////////////////////////////////////////////////////////////

class MovieWidget : public QWidget {
  Q_OBJECT

 public:
  explicit MovieWidget(QWidget* parent = nullptr);
  void start();
  void handle_user_input(WPARAM wParam, LPARAM lParam);

 protected:
  void paintEvent(QPaintEvent* event);
  void showEvent(QShowEvent* event);
  void hideEvent(QHideEvent* event);

 private:
  void init();
  void handle_timer_timeout();
  void handle_playback_error(QMediaPlayer::Error error);

 private:
  bool inited_{false};

  QVideoWidget* video_widget_{nullptr};
  QMediaPlayer* media_player_{nullptr};
  QMediaPlaylist* play_list_{nullptr};
  IndicatorWidget* indicator_widget_{nullptr};
  FileDialog* file_dialog_{nullptr};
  QTimer* cursor_hide_timer_{nullptr};
  FadeWidget* fade_widget_{nullptr};
  bool has_media_{false};

  QPoint cursor_pos_before_hide_{0, 0};
  bool hide_cursor_{true};
  const int valid_op_interval_{1000};
  const int op_total_fade_steps_{10};
  int op_fade_step_{op_total_fade_steps_};
  qint64 mouse_wheel_cmd_activate_msec_{0};
  qint64 free_cursor_time_msec_{0};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // MOVIE_WIDGET_
