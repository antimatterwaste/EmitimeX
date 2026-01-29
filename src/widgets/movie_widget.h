#ifndef MOVIE_WIDGET_
#define MOVIE_WIDGET_
//////////////////////////////////////////////////////////////////////////////

#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class QVideoWidget;
class QMediaPlayer;
class QGraphicsView;
class QMediaPlaylist;
class QLabel;
class PrismaticBurstWidget;
class QHBoxLayout;

//////////////////////////////////////////////////////////////////////////////

class MovieWidget : public QWidget {
  Q_OBJECT

 public:
  explicit MovieWidget(QWidget* parent = nullptr);
  void start();

  void paintEvent(QPaintEvent* event);
  void showEvent(QShowEvent* event);
  void hideEvent(QHideEvent* event);

 private:
  void init();
  void handle_click();
  void set_tip(const QString& tip);
  void handle_cursor_op_timer_timeout();

 private:
  bool inited_{false};
  QVideoWidget* video_widget_{nullptr};
  QMediaPlayer* media_player_{nullptr};
  QMediaPlaylist* play_list_{nullptr};
  PrismaticBurstWidget* gl_widget_{nullptr};
  QLabel* tip_label_{nullptr};
  QTimer* cursor_op_timer_{nullptr};
  QPoint cursor_pos_before_control_{0, 0};
  QLabel* cover_label_{nullptr};
  const int fade_total_steps_{50};
  int fade_step_{fade_total_steps_};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // MOVIE_WIDGET_
