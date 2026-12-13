#include <charconv>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

static constexpr auto int64FromString(const std::string &input) -> int64_t {
  int64_t result{};

  std::from_chars(std::to_address(input.begin()), std::to_address(input.end()),
                  result);

  return result;
}

class Instruction {
public:
  explicit Instruction(const std::string &line) {
    static const std::regex form_a = std::regex(R"(acc = acc \+ ([-0-9]+))");
    static const std::regex form_b = std::regex(R"(acc = ([-0-9]+) - acc)");
    static const std::regex if_condition =
        std::regex(R"(if acc ([<>]) ([-0-9]+))");

    auto match_form_a = std::sregex_iterator(line.begin(), line.end(), form_a);
    auto match_form_b = std::sregex_iterator(line.begin(), line.end(), form_b);
    auto match_condition =
        std::sregex_iterator(line.begin(), line.end(), if_condition);
    auto mismatch = std::sregex_iterator();

    if (match_form_a != mismatch) {
      is_form_a = true;
      value = int64FromString(match_form_a->str(1));
    } else if (match_form_b != mismatch) {
      is_form_a = false;
      value = int64FromString(match_form_b->str(1));
    } else {
      throw std::invalid_argument("malformed instruction");
    }

    if (match_condition != mismatch) {
      std::function<bool(int64_t, int64_t)> comparison;
      if (match_condition->str(1) == "<") {
        comparison = std::less<int64_t>{};
      } else {
        comparison = std::greater<int64_t>{};
      }
      auto comparator = int64FromString(match_condition->str(2));
      condition = std::pair(comparator, comparison);

    } else {
      condition = std::nullopt;
    }
  }

  [[nodiscard]] auto perform(int64_t acc) const -> int64_t {
    if (condition && !condition->second(acc, condition->first)) {
      return acc;
    }

    if (is_form_a) {
      return acc + value;
    } else {
      return value - acc;
    }
  }

  [[nodiscard]] auto reverse(int64_t acc) const -> std::vector<int64_t> {
    int64_t result = is_form_a ? acc - value : value - acc;
    if (!condition) {
      return {result};
    }

    if (condition->second(acc, condition->first)) {
      // acc cannot have been "passed" since it would've triggered the
      // condition.
      if (condition->second(result, condition->first)) {
        // Calculated input triggers condition and is valid.
        return {result};
      } else {
        // We don't have a valid input for this branch.
        return {};
      }
    }
    if (!condition->second(result, condition->first)) {
      // Result cannot trigger the condition.
      return {acc};
    }
    // Two valid inputs that yield that same output.
    return {acc, result};
  }

private:
  int64_t value;
  bool is_form_a;
  std::optional<std::pair<int64_t, std::function<bool(int64_t, int64_t)>>>
      condition;
};

static auto perform(const std::vector<Instruction> &instructions, int64_t acc)
    -> int64_t {
  for (const auto &instr : instructions) {
    acc = instr.perform(acc);
  }
  return acc;
}

static auto reverse(const std::vector<Instruction> &instructions,
                    std::vector<Instruction>::const_reverse_iterator it,
                    int64_t acc, std::unordered_set<int64_t> &results) -> void {
  if (it == instructions.rend()) {
    // All instructions are processed! This must be a valid input.
    results.insert(acc);
    return;
  }

  auto inputs = it->reverse(acc);
  for (auto input : inputs) {
    reverse(instructions, it + 1, input, results);
  }
}

static auto reverse(const std::vector<Instruction> &instructions, int64_t acc)
    -> size_t {
  std::unordered_set<int64_t> results{};

  reverse(instructions, instructions.rbegin(), acc, results);

  return results.size();
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.sample");
    std::string line{};
    std::vector<Instruction> instructions{};
    size_t id = 0;

    while (std::getline(in_file, line)) {
      instructions.emplace_back(line);
    }

    const int64_t seed = 2026;
    std::println("Part 1: {}", perform(instructions, seed));
    std::println("Part 2: {}", reverse(instructions, seed));

  } catch (const std::exception &except) {
    std::println(std::cerr, "{}", except.what());
    return 1;
  }
  return 0;
}