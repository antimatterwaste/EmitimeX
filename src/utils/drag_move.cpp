#include "drag_move.h"

#include <QMouseEvent>
#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

MouseMoveManager::MouseMoveManager(QObject *parent) : QObject(parent) {}

MouseMoveManager *MouseMoveManager::instance() {
  static MouseMoveManager manager;
  return &manager;
}

void MouseMoveManager::register_widget(QWidget *widget) {
  PosDataPtr data = std::make_shared<PosData>();
  widget_pos_map_.insert(widget, data);
  widget->installEventFilter(this);
}

void MouseMoveManager::ignore_widget(QWidget *widget, bool is_ignore) {
  if (!widget_pos_map_.contains(widget)) {
    return;
  }
  get_widget_data(widget)->is_ignore = is_ignore;
}

void MouseMoveManager::toggle_ignore_widget(QWidget *widget) {
  if (!widget_pos_map_.contains(widget)) {
    return;
  }
  PosDataPtr data = get_widget_data(widget);
  data->is_ignore = !data->is_ignore;
}

bool MouseMoveManager::eventFilter(QObject *obj, QEvent *event) {
  if (!widget_pos_map_.contains(static_cast<QWidget *>(obj))) {
    return false;
  }
  QWidget *widget = static_cast<QWidget *>(obj);
  PosDataPtr data = get_widget_data(widget);
  if (!data) {
    return false;
  }
  QMouseEvent *mouse_event = static_cast<QMouseEvent *>(event);

  if (!data->is_ignore && event->type() == QEvent::MouseButtonPress) {
    // 鼠标按下;
    data->widget_last_pos = widget->pos();
    data->mouse_press_global_pos = mouse_event->globalPos();
    data->mouse_press_pos = mouse_event->pos();
    return true;
  }

  if (!data->is_ignore && event->type() == QEvent::MouseMove) {
    // 鼠标移动;
    QPoint move_pos = data->widget_last_pos + mouse_event->globalPos() -
                      data->mouse_press_global_pos;
    widget->move(move_pos);
    return true;
  }

  return QObject::eventFilter(obj, event);
}

PosDataPtr MouseMoveManager::get_widget_data(QWidget *widget) {
  if (!widget_pos_map_.contains(widget)) {
    return PosDataPtr();
  }
  return widget_pos_map_.value(widget);
}
