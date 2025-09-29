#include "blur_window.h"
#include "utils/tools.h"

BlurWindow::BlurWindow(QWidget *parent /*= nullptr*/) : QWidget(parent) {
  setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_TranslucentBackground);
  Tools::set_window_blured(winId(), true);
}
