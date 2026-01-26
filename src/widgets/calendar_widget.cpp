#include "calendar_widget.h"
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QTimer>
#include "click_label.h"
#include "utils/tools.h"

const int kNItemDisplayR = 6;
const int kNItemDisplayC = 7;
const int kDisplayVOffset = 50;
const int kDisplayWidgetBottomMargin = 20;
const QSize kCalendarWidgetSize = QSize(386, 430);
const int kDayNameItemHeight = 30;
const QSize kDisplayWidgetSize = QSize(364, 344);
const QSize kDayNameItemSize = QSize(55, kDayNameItemHeight);
const QSize kPreviousNextLabelSize = QSize(20, 20);
const QSize kLocateTodayLabelSize = QSize(30, 30);
const int kPreviousNextLabelSpacing = 20;
const int kLocateLabel2PreviousLabelSpacing = 20;
const int kPreviousNextLabelRightMargin = 20;
const QColor kCurrentMonthDayColor = QColor(Qt::white);
const QColor kOtherMonthDayColor = QColor("#7d7d7d");
const QColor kTodayColor = QColor(Qt::white);
const QColor kTodayBgColor = QColor(30, 194, 164);
const QColor kTitleColor = QColor(Qt::white);
const QColor kSeperatorColor = QColor("#888888");
const int kSeperatorLineWidth = 1;
const QColor kDefaultBgColor = QColor(0, 0, 0, 200);
const QColor kFocusInBorderColor = "#a8abb0";

CalendarWidget::CalendarWidget(QWidget *parent /*= nullptr*/,
                               const QMap<QDate, QString> &holiday_map)
    : QWidget(parent),
      item_display_(nullptr),
      title_label_(nullptr),
      previous_label_(nullptr),
      next_label_(nullptr),
      locate_today_label_(nullptr),
      bg_color_(kDefaultBgColor),
      is_rounded_corner_(true),
      round_corner_radious_(10),
      is_show_seperator_(true),
      is_focus_in_(false),
      second_timer_(nullptr),
      show_animation_(nullptr),
      holiday_map_(holiday_map) {
  setFixedSize(kCalendarWidgetSize);
  init_widget();
}

CalendarWidget::~CalendarWidget() {}

void CalendarWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(bg_color_);
  QRect bg_rect(4, 4, width() - 8, height() - 8);
  if (!is_rounded_corner_) {
    painter.drawRect(bg_rect);
  } else {
    painter.drawRoundedRect(bg_rect, round_corner_radious_,
                            round_corner_radious_);
  }
  QPen line_pen;
  line_pen.setColor(kSeperatorColor);
  line_pen.setWidth(kSeperatorLineWidth);
  if (is_show_seperator_) {
    painter.setPen(line_pen);
    painter.setBrush(Qt::NoBrush);
    painter.setRenderHint(QPainter::Antialiasing, false);
    int seperator_line_y = kDisplayVOffset;
    painter.drawLine(QPoint(18, seperator_line_y),
                     QPoint(width() - 18, seperator_line_y));
  }
  if (is_focus_in_) {
    line_pen.setWidth(4);
    line_pen.setColor(kFocusInBorderColor);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(line_pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rect());
  }
}

void CalendarWidget::keyPressEvent(QKeyEvent *event) {
  do {
    if (Qt::ControlModifier == event->modifiers()) {
      break;
    }
    int key = event->key();
    if ((Qt::Key_Left == key || Qt::Key_Up == key)) {
      display_previous_month_slot();
    }
    if (Qt::Key_Right == key || Qt::Key_Down == key) {
      display_next_month_slot();
    }
    if (Qt::Key_Backspace == key) {
      display_current_month_slot();
    }
  } while (false);
  return QWidget::keyPressEvent(event);
}

void CalendarWidget::focusInEvent(QFocusEvent *event) {
  Q_UNUSED(event)
  is_focus_in_ = true;
  update();
}

void CalendarWidget::focusOutEvent(QFocusEvent *event) {
  Q_UNUSED(event)
  is_focus_in_ = false;
  display_current_month_slot();
  update();
}

void CalendarWidget::showEvent(QShowEvent *event) {
  Q_UNUSED(event)
  display_current_month_slot();
}

void CalendarWidget::set_rounded_corner(bool is_rounded, int radios) {
  is_rounded_corner_ = is_rounded;
  round_corner_radious_ = radios;
  update();
}

void CalendarWidget::set_bg_clolor(const QColor &color) {
  bg_color_ = color;
  update();
}

void CalendarWidget::set_seperator_visible(bool is_visible) {
  is_show_seperator_ = is_visible;
  update();
}

void CalendarWidget::init_widget() {
  setWindowFlags(Qt::FramelessWindowHint | Qt::Popup |
                 Qt::NoDropShadowWindowHint);
  setAttribute(Qt::WA_TranslucentBackground);
  setAttribute(Qt::WA_DeleteOnClose);
  QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect;
  shadow->setBlurRadius(10.0);  // 模糊半径（影响阴影柔和度）
  shadow->setColor(QColor(0, 0, 0, 255));
  shadow->setOffset(0, 0);          // 偏移量（0表示四周均匀投影）
  this->setGraphicsEffect(shadow);  // 应用阴影
  if (!item_display_) {
    item_display_ = new CalendarItemDisplayWidget(this, holiday_map_);
    item_display_->move(
        (width() - item_display_->width()) / 2,
        height() - item_display_->height() - kDisplayWidgetBottomMargin);
    item_display_->show();
  }
  if (!title_label_) {
    title_label_ = new ClickLabel(this);
    title_label_->setFixedSize(width(), kDisplayVOffset);
    QFont font;
    font.setFamily("Arial");
    font.setPointSize(14);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    title_label_->setStyleSheet("color:white; padding-left:13px");
    title_label_->setFont(font);
    title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    title_label_->setText(item_display_->get_display_month_str());
  }
  if (!previous_label_) {
    previous_label_ = new ClickLabel(this);
    previous_label_->setFixedSize(kPreviousNextLabelSize);
    previous_label_->set_tree_states_pix(
        QPixmap(":/resources/images/calendar/left_normal.png")
            .scaled(kPreviousNextLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation),
        QPixmap(":/resources/images/calendar/left_hover.png")
            .scaled(kPreviousNextLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation));
    previous_label_->move(width() - kPreviousNextLabelSize.width() * 2 -
                              kPreviousNextLabelSpacing -
                              kPreviousNextLabelRightMargin,
                          (kDisplayVOffset - previous_label_->height()) / 2);
    connect(previous_label_, &ClickLabel::clicked, this,
            &CalendarWidget::display_previous_month_slot);
  }
  if (!next_label_) {
    next_label_ = new ClickLabel(this);
    next_label_->setFixedSize(kPreviousNextLabelSize);
    next_label_->move(width() - kPreviousNextLabelSize.width() -
                          kPreviousNextLabelRightMargin,
                      (kDisplayVOffset - next_label_->height()) / 2);
    next_label_->set_tree_states_pix(
        QPixmap(":/resources/images/calendar/right_normal.png")
            .scaled(kPreviousNextLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation),
        QPixmap(":/resources/images/calendar/right_hover.png")
            .scaled(kPreviousNextLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation));
    connect(next_label_, &ClickLabel::clicked, this,
            &CalendarWidget::display_next_month_slot);
  }
  if (!locate_today_label_) {
    locate_today_label_ = new ClickLabel(this);
    locate_today_label_->setFixedSize(kLocateTodayLabelSize);
    locate_today_label_->set_tree_states_pix(
        QPixmap(":/resources/images/calendar/locate_normal.png")
            .scaled(kLocateTodayLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation),
        QPixmap(":/resources/images/calendar/locate_hover.png")
            .scaled(kLocateTodayLabelSize, Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation));
    locate_today_label_->move(
        previous_label_->x() - kLocateLabel2PreviousLabelSpacing -
            previous_label_->width(),
        (kDisplayVOffset - locate_today_label_->height()) / 2);
    connect(locate_today_label_, &ClickLabel::clicked, this,
            &CalendarWidget::display_current_month_slot);
  }
  display_current_month_slot();
}

void CalendarWidget::display_previous_month_slot() {
  if (item_display_) {
    item_display_->display_previous_month();
  }
  update_title_label();
}

void CalendarWidget::display_next_month_slot() {
  if (item_display_) {
    item_display_->display_next_month();
  }
  update_title_label();
}

void CalendarWidget::display_current_month_slot() {
  if (item_display_) {
    item_display_->display_current_month();
  }
  update_title_label();
}

void CalendarWidget::update_title_label() {
  if (!title_label_ || !item_display_) {
    return;
  }

  QString str = "";
  if (/*item_display_->is_displaying_current_month()*/ false) {
    str = QDateTime::currentDateTime().toString("yyyy.MM.dd");
    str += QString(
               "<font color= #888888 size = 12px>  "
               "[%1]</font>")
               .arg(QDateTime::currentDateTime().toString("hh:mm:ss"));
  } else {
    str = item_display_->get_display_month_str();
  }
  title_label_->setText(str);
}

CalendarItemLabel::CalendarItemLabel(QWidget *parent) : QLabel(parent) {}

CalendarItemLabel::~CalendarItemLabel() {}

void CalendarItemLabel::set_day_number(int day_number, const QColor &text_color,
                                       bool is_today /*= false*/,
                                       bool highlight_bg /*false*/) {
  day_number_ = day_number;
  text_color_ = text_color;
  is_today_ = is_today;
  highlight_bg_ = highlight_bg;
  update();
}

void CalendarItemLabel::set_holiday(const QString &holiday_name) {
  holiday_text_ = holiday_name;
  update();
}

void CalendarItemLabel::paintEvent(QPaintEvent *e) {
  Q_UNUSED(e)
  QPixmap pix(size());
  pix.fill(Qt::transparent);

  QFont font;
  font.setFamily("Arial");
  font.setPointSize(13);

  QFontMetrics metric(font);

  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);

  if (highlight_bg_) {
    painter.setPen(QColor(70, 70, 70));
    painter.setBrush(QColor(30, 30, 30));
    painter.drawRoundedRect(rect(), 3, 3);
  }

  if (is_today_) {
    QSize bg_size = QSize(31, 31);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(kTodayBgColor));
    painter.drawRoundedRect((width() - bg_size.width()) / 2,
                            (height() - bg_size.height()) / 2, bg_size.width(),
                            bg_size.height(), bg_size.width() / 2,
                            bg_size.height() / 2);
  }

  QString kDayStr = QString::number(day_number_);
  int txt_width = metric.width(kDayStr);
  int txt_height = metric.height();

  do {
    if (holiday_text_.isEmpty()) {
      break;
    }
    bool is_work = holiday_text_.contains("补班");
    QColor dot_color = is_work ? Qt::red : Qt::green;
    QString text = is_work ? "班" : "休";
    painter.setPen(Qt::NoPen);
    painter.setBrush(dot_color);
    //    painter.drawRoundedRect(35, 35, 10, 10, 5, 5);
    QFont font;
    font.setFamily("Microsoft YaHei");
    font.setPixelSize(11);
    painter.setFont(font);
    painter.setPen(is_work ? QColor(255, 128, 101) : QColor(69, 198, 214));
    painter.setBrush(Qt::NoBrush);
    painter.drawText(32, 32, 12, 12, Qt::AlignCenter, text);
  } while (0);

  painter.setFont(font);
  painter.setPen(/*is_today ? Qt::black : */ text_color_);
  painter.setBrush(Qt::NoBrush);
  painter.drawText(QRect((width() - txt_width) / 2, (height() - txt_height) / 2,
                         txt_width, txt_height),
                   kDayStr);

  QPainter widget_painter(this);
  widget_painter.drawPixmap(0, 0, pix);
}

CalendarItemDisplayWidget::CalendarItemDisplayWidget(
    QWidget *parent, const QMap<QDate, QString> &holiday_map)
    : QWidget(parent),
      layout_(nullptr),
      current_display_year_(QDate::currentDate().year()),
      current_display_month_(QDate::currentDate().month()),
      is_holiday_set_(false),
      holiday_map_(holiday_map) {
  setFixedSize(kDisplayWidgetSize);
  init_widget();
}

CalendarItemDisplayWidget::~CalendarItemDisplayWidget() {}

void CalendarItemDisplayWidget::set_holiday_map(
    const QMap<QDate, QString> holiday_map) {
  holiday_map_ = holiday_map;
  is_holiday_set_ = true;
}

bool CalendarItemDisplayWidget::is_displaying_current_month() {
  QDateTime current_date = QDateTime::currentDateTime();
  int current_year = current_date.date().year();
  int current_month = current_date.date().month();
  return current_year == current_display_year_ &&
         current_month == current_display_month_;
}

QString CalendarItemDisplayWidget::get_display_month_str() {
  return QDate(current_display_year_, current_display_month_, 1)
      .toString("yyyy.MM");
}

void CalendarItemDisplayWidget::display_previous_month() {
  if (1 == current_display_month_) {
    --current_display_year_;
    current_display_month_ = 12;
  } else {
    --current_display_month_;
  }
  display_month(current_display_year_, current_display_month_);
}

void CalendarItemDisplayWidget::display_next_month() {
  if (12 == current_display_month_) {
    ++current_display_year_;
    current_display_month_ = 1;
  } else {
    ++current_display_month_;
  }
  display_month(current_display_year_, current_display_month_);
}

void CalendarItemDisplayWidget::display_current_month() {
  int current_year = QDate::currentDate().year();
  int current_month = QDate::currentDate().month();
  current_display_year_ = current_year;
  current_display_month_ = current_month;
  display_month(current_display_year_, current_display_month_);
}

void CalendarItemDisplayWidget::init_widget() {
  if (!layout_) {
    layout_ = new QGridLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);
    setLayout(layout_);
    label_list_.clear();
    for (int i = 0; i < kNItemDisplayC * kNItemDisplayR; ++i) {
      CalendarItemLabel *label = new CalendarItemLabel(this);
      label->setFixedSize(52, 52);
      layout_->addWidget(label, i / kNItemDisplayC + 1, i % kNItemDisplayC,
                         Qt::AlignCenter);
      label_list_ << label;
    }
  }

  QFont font;
  font.setFamily("Arial");
  font.setPointSize(11);
  for (int i = 0; i < 7; ++i) {
    QLabel *label = new QLabel(this);
    label->setFixedSize(kDayNameItemSize);
    label->setStyleSheet("color:white");
    label->setAlignment(Qt::AlignCenter);
    label->setFont(font);
    layout_->addWidget(label, i / kNItemDisplayC, i % kNItemDisplayC);
    switch (i) {
      case 0:
        label->setText("Su");
        break;
      case 1:
        label->setText("Mo");
        break;
      case 2:
        label->setText("Tu");
        break;
      case 3:
        label->setText("We");
        break;
      case 4:
        label->setText("Th");
        break;
      case 5:
        label->setText("Fr");
        break;
      case 6:
        label->setText("Sa");
        break;
      default:
        break;
    }
  }
  display_month(current_display_year_, current_display_month_);
}

void CalendarItemDisplayWidget::display_month(int year, int month) {
  current_display_year_ = year;
  current_display_month_ = month;
  if (!layout_) {
    return;
  }
  QDate month_first_day(year, month, 1);
  int first_day_index = month_first_day.dayOfWeek() % 7;
  int last_day_index = first_day_index + month_first_day.daysInMonth() - 1;
  int display_number = -1;
  for (int i = 0; i < label_list_.size(); ++i) {
    if (!label_list_[i]) {
      return;
    }
    if (i < first_day_index) {
      // 上月;
      display_number = month_first_day.addMonths(-1).daysInMonth() -
                       (first_day_index - (i + 1));
      label_list_[i]->set_day_number(display_number, kOtherMonthDayColor, false,
                                     false);
      QString holi_text =
          holiday_map_.value(QDate(month == 1 ? year - 1 : year,
                                   month == 1 ? 12 : month - 1, display_number),
                             "");
      label_list_[i]->set_holiday(holi_text);
    } else if (i > last_day_index) {
      // 下月;
      display_number = i - last_day_index;
      label_list_[i]->set_day_number(display_number, kOtherMonthDayColor, false,
                                     false);
      QString holi_text =
          holiday_map_.value(QDate(month == 12 ? year + 1 : year,
                                   month == 12 ? 1 : month + 1, display_number),
                             "");
      label_list_[i]->set_holiday(holi_text);
    } else {
      // 本月;
      display_number = i - first_day_index + 1;
      label_list_[i]->set_day_number(
          display_number,
          QDate(year, month, display_number) == QDate::currentDate()
              ? kTodayColor
              : kCurrentMonthDayColor,
          QDate(year, month, display_number) == QDate::currentDate(), true);
      QString holi_text =
          holiday_map_.value(QDate(year, month, display_number), "");
      label_list_[i]->set_holiday(holi_text);
    }
  }
}
