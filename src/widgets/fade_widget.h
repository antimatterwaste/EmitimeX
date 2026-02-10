#ifndef FADEWIDGET_H
#define FADEWIDGET_H

//////////////////////////////////////////////////////////////////////////////

#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class FadeWidget : public QWidget {
 public:
  explicit FadeWidget(QWidget* parent = nullptr);
  void set_rgb(int r, int g, int b);
  void set_steps(int steps);
  void start();
  void stop();

 protected:
  void paintEvent(QPaintEvent* event);

 private:
  void handle_timeout();

 private:
  int r_{0}, g_{0}, b_{0};
  QTimer* timer_{nullptr};
  int total_steps_{10};
  int step_{total_steps_};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // FADEWIDGET_H
