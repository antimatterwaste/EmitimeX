#include "hub.h"

//////////////////////////////////////////////////////////////////////////////

Hub *Hub::instance() {
  static Hub hub;
  return &hub;
}

void Hub::start_app() {
  if (!ptr_time_widget_) {
    ptr_time_widget_ = new TimeWidget(nullptr);
  }
}

Hub::Hub() {}

Hub::~Hub() {}
