#pragma once

#include <string>
#include <vector>

namespace tutorial {

class BankAccount {
 public:
  BankAccount(std::string owner, int initial_balance);

  const std::string& Owner() const { return owner_; }
  int Balance() const { return balance_; }
  bool IsFrozen() const { return frozen_; }
  const std::vector<std::string>& History() const { return history_; }

  void Deposit(int amount);
  void Withdraw(int amount);
  void TransferTo(BankAccount& destination, int amount);

  void Freeze();
  void Unfreeze();

 private:
  void EnsureActive() const;

  std::string owner_;
  int balance_;
  bool frozen_ = false;
  std::vector<std::string> history_;
};

}  // namespace tutorial
