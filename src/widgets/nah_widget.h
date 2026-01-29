#ifndef NAH_WIDGET_
#define NAH_WIDGET_

//////////////////////////////////////////////////////////////////////////////

#include <QWidget>
#include "utils/hook.h"

//////////////////////////////////////////////////////////////////////////////

class QTimer;

//////////////////////////////////////////////////////////////////////////////

class NahWidget : public QWidget {
  Q_OBJECT

 public:
  explicit NahWidget(QWidget* parent = nullptr);
  ~NahWidget();
  void trigger(int code, WPARAM wParam, LPARAM lParam);
  void handle_unlock();

 protected:
  void paintEvent(QPaintEvent* event);
  void showEvent(QShowEvent* event);

 private:
  void handle_trigger_timer_timeout();

 private:
  QString user_input_cb_uuid_{""};
  int trigger_step_{0};
  const int trigger_total_steps_{20};
  QTimer* trigger_timer_{nullptr};
  bool trigger_{false};
  bool locked_{false};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // NAH_WIDGET_
