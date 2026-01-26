#ifndef CALENDARWIDGET_H
#define CALENDARWIDGET_H
#include <QDate>
#include <QLabel>
#include <QMap>

class QGridLayout;
class CalendarItemDisplayWidget;
class CalendarItemLabel;
class ClickLabel;
class QPropertyAnimation;
class QTimer;
class CalendarWidget : public QWidget {
  Q_OBJECT

 public:
  explicit CalendarWidget(
      QWidget* parent = nullptr,
      const QMap<QDate, QString>& holiday_map = QMap<QDate, QString>());
  ~CalendarWidget();
  static QDate get_pre_day(int year, int month, int day);
  static QDate get_next_day(int year, int month, int day);

 protected:
  void paintEvent(QPaintEvent* event);
  void keyPressEvent(QKeyEvent* event);
  void focusInEvent(QFocusEvent* event);
  void focusOutEvent(QFocusEvent* event);
  void showEvent(QShowEvent* event);

 public:
  void set_rounded_corner(bool is_rounded, int radios = 0);
  void set_bg_clolor(const QColor& color);
  void set_seperator_visible(bool is_visible);

 public slots:
  void display_previous_month_slot();
  void display_next_month_slot();
  void display_current_month_slot();

 private:
  void init_widget();

 private slots:
  void update_title_label();

 private:
  CalendarItemDisplayWidget* item_display_;
  ClickLabel* title_label_;
  ClickLabel* previous_label_;
  ClickLabel* next_label_;
  ClickLabel* locate_today_label_;
  QColor bg_color_;
  bool is_rounded_corner_;
  int round_corner_radious_;
  bool is_show_seperator_;
  bool is_focus_in_;
  QTimer* second_timer_;
  QPropertyAnimation* show_animation_;
  QMap<QDate, QString> holiday_map_;
};

class CalendarItemDisplayWidget : public QWidget {
  Q_OBJECT

 public:
  explicit CalendarItemDisplayWidget(
      QWidget* parent,
      const QMap<QDate, QString>& holiday_map = QMap<QDate, QString>());
  ~CalendarItemDisplayWidget();

 public:
  void set_holiday_map(const QMap<QDate, QString> holiday_map);
  bool is_displaying_current_month();
  QString get_display_month_str();
  void display_previous_month();
  void display_next_month();
  void display_current_month();

 private:
  void init_widget();
  void display_month(int year, int month);

 private:
  QGridLayout* layout_;
  QList<CalendarItemLabel*> label_list_;
  int current_display_year_;
  int current_display_month_;
  bool is_holiday_set_;
  QMap<QDate, QString> holiday_map_;
};

class CalendarItemLabel : public QLabel {
  Q_OBJECT

 public:
  explicit CalendarItemLabel(QWidget* parent = nullptr);
  ~CalendarItemLabel() override;
  void set_day_number(int day_number, const QColor& text_color,
                      bool is_today = false, bool highlight_bg = false);
  void set_holiday(const QString& holiday_name);

 private:
  void paintEvent(QPaintEvent*) override;

 private:
  int day_number_{-1};
  QColor text_color_{Qt::white};
  bool is_today_{false};
  QString holiday_text_{""};
  bool highlight_bg_{false};
};

#endif  // CALENDARWIDGET_H
