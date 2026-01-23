#ifndef TIME_WIDGET_
#define TIME_WIDGET_

//////////////////////////////////////////////////////////////////////////////

#include <QPointer>
#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class TimeWidget : public QWidget {
  Q_OBJECT

 public:
  explicit TimeWidget(QWidget* parent = nullptr);
  ~TimeWidget();
  void start();
  void stop();

 protected:
  void paintEvent(QPaintEvent* event);
  void timerEvent(QTimerEvent* event);

 private:
  void init();
  void update_data();
  void draw_main_panel();
  void draw_bg(QPixmap* pix, const QRect& bg_rect, int bg_radius);
  void draw_week_day(QPixmap* pix, const QRect& rect);
  void draw_date(QPixmap* pix, const QRect& rect);
  void draw_cpu(QPixmap* pix, const QRect& rect);
  void draw_ram(QPixmap* pix, const QRect& rect);
  void draw_cpu_text(QPixmap* pix, const QRect& rect);
  void draw_ram_text(QPixmap* pix, const QRect& rect);
  QPixmap frame();

 private:
  QSize size_{370, 58};
  QList<QPixmap> noise_pix_;
  QString text_font_{"digital-7 mono"};

  QColor main_color{45, 255, 144};
  QColor color_1{main_color};
  QColor color_2{main_color.red(), main_color.green(), main_color.blue(), 220};
  QColor color_3{main_color.red(), main_color.green(), main_color.blue(), 150};
  QColor color_4{main_color.red(), main_color.green(), main_color.blue(), 40};

  QString date_{""};
  QString week_day_{""};
  QString hh_{""};
  QString mm_{""};
  QString ss_{""};

  int timer_id_{0};
  int current_cpu_shed_{-1};
  int current_ram_shed_{-1};
  int usage_cycle_{0};
  int ss_cycle_{0};
  int hh_mm_cycle_{0};
  double cpu_{0};
  double ram_{0};

  bool ss_changed_{false};
  bool hh_mm_changed_{false};
  bool highlight_ss_{false};
  bool hightlight_hh_mm_{false};
  bool inited_{false};
};
typedef QPointer<TimeWidget> TimeFramerPtr;

//////////////////////////////////////////////////////////////////////////////

#endif  // TIME_WIDGET_
