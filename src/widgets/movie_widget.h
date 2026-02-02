#ifndef MOVIE_WIDGET_
#define MOVIE_WIDGET_
//////////////////////////////////////////////////////////////////////////////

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

//////////////////////////////////////////////////////////////////////////////

class MovieWidget : public QWidget {
  Q_OBJECT

 public:
  explicit MovieWidget(QWidget* parent = nullptr);
  void start();
  void handle_user_input(WPARAM wParam);

 protected:
  void paintEvent(QPaintEvent* event);
  void showEvent(QShowEvent* event);
  void hideEvent(QHideEvent* event);

 private:
  void init();
  void handle_click();
  void handle_timer_timeout();
  void update_lock_indicator(bool locked);

 private:
  bool inited_{false};
  QVideoWidget* video_widget_{nullptr};
  QMediaPlayer* media_player_{nullptr};
  QMediaPlaylist* play_list_{nullptr};
  PrismaticBurstWidget* gl_widget_{nullptr};
  IndicatorWidget* indicator_widget_{nullptr};
  QTimer* cursor_hide_timer_{nullptr};
  QPoint cursor_pos_before_hide_{0, 0};
  bool hide_cursor_{true};
  QLabel* fade_label_{nullptr};
  const int fade_total_steps_{20};
  const int valid_op_interval_{1000};
  int fade_step_{fade_total_steps_};
  const int op_total_fade_steps_{10};
  int op_fade_step_{op_total_fade_steps_};
  qint64 mouse_wheel_cmd_activate_msec_{0};
  qint64 free_cursor_time_msec_{0};
  QLabel* lock_indicator_label_{nullptr};
};

//////////////////////////////////////////////////////////////////////////////

class IndicatorWidget : public QWidget {
  Q_OBJECT
 public:
  enum OperateType {
    PAUSE,
    PLAY,
    FORWARD,
    BACKWARD,
    NEXT,
    PREVIOUS,
    VOLUME_UP,
    VOLUME_DOWN,
  };

 public:
  explicit IndicatorWidget(QWidget* parent = nullptr);
  ~IndicatorWidget();
  void operate(OperateType type);

 private:
  void init(const QSize& size);
  void handle_timeout();
  void set_lock_status(bool locked);

 private:
  const int total_fade_steps_{10};
  int fade_step_{total_fade_steps_};
  QLabel* op_label_{nullptr};
  QLabel* lock_label_{nullptr};
  QTimer* timer_{nullptr};
};

#endif  // MOVIE_WIDGET_
