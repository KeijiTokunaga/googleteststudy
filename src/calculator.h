#pragma once

#include <string>
#include <vector>

namespace tutorial {

class Calculator {
 public:
  static int Add(int a, int b);
  static int Subtract(int a, int b);
  static int Multiply(int a, int b);

  // b == 0.0 の場合は std::invalid_argument を送出する
  static double Divide(double a, double b);

  // radius < 0.0 の場合は std::invalid_argument を送出する
  static double CircleArea(double radius);

  // 例: FormatReceipt("Coffee", 450) -> "Coffee: 450 yen"
  static std::string FormatReceipt(const std::string& item, int price);

  // 偶数の要素だけを抽出して返す
  static std::vector<int> FilterEven(const std::vector<int>& values);

  // value <= 0 の場合、標準エラー出力にメッセージを出して std::abort() する (Death Test 用)
  static int RequirePositiveOrDie(int value);
};

}  // namespace tutorial
