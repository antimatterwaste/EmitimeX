#ifndef LOCKSCREEN_H
#define LOCKSCREEN_H

#include <QWidget>

class QTimer;

class LockWidget : public QWidget {
  Q_OBJECT

 public:
  enum Mode {
    BLACK_SCREEN = 0,
    GRADUAL_BLACK_SCREEN = 1,
  };

 public:
  explicit LockWidget(QWidget *parent = nullptr);

 protected:
  void paintEvent(QPaintEvent *event);
  void showEvent(QShowEvent *event);
  void hideEvent(QHideEvent *event);

 private:
  void black_screen();
  void gradual_black_screen();
  void handle_timer_timeout();

 private:
  Mode mode_{BLACK_SCREEN};
  QPixmap pix_;
  QTimer *timer_{nullptr};
  int gradual_black_step_{0};
  int gradual_black_timer_id_{0};
  QPoint cursor_pos_before_lock_;
};

#endif  // LOCKSCREEN_H
