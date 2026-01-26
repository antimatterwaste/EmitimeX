#ifndef CLICKLABEL_H
#define CLICKLABEL_H

/***********************************************************
 *
 * Deprecated, old code from PROJECT TIMEWIDGET;
 *
 ************************************************************/

#include <QLabel>

class ClickLabel : public QLabel {
  Q_OBJECT
 public:
  ClickLabel(QWidget* parent = nullptr);

 public:
  bool set_tree_states_pix(const QPixmap& norm_pix,
                           const QPixmap& hove_pix = QPixmap(),
                           const QPixmap& pres_pix = QPixmap());

 signals:
  void clicked();
  void mouse_hover_leave();
  void mouse_hover_enter();
  void focus_in_signal();
  void focus_out_signal();
  //  void keyboard_ctrl_c();

 protected:
  void mousePressEvent(QMouseEvent* ev);
  void mouseReleaseEvent(QMouseEvent* ev);
  //  void keyPressEvent(QKeyEvent* ev);
  bool event(QEvent* ev);

 private:
  bool is_pressed_;
  bool is_clicked_;
  bool is_checked_;
  bool is_three_states_;
  QPixmap normal_pix_;
  QPixmap hover_pix_;
  QPixmap press_pix_;
};

#endif  // CLICKLABEL_H
