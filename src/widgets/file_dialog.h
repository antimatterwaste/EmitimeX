#ifndef FILEDIALOG_H
#define FILEDIALOG_H

//////////////////////////////////////////////////////////////////////////////

#include <QDir>
#include <QFileInfo>
#include "click_label.h"

//////////////////////////////////////////////////////////////////////////////

class QGridLayout;
class QVBoxLayout;
class QScrollArea;
class BlurWindow;
class QPropertyAnimation;

//////////////////////////////////////////////////////////////////////////////

class FileDialogItem : public ClickLabel {
  Q_OBJECT
 public:
  explicit FileDialogItem(QWidget* parent = nullptr);
  ~FileDialogItem();
  void set_info(const QFileInfo& info);

 signals:
  void open_path(const QString& path);

 protected:
  void enterEvent(QEvent* event);
  void leaveEvent(QEvent* event);

 private:
  void init();
  void handle_click();

 private:
  QFileInfo info_;
  QLabel* label_{nullptr};
  QPropertyAnimation* animation_{nullptr};
};

//////////////////////////////////////////////////////////////////////////////

class FileDialog : public QWidget {
  Q_OBJECT
 public:
  explicit FileDialog(QWidget* parent = nullptr);
  ~FileDialog();
  void open(const QString& path);
  static bool is_drive_root(const QFileInfo& info);
  static bool is_drive_root(const QDir& dir);

 protected:
  bool eventFilter(QObject* obj, QEvent* event);

 private:
  void init();
  void add_item(const QFileInfo& file_info);
  void handle_click_back_btn();

 private:
  BlurWindow* blur_window_{nullptr};
  QWidget* main_widget_{nullptr};
  QVBoxLayout* main_layout_{nullptr};
  QGridLayout* item_layout_{nullptr};
  QScrollArea* item_scroll_area_{nullptr};
  QWidget* item_container_{nullptr};
  QWidget* top_control_widget_{nullptr};
  QDir current_dir_{"C:/"};
  bool is_current_dir_root_{true};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // FILEDIALOG_H
