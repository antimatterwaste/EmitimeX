// QCodeEditor
#include "line_number_area.h"
#include "cmd_widget.h"

// Qt
#include <QAbstractTextDocumentLayout>
#include <QPaintEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextEdit>

LineNumberArea::LineNumberArea(CmdEditWidget* parent)
    : QWidget(parent), m_codeEditParent(parent) {}

QSize LineNumberArea::sizeHint() const {
  if (m_codeEditParent == nullptr) {
    return QWidget::sizeHint();
  }

  // Calculating width
  int digits = 1;
  int max = qMax(1, m_codeEditParent->document()->blockCount());
  while (max >= 10) {
    max /= 10;
    ++digits;
  }

#if QT_VERSION >= 0x050B00
  int space =
      13 + m_codeEditParent->fontMetrics().horizontalAdvance(QLatin1Char('9')) *
               digits;
#else
  int space =
      13 + m_codeEditParent->fontMetrics().width(QLatin1Char('9')) * digits;
#endif

  return {space, 0};
}

void LineNumberArea::paintEvent(QPaintEvent* event) {
  QPainter painter(this);

  //  QPixmap pix(event->rect().size());
  //  pix.fill(Qt::transparent);
  //  {
  //    QPainter painter(&pix);
  //    painter.setPen(Qt::NoPen);
  //    painter.setBrush(QColor(40, 42, 54, 150));
  //    painter.drawRoundedRect(pix.rect(), 10, 10);
  //  }

  //  painter.drawPixmap(event->rect().topLeft(), pix);

  auto blockNumber = m_codeEditParent->get_first_visible_block();
  auto block = m_codeEditParent->document()->findBlockByNumber(blockNumber);
  auto top = static_cast<int>(
      m_codeEditParent->document()
          ->documentLayout()
          ->blockBoundingRect(block)
          .translated(0, -m_codeEditParent->verticalScrollBar()->value())
          .top());
  auto bottom = top + static_cast<int>(m_codeEditParent->document()
                                           ->documentLayout()
                                           ->blockBoundingRect(block)
                                           .height());

  auto currentLine = QColor("#f8f8f2");
  auto otherLines = QColor("#6272a4");

  painter.setFont(m_codeEditParent->font());

  while (block.isValid() && top <= event->rect().bottom()) {
    if (block.isVisible() && bottom >= event->rect().top()) {
      QString number = QString::number(blockNumber + 1);

      auto isCurrentLine =
          m_codeEditParent->textCursor().blockNumber() == blockNumber;
      painter.setPen(isCurrentLine ? currentLine : otherLines);

      painter.drawText(-5, top, sizeHint().width(),
                       m_codeEditParent->fontMetrics().height(), Qt::AlignRight,
                       number);
    }

    block = block.next();
    top = bottom;
    bottom = top + static_cast<int>(m_codeEditParent->document()
                                        ->documentLayout()
                                        ->blockBoundingRect(block)
                                        .height());
    ++blockNumber;
  }
}
