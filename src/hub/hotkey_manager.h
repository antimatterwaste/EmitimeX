#ifndef HOTKEYMANAGER_H
#define HOTKEYMANAGER_H

//////////////////////////////////////////////////////////////////////////////

#include <QHotkey>
#include <QObject>
#include <QPointer>
#include <QVector>
#include <functional>

//////////////////////////////////////////////////////////////////////////////

class QHotkey;

//////////////////////////////////////////////////////////////////////////////

enum HotkeyType {
  HOTKEY_UNKNOWN,
  HOTKEY_START_MENU,
  HOTKEY_LOCK_SCREEN,
  HOTKEY_POP_DATE
};

//////////////////////////////////////////////////////////////////////////////

typedef std::function<void()> HotkeyCallback;
class HotkeyReactor : public QHotkey {
  Q_OBJECT
 public:
  HotkeyReactor(QObject* parent, const QString& sequence,
                const HotkeyCallback& callback, bool is_release = false);

 private:
  QString sequence_;
  HotkeyCallback callback_;
};
typedef QPointer<HotkeyReactor> HotkeyReactorPtr;
typedef QVector<HotkeyReactorPtr> HotkeyReactorVec;

//////////////////////////////////////////////////////////////////////////////

class HotkeyManager : public QObject {
  Q_OBJECT
 public:
  static HotkeyManager* instance();
  void register_hotkey(const QString& sequence, const HotkeyCallback& callback,
                       bool is_release = false);
  void reset_hotkey();

 private:
  explicit HotkeyManager(QObject* parent = nullptr);
  HotkeyReactorVec reactor_vec_;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // HOTKEYMANAGER_H
