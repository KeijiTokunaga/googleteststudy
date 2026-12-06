#include "validator.h"

#include <cctype>
#include <stdexcept>

namespace tutorial {

bool IsStrongPassword(const std::string& password) {
  if (password.size() < 8) {
    return false;
  }

  bool has_upper = false;
  bool has_lower = false;
  bool has_digit = false;

  for (unsigned char ch : password) {
    if (std::isupper(ch)) {
      has_upper = true;
    } else if (std::islower(ch)) {
      has_lower = true;
    } else if (std::isdigit(ch)) {
      has_digit = true;
    }
  }
  return has_upper && has_lower && has_digit;
}

int CalculateShippingFee(int weight_grams, bool is_express) {
  if (weight_grams <= 0) {
    throw std::invalid_argument("Weight must be positive");
  }

  int base_fee = 0;
  if (weight_grams <= 500) {
    base_fee = 300;
  } else if (weight_grams <= 2000) {
    base_fee = 600;
  } else {
    base_fee = 1000;
  }

  return is_express ? base_fee + 400 : base_fee;
}

}  // namespace tutorial
