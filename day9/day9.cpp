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

class Map {
public:
  Map(std::vector<std::vector<Trace>> traces, size_t width, size_t height)
      : traces(std::move(traces)), width(width), height(height) {};

  auto deduce_all() {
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

  auto print() {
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
        // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,
        // cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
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
      // NOLINTEND(cppcoreguidelines-avoid-magic-numbers,
      // cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    }

    return sum;
  }

private:
  std::vector<std::vector<Trace>> traces;
  size_t width;
  size_t height;

  auto check(size_t x, size_t y, Direction dir) -> Conclusion {
    if (x >= width || y >= height) {
      return Conclusion::obstructed;
    }
    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto &trace = traces[y][x];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    return can_connect(trace, dir);
  }

  auto deduce(size_t x, size_t y) -> bool {
    using enum Conclusion;

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    auto &trace = traces[y][x];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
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
    map.print();

    std::println();
    map.deduce_all();
    map.print();
    std::println("{}", map.cost());

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
  }
}