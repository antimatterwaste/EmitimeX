#ifndef CMDWIDGET_H
#define CMDWIDGET_H

//////////////////////////////////////////////////////////////////////////////

#include <QTextEdit>
#include <QWidget>

//////////////////////////////////////////////////////////////////////////////

class RoundedRectNoiseWidget;
class CmdEditWidget;
class DocumentHighlighter;
class LineNumberArea;

//////////////////////////////////////////////////////////////////////////////

struct CmdInfo {
  enum Type {
    CALC = 0,
  };
  CmdInfo(Type type, const QString &data) {
    this->type = type;
    this->data = data;
  }
  Type type;
  QString data;
};

//////////////////////////////////////////////////////////////////////////////

class CmdWidget : public QWidget {
  Q_OBJECT

 public:
  explicit CmdWidget(QWidget *parent = nullptr);
  QRegion drag_region(const QPoint &zero_point);
  inline static int widget_width() { return 1280; }
  inline static int widget_height() { return 860; }
  inline static int corner_width() { return 15; }
  inline static int shade_width() { return 8; }
  static QSize widget_size();
  static QSize none_shade_size();

 signals:
  void kill_app_signal();
  void toggle_background_blur();

 protected:
  void paintEvent(QPaintEvent *event);
  void resizeEvent(QResizeEvent *event);
  void showEvent(QShowEvent *event);

 private:
  void toggle_background();

 private:
  QPixmap bg_;
  CmdEditWidget *edit_widget_{nullptr};
  RoundedRectNoiseWidget *noise_widget_{nullptr};
  int corner_width_{0};
  int shade_width_{0};
  bool blur_bg_{true};
};

//////////////////////////////////////////////////////////////////////////////

class CmdEditWidget : public QTextEdit {
  Q_OBJECT
 public:
  explicit CmdEditWidget(QWidget *parent = nullptr);
  int get_first_visible_block();

 signals:
  void kill_app_signal();
  void toggle_background_signal();

 protected:
  void paintEvent(QPaintEvent *e);
  void keyPressEvent(QKeyEvent *e);
  void resizeEvent(QResizeEvent *e);

 private:
  void update_extract_selection();
  void highlight_current_line(QList<QTextEdit::ExtraSelection> &extraSelection);
  QString formated_math_expression(const QString &expression);
  void update_line_geometry();
  void update_line_number_area(const QRect &rect);
  void update_line_number_area_width(int);
  int available_width();
  void delete_line();
  void clear_line();
  QString get_line_text();
  void insert_seperator_line_to_new_line();
  void insert_seperator_line();
  void move_text_cursor(QTextCursor::MoveOperation op);
  bool handle_cmd();
  void handle_cmd_k(const QString &line_text);
  void handle_cmd_c(const QString &line_text);
  void handle_cmd_d(const QString &line_text);
  void handle_cmd_s(const QString &line_text);

 private:
  DocumentHighlighter *document_highlighter_{nullptr};
  LineNumberArea *line_number_area_{nullptr};
  int current_line_number_{0};
};

//////////////////////////////////////////////////////////////////////////////

#endif  // CMDWIDGET_H
