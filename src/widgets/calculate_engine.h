#ifndef CALCULATEENGINE_H
#define CALCULATEENGINE_H

//////////////////////////////////////////////////////////////////////////////

#include <QString>
#include "calculate_expression.h"

//////////////////////////////////////////////////////////////////////////////

class CalculateEngine {
 public:
  static CalculateEngine* instance();
  Calculator::Result get_result(const QString& expression);
  inline Calculator::Result last_result() const { return last_result_; }

 private:
  CalculateEngine();

 private:
  Calculator::Result last_result_;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // CALCULATEENGINE_H
