#ifndef EVALUATEEXPRESSION_H
#define EVALUATEEXPRESSION_H

#include <QString>

class Calculator {
 public:
  struct Result;
  static QString get_expression_result_string(const QString& expression);
  static Result get_result(const QString& expression);

 private:
  Calculator();
};

struct Calculator::Result {
  bool is_valid_expression{false};
  double result{0.0};
  Result() {}
  const Result& operator=(const Result& other) {
    if (this == &other) {
      return *this;
    }
    is_valid_expression = other.is_valid_expression;
    result = other.result;
    return *this;
  }
  Result(const Result& other) { *this = other; }
};

#endif  // EVALUATEEXPRESSION_H
