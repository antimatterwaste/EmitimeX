#include "qt_tools.h"
#include <QApplication>
#include <QDesktopWidget>

QSize QtTools::desktop_size() {
  if (!qApp || !qApp->desktop()) {
    return QSize();
  }
  return qApp->desktop()->size();
}
