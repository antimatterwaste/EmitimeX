#include "cmd_widget.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QTextBlock>
#include <QTextCursor>
#include <cmath>
#include "calculate_engine.h"
#include "dictionary.h"
#include "document_highlighter.h"
#include "rounded_rect_noise_widget.h"
#include "utils/tools.h"

//////////////////////////////////////////////////////////////////////////////

CmdWidget::CmdWidget(QWidget *parent) : QWidget(parent) {
  corner_width_ = 15;
  shade_width_ = 8;
  noise_widget_ = new RoundedRectNoiseWidget(this);
  noise_widget_->set_radius(corner_width_);
  noise_widget_->set_margin(8);
  noise_widget_->move(0, 0);

  if (bg_.isNull()) {
    bg_ = Tools::rounded_shaded_rect_pix(
        corner_width_, shade_width_, QColor(51, 61, 54, 200), QSize(1125, 730));
  }
  QHBoxLayout *layout = new QHBoxLayout(this);
  layout->setContentsMargins(corner_width_, corner_width_, corner_width_,
                             corner_width_);
  layout->setSpacing(0);
  setLayout(layout);

  edit_widget_ = new CmdEditWidget(this);
  connect(edit_widget_, &CmdEditWidget::kill_app_signal, this,
          &CmdWidget::kill_app_signal);
  layout->addWidget(edit_widget_);
}

QRegion CmdWidget::drag_region(const QPoint &zero_point) {
  int base_x = zero_point.x();
  int base_y = zero_point.y();
  int combined_width = corner_width_ + shade_width_;
  QRegion region =
      QRect(base_x + shade_width_, base_y + shade_width_,
            width() - 2 * combined_width, corner_width_) |
      QRect(base_x + width() - combined_width, base_y + combined_width,
            corner_width_, height() - 2 * combined_width) |
      QRect(base_x + combined_width, base_y + height() - combined_width,
            width() - 2 * combined_width, corner_width_) |
      QRect(base_x + shade_width_, base_y + combined_width, corner_width_,
            height() - 2 * combined_width);
  return region;
}

QSize CmdWidget::widget_size() {
  return QSize(widget_width(), widget_height());
}

QSize CmdWidget::none_shade_size() {
  return QSize(widget_width() - 2 * shade_width(),
               widget_height() - 2 * shade_width());
}

void CmdWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  Tools::config_painter(painter);
  painter.drawPixmap(0, 0, bg_);
}

void CmdWidget::resizeEvent(QResizeEvent *event) {
  if (noise_widget_) {
    noise_widget_->resize(event->size());
  }
}

void CmdWidget::showEvent(QShowEvent *event) {
  Q_UNUSED(event)
  if (edit_widget_) {
    edit_widget_->setFocus();
  }
}

void CmdEditWidget::delete_line() {
  QTextCursor cursor = textCursor();
  cursor.beginEditBlock();
  cursor.select(QTextCursor::LineUnderCursor);
  cursor.removeSelectedText();
  cursor.deletePreviousChar();
  cursor.endEditBlock();
  int position = cursor.position();
  if (position >= 0 && cursor.document() &&
      position < cursor.document()->toRawText().size()) {
    cursor.setPosition(position + 1);
    setTextCursor(cursor);
  }
}

QString CmdEditWidget::get_line_text() {
  QTextCursor cursor = textCursor();
  int row = cursor.blockNumber();
  QString str = "";
  if (document()) {
    str = document()->findBlockByLineNumber(row).text();
  }
  return str;
}

void CmdEditWidget::insert_seperator_line() {
  if (!get_line_text().isEmpty()) {
    textCursor().insertText("\n");
  }
  QFontMetrics metrics(font());
  QString hyphen = "-";
  int single_hyphen_width = metrics.width(hyphen);
  int amount = available_width() / single_hyphen_width;
  QString str_seperator = "";
  for (int i = 0; i < amount; ++i) {
    str_seperator += hyphen;
  }
  textCursor().insertText(QString("%1").arg(str_seperator));
}

void CmdEditWidget::move_text_cursor(QTextCursor::MoveOperation op) {
  QTextCursor cursor = textCursor();
  cursor.movePosition(op);
  setTextCursor(cursor);
}

void CmdEditWidget::handle_cmd_k(const QString &line_text) {
  Q_UNUSED(line_text)
  emit kill_app_signal();
}

void CmdEditWidget::handle_cmd_c(const QString &line_text) {
  QString expression = line_text.mid(2);
  expression = formated_math_expression(expression);
  bool was_first_line = textCursor().blockNumber() == 0;
  delete_line();
  if (!was_first_line) {
    textCursor().insertText("\n");
  }
  textCursor().insertText("#c " + expression);
  Calculator::Result result =
      CalculateEngine::instance()->get_result(expression);
  QString ans;
  if (result.is_valid_expression) {
    ans = Tools::double_format_str(result.result);
  } else {
    ans = "expression error.";
  }
  move_text_cursor(QTextCursor::EndOfBlock);
  textCursor().insertText("\n>> ");
  textCursor().insertText(ans);
  insert_seperator_line();
}

void CmdEditWidget::handle_cmd_d(const QString &line_text) {
  QString data = line_text.mid(2).simplified();
  QueryResultPtr query_res = Dictionary::instance()->query(data);

  QString str = "";
  QString prefix = "   ";
  int available_width = this->available_width();
  if (query_res->is_search_for_EN) {
    for (int i = 0; i < static_cast<int>(query_res->record_list.size()); ++i) {
      const QueryRecordPtr &record =
          query_res->record_list[static_cast<quint64>(i)];
      if (!record) {
        continue;
      }
      QStringList translation_list = record->translation.split("\n");
      QStringList definition_list = record->definition.split("\n");
      QStringList list;
      for (QString s : translation_list) {
        list << Tools::split_str_by_width(s, QFontMetrics(font()),
                                          available_width, prefix);
      }
      //      if (!record->phonetic.isEmpty()) {
      //        str += QString("%1[%2]\n").arg(prefix).arg(record->phonetic);
      //      }
      for (QString s : list) {
        if (!s.isEmpty()) {
          str += s;
          str += "\n";
        }
      }
      list.clear();
      for (QString s : definition_list) {
        list << Tools::split_str_by_width(s, QFontMetrics(font()),
                                          available_width, prefix);
      }
      for (QString s : list) {
        if (!s.isEmpty()) {
          str += s;
          str += "\n";
        }
      }
    }
    str.chop(1);
  } else {
    for (int i = 0; i < static_cast<int>(query_res->record_list.size()); ++i) {
      QueryRecordPtr record = query_res->record_list[static_cast<quint64>(i)];
      if (!record) {
        continue;
      }
      QString word = record->word;
      QString translation = record->translation.replace("\n", " ");
      QString definition = record->definition.replace("\n", " ");
      QStringList trans_list = Tools::split_str_by_width(
          translation, QFontMetrics(font()), available_width, prefix);
      QStringList def_list = Tools::split_str_by_width(
          definition, QFontMetrics(font()), available_width, prefix);
      str += "  > " + word + "\n";
      for (QString s : trans_list) {
        if (!s.isEmpty()) {
          str += s + "\n";
        }
      }

      for (QString s : def_list) {
        if (!s.isEmpty()) {
          str += s + "\n";
        }
      }
      str += "\n";
    }
    str.chop(2);
  }

  if (str.isEmpty()) {
    str = "None found.";
  }
  textCursor().insertText("\n>> \n");
  textCursor().insertText(str);
  insert_seperator_line();
}

CmdEditWidget::CmdEditWidget(QWidget *parent) : QTextEdit(parent) {
  QString sheet = QString(
      "QTextEdit{"
      "	 background-color: rgba(0, 0, 0, 0);                           "
      "	 color: rgb(248, 249, 249);                                    "
      "	 border: 0px;                                                  "
      "	 padding-left: 20px;                                           "
      "	 padding-right: 20px;                                          "
      "  padding-bottom: 20px;                                         "
      "	 padding-top: 20px;                                            "
      "}                                                                    "
      "QScrollBar:vertical {                                                "
      "  border: none;                                                      "
      "  background: transparent;                                           "
      "  width: 6px;                                                        "
      "}                                                                    "
      "QScrollBar::handle:vertical {                                        "
      "  background-color: rgba(255,255,255,50);                            "
      "  min-height: 30px;                                                  "
      "  border-radius: 3px;                                                "
      "  width: 6px;                                                        "
      "}                                                                    "
      "QScrollBar::add-line:vertical {                                      "
      "  border: none;                                                      "
      "  height: 0px;                                                       "
      "}                                                                    "
      "QScrollBar::sub-line:vertical {                                      "
      "  border: none;                                                      "
      "  height: 0px;                                                       "
      "}                                                                    "
      "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical {        "
      "  background: transparent;                                           "
      "  border-radius: 3px;                                                "
      "}                                                                    ");
  setStyleSheet(sheet);

  QFont font;
  font.setFamily("Courier");
  font.setPointSize(15);
  setFont(font);

  QPalette palette = this->palette();
  palette.setBrush(QPalette::Highlight, QColor(69, 198, 214, 100));
  setPalette(palette);

  setTabStopDistance(QFontMetrics(font).width(" ") * 4 /*tab_width*/);

  document_highlighter_ = new DocumentHighlighter(document(), this->font());

  textCursor().insertHtml(help_html());
  textCursor().insertText("\n");
  reset_cursor_format();
}

void CmdEditWidget::keyPressEvent(QKeyEvent *e) {
  Qt::KeyboardModifiers modifiers = e->modifiers();
  int key = e->key();
  if (modifiers == Qt::ControlModifier && key == Qt::Key_A) {
    select_all();
    return;
  }

  if (textCursor().blockNumber() == 0 && key != Qt::Key_Escape) {
    return;
  }
  if (textCursor().blockNumber() == 1 && get_line_text().isEmpty() &&
      (key == Qt::Key_Backspace || key == Qt::Key_Delete || key == Qt::Key_Up ||
       key == Qt::Key_Left)) {
    reset_cursor_format();
    return;
  }

  do {
    // 清屏;
    if (modifiers == Qt::ControlModifier && key == Qt::Key_L) {
      clear();
      break;
    }
    // 删除行;
    if (modifiers == (Qt::ControlModifier | Qt::ShiftModifier) &&
        key == Qt::Key_L) {
      delete_line();
      break;
    }
    // 处理命令;
    if (key == Qt::Key_Return) {
      handle_cmd();
      break;
    }
  } while (0);

  QTextEdit::keyPressEvent(e);
}

void CmdEditWidget::select_all() {
  QTextDocument *doc = document();
  if (!doc) return;  // 空文档防护

  // 1. 获取 blockNumber=1 的文本块
  QTextBlock block = doc->findBlockByNumber(1);
  if (!block.isValid()) {  // 检查块是否有效（避免越界）
    return;
  }

  // 2. 创建光标并设置选中范围
  QTextCursor cursor(doc);
  // 将光标移到 blockNumber=1 的起始位置
  cursor.setPosition(block.position());
  // 将光标扩展到文档末尾
  cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);

  // 3. 将选中的光标应用到文本编辑框
  setTextCursor(cursor);
}

void CmdEditWidget::clear() {
  QTextEdit::clear();
  textCursor().insertHtml(help_html());
  textCursor().insertText("\n");
  reset_cursor_format();
}

void CmdEditWidget::reset_cursor_format() {
  QTextCursor cursor = textCursor();
  cursor.setCharFormat(QTextCharFormat());
  setTextCursor(cursor);
}

QString CmdEditWidget::help_html() {
  QString text =
      "------------------------------------------------------------------------"
      "-------------<br>"
      //      "&nbsp;&nbsp;&nbsp;&nbsp;[Cmd]&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&"
      //      "nbsp;&"
      //      "nbsp;&"
      //      "nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&"
      //      "nbsp;&nbsp;&nbsp;&nbsp;&nbsp;[Key&nbsp;Binding]<br>"
      "&nbsp;&nbsp;&nbsp;&nbsp;<font color=\"#24A17F\" "
      "style=\"background-color:#00000000\">#k</"
      "font>&nbsp;---&nbsp;Kill&nbsp;app&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&"
      "nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<font "
      "color=\"#24A17F\" "
      "style=\"background-color:#00000000\">sihft+alt+m</"
      "font>&nbsp;---&nbsp;Cmd&nbsp;panel<br>"
      "&nbsp;&nbsp;&nbsp;&nbsp;<font color=\"#24A17F\" "
      "style=\"background-color:#00000000\">#d</"
      "font>&nbsp;---&nbsp;Dictionary&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;"
      "&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<font color=\"#24A17F\" "
      "style=\"background-color:#00000000\">sihft+f1</"
      "font>&nbsp;---&nbsp;Lock&nbsp;screen<br>"
      "&nbsp;&nbsp;&nbsp;&nbsp;<font color=\"#24A17F\" "
      "style=\"background-color:#00000000\">#k</"
      "font>&nbsp;---&nbsp;Calculator&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;"
      "&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<font color=\"#24A17F\" "
      "style=\"background-color:#00000000\">sihft+f4</"
      "font>&nbsp;---&nbsp;Jam&nbsp;input<br>"
      "------------------------------------------------------------------------"
      "-------------";
  return text;
}

QString CmdEditWidget::formated_math_expression(const QString &expression) {
  // 1. 移除所有现有空格，统一初始状态
  QString simplified{expression};
  simplified.remove(QRegularExpression("\\s+"));
  QString formatted = simplified;

  if (formatted.isEmpty()) {
    return "";
  }

  // 2. 定义需要处理的运算符/括号（按优先级处理）
  const QList<QString> operators = {"(", ")", "+", "-", "*", "/", "^"};

  // 3. 为每个运算符/括号添加空格（先处理括号，再处理运算符）
  for (const QString &op : operators) {
    // 转义正则特殊字符（如()*+^等）
    QString escapedOp = QRegularExpression::escape(op);
    // 正则：匹配运算符，在其前后加空格（避免连续空格）
    QRegularExpression regExp(QString("(%1)").arg(escapedOp));
    formatted.replace(regExp, " \\1 ");
  }

  // 4. 处理特殊场景：负号开头 或 左括号后接负号（移除负号前多余空格）
  // 场景1：开头是 "-" （如 "-1+2" → "- 1 + 2"）
  if (formatted.startsWith(" - ")) {
    formatted.replace(0, 3, "- ");
  }
  // 场景2：左括号后接 "-" （如 "( -1+2)" → "( - 1 + 2)"）
  formatted.replace(QRegularExpression("\\( \\- "), "( - ");

  // 5. 清理连续空格，只保留单个空格
  formatted.replace(QRegularExpression("\\s+"), " ");
  // 6. 移除首尾空格
  formatted = formatted.trimmed();

  return formatted;
}

int CmdEditWidget::available_width() {
  return width() - contentsMargins().left() - contentsMargins().right() - 30;
}

void CmdEditWidget::handle_cmd() {
  QString line_text = get_line_text();
  if (line_text.startsWith("#k")) {
    handle_cmd_k(line_text);
  } else if (line_text.startsWith("#c")) {
    handle_cmd_c(line_text);
  } else if (line_text.startsWith("#d")) {
    handle_cmd_d(line_text);
  }
}
