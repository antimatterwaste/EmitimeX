#ifndef HUB_
#define HUB_

//////////////////////////////////////////////////////////////////////////////

#include <QPointer>
#include "widgets/main_widget.h"

//////////////////////////////////////////////////////////////////////////////

class Hub : public QObject {
  Q_OBJECT
 public:
  static Hub* instance();
  void start_app();

 private:
  void jam_user_input(bool need_unlock_handle);
  void black_screen();
  void jam_screen();
  void handle_unlock_screen();
  void register_hotkeys();
  void kill_app();

 private:
  explicit Hub(QObject* parent = nullptr);

 private:
  MainPanelPtr ptr_main_panel_{nullptr};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // HUB_
