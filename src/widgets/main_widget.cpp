#include "main_widget.h"
#include <QDebug>
#include <QHBoxLayout>
#include <QHotkey>
#include <QKeyEvent>
#include <QPainter>
#include <QStackedWidget>
#include <QTimer>
#include "blur_window.h"
#include "calendar_widget.h"
#include "cmd_widget.h"
#include "lock_widget.h"
#include "movie_widget.h"
#include "nah_widget.h"
#include "rounded_rect_noise_widget.h"
#include "time_widget.h"
#include "utils/drag_move.h"
#include "utils/tools.h"

MainWidget::MainWidget(QWidget* parent) : QWidget(parent) { init(); }

MainWidget::~MainWidget() {
  if (blur_window_) {
    blur_window_->deleteLater();
  }
}

void MainWidget::init() {
  if (inited_) {
    return;
  }
  inited_ = true;

  setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_TranslucentBackground);

  {
    ptr_time_framer_ = new TimeWidget(this);
    add_page(TIME, ptr_time_framer_);
  }

  {
    cmd_widget_ = new CmdWidget(this);
    connect(cmd_widget_, &CmdWidget::kill_app_signal, this,
            &MainWidget::kill_app_signal);
    connect(cmd_widget_, &CmdWidget::toggle_background_blur, this,
            &MainWidget::handle_cmd_widget_toggle_bg);
    add_page(CMD, cmd_widget_);
  }

  {
    lock_widget_ = new LockWidget(this);
    add_page(LOCK, lock_widget_);
  }

  {
    calendar_widget_ = new CalendarWidget(this);
    add_page(CALENDAR, calendar_widget_);
  }

  {
    nah_widget_ = new NahWidget(this);
    add_page(NAH, nah_widget_);
  }

  {
    movie_widget_ = new MovieWidget(nullptr);
    movie_widget_->move(0, 0);
    movie_widget_->hide();
  }

  QSize desktop_size = Tools::desktop_size();

  setFixedSize(370, 58);
  move(desktop_size.width() - width(), 0);
  show();

  target_geometry_ = geometry();

  MouseMoveManager::instance()->register_widget(this);

  register_user_input_cb(std::bind(&MainWidget::handle_input_hook, this,
                                   std::placeholders::_1, std::placeholders::_2,
                                   std::placeholders::_3));
}

void MainWidget::start() {
  int interval = 16;
  startTimer(interval);
  if (ptr_time_framer_) {
    ptr_time_framer_->start();
  }
  NoisePixResource::instance()->init_resource_async();
}

void MainWidget::timerEvent(QTimerEvent* event) {
  Q_UNUSED(event)
  if (!isVisible()) {
    return;
  }
  QRect time_widget_hide_rect =
      QRect(Tools::desktop_size().width() - 370, 0, 370, 58)
          .adjusted(-5, 0, 10, 0);
  if (!time_widget_hide_rect.contains(QCursor::pos())) {
    last_cursor_pos_ = QCursor::pos();
  }
  if (current_mode() == TIME &&
      !time_widget_hide_rect.contains(QCursor::pos())) {
    if (pos() != QPoint(Tools::desktop_size().width() - 370, 0)) {
      move(Tools::desktop_size().width() - 370, 0);
    }
  }
  if (current_mode() == TIME &&
      time_widget_hide_rect.contains(QCursor::pos())) {
    move_horizontal_ = (last_cursor_pos_.y() < 58);
    int move_x, move_y;
    if (move_horizontal_) {
      move_y = 0;
      move_x = QCursor::pos().x() + 5;
    } else {
      move_x = Tools::desktop_size().width() - 370;
      move_y = QCursor::pos().y() - 58;
    }
    move(move_x, move_y);
  }

  do {
    if (current_mode() != CMD) {
      break;
    }
    if (!cmd_widget_) {
      break;
    }
    QCursor cursor = cmd_widget_->drag_region(pos()).contains(QCursor::pos())
                         ? Qt::PointingHandCursor
                         : Qt::ArrowCursor;
    setCursor(cursor);
    if (!hasFocus()) {
      activateWindow();
    }
    if (!blur_window_) {
      blur_window_ = new BlurWindow(nullptr);
      blur_window_->setFixedSize(CmdWidget::none_shade_size());
    }
    if (!blur_window_->isVisible() && show_blur_window_) {
      QPoint move_pos{CmdWidget::shade_width() + x(),
                      CmdWidget::shade_width() + y()};
      blur_window_->move(move_pos);
      blur_window_->show();
      Tools::raise_window(blur_window_->winId());
    }
  } while (0);
  if ((current_mode() == CALENDAR || current_mode() == MOVIE) && !hasFocus()) {
    activateWindow();
  }

  if (current_mode() != CMD && blur_window_ && blur_window_->isVisible()) {
    blur_window_->hide();
  }

  if (current_mode() == TIME) {
    set_to_page(TIME);
  }

  if (phasing()) {
    change_geometry();
  }

  if (current_mode() == MOVIE && movie_widget_) {
    //    movie_widget_->start();
  }

  if (current_mode() != MOVIE) {
    Tools::raise_window(winId());
  }

  if (current_mode() == MOVIE && movie_widget_) {
    Tools::raise_window(movie_widget_->winId());
  }
}

void MainWidget::keyPressEvent(QKeyEvent* event) {
  int key = event->key();
  if (key == Qt::Key_Escape) {
    change_mode(TIME);
  }
}

void MainWidget::moveEvent(QMoveEvent* event) {
  if (current_mode() == CMD && blur_window_ && blur_window_->isVisible()) {
    QPoint move_pos{CmdWidget::shade_width() + event->pos().x(),
                    CmdWidget::shade_width() + event->pos().y()};
    blur_window_->move(move_pos);
  }
}

void MainWidget::focusInEvent(QFocusEvent* event) {
  Q_UNUSED(event)
  if (blur_window_ && blur_window_->isVisible()) {
    Tools::raise_window(blur_window_->winId());
    Tools::raise_window(winId());
  }
}

MainWidget::Mode MainWidget::current_mode() const {
  if (phasing()) {
    return UNKNOWN;
  }
  return target_mode_;
}

MainWidget::Mode MainWidget::target_mode() const { return target_mode_; }

void MainWidget::change_geometry() {
  if (!phasing()) {
    return;
  }
  if (phase_ >= phase_steps_) {
    phase_ = -1;
    geometry_diff_ = QRect(0, 0, 0, 0);
    return;
  }
  double x = (geometry().x() + geometry_diff_.x());
  double y = (geometry().y() + geometry_diff_.y());
  double w = (geometry().width() + geometry_diff_.width());
  double h = (geometry().height() + geometry_diff_.height());
  move(static_cast<int>(x), static_cast<int>(y));
  setFixedSize(static_cast<int>(w), static_cast<int>(h));
  ++phase_;
}

void MainWidget::change_mode(MainWidget::Mode mode) {
  if (mode == current_mode()) {
    return;
  }
  target_mode_ = mode;

  bool show_movie_widget = (target_mode_ == MOVIE);

  if (movie_widget_) {
    movie_widget_->setVisible(show_movie_widget);
  }

  if (!show_movie_widget) {
    if (target_mode() != TIME) {
      set_to_page(mode);
    }
    if (target_mode() == CMD) {
      show_blur_window_ = true;
    }
  }

  if (show_movie_widget) {
    show_blur_window_ = false;
  }

  begin_phase();
}

void MainWidget::handle_unlock() {
  if (current_mode() == NAH && nah_widget_) {
    nah_widget_->handle_unlock();
  }
}

bool MainWidget::phasing() const { return phase_ >= 0; }

void MainWidget::set_to_page(MainWidget::Mode mode) {
  if (!stack_widget_) {
    return;
  }
  if (!mode_index_map_.contains(mode)) {
    return;
  }
  int index = mode_index_map_.value(mode);
  if (index < 0 || index > stack_widget_->count() - 1) {
    return;
  }
  stack_widget_->setCurrentIndex(index);
}

void MainWidget::add_page(Mode mode, QWidget* widget) {
  QHBoxLayout* main_layout = qobject_cast<QHBoxLayout*>(this->layout());
  if (!main_layout) {
    main_layout = new QHBoxLayout(this);
    main_layout->setSpacing(0);
    main_layout->setContentsMargins(0, 0, 0, 0);
    setLayout(main_layout);
  }

  if (!stack_widget_) {
    stack_widget_ = new QStackedWidget(this);
    main_layout->addWidget(stack_widget_);
  }

  if (widget) {
    QWidget* page_widget = new QWidget(this);
    QHBoxLayout* page_widget_layout = new QHBoxLayout(page_widget);
    page_widget_layout->setContentsMargins(0, 0, 0, 0);
    page_widget_layout->setSpacing(0);
    page_widget->setLayout(page_widget_layout);
    page_widget_layout->addWidget(widget);
    stack_widget_->addWidget(page_widget);
    int index = stack_widget_->indexOf(page_widget);
    mode_index_map_.insert(mode, index);
  }
}

void MainWidget::begin_phase() {
  QSize desk_size = Tools::desktop_size();

  if (TIME == target_mode_) {
    target_geometry_ = QRectF(desk_size.width() - 370, 0, 370, 58);
  } else if (CMD == target_mode_) {
    const QSizeF k_size{CmdWidget::widget_size()};
    target_geometry_ = QRectF((desk_size.width() - k_size.width()) / 2,
                              (desk_size.height() - k_size.height()) / 2,
                              k_size.width(), k_size.height());
  } else if (LOCK == target_mode_) {
    target_geometry_ = QRectF(QPointF(0, 0), desk_size);
  } else if (CALENDAR == target_mode_ && calendar_widget_) {
    target_geometry_ =
        QRectF((desk_size.width() - calendar_widget_->width()) / 2,
               (desk_size.height() - calendar_widget_->height()) / 2,
               calendar_widget_->width(), calendar_widget_->height());
  } else if (NAH == target_mode_ && nah_widget_) {
    target_geometry_ = QRectF(QPoint(0, 0), Tools::desktop_size());
  } else if (MOVIE == target_mode_ && movie_widget_) {
    target_geometry_ = QRectF(Tools::desktop_size().width(), 0, 2, 2);
  } else {
    target_geometry_ = QRectF(0, 0, 0, 0);
  }

  phase_steps_ = 5;

  if (LOCK == target_mode_ || MOVIE == target_mode_) {
    phase_steps_ = 1;
  }

  phase_ = 0;
  double diff_x = (target_geometry_.x() - geometry().x()) / phase_steps_;
  double diff_y = (target_geometry_.y() - geometry().y()) / phase_steps_;
  double diff_w =
      (target_geometry_.width() - geometry().width()) / phase_steps_;
  double diff_h =
      (target_geometry_.height() - geometry().height()) / phase_steps_;

  geometry_diff_ = QRectF(diff_x, diff_y, diff_w, diff_h);
}

void MainWidget::handle_cmd_widget_toggle_bg() {
  if (!blur_window_) {
    return;
  }
  show_blur_window_ = !show_blur_window_;
  blur_window_->setVisible(show_blur_window_);
}

void MainWidget::handle_input_hook(int code, WPARAM wParam, LPARAM lParam) {
  Q_UNUSED(lParam)
  // 锁定模式下不理会输入;
  if (current_mode() == LOCK || current_mode() == NAH || code != HC_ACTION) {
    return;
  }

  // 分发给电影控件;
  if (current_mode() == MOVIE && movie_widget_) {
    movie_widget_->handle_user_input(wParam, lParam);
  }

  // MainWidget里只允许滚轮点击;
  if (wParam != WM_MBUTTONDOWN) {
    return;
  }

  qint64 current_msec = QDateTime::currentDateTime().toMSecsSinceEpoch();

  constexpr qint64 k_interval = 1000;

  if (current_msec < mouse_wheel_cmd_activate_msec_) {
    mouse_wheel_cmd_activate_msec_ = 0;
    return;
  }

  // 超过指定时间, 视为激活操作;
  if (current_msec - mouse_wheel_cmd_activate_msec_ > k_interval) {
    mouse_wheel_cmd_activate_msec_ = current_msec;
    return;
  }

  //指定时间内, 允许操作;
  if (current_mode() != MOVIE) {
    change_mode(MOVIE);
  } else {
    change_mode(TIME);
  }

  // 已经操作过, 重置激活时间;
  mouse_wheel_cmd_activate_msec_ = 0;
}
