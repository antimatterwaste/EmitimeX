#include "hub.h"
#include <QApplication>
#include <QDebug>
#include <functional>
#include "hotkey_manager.h"
#include "utils/hook.h"

//////////////////////////////////////////////////////////////////////////////

Hub::Hub(QObject* parent) : QObject(parent) {}

Hub* Hub::instance() {
  static Hub hub;
  return &hub;
}

void Hub::start_app() {
  register_hotkeys();

  if (!ptr_main_panel_) {
    ptr_main_panel_ = new MainWidget(nullptr);
    connect(ptr_main_panel_, &MainWidget::kill_app_signal, this,
            &Hub::kill_app);
  }
  ptr_main_panel_->start();
  ListenUserInput();
}

void Hub::jam_user_input(bool need_unlock_handle) {
  if (need_unlock_handle) {
    SetHook(std::bind(&Hub::handle_unlock_screen, this));
  } else {
    SetHook(nullptr);
  }
}

void Hub::black_screen() {
  if (ptr_main_panel_) {
    ptr_main_panel_->change_mode(MainWidget::LOCK);
  }
  jam_user_input(true);
}

void Hub::jam_screen() {
  if (ptr_main_panel_) {
    ptr_main_panel_->change_mode(MainWidget::NAH);
  }
  jam_user_input(true);
}

void Hub::handle_unlock_screen() {
  if (ptr_main_panel_) {
    ptr_main_panel_->handle_unlock();
    ptr_main_panel_->change_mode(MainWidget::TIME);
  }
}

void Hub::register_hotkeys() {
  HotkeyManager::instance()->register_hotkey("shift+f4",
                                             std::bind(&Hub::jam_screen, this));
  HotkeyManager::instance()->register_hotkey(
      "shift+f1", std::bind(&Hub::black_screen, this));
  HotkeyManager::instance()->register_hotkey("shift+alt+m", [&]() {
    if (ptr_main_panel_) ptr_main_panel_->change_mode(MainWidget::CMD);
  });
  HotkeyManager::instance()->register_hotkey("shift+alt+d", [&]() {
    if (ptr_main_panel_) ptr_main_panel_->change_mode(MainWidget::CALENDAR);
  });
}

void Hub::kill_app() {
  if (ptr_main_panel_) {
    ptr_main_panel_->deleteLater();
  }
  HotkeyManager::instance()->reset_hotkey();
  QApplication::quit();
}
