#include "time_widget.h"
#include <QApplication>
#include <QDateTime>
#include <QGraphicsDropShadowEffect>
#include <QHotkey>
#include <QPainter>
#include <QTimer>
#include <cmath>
#include "utils/system_usage.h"
#include "utils/tools.h"

//////////////////////////////////////////////////////////////////////////////

TimeWidget::TimeWidget(QWidget *parent) : QWidget(parent) { init(); }

TimeWidget::~TimeWidget() {}

void TimeWidget::start() { timer_id_ = startTimer(16); }

void TimeWidget::stop() {
  if (timer_id_ != 0) {
    killTimer(timer_id_);
  }
}

void TimeWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  Tools::config_painter(painter);
  painter.drawPixmap(0, 0, frame());
}

void TimeWidget::timerEvent(QTimerEvent *event) {
  Q_UNUSED(event)
  update();
}

QPixmap TimeWidget::frame() {
  update_data();

  QPixmap pix(size_);
  pix.fill(Qt::transparent);

  const int k_radius = 13;
  const int k_margin = 4;

  QRect bg_rect{k_margin, k_margin, size_.width() - 2 * k_margin,
                size_.height() - 2 * k_margin};
  draw_bg(&pix, bg_rect, k_radius);

  auto translated_rect = [bg_rect](int x, int y, int width, int height) {
    return QRect(bg_rect.x() + x, bg_rect.y() + y, width, height);
  };

  QRect ddd_rect = translated_rect(10, 6, 45, 17);
  draw_week_day(&pix, ddd_rect);

  QRect date_rect = translated_rect(10, 24, 45, 17);
  draw_date(&pix, date_rect);

  {
    QFont hh_mm_font;
    hh_mm_font.setFamily(text_font_);
    hh_mm_font.setPixelSize(46);
    hh_mm_font.setItalic(true);
    QString str_hh_mm = QString("%1:%2").arg(hh_).arg(mm_);
    int hh_mm_width = Tools::text_width(hh_mm_font, str_hh_mm);
    QRect hh_mm_rect =
        translated_rect(63, 2, hh_mm_width, hh_mm_font.pixelSize());
    QPainter painter(&pix);
    Tools::config_painter(painter);
    painter.setFont(hh_mm_font);
    painter.setPen(color_4);
    painter.drawText(hh_mm_rect, Qt::AlignVCenter | Qt::AlignRight, "88:88");
    painter.setPen(hightlight_hh_mm_ ? color_3 : color_1);
    painter.drawText(hh_mm_rect, Qt::AlignVCenter | Qt::AlignRight, str_hh_mm);

    int ss_height = 20;
    QRect ss_rect{63 + hh_mm_width + 6, hh_mm_rect.bottom() - ss_height - 5,
                  ss_height, ss_height};
    QFont ss_font;
    ss_font.setFamily(text_font_);
    ss_font.setPixelSize(ss_height);
    ss_font.setItalic(true);
    painter.setFont(ss_font);
    painter.setPen(color_4);
    painter.drawText(ss_rect, Qt::AlignVCenter | Qt::AlignLeft, "88");
    painter.setPen(highlight_ss_ ? color_1 : color_3);
    painter.drawText(ss_rect, Qt::AlignVCenter | Qt::AlignLeft, ss_);
  }

  QRect cpu_rect = translated_rect(183, 12, 123, 5);
  draw_cpu(&pix, cpu_rect);
  QRect cpu_text_rect = translated_rect(315, 7, 35, 17);
  draw_cpu_text(&pix, cpu_text_rect);

  QRect ram_rect = translated_rect(206, 32, 100, 5);
  draw_ram(&pix, ram_rect);
  QRect ram_text_rect = translated_rect(315, 27, 35, 17);
  draw_ram_text(&pix, ram_text_rect);

  // filter
  if (1) {
    QPainter painter(&pix);
    Tools::config_painter(painter);
    painter.setPen(Qt::NoPen);
    QColor color{color_1};
    color.setAlpha(50);
    painter.setBrush(color);
    painter.drawPath(Tools::get_rounded_rect_path(bg_rect, k_radius));
  }

  // noise;
  if (0) {
    QPainter painter(&pix);
    Tools::config_painter(painter);
    painter.setPen(Qt::NoPen);
    painter.setBrush(noise_pix_[Tools::random_int(0, noise_pix_.size() - 1)]);
    painter.drawPath(Tools::get_rounded_rect_path(bg_rect, k_radius));
  }

  return pix;
}

void TimeWidget::init() {
  setFixedSize(size_);
  if (noise_pix_.isEmpty()) {
    for (int i = 0; i < 10; ++i) {
      noise_pix_ << Tools::get_noise_pix(size_, 1, 100);
    }
  }
}

void TimeWidget::update_data() {
  QMap<int, QString> week_day_name;
  week_day_name[1] = "Mon";
  week_day_name[2] = "Tue";
  week_day_name[3] = "Wed";
  week_day_name[4] = "Thu";
  week_day_name[5] = "Fri";
  week_day_name[6] = "Sat";
  week_day_name[7] = "Sun";

  QDateTime current_time = QDateTime::currentDateTime();
  QString ddd = week_day_name.value(current_time.date().dayOfWeek());
  QString date = current_time.toString("M.d");
  QString hh = current_time.toString("hh");
  QString mm = current_time.toString("mm");
  QString ss = current_time.toString("ss");

  ss_changed_ = (ss != ss_);
  hh_mm_changed_ = (mm != mm_);

  const int k_ss_hightlight_cycle = 5;
  if (ss_changed_) {
    ss_cycle_ = 0;
  }
  if (ss_cycle_ <= k_ss_hightlight_cycle) {
    ++ss_cycle_;
  }
  highlight_ss_ = (ss_cycle_ <= k_ss_hightlight_cycle);

  const int k_hh_mm_highlight_cycle = 5;
  if (hh_mm_changed_) {
    hh_mm_cycle_ = 0;
  }
  if (hh_mm_cycle_ <= k_hh_mm_highlight_cycle) {
    ++hh_mm_cycle_;
  }
  hightlight_hh_mm_ = (hh_mm_cycle_ <= k_hh_mm_highlight_cycle);

  week_day_ = ddd;
  date_ = date;
  hh_ = hh;
  mm_ = mm;
  ss_ = ss;

  const int k_usage_cycle = 62;
  if (!inited_ || usage_cycle_ >= k_usage_cycle) {
    cpu_ = SystemUsage::GetCPUUsageByPdh();
    ram_ = SystemUsage::GetRamPercentage();
  }
  ++usage_cycle_;
  if (usage_cycle_ > k_usage_cycle) {
    usage_cycle_ = 0;
  }

  if (!inited_) {
    inited_ = true;
  }
}

void TimeWidget::draw_bg(QPixmap *pix, const QRect &bg_rect, int bg_radius) {
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);
  auto calc_alpha = [](int step) {
    return static_cast<int>(std::abs(std::pow(step - 5, 3)));
  };
  for (int i = 0; i <= 5; ++i) {
    int alpha = calc_alpha(i);
    if (alpha < 0) {
      alpha = 0;
    }
    if (alpha > 255) {
      alpha = 255;
    }
    QColor color(46, 47, 48, alpha);
    QPen pen;
    pen.setWidth(2);
    pen.setColor(color);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(Tools::get_rounded_rect_path(
        bg_rect.adjusted(-i, -i, i, i), bg_radius + i));
  }
  painter.setPen(Qt::NoPen);
  painter.setBrush(Qt::black);
  painter.drawPath(Tools::get_rounded_rect_path(bg_rect, bg_radius));
}

void TimeWidget::draw_week_day(QPixmap *pix, const QRect &rect) {
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);

  QFont font;
  font.setFamily(text_font_);
  font.setItalic(true);
  font.setPixelSize(rect.height());
  painter.setFont(font);
  painter.setPen(color_4);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, "888");
  painter.setPen(color_2);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, week_day_);
}

void TimeWidget::draw_date(QPixmap *pix, const QRect &rect) {
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);

  QFont font;
  font.setFamily(text_font_);
  font.setPixelSize(rect.height());
  font.setItalic(true);
  painter.setFont(font);
  painter.setPen(color_3);
  painter.drawRoundedRect(rect, 2, 2);
  int diff = 2;
  painter.setPen(color_4);
  painter.drawText(rect.adjusted(diff, diff, -diff, -diff),
                   Qt::AlignVCenter | Qt::AlignRight, "88.88");
  painter.setPen(color_2);
  painter.drawText(rect.adjusted(diff, diff, -diff, -diff),
                   Qt::AlignVCenter | Qt::AlignRight, date_);
}

void TimeWidget::draw_cpu(QPixmap *pix, const QRect &rect) {
  double ratio = cpu_ / 100;
  if (cpu_ < 10) {
    ratio = cpu_ / 10;
  }
  int amount = 25;
  int spacing = 2;
  double width =
      static_cast<double>(rect.width() - spacing * (amount - 1)) / amount;
  if (current_cpu_shed_ < 0) {
    current_cpu_shed_ = amount - 1;
  }
  int shed = amount - static_cast<int>(ratio * amount);
  int speed = 0;
  if (shed != current_cpu_shed_) {
    speed = (shed - current_cpu_shed_) / std::abs(shed - current_cpu_shed_);
  }
  current_cpu_shed_ += speed;
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);
  double draw_x = 0;
  for (int i = 0; i < amount; ++i) {
    QColor color = i < current_cpu_shed_ ? color_4 : color_1;
    painter.setBrush(color);
    painter.drawRoundedRect(
        QRectF(rect.left() + draw_x, rect.top(), width, rect.height()), 1, 1);
    draw_x += width + spacing;
  }
}

void TimeWidget::draw_ram(QPixmap *pix, const QRect &rect) {
  double ratio = static_cast<double>(ram_) / 100;
  int amount = 20;
  int spacing = 2;
  double width =
      static_cast<double>(rect.width() - spacing * (amount - 1)) / amount;
  if (current_ram_shed_ < 0) {
    current_ram_shed_ = amount - 1;
  }
  int shed = amount - static_cast<int>(ratio * amount);
  int speed = 0;
  if (shed != current_ram_shed_) {
    speed = (shed - current_ram_shed_) / std::abs(shed - current_ram_shed_);
  }
  current_ram_shed_ += speed;
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);
  double draw_x = 0;
  for (int i = 0; i < amount; ++i) {
    QColor color = i < shed ? color_4 : color_1;
    painter.setBrush(color);
    painter.drawRoundedRect(
        QRectF(rect.left() + draw_x, rect.top(), width, rect.height()), 1, 1);
    draw_x += width + spacing;
  }
}

void TimeWidget::draw_cpu_text(QPixmap *pix, const QRect &rect) {
  double percent = static_cast<int>(cpu_);
  QString text;
  if (percent > 0) {
    text = QString::number(static_cast<int>(percent));
  } else {
    int num = static_cast<int>(percent / 0.1);
    text = "." + QString::number(num);
  }
  if (percent >= 100) {
    text = "hh";
  }
  text += " %";
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);
  QFont font(text_font_);
  font.setItalic(true);
  font.setPixelSize(rect.height());
  painter.setFont(font);
  painter.setPen(color_4);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, "88 8");
  painter.setPen(color_1);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, text);
}

void TimeWidget::draw_ram_text(QPixmap *pix, const QRect &rect) {
  int percent = static_cast<int>(ram_);
  QString text = QString::number(percent);
  if (percent >= 100) {
    text = "hh";
  }
  text += " %";
  if (!pix) {
    return;
  }
  QPainter painter(pix);
  Tools::config_painter(painter);
  QFont font(text_font_);
  font.setItalic(true);
  font.setPixelSize(rect.height());
  painter.setFont(font);
  painter.setPen(color_4);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, "88 8");
  painter.setPen(color_1);
  painter.drawText(rect, Qt::AlignVCenter | Qt::AlignRight, text);
}
