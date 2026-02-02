#include "hook.h"

//////////////////////////////////////////////////////////////////////////////

QMap<QString, UserInputCallBack> g_user_input_cb_list;

//////////////////////////////////////////////////////////////////////////////

QString register_user_input_cb(UserInputCallBack cb) {
  if (!cb) {
    return "";
  }
  QString uuid = QUuid::createUuid().toString();
  g_user_input_cb_list.insert(uuid, cb);
  return uuid;
}

void unregister_user_input_cb(const QString &uuid) {
  if (g_user_input_cb_list.contains(uuid)) {
    return;
  }
  g_user_input_cb_list.remove(uuid);
}

void user_input_cb(int code, WPARAM wParam, LPARAM lParam) {
  QMap<QString, UserInputCallBack>::iterator iter =
      g_user_input_cb_list.begin();
  for (; iter != g_user_input_cb_list.end(); ++iter) {
    if (iter.value()) {
      iter.value()(code, wParam, lParam);
    }
  }
}

LRESULT KeyBoardProc(int code, WPARAM wParam, LPARAM lParam) {
  if (code == HC_ACTION) {
    PKBDLLHOOKSTRUCT p;
    if (wParam == WM_KEYDOWN) {
      p = (PKBDLLHOOKSTRUCT)lParam;
      input_word_vec.push_back(p->vkCode);
      std::vector<DWORD> word_list;
      if (lock_method == LOCK_METHOD_TIME) {
        word_list = safe_word_vec;
      } else if (lock_method == LOCK_METHOD_NO_DISPLAY) {
        word_list = safe_word_vec;
      }
      if (input_word_vec.size() >= word_list.size()) {
        std::vector<DWORD>::iterator last = input_word_vec.end();
        std::vector<DWORD>::iterator first = last - word_list.size();
        std::vector<DWORD> cmpr_vec(first, last);
        if (cmpr_vec == word_list) {
          QString log_str("");
          for (unsigned long long i = 0; i < cmpr_vec.size(); ++i) {
            log_str
                .append(QString("0x").append(
                    (QString("%1").arg(static_cast<int>(cmpr_vec[i]), 0,
                                       16 /*0, 16表示十六进制;*/, QChar('0')))))
                .append("|");
          }
          log_str.chop(1);
          cmd_stop = true;
          input_word_vec.clear();
          UnSetHook();
          if (g_unset_hook_callback) {
            g_unset_hook_callback();
          }
        }
      }
    }
    if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN ||
        wParam == WM_MBUTTONDOWN || wParam == WM_KEYDOWN ||
        wParam == WM_MOUSEWHEEL) {
      user_input_cb(code, wParam, lParam);
    }
  }
  return 1;
}

LRESULT UserInputProc(int code, WPARAM wParam, LPARAM lParam) {
  user_input_cb(code, wParam, lParam);
  return CallNextHookEx(nullptr, code, wParam, lParam);
}

void ListenUserInput() {
  if (!listen_user_input) {
    listen_user_input = true;
  }
  g_hKeyBoard = SetWindowsHookEx(WH_KEYBOARD_LL, UserInputProc,
                                 GetModuleHandle(L"Hook"), 0);
  g_hMouse =
      SetWindowsHookEx(WH_MOUSE_LL, UserInputProc, GetModuleHandle(L"Hook"), 0);
}

void SetHook(UnsetHookCallback unset_hook_callback) {
  if (g_hKeyBoard) {
    UnhookWindowsHookEx(g_hKeyBoard);
  }
  if (g_hMouse) {
    UnhookWindowsHookEx(g_hMouse);
  }
  if (unset_hook_callback) {
    g_unset_hook_callback = unset_hook_callback;
  }
  g_hKeyBoard = SetWindowsHookEx(WH_KEYBOARD_LL, KeyBoardProc,
                                 GetModuleHandle(L"Hook"), 0);
  g_hMouse =
      SetWindowsHookEx(WH_MOUSE_LL, KeyBoardProc, GetModuleHandle(L"Hook"), 0);

  // 修改注册表屏蔽win+L;
  QSettings reg(kWindowsLockRegPath, QSettings::NativeFormat);
  reg.setValue(kBlockWindowsLockKeyName, 1);
}

void UnSetHook() {
  if (g_hKeyBoard) {
    UnhookWindowsHookEx(g_hKeyBoard);
  }
  if (g_hMouse) {
    UnhookWindowsHookEx(g_hMouse);
  }
  g_hKeyBoard = nullptr;
  g_hMouse = nullptr;

  // 修改注册表恢复win+L;
  QSettings reg(kWindowsLockRegPath, QSettings::NativeFormat);
  reg.remove(kBlockWindowsLockKeyName);

  // 激活一下锁屏快捷键, 之前被hook掉了;
  keybd_event(VK_LSHIFT, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_RSHIFT, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_LMENU, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_RMENU, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_F1, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_F2, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_F3, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_LCONTROL, 0, KEYEVENTF_KEYUP, 0);
  keybd_event(VK_RCONTROL, 0, KEYEVENTF_KEYUP, 0);

  if (listen_user_input) {
    ListenUserInput();
  }
}
