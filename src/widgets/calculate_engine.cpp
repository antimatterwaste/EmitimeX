#include "calculate_engine.h"
#include <QDebug>

//////////////////////////////////////////////////////////////////////////////

CalculateEngine::CalculateEngine() {}

CalculateEngine *CalculateEngine::instance() {
  static CalculateEngine engine;
  return &engine;
}

Calculator::Result CalculateEngine::get_result(const QString &expression) {
  QString exp{expression};
  do {
    if (!expression.contains("ans", Qt::CaseInsensitive)) {
      break;
    }
    if (!last_result_.is_valid_expression) {
      return Calculator::Result();
    }
    QString last_result = QString::number(last_result_.result);
    exp.replace("ans", last_result, Qt::CaseInsensitive);
  } while (0);
  Calculator::Result res = Calculator::get_result(exp);
  if (res.is_valid_expression) {
    last_result_ = res;
  }
  return res;
}
