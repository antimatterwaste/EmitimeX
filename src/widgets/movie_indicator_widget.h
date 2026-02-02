#ifndef INDICATORWIDGET_H
#define INDICATORWIDGET_H

//////////////////////////////////////////////////////////////////////////////

#include <QLabel>
#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class IndicatorWidget : public QWidget {
  Q_OBJECT
 public:
  enum OperateType {
    NONE,
    LOCK,
    PAUSE,
    PLAY,
    FORWARD,
    BACKWARDS,
    NEXT,
    PREVIOUS,
    VOLUME,
  };

 public:
  explicit IndicatorWidget(QWidget* parent = nullptr);
  ~IndicatorWidget();
  void operate(OperateType type, int volume = 0);
  void tip(const QString& text);

 private:
  void init(const QSize& size);
  void handle_timeout();
  void paint_op_label();
  enum RectangleDirection { LEFT, TOP, RIGHT, BOTTOM };
  QPolygon get_rectangle_polygon(RectangleDirection direction,
                                 const QRect& rect);

 private:
  const int op_fade_total_steps_{10};
  int op_fade_step_{0};
  QLabel* op_label_{nullptr};
  QTimer* timer_{nullptr};
  OperateType operate_type_{NONE};
  int volume_{0};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // INDICATORWIDGET_H
