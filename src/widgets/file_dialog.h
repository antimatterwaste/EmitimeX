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

//////////////////////////////////////////////////////////////////////////////

class FileDialogItem : public ClickLabel {
  Q_OBJECT
 public:
  explicit FileDialogItem(QWidget* parent = nullptr);
  ~FileDialogItem();
  void set_info(const QFileInfo& info);

 signals:
  void open_path(const QString& path);

 private:
  void init();
  void handle_click();

 private:
  QFileInfo info_;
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

 private:
  void init();
  void add_item(const QFileInfo& file_info);
  void handle_click_back_btn();

 private:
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
