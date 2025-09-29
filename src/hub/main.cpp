#include <QApplication>
#include "hub/hub.h"

int main(int argc, char* argv[]) {
  QApplication a(argc, argv);
  Hub::instance()->start_app();
  return a.exec();
}
