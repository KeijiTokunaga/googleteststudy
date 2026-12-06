#include "bank_account.h"

#include <stdexcept>
#include <utility>

namespace tutorial {

BankAccount::BankAccount(std::string owner, int initial_balance)
    : owner_(std::move(owner)), balance_(initial_balance) {
  if (owner_.empty()) {
    throw std::invalid_argument("Owner name must not be empty");
  }
  if (initial_balance < 0) {
    throw std::invalid_argument("Initial balance must be non-negative");
  }
  history_.push_back("OPEN:" + std::to_string(initial_balance));
}

void BankAccount::Deposit(int amount) {
  EnsureActive();
  if (amount <= 0) {
    throw std::invalid_argument("Deposit amount must be positive");
  }
  balance_ += amount;
  history_.push_back("DEPOSIT:" + std::to_string(amount));
}

void BankAccount::Withdraw(int amount) {
  EnsureActive();
  if (amount <= 0) {
    throw std::invalid_argument("Withdrawal amount must be positive");
  }
  if (amount > balance_) {
    throw std::runtime_error("Insufficient funds");
  }
  balance_ -= amount;
  history_.push_back("WITHDRAW:" + std::to_string(amount));
}

void BankAccount::TransferTo(BankAccount& destination, int amount) {
  if (this == &destination) {
    throw std::invalid_argument("Cannot transfer to the same account");
  }
  EnsureActive();
  destination.EnsureActive();
  Withdraw(amount);
  destination.Deposit(amount);
}

void BankAccount::Freeze() {
  frozen_ = true;
}

void BankAccount::Unfreeze() {
  frozen_ = false;
}

void BankAccount::EnsureActive() const {
  if (frozen_) {
    throw std::runtime_error("Account is frozen");
  }
}

}  // namespace tutorial
