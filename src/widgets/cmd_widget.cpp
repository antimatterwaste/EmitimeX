#include "cmd_widget.h"
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <cmath>
#include "calculate_engine.h"
#include "dictionary.h"
#include "document_highlighter.h"
#include "line_number_area.h"
#include "rounded_rect_noise_widget.h"
#include "utils/tools.h"

//////////////////////////////////////////////////////////////////////////////

CmdWidget::CmdWidget(QWidget *parent) : QWidget(parent) {
  corner_width_ = 15;
  shade_width_ = 7;

  noise_widget_ = new RoundedRectNoiseWidget(this);
  noise_widget_->set_radius(corner_width_);
  noise_widget_->set_margin(8);
  noise_widget_->move(0, 0);

  if (bg_.isNull()) {
    bg_ = Tools::rounded_shaded_rect_pix(corner_width_, shade_width_,
                                         QColor(40, 42, 54, 200),
                                         QColor(Qt::black), widget_size());
  }
  QHBoxLayout *layout = new QHBoxLayout(this);
  layout->setContentsMargins(corner_width_, corner_width_, corner_width_,
                             corner_width_);
  layout->setSpacing(0);
  setLayout(layout);

  edit_widget_ = new CmdEditWidget(this);
  connect(edit_widget_, &CmdEditWidget::kill_app_signal, this,
          &CmdWidget::kill_app_signal);
  connect(edit_widget_, &CmdEditWidget::toggle_background_signal, this,
          &CmdWidget::toggle_background);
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
  if (!blur_bg_) {
    toggle_background();
  }
}

void CmdWidget::toggle_background() {
  blur_bg_ = !blur_bg_;
  if (blur_bg_) {
    bg_ = Tools::rounded_shaded_rect_pix(corner_width_, shade_width_,
                                         QColor(40, 42, 54, 230),
                                         QColor(Qt::black), widget_size());
  } else {
    bg_ = Tools::rounded_shaded_rect_pix(
        corner_width_, shade_width_, Qt::transparent, Qt::black, widget_size());
  }
  update();
  emit toggle_background_blur();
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

void CmdEditWidget::clear_line() {
  QTextCursor cursor = textCursor();
  cursor.beginEditBlock();
  cursor.movePosition(QTextCursor::StartOfLine);
  cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
  //  cursor.select(QTextCursor::LineUnderCursor);
  cursor.removeSelectedText();
  //  cursor.deletePreviousChar();
  cursor.endEditBlock();
  //  int position = cursor.position();
  //  if (position >= 0 && cursor.document() &&
  //      position < cursor.document()->toRawText().size()) {
  //    cursor.setPosition(position + 1);
  //    setTextCursor(cursor);
  //  }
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

void CmdEditWidget::insert_seperator_line_to_new_line() {
  if (!get_line_text().isEmpty()) {
    textCursor().insertText("\n");
  }
  insert_seperator_line();
}

void CmdEditWidget::insert_seperator_line() {
  QFontMetrics metrics(font());
  QString hyphen = ".";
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
  insert_seperator_line_to_new_line();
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
  insert_seperator_line_to_new_line();
}

void CmdEditWidget::handle_cmd_s(const QString &line_text) {
  Q_UNUSED(line_text)
  clear_line();
  insert_seperator_line();
}

CmdEditWidget::CmdEditWidget(QWidget *parent) : QTextEdit(parent) {
  QString sheet = QString(
      "QTextEdit{"
      "	 background-color: rgba(0, 0, 0, 0);                           "
      "	 color: \"#f8f8f2\";                                    "
      "	 border: 0px;                                                  "
      "	 padding-left: 0px;                                            "
      "	 padding-right: 20px;                                          "
      "  padding-bottom: 0px;                                          "
      "	 padding-top: 0px;                                             "
      "}                                                                    "
      "QScrollBar:vertical {                                                "
      "  border: none;                                                      "
      "  background: transparent;                                           "
      "  width: 0px;                                                        "
      "}                                                                    "
      "QScrollBar::handle:vertical {                                        "
      "  background-color: rgba(255,255,255,50);                            "
      "  min-height: 30px;                                                  "
      "  border-radius: 3px;                                                "
      "  width: px;                                                        "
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

  connect(this, &CmdEditWidget::cursorPositionChanged, this,
          &CmdEditWidget::update_extract_selection);

  QFont font;
  font.setFamily("Courier");
  font.setFamily("Fixedsys Excelsior 3.01");
  font.setFamily("jetbrains mono");
  font.setPointSize(15);
  setFont(font);

  QPalette palette = this->palette();
  palette.setBrush(QPalette::Highlight, QColor("#44475a"));
  setPalette(palette);

  setTabStopDistance(QFontMetrics(font).width(" ") * 4 /*tab_width*/);

  document_highlighter_ = new DocumentHighlighter(document(), this->font());

  line_number_area_ = new LineNumberArea(this);
  if (verticalScrollBar()) {
    connect(verticalScrollBar(), &QScrollBar::valueChanged,
            [this](int) { line_number_area_->update(); });
  }
  update_extract_selection();
}

int CmdEditWidget::get_first_visible_block() {
  QTextCursor curs = QTextCursor(document());
  curs.movePosition(QTextCursor::Start);
  for (int i = 0; i < document()->blockCount(); ++i) {
    QTextBlock block = curs.block();

    QRect r1 = viewport()->geometry();
    QRect r2 = document()
                   ->documentLayout()
                   ->blockBoundingRect(block)
                   .translated(viewport()->geometry().x(),
                               viewport()->geometry().y() -
                                   verticalScrollBar()->sliderPosition())
                   .toRect();

    if (r1.intersects(r2)) {
      return i;
    }

    curs.movePosition(QTextCursor::NextBlock);
  }

  return 0;
}

void CmdEditWidget::paintEvent(QPaintEvent *e) {
  update_line_number_area(e->rect());
  QTextEdit::paintEvent(e);
}

void CmdEditWidget::keyPressEvent(QKeyEvent *e) {
  Qt::KeyboardModifiers modifiers = e->modifiers();
  int key = e->key();
  bool eat_event = false;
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
      eat_event = handle_cmd();
      break;
    }
    // toggle背景;
    if (modifiers == Qt::ControlModifier && key == Qt::Key_Tab) {
      emit toggle_background_signal();
      break;
    }
  } while (0);

  if (!eat_event) {
    QTextEdit::keyPressEvent(e);
  }
}

void CmdEditWidget::resizeEvent(QResizeEvent *e) {
  QTextEdit::resizeEvent(e);
  update_line_geometry();
}

void CmdEditWidget::update_extract_selection() {
  QList<QTextEdit::ExtraSelection> extra;

  highlight_current_line(extra);

  setExtraSelections(extra);
}

void CmdEditWidget::highlight_current_line(
    QList<QTextEdit::ExtraSelection> &extraSelection) {
  if (!isReadOnly()) {
    QTextEdit::ExtraSelection selection{};

    selection.format.setBackground(QColor(255, 255, 255, 20));
    selection.format.setForeground(QBrush());
    selection.format.setProperty(QTextFormat::FullWidthSelection, true);
    selection.cursor = textCursor();
    selection.cursor.clearSelection();

    extraSelection.append(selection);
  }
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

void CmdEditWidget::update_line_geometry() {
  QRect cr = contentsRect();
  line_number_area_->setGeometry(QRect(
      cr.left(), cr.top(), line_number_area_->sizeHint().width(), cr.height()));
}

void CmdEditWidget::update_line_number_area(const QRect &rect) {
  if (!line_number_area_) {
    return;
  }
  line_number_area_->update(0, rect.y(), line_number_area_->sizeHint().width(),
                            rect.height());
  update_line_geometry();

  if (rect.contains(viewport()->rect())) {
    update_line_number_area_width(0);
  }
}

void CmdEditWidget::update_line_number_area_width(int) {
  if (!line_number_area_) {
    return;
  }
  setViewportMargins(line_number_area_->sizeHint().width(), 0, 0, 0);
}

int CmdEditWidget::available_width() {
  return width() - contentsMargins().left() - contentsMargins().right() - 100 -
         (line_number_area_ ? line_number_area_->sizeHint().width() : 0);
}

bool CmdEditWidget::handle_cmd() {
  QString line_text = get_line_text();
  bool eat_keyboard_event = false;

  QString lowered_line_text = line_text.toLower();
  if (lowered_line_text.startsWith("#k")) {
    handle_cmd_k(line_text);
  } else if (lowered_line_text.startsWith("#c")) {
    handle_cmd_c(line_text);
  } else if (lowered_line_text.startsWith("#d")) {
    handle_cmd_d(line_text);
  } else if (lowered_line_text.startsWith("#s")) {
    handle_cmd_s(line_text);
  }
  return eat_keyboard_event;
}
