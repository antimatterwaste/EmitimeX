#include "document_highlighter.h"
#include <QDebug>

//////////////////////////////////////////////////////////////////////////////

DocumentHighlighter::DocumentHighlighter(QTextDocument *parent,
                                         const QFont &font)
    : QSyntaxHighlighter(parent) {
  HighlightingRule rule;

  {  // cmd命令;
    std::vector<std::tuple<QString, QColor, QColor>> cmd_config_vec;
    auto insert = [&cmd_config_vec](const QString &keyword,
                                    const QColor &background,
                                    const QColor &foreground) {
      cmd_config_vec.push_back(std::make_tuple<QString, QColor, QColor>(
          QString(keyword), QColor(background), QColor(foreground)));
    };
    insert("k", Qt::transparent, Qt::red);
    insert("K", Qt::transparent, Qt::red);
    insert("c", Qt::transparent, QColor("#ff79c6"));
    insert("C", Qt::transparent, QColor("#ff79c6"));
    insert("d", Qt::transparent, QColor("#ff79c6"));
    insert("D", Qt::transparent, QColor("#ff79c6"));
    insert("s", Qt::transparent, QColor("#ff79c6"));
    insert("D", Qt::transparent, QColor("#ff79c6"));
    for (std::vector<std::tuple<QString, QColor, QColor>>::const_iterator iter =
             cmd_config_vec.cbegin();
         iter != cmd_config_vec.cend(); ++iter) {
      const QString &keyword = std::get<0>(*iter);
      const QColor &background_color = std::get<1>(*iter);
      const QColor &foreground_color = std::get<2>(*iter);
      if (keyword != "-" && keyword != "+" && keyword != "*" &&
          keyword != "/") {
        rule.pattern = QRegularExpression(QString("^#%1").arg(keyword));
        QTextCharFormat format;
        QFont temp_font(font);
        temp_font.setBold(true);
        format.setFont(temp_font);
        format.setBackground(background_color);
        format.setForeground(foreground_color);
        rule.format = format;
        highlightingRules.append(rule);
      }
    }
  }

  {  // > word ;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontWeight(QFont::Normal);
    format.setForeground(QColor(Qt::green));
    format.setBackground(QColor(66, 67, 68));
    rule.pattern = QRegularExpression("(?<= > )[( )?\\w]+");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 双引号;
    QTextCharFormat format;
    format.setFont(font);
    format.setForeground(QColor("#f1fa8c"));
    format.setFontWeight(QFont::Normal);
    rule.pattern = QRegularExpression("\".*\"");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 函数括号内;
    QTextCharFormat format;
    format.setFont(font);
    format.setForeground(QColor("#f18d00"));
    format.setFontWeight(QFont::Normal);
    rule.pattern = QRegularExpression("(?<=\\()[^,]*?(?=\\))");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 函数名;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontItalic(true);
    format.setFontWeight(QFont::Normal);
    format.setForeground(QColor("#50fa7b"));
    rule.pattern = QRegularExpression("\\b[A-Za-z0-9_]+(?=\\()");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 字符;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontItalic(false);
    format.setFontWeight(QFont::Normal);
    format.setForeground(QColor("#f18d00"));
    rule.pattern = QRegularExpression("'\\S'");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 数字;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontItalic(false);
    format.setFontWeight(QFont::Normal);
    format.setForeground(QColor("#bd93f9"));
    rule.pattern = QRegularExpression("[\\b#\\b]?\\b[0-9]+\\b");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // ans输出;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontItalic(false);
    format.setFontWeight(QFont::Bold);
    format.setForeground(QColor(255, 255, 255, 100));
    rule.pattern = QRegularExpression("(?<=--->)(.*)");
    rule.format = format;
    highlightingRules << rule;
  }

  {  // 输出分割;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontItalic(false);
    format.setFontWeight(QFont::Bold);
    format.setForeground(QColor(8, 170, 101, 200));
    rule.pattern = QRegularExpression("[.]{4,}");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 日期;
    QTextCharFormat format;
    format.setFont(font);
    format.setFontWeight(QFont::Bold);
    format.setForeground(QColor(50, 200, 100));
    rule.pattern = QRegularExpression(
        "\\d\\d\\d\\d.\\d\\d.\\d\\d | (?=\\d\\d:\\d\\d:\\d\\d)");
    rule.format = format;
    highlightingRules.append(rule);
  }

  {  // 中文字符;
    QTextCharFormat format;
    format.setFont(font);
    QFont temp(font);
    format.setFont(temp);
    format.setForeground(QColor("#f1fa8c"));
    rule.pattern = QRegularExpression("[\u4e00-\u9fa5]");
    rule.format = format;
    highlightingRules.append(rule);
  }
}

void DocumentHighlighter::highlightBlock(const QString &text) {
  foreach(const HighlightingRule &rule, highlightingRules) {
    QRegularExpressionMatchIterator matchIterator =
        rule.pattern.globalMatch(text);
    while (matchIterator.hasNext()) {
      QRegularExpressionMatch match = matchIterator.next();
      setFormat(match.capturedStart(), match.capturedLength(), rule.format);
    }
  }
  setCurrentBlockState(0);
}
