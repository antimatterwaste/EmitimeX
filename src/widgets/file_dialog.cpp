#include "file_dialog.h"
#include <QDebug>
#include <QDir>
#include <QGridLayout>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>

FileDialog::FileDialog(QWidget* parent) : QWidget(parent) { init(); }

FileDialog::~FileDialog() {}

void FileDialog::open(const QString& path) {
  if (item_container_) {
    QList<FileDialogItem*> items =
        item_container_->findChildren<FileDialogItem*>();
    for (int i = 0; i < items.size(); ++i) {
      FileDialogItem* item = items[i];
      if (!item) {
        continue;
      }
      if (item_layout_) {
        item_layout_->removeWidget(item);
      }
      item->deleteLater();
    }
  }

  do {
    if (path.isEmpty()) {
      break;
    }
    QDir dir(path);
    if (!dir.exists()) {
      qDebug() << "path doesn't exist:" << path;
      is_current_dir_root_ = true;
      return;
    }

    current_dir_ = dir;
    is_current_dir_root_ = false;
    dir.setFilter(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
    dir.setSorting(QDir::DirsFirst | QDir::Name);

    QFileInfoList infoList = dir.entryInfoList();

    for (const QFileInfo& info : infoList) {
      add_item(info);
    }
  } while (0);

  do {
    if (!path.isEmpty()) {
      break;
    }
    is_current_dir_root_ = true;
    for (auto item : QDir::drives()) {
      add_item(item);
    }
  } while (0);
}

void FileDialog::init() {
  const QSize k_size{800, 600};
  if (size() != k_size) {
    setFixedSize(k_size);
  }
  if (!main_layout_) {
    main_layout_ = new QVBoxLayout(this);
    main_layout_->setContentsMargins(0, 0, 0, 0);
    main_layout_->setSpacing(20);
    setLayout(main_layout_);
  }
  if (!top_control_widget_) {
    top_control_widget_ = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(top_control_widget_);
    QPushButton* button = new QPushButton(top_control_widget_);
    connect(button, &QPushButton::clicked, this,
            &FileDialog::handle_click_back_btn);
    layout->addWidget(button);
    layout->addSpacerItem(
        new QSpacerItem(0, 1, QSizePolicy::Expanding, QSizePolicy::Fixed));
    main_layout_->addWidget(top_control_widget_);
  }
  if (!item_scroll_area_) {
    item_scroll_area_ = new QScrollArea(this);
    item_scroll_area_->setFixedSize(800, 600);
    item_scroll_area_->setStyleSheet(
        "QScrollArea{background-color:red;border:0px;}");
    item_scroll_area_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    main_layout_->addWidget(item_scroll_area_);
  }
  if (!item_container_) {
    item_container_ = new QWidget(this);
    item_scroll_area_->setWidget(item_container_);
  }
  if (!item_layout_) {
    item_layout_ = new QGridLayout(item_container_);
    item_layout_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    item_layout_->setSpacing(10);
    item_container_->setLayout(item_layout_);
  }
}

void FileDialog::add_item(const QFileInfo& file_info) {
  if (!item_layout_) {
    return;
  }
  FileDialogItem* new_item = new FileDialogItem(this);
  connect(new_item, &FileDialogItem::open_path, this, &FileDialog::open);
  new_item->set_info(file_info);
  const int k_col_max = 6;
  int index = item_layout_->count();
  int row = index / k_col_max;
  int col = index % k_col_max;

  item_layout_->addWidget(new_item, row, col);

  int margins = item_layout_->contentsMargins().top() +
                item_layout_->contentsMargins().bottom();
  int row_count = item_layout_->count() / k_col_max + 1;
  int spacing = item_layout_->spacing() * (row_count - 1);
  int widget_height = row_count * new_item->height();
  item_container_->setFixedHeight(margins + spacing + widget_height);
  item_container_->setFixedWidth(width());
}

void FileDialog::handle_click_back_btn() {
  QString path = current_dir_.path() + "/..";
  if (!is_drive_root(current_dir_) && QDir().exists(path)) {
    open(path);
    return;
  }
  open("");
}

bool FileDialog::is_drive_root(const QFileInfo& info) {
  return QFileInfo(info.absoluteFilePath() + "/..").absoluteFilePath() ==
         info.absoluteFilePath();
}

bool FileDialog::is_drive_root(const QDir& dir) {
  return QDir(dir.absolutePath() + "/..").absolutePath() == dir.absolutePath();
}

FileDialogItem::FileDialogItem(QWidget* parent) : ClickLabel(parent) { init(); }

FileDialogItem::~FileDialogItem() {}

void FileDialogItem::set_info(const QFileInfo& info) {
  const QSize k_pix_size{100, 120};
  QPixmap pix(k_pix_size);
  pix.fill(info.isDir() ? Qt::green : Qt::white);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.drawText(
      pix.rect(), Qt::AlignCenter,
      FileDialog::is_drive_root(info) ? info.filePath() : info.fileName());
  if (size() != k_pix_size) {
    setFixedSize(k_pix_size);
  }
  setPixmap(pix);
  info_ = info;
}

void FileDialogItem::init() {
  connect(this, &FileDialogItem::clicked, this, &FileDialogItem::handle_click);
}

void FileDialogItem::handle_click() {
  if (!info_.isDir()) {
    return;
  }
  emit open_path(info_.filePath());
}
