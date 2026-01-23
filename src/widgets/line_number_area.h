#ifndef LINE_NUMBER_AREA_
#define LINE_NUMBER_AREA_

// Qt
#include <QWidget>  // Required for inheritance

class CmdEditWidget;

/**
 * @brief Class, that describes line number area widget.
 */
class LineNumberArea : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief Constructor.
   * @param parent Pointer to parent QTextEdit widget.
   */
  explicit LineNumberArea(CmdEditWidget* parent = nullptr);

  // Disable copying
  LineNumberArea(const LineNumberArea&) = delete;
  LineNumberArea& operator=(const LineNumberArea&) = delete;

  /**
   * @brief Overridden method for getting line number area
   * size.
   */
  QSize sizeHint() const override;

 protected:
  void paintEvent(QPaintEvent* event) override;

 private:
  CmdEditWidget* m_codeEditParent;
};

#endif  //  LINE_NUMBER_AREA_
