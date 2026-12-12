// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

enum class Trace : char {
  obstruction = '#',
  damaged = '.',
  up_down = '|',
  left_right = '-',
  up_right = 'L',
  up_left = 'J',
  down_right = 'F',
  down_left = '7'
};

enum class Direction : uint8_t { up, right, down, left };

enum class Conclusion : uint8_t { obstructed, damaged, connectable };

constexpr auto parse_trace(char c) -> Trace {
  using enum Trace;
  constexpr std::array valid{obstruction, damaged, up_down,    left_right,
                             up_right,    up_left, down_right, down_left};

  auto it = std::ranges::find(valid, c, std::to_underlying<Trace>);
  if (it == valid.end()) {
    throw std::invalid_argument("not a character representing a trace");
  }
  return *it;
}

constexpr auto can_connect(Trace trace, Direction dir) -> Conclusion {
  using enum Trace;
  using enum Direction;

  if (trace == damaged) {
    return Conclusion::damaged;
  }

  switch (dir) {
  case up:
    switch (trace) {
    case up_down:
    case up_left:
    case up_right:
      return Conclusion::connectable;

    default:
      return Conclusion::obstructed;
    }

  case down:
    switch (trace) {
    case up_down:
    case down_left:
    case down_right:
      return Conclusion::connectable;

    default:
      return Conclusion::obstructed;
    }

  case left:
    switch (trace) {
    case left_right:
    case up_left:
    case down_left:
      return Conclusion::connectable;

    default:
      return Conclusion::obstructed;
    }

  case right:
    switch (trace) {
    case left_right:
    case up_right:
    case down_right:
      return Conclusion::connectable;

    default:
      return Conclusion::obstructed;
    }
  }
}

struct Step {
  size_t x, y;
  std::vector<Trace> candidates;
};

class Map {
public:
  Map(std::vector<std::vector<Trace>> traces, size_t width, size_t height)
      : traces(std::move(traces)), width(width), height(height) {
    expected_num_traces =
        (width * height) - find_all(Trace::obstruction).size();
  };

  auto deduce_partial() {
    auto did_deduce_something = true;
    while (did_deduce_something) {
      did_deduce_something = false;
      for (size_t y = 0; y < height; ++y) {
        for (size_t x = 0; x < width; ++x) {
          did_deduce_something |= deduce(x, y);
        }
      }
    }
  }

  auto deduce_remaining() {
    const auto coordinates = find_all(Trace::damaged);
    if (coordinates.empty()) {
      return;
    }

    std::vector<Step> backtrace{};

    const auto &coordinate = coordinates[0];
    auto candidates = this->candidates(coordinate.first, coordinate.second);
    auto count = candidates.size();
    if (count == 0) {
      throw std::invalid_argument("no candidates for first damaged trace");
    }
    backtrace.emplace_back(coordinate.first, coordinate.second, candidates);

    while (!backtrace.empty()) {
      auto &step = backtrace.back();
      if (step.candidates.empty()) {
        // Candidates exhausted, need to step back.
        traces[step.y][step.x] = Trace::damaged;
        backtrace.pop_back();
        continue;
      }

      auto candidate = step.candidates.back();
      step.candidates.pop_back();
      traces[step.y][step.x] = candidate;

      auto closed = follow_trace(step.x, step.y);
      if (closed == expected_num_traces) {
        // We're done!
        return;
      }
      if (closed > 0) {
        // Too short, abandon this path.
        continue;
      }
      if (blocks_others(step.x, step.y)) {
        // This trace causes other positions to become impossible. Abandon this
        // path.
        continue;
      }

      auto next_coordinate = coordinates[backtrace.size()];
      backtrace.emplace_back(
          next_coordinate.first, next_coordinate.second,
          this->candidates(next_coordinate.first, next_coordinate.second));
    }
  }

  auto print() -> void {
    for (const auto &line : traces) {
      auto string = line
          | std::views::transform([](const auto &t) -> char {
                      return static_cast<char>(t);
                    })
          | std::ranges::to<std::string>();
      std::println("{}", string);
    }
  }

  auto cost() -> size_t {
    using enum Trace;

    size_t sum = 0;

    for (size_t y = 0; y < height; ++y) {
      for (size_t x = 0; x < width; ++x) {
        size_t base = 0;
        // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)
        switch (traces[y][x]) {
        case up_down:
          base = 2;
          break;
        case left_right:
          base = 3;
          break;
        case down_right:
          base = 5;
          break;
        case down_left:
          base = 7;
          break;
        case up_right:
          base = 11;
          break;
        case up_left:
          base = 13;
          break;
        default:
          break;
        }
        sum += base * (1 + y + (x * 1000));
      }
      // NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
    }

    return sum;
  }

private:
  std::vector<std::vector<Trace>> traces;
  size_t width;
  size_t height;
  size_t expected_num_traces;

  auto check(size_t x, size_t y, Direction dir) -> Conclusion {
    if (x >= width || y >= height) {
      return Conclusion::obstructed;
    }
    const auto &trace = traces[y][x];
    return can_connect(trace, dir);
  }

  auto deduce(size_t x, size_t y) -> bool {
    using enum Conclusion;

    auto &trace = traces[y][x];
    if (trace != Trace::damaged) {
      return false;
    }

    auto up = check(x, y - 1, Direction::down);
    auto down = check(x, y + 1, Direction::up);
    auto left = check(x - 1, y, Direction::right);
    auto right = check(x + 1, y, Direction::left);

    if (up != obstructed && down != obstructed && left == obstructed
        && right == obstructed) {
      trace = Trace::up_down;
      return true;
    }
    if (up == connectable && down == connectable && left != connectable
        && right != connectable) {
      trace = Trace::up_down;
      return true;
    }
    if (up == obstructed && down == obstructed && left != obstructed
        && right != obstructed) {
      trace = Trace::left_right;
      return true;
    }
    if (up != connectable && down != connectable && left == connectable
        && right == connectable) {
      trace = Trace::left_right;
      return true;
    }
    if (up != obstructed && down == obstructed && left != obstructed
        && right == obstructed) {
      trace = Trace::up_left;
      return true;
    }
    if (up == connectable && down != connectable && left == connectable
        && right != connectable) {
      trace = Trace::up_left;
      return true;
    }
    if (up != obstructed && down == obstructed && left == obstructed
        && right != obstructed) {
      trace = Trace::up_right;
      return true;
    }
    if (up == connectable && down != connectable && left != connectable
        && right == connectable) {
      trace = Trace::up_right;
      return true;
    }
    if (up == obstructed && down != obstructed && left != obstructed
        && right == obstructed) {
      trace = Trace::down_left;
      return true;
    }
    if (up != connectable && down == connectable && left == connectable
        && right != connectable) {
      trace = Trace::down_left;
      return true;
    }
    if (up == obstructed && down != obstructed && left == obstructed
        && right != obstructed) {
      trace = Trace::down_right;
      return true;
    }
    if (up != connectable && down == connectable && left != connectable
        && right == connectable) {
      trace = Trace::down_right;
      return true;
    }

    return false;
  }

  auto find_all(Trace type) -> std::vector<std::pair<size_t, size_t>> {
    std::vector<std::pair<size_t, size_t>> result{};

    for (size_t y = 0; y < height; ++y) {
      const auto &line = traces[y];
      for (size_t x = 0; x < width; ++x) {
        if (line[x] == type) {
          result.emplace_back(x, y);
        }
      }
    }

    return result;
  }

  auto candidates(size_t x, size_t y) -> std::vector<Trace> {
    using enum Conclusion;
    std::vector<Trace> result;

    const auto &trace = traces[y][x];
    if (trace != Trace::damaged) {
      throw std::invalid_argument("not a damaged trace");
    }

    auto up = check(x, y - 1, Direction::down);
    auto down = check(x, y + 1, Direction::up);
    auto left = check(x - 1, y, Direction::right);
    auto right = check(x + 1, y, Direction::left);

    if (up != obstructed && down != obstructed && left != connectable
        && right != connectable) {
      result.push_back(Trace::up_down);
    }
    if (left != obstructed && right != obstructed && up != connectable
        && down != connectable) {
      result.push_back(Trace::left_right);
    }
    if (up != obstructed && right != obstructed && down != connectable
        && left != connectable) {
      result.push_back(Trace::up_right);
    }
    if (up != obstructed && left != obstructed && down != connectable
        && right != connectable) {
      result.push_back(Trace::up_left);
    }
    if (down != obstructed && right != obstructed && up != connectable
        && left != connectable) {
      result.push_back(Trace::down_right);
    }
    if (down != obstructed && left != obstructed && up != connectable
        && right != connectable) {
      result.push_back(Trace::down_left);
    }

    return result;
  }

  auto follow_trace(size_t start_x, size_t start_y) -> size_t {
    using enum Trace;
    size_t count = 0;

    size_t x = start_x;
    size_t y = start_y;
    size_t prev_x = start_x;
    size_t prev_y = start_y;

    // Need to make a decision for the start: where to move first?
    switch (traces[y][x]) {
    case obstruction:
    case damaged:
      throw std::logic_error("invalid start");

    case up_down:
      y++;
      break;

    case left_right:
    case up_right:
    case down_right:
      x++;
      break;

    case up_left:
    case down_left:
      x--;
      break;
    }

    count++;

    while (!(x == start_x && y == start_y)) {
      size_t next_x = x;
      size_t next_y = y;
      const auto &trace = traces.at(y).at(x);

      switch (trace) {
      case obstruction:
      case damaged:
        // Not closed yet.
        return 0;

      case up_down:
        if (prev_y < y) {
          // Coming from above.
          next_y++;
        } else {
          next_y--;
        }
        break;

      case left_right:
        if (prev_x < x) {
          // Coming from left.
          next_x++;
        } else {
          next_x--;
        }
        break;

      case up_right:
        if (prev_y < y) {
          // Coming from above.
          next_x++;
        } else {
          next_y--;
        }
        break;

      case up_left:
        if (prev_y < y) {
          // Coming from above.
          next_x--;
        } else {
          next_y--;
        }
        break;

      case down_right:
        if (prev_y > y) {
          // Coming from below.
          next_x++;
        } else {
          next_y++;
        }
        break;

      case down_left:
        if (prev_y > y) {
          // Coming from below.
          next_x--;
        } else {
          next_y++;
        }
        break;
      }

      count++;
      prev_x = x;
      prev_y = y;
      x = next_x;
      y = next_y;
    }

    return count;
  }

  auto blocks_others(size_t x, size_t y) -> bool {
    using enum Trace;
    if (x > 0 && traces[y][x - 1] == damaged && candidates(x - 1, y).empty()) {
      return true;
    }
    if (y > 0 && traces[y - 1][x] == damaged && candidates(x, y - 1).empty()) {
      return true;
    }
    if (x + 1 < width && traces[y][x + 1] == damaged
        && candidates(x + 1, y).empty()) {
      return true;
    }
    if (y + 1 < height && traces[y + 1][x] == damaged
        && candidates(x, y + 1).empty()) {
      return true;
    }
    return false;
  }
};

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    std::string line{};
    size_t width = 0;
    std::vector<std::vector<Trace>> traces{};
    while (std::getline(in_file, line)) {
      auto line_traces = line
          | std::views::transform([](char c) { return parse_trace(c); })
          | std::ranges::to<std::vector<Trace>>();
      if (width == 0) {
        width = line_traces.size();
      } else if (width != line_traces.size()) {
        throw std::invalid_argument("inconsistent line lengths");
      }
      traces.push_back(line_traces);
    }

    auto map = Map(traces, width, traces.size());

    map.deduce_partial();
    std::println("Part 1: {}", map.cost());

    map.deduce_remaining();
    std::println("Part 2: {}", map.cost());

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
  }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
