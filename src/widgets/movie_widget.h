#ifndef MOVIE_WIDGET_
#define MOVIE_WIDGET_
//////////////////////////////////////////////////////////////////////////////

#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class QVideoWidget;
class QMediaPlayer;
class QGraphicsView;
class QMediaPlaylist;

//////////////////////////////////////////////////////////////////////////////

class MovieWidget : public QWidget {
  Q_OBJECT

 public:
  explicit MovieWidget(QWidget* parent = nullptr);
  void start();

 protected:
  void paintEvent(QPaintEvent* event);

 private:
  void init();

 private:
  bool inited_{false};
  QVideoWidget* video_widget_{nullptr};
  QMediaPlayer* media_player_{nullptr};
  QMediaPlaylist* play_list_{nullptr};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // MOVIE_WIDGET_
