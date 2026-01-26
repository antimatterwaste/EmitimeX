#ifndef HOOK_H
#define HOOK_H

//////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include <QDebug>
#include <QSettings>
#include <QString>
#include <QUuid>
#include <functional>
#include <vector>

//////////////////////////////////////////////////////////////////////////////

extern QMap<QString, std::function<void()>> g_user_input_cb_list;

QString register_user_input_cb(std::function<void()> cb) {
  if (!cb) {
    return "";
  }
  QString uuid = QUuid::createUuid().toString();
  g_user_input_cb_list.insert(uuid, cb);
  return uuid;
}

void unregister_user_input_cb(const QString& uuid) {
  if (g_user_input_cb_list.contains(uuid)) {
    return;
  }
  g_user_input_cb_list.remove(uuid);
}

void user_input_cb() {
  QMap<QString, std::function<void()>>::iterator iter =
      g_user_input_cb_list.begin();
  for (; iter != g_user_input_cb_list.end(); ++iter) {
    if (iter.value()) {
      iter.value()();
    }
  }
}

typedef std::function<void()> UnsetHookCallback;

static HHOOK g_hKeyBoard = nullptr;
static HHOOK g_hMouse = nullptr;
static std::vector<DWORD> safe_word_vec =
    /*{0x53, 0x54, 0x4F, 0x50, VK_RETURN}*/ {0xBA, 0xDE, VK_RETURN};
static std::vector<DWORD> word_hey_vec = {0x48, 0x45, 0x59, VK_RETURN};
static std::vector<DWORD> input_word_vec;
static bool cmd_stop = false;

static UnsetHookCallback g_unset_hook_callback = nullptr;

// 禁用win+l注册表地址;
const QString kWindowsLockRegPath(
    "HKEY_CURRENT_"
    "USER\\Software\\MicroSoft\\Windows\\CurrentVersion\\Policies\\System");

// 禁用win+l注册表键值;
const QString kBlockWindowsLockKeyName("DisableLockWorkstation");

// 进入倒计时动画的时间(秒);
const int kCountDownTime = 30;
const int k_switch_wallpaper_secs = 30;

static int lock_method = 1;
const int LOCK_METHOD_TIME = 1;
const int LOCK_METHOD_NO_DISPLAY = 2;

void UnSetHook();

LRESULT CALLBACK KeyBoardProc(int code, WPARAM wParam, LPARAM lParam) {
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
    user_input_cb();
  }
  return 1;
}

void SetHook(UnsetHookCallback unset_hook_callback) {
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
}
//////////////////////////////////////////////////////////////////////////////

#endif  // HOOK_H
