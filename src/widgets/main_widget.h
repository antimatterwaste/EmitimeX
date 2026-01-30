#ifndef MAINPANEL_H
#define MAINPANEL_H

//////////////////////////////////////////////////////////////////////////////

#include <QMap>
#include <QPointer>
#include <QWidget>
#include "utils/hook.h"

//////////////////////////////////////////////////////////////////////////////

class QStackedWidget;
class TimeWidget;
class CmdWidget;
class LockWidget;
class BlurWindow;
class CalendarWidget;
class NahWidget;
class MovieWidget;

//////////////////////////////////////////////////////////////////////////////

class MainWidget : public QWidget {
  Q_OBJECT

 public:
  enum Mode {
    UNKNOWN = 0,
    TIME = 1,
    CMD = 2,
    LOCK = 3,
    CALENDAR = 4,
    NAH = 5,
    MOVIE = 6,
  };
  explicit MainWidget(QWidget* parent = nullptr);
  ~MainWidget();
  void start();
  void change_mode(Mode current_mode);
  void handle_unlock();

 signals:
  void kill_app_signal();

 protected:
  void timerEvent(QTimerEvent* event);
  void keyPressEvent(QKeyEvent* event);
  void moveEvent(QMoveEvent* event);
  void focusInEvent(QFocusEvent* event);

 private:
  Mode current_mode() const;
  Mode target_mode() const;
  void init();
  void change_geometry();
  bool phasing() const;
  void set_to_page(Mode current_mode);
  void page_react();
  void add_page(Mode mode, QWidget* widget);
  void begin_phase();
  void handle_cmd_widget_toggle_bg();
  void handle_input_hook(int code, WPARAM wParam, LPARAM lParam);

 private:
  Mode target_mode_{TIME};
  TimeWidget* ptr_time_framer_{nullptr};
  CmdWidget* cmd_widget_{nullptr};
  LockWidget* lock_widget_{nullptr};
  CalendarWidget* calendar_widget_{nullptr};
  NahWidget* nah_widget_{nullptr};
  MovieWidget* movie_widget_{nullptr};
  QRectF current_geometry_;
  QRectF target_geometry_;
  QRectF geometry_diff_{0, 0, 0, 0};
  int phase_{-1};
  int phase_steps_{0};
  QStackedWidget* stack_widget_{nullptr};
  BlurWindow* blur_window_{nullptr};
  QMap<Mode, int> mode_index_map_;
  bool show_blur_window_{false};
  QPoint last_cursor_pos_{0, 0};
  bool move_horizontal_;
  bool inited_{false};
  qint64 mouse_wheel_cmd_activate_msec_{0};
};
typedef QPointer<MainWidget> MainPanelPtr;

//////////////////////////////////////////////////////////////////////////////

#endif  // MAINPANEL_H
