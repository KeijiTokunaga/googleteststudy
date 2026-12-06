#include <iostream>

#include "bank_account.h"
#include "calculator.h"

// 本番アプリ側のサンプルエントリーポイント。
// GoogleTest / GoogleMock には一切依存せず、tutorial_lib だけを利用する。
int main() {
  std::cout << "=== GoogleTest Tutorial Sample App ===\n";
  std::cout << "Receipt: " << tutorial::Calculator::FormatReceipt("Matcha", 520) << '\n';
  std::cout << "CircleArea(r=2): " << tutorial::Calculator::CircleArea(2.0) << '\n';

  tutorial::BankAccount account("Hanako", 1000);
  account.Deposit(500);
  std::cout << account.Owner() << "'s balance: " << account.Balance() << " yen\n";

  return 0;
}
