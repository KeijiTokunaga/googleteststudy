#include "calculator.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace tutorial {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

int Calculator::Add(int a, int b) {
  return a + b;
}

int Calculator::Subtract(int a, int b) {
  return a - b;
}

int Calculator::Multiply(int a, int b) {
  return a * b;
}

double Calculator::Divide(double a, double b) {
  if (b == 0.0) {
    throw std::invalid_argument("Division by zero is not allowed");
  }
  return a / b;
}

double Calculator::CircleArea(double radius) {
  if (radius < 0.0) {
    throw std::invalid_argument("Radius must be non-negative");
  }
  return kPi * radius * radius;
}

std::string Calculator::FormatReceipt(const std::string& item, int price) {
  return item + ": " + std::to_string(price) + " yen";
}

std::vector<int> Calculator::FilterEven(const std::vector<int>& values) {
  std::vector<int> result;
  for (int v : values) {
    if (v % 2 == 0) {
      result.push_back(v);
    }
  }
  return result;
}

int Calculator::RequirePositiveOrDie(int value) {
  if (value <= 0) {
    std::cerr << "Fatal error: value must be positive, got " << value << '\n';
    std::abort();
  }
  return value;
}

}  // namespace tutorial
