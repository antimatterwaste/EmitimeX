#include "file_dialog.h"
#include <QDebug>
#include <QDir>
#include <QGridLayout>
#include <QMoveEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include "blur_window.h"
#include "utils/tools.h"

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
  setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_TranslucentBackground);
  const QSize k_size{800, 600};
  installEventFilter(this);

  if (size() != k_size) {
    setFixedSize(k_size);
  }

  if (!main_widget_) {
    main_widget_ = new QWidget(this);
    main_widget_->installEventFilter(this);
    main_widget_->setFixedSize(size());
    main_widget_->setWindowFlags(Qt::FramelessWindowHint | Qt::Tool |
                                 Qt::WindowStaysOnTopHint);
    main_widget_->setAttribute(Qt::WA_NoSystemBackground);
    main_widget_->setAttribute(Qt::WA_TranslucentBackground);
    main_widget_->update();
  }

  if (!blur_window_) {
    blur_window_ = new BlurWindow(this);
    blur_window_->setFixedSize(width() - 20, height() - 20);
    blur_window_->move(5, 5);
  }

  if (!main_layout_) {
    main_layout_ = new QVBoxLayout(main_widget_);
    main_layout_->setContentsMargins(20, 20, 20, 20);
    main_layout_->setSpacing(20);
    main_widget_->setLayout(main_layout_);
  }
  if (!top_control_widget_) {
    top_control_widget_ = new QWidget(main_widget_);
    QHBoxLayout* layout = new QHBoxLayout(top_control_widget_);
    QPushButton* button = new QPushButton(top_control_widget_);
    button->setStyleSheet(
        "QPushButton {background-color: rgba(255, 134, 70, 100); color: "
        "rgb(255, 144, 73); font-size:14px;"
        "border-radius: 5px; padding: 8px 16px; border: none; }");
    button->setText("<-");
    connect(button, &QPushButton::clicked, this,
            &FileDialog::handle_click_back_btn);
    layout->addWidget(button);
    layout->addSpacerItem(
        new QSpacerItem(0, 1, QSizePolicy::Expanding, QSizePolicy::Fixed));
    main_layout_->addWidget(top_control_widget_);
  }
  if (!item_scroll_area_) {
    item_scroll_area_ = new QScrollArea(main_widget_);
    item_scroll_area_->setFixedSize(800, 478);
    item_scroll_area_->setStyleSheet(
        "QScrollArea{background-color:transparent;border:0px;}");
    item_scroll_area_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    item_scroll_area_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    main_layout_->addWidget(item_scroll_area_);
  }
  if (!item_container_) {
    item_container_ = new QWidget(main_widget_);
    item_container_->setStyleSheet("background-color:transparent;");
    item_container_->setFixedWidth(main_widget_->width() - 10);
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
  if (!item_layout_ || !main_widget_) {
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
                item_layout_->contentsMargins().bottom() + main_layout_->contentsMargins().top() + main_layout_->contentsMargins().bottom();
  int row_count = item_layout_->count() / k_col_max + 1;
  int spacing = item_layout_->spacing() * (row_count - 1);
  int widget_height = row_count * new_item->height();
  item_container_->setFixedHeight(margins + spacing + widget_height);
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

bool FileDialog::eventFilter(QObject* obj, QEvent* event) {
  if (obj == this && event->type() == QEvent::Show && blur_window_ &&
      main_widget_) {
    blur_window_->show();
    main_widget_->show();
    blur_window_->raise();
    main_widget_->raise();
  }
  if (obj == this && event->type() == QEvent::Hide && blur_window_ &&
      main_widget_) {
    blur_window_->hide();
    main_widget_->hide();
  }
  if (obj == this && event->type() == QEvent::Move && blur_window_ &&
      main_widget_) {
    QPoint zero_pt = static_cast<QMoveEvent*>(event)->pos();
    blur_window_->move(zero_pt +
                       QPoint((width() - blur_window_->width()) / 2,
                              (height() - blur_window_->height()) / 2));
    main_widget_->move(zero_pt);
  }
  if (obj && obj == main_widget_ && QEvent::Paint == event->type()) {
    QPainter painter(main_widget_);
    QPixmap pix = Tools::rounded_shaded_rect_pix(
        15, 8, QColor(0, 0, 0, 150), QColor(/*149, 59, 0*/ "#7B2A1B"), size());
    painter.drawPixmap(0, 0, pix);
    return true;
  }

  return QWidget::eventFilter(obj, event);
}

FileDialogItem::FileDialogItem(QWidget* parent) : ClickLabel(parent) { init(); }

FileDialogItem::~FileDialogItem() {}

void FileDialogItem::set_info(const QFileInfo& info) {
  if (!label_) {
    return;
  }
  const QSize k_icon_size{64, 74};
  const QSize k_text_size{90, 40};
  const int k_spacing = 6;

  QPixmap pix(label_->size());
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  if(info.isDir()){
    int off_x = (pix.width() - k_icon_size.width()) / 2;
    painter.setPen(QColor(231, 114, 91));
    painter.setBrush(QColor(222, 79, 79, 100));
    int layers = 2;
    int layer_width = static_cast<int>(40 / static_cast<double>(layers));
//    for(int i = 0; i < layers; ++i){
//        QPolygon polygon;
//        int points[] = {off_x + , 0, off_x + 50, 24, off_x + 50, k_icon_size.height(), off_x, k_icon_size.height() - 24};
//        polygon.setPoints(4, points);
//        painter.drawPolygon(polygon);
//    }
    QPolygon polygon_1;
    int points_1[] = {off_x + k_icon_size.width() - 50, 0, off_x + k_icon_size.width(), 24, off_x + k_icon_size.width(), k_icon_size.height(), off_x + k_icon_size.width() - 50, k_icon_size.height() - 24};
    polygon_1.setPoints(4, points_1);
    painter.drawPolygon(polygon_1);
    QPolygon polygon;
    int points[] = {off_x, 0, off_x + 50, 24, off_x + 50, k_icon_size.height(), off_x, k_icon_size.height() - 24};
    polygon.setPoints(4, points);
    painter.drawPolygon(polygon);
  }else{
      painter.setPen(QColor(255, 140, 58));
      painter.setBrush(QColor(255, 140, 58, 100));
      QPolygon polygon;
      int off_x = (pix.width() - k_icon_size.width()) / 2;
      int points[] = {off_x, 0, off_x + 50, 0, off_x + 64, 14, off_x + 64, k_icon_size.height(), off_x + 0, k_icon_size.height() };
      polygon.setPoints(5, points);
      painter.drawPolygon(polygon);
  }
  painter.setBrush(Qt::NoBrush);
  painter.setPen(QColor(250, 147, 111));
  QFont font;
  font.setFamily("microsoft yahei");
  font.setPixelSize(13);
  painter.setFont(font);
  QStringList str_list = Tools::split_str_by_width(FileDialog::is_drive_root(info) ? info.filePath() : info.fileName(), QFontMetrics(painter.font()), k_text_size.width(), "");
  int draw_x = 0;
  int draw_y = k_icon_size.height() + k_spacing;
  int draw_width = pix.width();
  int draw_height = QFontMetrics(painter.font()).height();
  for(int i = 0; i < str_list.size(); ++i){
      QString str = str_list[i];
      if(k_text_size.height() - (i + 1) * QFontMetrics(painter.font()).height() < QFontMetrics(painter.font()).height()){
          str = QFontMetrics(painter.font()).elidedText(str + "...", Qt::ElideRight, draw_width);
          painter.drawText(draw_x, draw_y, draw_width, draw_height, Qt::AlignCenter, str);
          break;
      }
      painter.setBrush(Qt::NoBrush);
      painter.drawText(draw_x, draw_y, draw_width, draw_height, Qt::AlignCenter, str.simplified());
      draw_y += draw_height;
  }
  label_->setPixmap(pix);
  info_ = info;
}

void FileDialogItem::enterEvent(QEvent* event) {
  Q_UNUSED(event)
  if (!label_ || !animation_) {
    return;
  }
  if (animation_->state() == QPropertyAnimation::Running) {
    animation_->stop();
  }
  QPoint start = label_->pos();
  QPoint end = QPoint((width() - label_->width()) / 2, 0);
  animation_->setStartValue(start);
  animation_->setEndValue(end);
  animation_->start();
}

void FileDialogItem::leaveEvent(QEvent* event) {
  Q_UNUSED(event)
  if (!label_ || !animation_) {
    return;
  }
  if (animation_->state() == QPropertyAnimation::Running) {
    animation_->stop();
  }
  QPoint start = label_->pos();
  QPoint end = QPoint((width() - label_->width()) / 2,
                      (height() - label_->height()) / 2);
  animation_->setStartValue(start);
  animation_->setEndValue(end);
  animation_->start();
}

void FileDialogItem::init() {
  setFixedSize(115, 145);
  connect(this, &FileDialogItem::clicked, this, &FileDialogItem::handle_click);
  if (!label_) {
    label_ = new QLabel(this);
    label_->setFixedSize(width() - 20, height() - 20);
    label_->move(10, 10);
  }
  if (!animation_) {
    animation_ = new QPropertyAnimation(label_, "pos", this);
    animation_->setDuration(100);
  }
}

void FileDialogItem::handle_click() {
  if (!info_.isDir()) {
    return;
  }
  emit open_path(info_.filePath());
}
