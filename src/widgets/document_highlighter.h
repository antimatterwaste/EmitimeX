#ifndef DOCUMENT_HIGHLIGHTER_H
#define DOCUMENT_HIGHLIGHTER_H

//////////////////////////////////////////////////////////////////////////////

#include <QFont>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

//////////////////////////////////////////////////////////////////////////////

QT_BEGIN_NAMESPACE
class QTextDocument;
QT_END_NAMESPACE

//////////////////////////////////////////////////////////////////////////////

class DocumentHighlighter : public QSyntaxHighlighter {
  Q_OBJECT

 public:
  DocumentHighlighter(QTextDocument *parent = nullptr,
                      const QFont &font = QFont());

 protected:
  void highlightBlock(const QString &text) override;

 private:
  struct HighlightingRule {
    QRegularExpression pattern;
    QTextCharFormat format;
  };
  QVector<HighlightingRule> highlightingRules;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // DOCUMENT_HIGHLIGHTER_H
