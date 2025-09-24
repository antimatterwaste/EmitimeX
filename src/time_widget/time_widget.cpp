#include "time_widget.h"
#include "utils/qt_tools.h"

//////////////////////////////////////////////////////////////////////////////

TimeWidget::TimeWidget(QWidget *parent) : QWidget(parent) { init(); }

TimeWidget::~TimeWidget() {}

void TimeWidget::init() {
  setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

  QSize desktop_size = QtTools::desktop_size();

  setFixedSize(271, 53);

  move(desktop_size.width() - width(), 0);

  show();
}
