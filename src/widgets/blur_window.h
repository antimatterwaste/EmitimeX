#ifndef BLURWINDOW_H
#define BLURWINDOW_H

#include <QWidget>

class BlurWindow : public QWidget {
  Q_OBJECT

 public:
  explicit BlurWindow(QWidget *parent = nullptr);

 private:
};

#endif  // BLURWINDOW_H
