#include <charconv>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <ranges>
#include <regex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

static constexpr auto int64FromString(const std::string &input) -> int64_t {
  int64_t result{};

  std::from_chars(std::to_address(input.begin()), std::to_address(input.end()),
                  result);

  return result;
}

enum class Comparison : uint8_t { Less, Greater };

struct Range {
  int64_t start;
  int64_t end;
};

using RangeList = std::vector<Range>;

constexpr static auto add_range(RangeList &list, Range range) -> void {
  // Insert by range start.
  auto it = list.begin();
  for (; it != list.end(); ++it) {
    if (range.start >= it->start && range.end <= it->end) {
      // Range already known.
      return;
    }
    if (range.start < it->start) {
      break;
    }
  }

  list.insert(it, range);

  // Compact overlapping ranges.
  if (list.size() == 1) {
    return;
  }

  for (auto did_something = true; did_something; did_something = false) {
    auto end_minus_one = list.end() - 1;
    for (auto it = list.begin(); it != end_minus_one; it++) {
      auto &r1 = *it;
      auto &r2 = *(it + 1);

      if ((r1.end + 1) >= r2.start) {
        r1.end = r2.end;
        did_something = true;
        list.erase(it + 1);
        break;
      }
    }
  }
}

constexpr static auto offset_range(RangeList &list, int64_t offset) -> void {
  for (auto &it : list) {
    it.start -= offset;
    it.end -= offset;
  }
}

constexpr static auto offset_range_reverse(RangeList &list, int64_t offset)
    -> void {
  RangeList intermediate{};
  for (auto &it : std::views::reverse(list)) {
    intermediate.push_back(
        {.start = offset - it.end, .end = offset - it.start});
  }
  list = intermediate;
}

// The idea with all four following offset_range_* functions is to check for
// each "output" range which parts can take the "skipped" part (not matching the
// condition) and which parts take the "executed" part (matching the condition).
constexpr static auto offset_range_below(RangeList &list, int64_t offset,
                                         int64_t below) -> void {
  RangeList inputs;
  for (Range output : list) {
    Range skipped{.start = std::max(output.start, below), .end = output.end};
    if (skipped.start <= skipped.end) {
      add_range(inputs, skipped);
    }

    Range executed{.start = output.start - offset,
                   .end = std::min(output.end - offset, below - 1)};
    if (executed.start <= executed.end) {
      add_range(inputs, executed);
    }
  }
  list = inputs;
}

constexpr static auto offset_range_above(RangeList &list, int64_t offset,
                                         int64_t above) -> void {
  RangeList inputs;
  for (Range output : list) {
    Range skipped{.start = output.start, .end = std::min(output.end, above)};
    if (skipped.start <= skipped.end) {
      add_range(inputs, skipped);
    }

    Range executed{.start = std::max(output.start - offset, above + 1),
                   .end = output.end - offset};
    if (executed.start <= executed.end) {
      add_range(inputs, executed);
    }
  }
  list = inputs;
}

constexpr static auto offset_range_reverse_below(RangeList &list,
                                                 int64_t offset, int64_t below)
    -> void {
  RangeList inputs;
  for (Range output : list) {
    Range skipped{.start = std::max(output.start, below), .end = output.end};
    if (skipped.start <= skipped.end) {
      add_range(inputs, skipped);
    }

    Range executed{.start = offset - output.end, .end = offset - output.start};
    executed.end = std::min(executed.end, below - 1);
    if (executed.start <= executed.end) {
      add_range(inputs, executed);
    }
  }
  list = inputs;
}

constexpr static auto offset_range_reverse_above(RangeList &list,
                                                 int64_t offset, int64_t above)
    -> void {
  RangeList inputs;
  for (Range output : list) {
    Range skipped{.start = output.start, .end = std::min(output.end, above)};
    if (skipped.start <= skipped.end) {
      add_range(inputs, skipped);
    }

    Range executed{.start = offset - output.end, .end = offset - output.start};
    executed.start = std::max(executed.start, above + 1);
    if (executed.start <= executed.end) {
      add_range(inputs, executed);
    }
  }
  list = inputs;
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
        this->comparison = Comparison::Less;
      } else {
        comparison = std::greater<int64_t>{};
        this->comparison = Comparison::Greater;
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

  auto reverse(RangeList &list) const -> void {
    if (!condition) {
      // Easy!
      if (is_form_a) {
        offset_range(list, value);
      } else {
        offset_range_reverse(list, value);
      }
      return;
    }

    if (is_form_a) {
      if (comparison == Comparison::Less) {
        offset_range_below(list, value, condition->first);
      } else {
        offset_range_above(list, value, condition->first);
      }
      return;
    }

    if (comparison == Comparison::Less) {
      offset_range_reverse_below(list, value, condition->first);
    } else {
      offset_range_reverse_above(list, value, condition->first);
    }
  }

private:
  int64_t value;
  bool is_form_a;
  std::optional<std::pair<int64_t, std::function<bool(int64_t, int64_t)>>>
      condition;
  Comparison comparison{};
};

static auto perform(const std::vector<Instruction> &instructions, int64_t acc)
    -> int64_t {
  for (const auto &instr : instructions) {
    acc = instr.perform(acc);
  }
  return acc;
}

static auto reverse(const std::vector<Instruction> &instructions, int64_t acc)
    -> size_t {
  RangeList list{Range{.start = acc, .end = acc}};

  for (auto &instr : std::views::reverse(instructions)) {
    instr.reverse(list);
  }

  size_t count = 0;
  for (auto &range : list) {
    count += (range.end + 1) - range.start;
  }

  return count;
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");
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