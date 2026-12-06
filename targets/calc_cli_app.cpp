#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

// 独立したテスト対象 CLI バイナリ (calc_cli_app)
// - GoogleTest に一切依存しない
namespace {

constexpr double kPi = 3.14159265358979323846;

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

int PrintUsage() {
  std::cerr << "Usage: calc_cli_app <command> [args...]\n"
            << "Commands: add, subtract, multiply, divide, circle_area, "
            << "receipt, shipping, strong_password, require_positive\n";
  return 2;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    return PrintUsage();
  }

  const std::string cmd = argv[1];
  try {
    if (cmd == "add" && argc == 4) {
      std::cout << (std::stoi(argv[2]) + std::stoi(argv[3])) << '\n';
      return 0;
    }
    if (cmd == "subtract" && argc == 4) {
      std::cout << (std::stoi(argv[2]) - std::stoi(argv[3])) << '\n';
      return 0;
    }
    if (cmd == "multiply" && argc == 4) {
      std::cout << (std::stoi(argv[2]) * std::stoi(argv[3])) << '\n';
      return 0;
    }
    if (cmd == "divide" && argc == 4) {
      const double a = std::stod(argv[2]);
      const double b = std::stod(argv[3]);
      if (b == 0.0) {
        std::cerr << "Error: division by zero\n";
        return 1;
      }
      std::cout << std::setprecision(15) << (a / b) << '\n';
      return 0;
    }
    if (cmd == "circle_area" && argc == 3) {
      const double r = std::stod(argv[2]);
      if (r < 0.0) {
        std::cerr << "Error: radius must be non-negative\n";
        return 1;
      }
      std::cout << std::setprecision(15) << (kPi * r * r) << '\n';
      return 0;
    }
    if (cmd == "receipt" && argc == 4) {
      std::cout << argv[2] << ": " << std::stoi(argv[3]) << " yen\n";
      return 0;
    }
    if (cmd == "shipping" && argc == 4) {
      const int weight = std::stoi(argv[2]);
      const std::string mode = argv[3];
      if (mode != "regular" && mode != "express") {
        std::cerr << "Error: mode must be regular or express\n";
        return 1;
      }
      std::cout << CalculateShippingFee(weight, mode == "express") << '\n';
      return 0;
    }
    if (cmd == "strong_password" && argc == 3) {
      std::cout << (IsStrongPassword(argv[2]) ? "STRONG" : "WEAK") << '\n';
      return 0;
    }
    if (cmd == "require_positive" && argc == 3) {
      const int value = std::stoi(argv[2]);
      if (value <= 0) {
        std::cerr << "Fatal error: value must be positive, got " << value << '\n';
        std::abort();
      }
      std::cout << value << '\n';
      return 0;
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }

  return PrintUsage();
}
