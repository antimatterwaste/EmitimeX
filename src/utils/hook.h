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

typedef std::function<void(int, WPARAM, LPARAM)> UserInputCallBack;
extern QMap<QString, UserInputCallBack> g_user_input_cb_list;

QString register_user_input_cb(UserInputCallBack cb);

void unregister_user_input_cb(const QString& uuid);

void user_input_cb();

typedef std::function<void()> UnsetHookCallback;

static HHOOK g_hKeyBoard = nullptr;
static HHOOK g_hMouse = nullptr;
static std::vector<DWORD> safe_word_vec =
    /*{0x53, 0x54, 0x4F, 0x50, VK_RETURN}*/ {0xBA, 0xDE, VK_RETURN};
static std::vector<DWORD> word_hey_vec = {0x48, 0x45, 0x59, VK_RETURN};
static std::vector<DWORD> input_word_vec;
static bool cmd_stop = false;
static bool listen_user_input = false;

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

LRESULT CALLBACK KeyBoardProc(int code, WPARAM wParam, LPARAM lParam);

void SetHook(UnsetHookCallback unset_hook_callback);

void UnSetHook();

void ListenUserInput();
//////////////////////////////////////////////////////////////////////////////

#endif  // HOOK_H
