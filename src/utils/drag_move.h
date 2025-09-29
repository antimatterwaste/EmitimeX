#ifndef MOUSEMOVEMANAGER_H
#define MOUSEMOVEMANAGER_H

//////////////////////////////////////////////////////////////////////////////

#include <QMap>
#include <QObject>
#include <QPoint>
#include <memory>

//////////////////////////////////////////////////////////////////////////////

struct PosData {
  QPoint widget_last_pos;
  QPoint mouse_press_pos;
  QPoint mouse_press_global_pos;
  bool is_ignore;
  PosData()
      : widget_last_pos(0, 0),
        mouse_press_pos(0, 0),
        mouse_press_global_pos(0, 0),
        is_ignore(false) {}
  const PosData& operator=(const PosData& other) {
    if (this == &other) {
      return *this;
    }
    widget_last_pos = other.widget_last_pos;
    mouse_press_pos = other.mouse_press_pos;
    mouse_press_global_pos = other.mouse_press_global_pos;
    is_ignore = other.is_ignore;
    return *this;
  }
  PosData(const PosData& other) { *this = other; }
};
typedef std::shared_ptr<PosData> PosDataPtr;
typedef QMap<QWidget*, PosDataPtr> WidgetPosMap;

//////////////////////////////////////////////////////////////////////////////

class MouseMoveManager : public QObject {
  Q_OBJECT

 public:
  static MouseMoveManager* instance();
  void register_widget(QWidget* widget);
  void ignore_widget(QWidget* widget, bool is_ignore);
  void toggle_ignore_widget(QWidget* widget);

 protected:
  bool eventFilter(QObject* obj, QEvent* event);

 private:
  explicit MouseMoveManager(QObject* parent = nullptr);
  PosDataPtr get_widget_data(QWidget* widget);
  WidgetPosMap widget_pos_map_;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // MOUSEMOVEMANAGER_H
