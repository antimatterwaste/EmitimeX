#include "hotkey_manager.h"
#include <QHotkey>

HotkeyManager::HotkeyManager(QObject* parent) : QObject(parent) {}

HotkeyManager* HotkeyManager::instance() {
  static HotkeyManager manager;
  return &manager;
}

void HotkeyManager::register_hotkey(const QString& sequence,
                                    const HotkeyCallback& callback,
                                    bool is_release) {
  HotkeyReactorPtr reactor =
      new HotkeyReactor(this, sequence, callback, is_release);
  reactor_vec_ << reactor;
}

void HotkeyManager::reset_hotkey() {
  for (HotkeyReactorPtr ptr : reactor_vec_) {
    if (!ptr) {
      continue;
    }
    ptr->resetShortcut();
  }
}

HotkeyReactor::HotkeyReactor(QObject* parent, const QString& sequence,
                             const HotkeyCallback& callback, bool is_release)
    : QHotkey(parent), sequence_{sequence}, callback_(callback) {
  setShortcut(sequence, true);
  if (is_release) {
    connect(this, &QHotkey::released, [&]() {
      if (callback_) {
        callback_();
      }
    });
  } else {
    connect(this, &QHotkey::activated, [&]() {
      if (callback_) {
        callback_();
      }
    });
  }
}
