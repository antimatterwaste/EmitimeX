#include "calculate_expression.h"

//////////////////////
#include <cmath>
#include <iostream>
#include <sstream>
#include <stack>
#include <string>

// 判断是否是数字
bool isNumber(const std::string &token) {
  std::istringstream iss(token);
  double num;
  iss >> num;
  return !iss.fail() && iss.eof();
}

// 判断操作符的优先级
int getPriority(const std::string &op) {
  if (op == "+" || op == "-") {
    return 1;
  } else if (op == "*" || op == "/") {
    return 2;
  } else if (op == "^") {
    return 3;
  } else {
    return 0;
  }
}

// 执行运算
double calculate(double operand1, double operand2, const std::string &op) {
  if (op == "+") {
    return operand1 + operand2;
  } else if (op == "-") {
    return operand1 - operand2;
  } else if (op == "*") {
    return operand1 * operand2;
  } else if (op == "/") {
    if (operand2 != 0.0) {
      return operand1 / operand2;
    } else {
      return 0.0;
    }
  } else if (op == "^") {
    return std::pow(operand1, operand2);
  } else {
    return 0.0;
  }
}

// 计算表达式
std::string evaluateExpression(const std::string &expression) {
  std::stack<double> operandStack;
  std::stack<std::string> operatorStack;

  std::istringstream iss(expression);
  std::string token;
  while (iss >> token) {
    if (isNumber(token)) {  // 如果是数字，入栈
      operandStack.push(std::stod(token));
    } else if (token == "(") {  // 如果是左括号，入栈
      operatorStack.push(token);
    } else if (token == ")") {  // 如果是右括号，进行运算，直到遇到左括号
      while (!operatorStack.empty() && operatorStack.top() != "(") {
        std::string op = operatorStack.top();
        operatorStack.pop();
        if (operandStack.size() < 2) {
          return "invalid expression!";
        }
        double operand2 = operandStack.top();
        operandStack.pop();
        double operand1 = operandStack.top();
        operandStack.pop();
        double result = calculate(operand1, operand2, op);
        operandStack.push(result);
      }
      if (!operatorStack.empty() && operatorStack.top() == "(") {
        operatorStack.pop();  // 弹出左括号
      }
    } else {  // 如果是操作符
      while (!operatorStack.empty() && operatorStack.top() != "(" &&
             getPriority(operatorStack.top()) >= getPriority(token)) {
        std::string op = operatorStack.top();
        operatorStack.pop();
        if (operandStack.size() < 2) {
          return "invalid expression!";
        }
        double operand2 = operandStack.top();
        operandStack.pop();
        double operand1 = operandStack.top();
        operandStack.pop();
        double result = calculate(operand1, operand2, op);
        operandStack.push(result);
      }
      operatorStack.push(token);
    }
  }

  while (!operatorStack.empty()) {
    std::string op = operatorStack.top();
    operatorStack.pop();
    if (operandStack.size() < 2) {
      return "invalid expression!";
    }
    double operand2 = operandStack.top();
    operandStack.pop();
    double operand1 = operandStack.top();
    operandStack.pop();
    double result = calculate(operand1, operand2, op);
    operandStack.push(result);
  }

  if (!operandStack.empty()) {
    return std::to_string(operandStack.top());
  } else {
    return "invalid expression!";
  }
}

std::string formatSpaces(const std::string &expression) {
  std::string result;
  for (int i = 0; i < expression.length(); i++) {
    if (expression[i] == '+' || expression[i] == '-' || expression[i] == '*' ||
        expression[i] == '/' || expression[i] == '^' || expression[i] == '(' ||
        expression[i] == ')') {
      result += " " + std::string(1, expression[i]) + " ";
    } else if (expression[i] != ' ') {
      result += expression[i];
    }
  }
  return result;
}

/////////////////////////////////////////////

Calculator::Calculator() {}

QString Calculator::get_expression_result_string(const QString &expression) {
  std::string modified_str = formatSpaces(expression.toStdString());
  return QString::fromStdString(evaluateExpression(modified_str));
}

Calculator::Result Calculator::get_result(const QString &expression) {
  std::string formated_expression = formatSpaces(expression.toStdString());
  Result result;
  std::stack<double> operandStack;
  std::stack<std::string> operatorStack;

  std::istringstream iss(formated_expression);
  std::string token;
  while (iss >> token) {
    if (isNumber(token)) {  // 如果是数字，入栈
      operandStack.push(std::stod(token));
    } else if (token == "(") {  // 如果是左括号，入栈
      operatorStack.push(token);
    } else if (token == ")") {  // 如果是右括号，进行运算，直到遇到左括号
      while (!operatorStack.empty() && operatorStack.top() != "(") {
        std::string op = operatorStack.top();
        operatorStack.pop();
        if (operandStack.size() < 2) {
          std::cout << "Calculator::get_result, error 1, formated_exp:"
                    << formated_expression << std::endl;
          return result;
        }
        double operand2 = operandStack.top();
        operandStack.pop();
        double operand1 = operandStack.top();
        operandStack.pop();
        double result = calculate(operand1, operand2, op);
        operandStack.push(result);
      }
      if (!operatorStack.empty() && operatorStack.top() == "(") {
        operatorStack.pop();  // 弹出左括号
      }
    } else {  // 如果是操作符
      while (!operatorStack.empty() && operatorStack.top() != "(" &&
             getPriority(operatorStack.top()) >= getPriority(token)) {
        std::string op = operatorStack.top();
        operatorStack.pop();
        if (operandStack.size() < 2) {
          std::cout << "Calculator::get_result, error 2, formated_exp:"
                    << formated_expression << std::endl;
          return result;
        }
        double operand2 = operandStack.top();
        operandStack.pop();
        double operand1 = operandStack.top();
        operandStack.pop();
        double result = calculate(operand1, operand2, op);
        operandStack.push(result);
      }
      operatorStack.push(token);
    }
  }

  while (!operatorStack.empty()) {
    std::string op = operatorStack.top();
    operatorStack.pop();
    if (operandStack.size() < 2) {
      std::cout << "Calculator::get_result, error 3, formated_exp:"
                << formated_expression << std::endl;
      return result;
    }
    double operand2 = operandStack.top();
    operandStack.pop();
    double operand1 = operandStack.top();
    operandStack.pop();
    double result = calculate(operand1, operand2, op);
    operandStack.push(result);
  }

  if (!operandStack.empty()) {
    result.is_valid_expression = true;
    result.result = operandStack.top();
    return result;
  } else {
    std::cout << "Calculator::get_result, error 4, formated_exp:"
              << formated_expression << std::endl;
    return result;
  }
}
