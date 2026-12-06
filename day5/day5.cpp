#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

static const int max_button_presses = 3;
static const int max_display_value = 9999;

static auto throwing_char_to_int(const std::string &str, size_t pos) -> int {
  const char c = str.at(pos);
  switch (c) {
  case '0' ... '9':
    return c - '0';

  default:
    throw std::invalid_argument("invalid digit");
  }
}

class Operation {
public:
  explicit Operation(const std::string &representation) {
    if (representation == "oct") {
      type = Type::octal;
      digit = alt_digit = 0;
      return;
    } else if (representation == "bksp") {
      type = Type::backspace;
      digit = alt_digit = 0;
      return;
    }

    const auto len = representation.size();

    if (len == 0) {
      throw std::invalid_argument("empty representation");
    }

    const auto c = representation.at(0);
    switch (c) {
    case '0' ... '9':
      digit = c - '0';
      if (len == 1) {
        alt_digit = 0;
        type = Type::digit;
        return;
      }
      if (len == 4) {
        if (representation.substr(1, 2) != "->") {
          throw std::invalid_argument("invalid representation");
        }
        alt_digit = throwing_char_to_int(representation, 3);
        type = Type::transform;
        return;
      }
      throw std::invalid_argument("invalid representation");

    case '*':
      type = Type::multiply;
      digit = throwing_char_to_int(representation, 1);
      alt_digit = 0;
      return;

    case '/':
      type = Type::divide;
      digit = throwing_char_to_int(representation, 1);
      alt_digit = 0;
      return;

    default:
      throw std::invalid_argument("invalid representation");
    }
  }

  [[nodiscard]] auto apply(int input) const -> int {
    // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)
    switch (type) {
    case Type::digit:
      if (input == 0) {
        return digit;
      }
      return (input * 10) + digit;

    case Type::multiply:
      return input * digit;

    case Type::divide:
      return input / digit;

    case Type::transform: {
      int accumulator = input;
      int output = 0;
      int pos = 0;

      if (accumulator == 0) {
        return alt_digit;
      }

      while (accumulator != 0) {
        int digit = accumulator % 10;
        accumulator /= 10;

        if (digit == this->digit) {
          output += static_cast<int>(std::pow(10, pos++)) * alt_digit;
        } else {
          output += static_cast<int>(std::pow(10, pos++)) * digit;
        }
      }

      return output;
    }

    case Type::octal: {
      int accumulator = input;
      int output = 0;
      int pos = 0;

      while (accumulator != 0) {
        int digit = accumulator % 8;
        accumulator /= 8;

        output += static_cast<int>(std::pow(10, pos++)) * digit;
      }

      return output;
    }

    case Type::backspace:
      if (input <= 9) {
        return 0;
      }
      return input / 10;
    }
    // NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
  }

  auto operator==(const Operation &) const -> bool = default;

private:
  enum class Type : uint8_t {
    digit,
    multiply,
    divide,
    transform,
    octal,
    backspace
  };
  Type type;
  int digit;
  int alt_digit;
};

using OpsMap = std::unordered_map<int, std::vector<Operation>>;

static auto evaluate(int display, const Operation &op) -> int {
  auto intermediate = op.apply(display);
  if (intermediate > max_display_value) {
    return -1;
  }

  return intermediate;
}

static auto recurse_limited(const std::vector<Operation> &ops, int max_presses,
                            std::vector<Operation> &current,
                            std::unordered_set<int> &numbers,
                            int previous_value) -> void {
  for (auto &op : ops) {
    auto intermediate = current;
    intermediate.push_back(op);

    const auto value = evaluate(previous_value, op);
    if (value < 0) {
      // Should not happen in the "limited" version.
      continue;
    }

    numbers.emplace(value);

    if (intermediate.size() < max_presses) {
      recurse_limited(ops, max_presses, intermediate, numbers, value);
    }
  }
}

static auto recurse_unlimited(const std::vector<Operation> &ops,
                              std::vector<Operation> &current,
                              std::unordered_set<int> &numbers, OpsMap &map,
                              int previous_value) -> void {
  // The idea here is this: for every number displayed, record which branches
  // we've explored (which buttons were pressed). No matter how we end up at
  // a given number, if we've seen it before and explored a certain button press
  // before, we don't need to do that again. Eventually all options are
  // explored and the search ends.

  for (auto &op : ops) {
    if (map.contains(previous_value)) {
      auto &previous_ops = map[previous_value];
      if (std::ranges::contains(previous_ops, op)) {
        // We've done this operation to this number already.
        continue;
      } else {
        previous_ops.push_back(op);
      }
    } else {
      map[previous_value] = {op};
    }

    current.push_back(op);

    const auto value = evaluate(previous_value, op);
    if (value < 0) {
      current.pop_back();
      continue;
    }

    numbers.emplace(value);

    recurse_unlimited(ops, current, numbers, map, value);
    current.pop_back();
  }
}

static auto possible_numbers_limited(const std::vector<Operation> &ops,
                                     int max_presses)
    -> std::unordered_set<int> {
  std::unordered_set<int> numbers = {0};
  std::vector<Operation> current{};

  recurse_limited(ops, max_presses, current, numbers, 0);

  return numbers;
}

static auto possible_numbers_unlimited(const std::vector<Operation> &ops)
    -> std::unordered_set<int> {
  std::unordered_set<int> numbers = {0};
  OpsMap map = {};
  std::vector<Operation> current{};

  recurse_unlimited(ops, current, numbers, map, 0);

  return numbers;
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");
    std::string line{};
    std::getline(in_file, line);
    if (line.empty()) {
      throw std::invalid_argument("empty buttons line");
    }

    std::regex rx = std::regex(R"(\[([^\]]*)\])");
    auto matches_begin = std::sregex_iterator(line.cbegin(), line.cend(), rx);
    auto matches_end = std::sregex_iterator();
    std::vector<Operation> ops = {};

    for (auto match = matches_begin; match != matches_end; ++match) {
      const auto op = Operation(match->str(1));
      ops.push_back(op);
    }

    const auto part1_numbers =
        possible_numbers_limited(ops, max_button_presses);
    auto part1 = std::ranges::fold_left(part1_numbers, 0, std::plus{});
    std::cout << "Part 1: " << part1 << "\n";

    const auto part2_numbers = possible_numbers_unlimited(ops);
    auto part2 = std::ranges::fold_left(part2_numbers, 0, std::plus{});
    std::cout << "Part 2: " << part2 << "\n";

  } catch (std::exception except) {
    std::cerr << except.what() << "\n";
    return 1;
  }

  return 0;
}