#include "click_label.h"
#include <QEvent>
#include <QMouseEvent>
//#include <QKeyEvent>

ClickLabel::ClickLabel(QWidget* parent)
    : QLabel(parent),
      is_pressed_(false),
      is_clicked_(true),
      is_checked_(false),
      is_three_states_(false),
      normal_pix_(QPixmap()),
      hover_pix_(QPixmap()),
      press_pix_(QPixmap()) {
  setAttribute(Qt::WA_Hover);
}

bool ClickLabel::set_tree_states_pix(const QPixmap& norm_pix,
                                     const QPixmap& hove_pix /*= QPixmap()*/,
                                     const QPixmap& pres_pix /*= QPixmap()*/) {
  if (norm_pix.isNull()) {
    return false;
  }
  normal_pix_ = norm_pix;

  if (hove_pix.isNull()) {
    hover_pix_ = normal_pix_;
  } else {
    hover_pix_ = hove_pix;
  }

  if (pres_pix.isNull()) {
    press_pix_ = normal_pix_;
  } else {
    press_pix_ = pres_pix;
  }

  is_three_states_ = true;
  setPixmap(normal_pix_);

  return true;
}

void ClickLabel::mousePressEvent(QMouseEvent* ev) {
  QLabel::mousePressEvent(ev);
  if (is_clicked_ && (ev->buttons() & Qt::LeftButton)) {
    is_pressed_ = true;
    if (is_three_states_) {
      setPixmap(press_pix_);
    }
  } else {
    is_pressed_ = false;
  }
}

void ClickLabel::mouseReleaseEvent(QMouseEvent* ev) {
  QLabel::mouseReleaseEvent(ev);
  if (is_clicked_ && is_pressed_ && this->rect().contains(ev->pos())) {
    emit clicked();
  }
}

bool ClickLabel::event(QEvent* ev) {
  if (ev->type() == QEvent::HoverEnter) {
    emit mouse_hover_enter();
    if (is_three_states_) {
      setPixmap(hover_pix_);
    }
  } else if (ev->type() == QEvent::HoverLeave) {
    emit mouse_hover_leave();
    if (is_three_states_) {
      setPixmap(normal_pix_);
    }
  } else if (ev->type() == QEvent::FocusIn) {
    emit focus_in_signal();
  } else if (ev->type() == QEvent::FocusOut) {
    emit focus_out_signal();
  }
  return QLabel::event(ev);
}

// void ClickLabel::keyPressEvent(QKeyEvent* ev) {
//  if (ev->key() == Qt::Key_C && ev->modifiers() == Qt::ControlModifier) {
//    emit keyboard_ctrl_c();
//  }
//  return QLabel::keyPressEvent(ev);
//}
