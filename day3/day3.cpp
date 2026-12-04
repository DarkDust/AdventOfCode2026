#include <algorithm>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <ranges>
#include <stdexcept>
#include <vector>

struct TreeMap {
  std::vector<std::vector<bool>> map;
  size_t width;
  size_t height;

  auto has_square_at(size_t x, size_t y, size_t alpha, size_t beta) -> bool {
    const auto x1 = x;
    const auto y1 = y;
    const auto x2 = x + alpha;
    const auto y2 = y + beta;
    const auto x3 = x - beta;
    const auto y3 = y + alpha;
    const auto x4 = x2 - beta;
    const auto y4 = y2 + alpha;

    if (beta > x) {
      return false;
    }
    if (x2 >= width || y4 >= height) {
      return false;
    }

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    return map[y1][x1] && map[y2][x2] && map[y3][x3] && map[y4][x4];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
  }

  auto count_squares_simple() -> size_t {
    size_t count = 0;
    const auto max_x = this->width - 1;
    const auto max_y = this->height - 1;
    for (size_t y = 0; y < max_y; ++y) {
      for (size_t x = 0; x < max_x; ++x) {
        for (size_t len = 1; len <= std::min(max_x, max_y) - std::max(x, y);
             ++len) {
          if (this->has_square_at(x, y, len, 0)) {
            count++;
          }
        }
      }
    }
    return count;
  }

  auto count_squares_rotated() -> size_t {
    size_t count = 0;
    const auto max_x = this->width - 1;
    const auto max_y = this->height - 1;
    for (size_t y = 0; y < max_y; ++y) {
      for (size_t x = 0; x < max_x; ++x) {
        // I am very dissatisfied with not getting the math right here.
        // So this producing coordinates that are out-of-bounds and thus
        // need extra checking in `has_square_at` and wasting cycles.
        // Since I'm already tired I call it a day since the result is
        // correct, albeit way too slow.
        const size_t max_len_x = max_x - x;
        const size_t max_len_y = max_y - y;
        for (size_t len_x = 1; len_x <= max_len_x; ++len_x) {
          for (size_t len_y = 0; len_y <= max_len_y; ++len_y) {
            if (this->has_square_at(x, y, len_x, len_y)) {
              count++;
            }
          }
        }
      }
    }
    return count;
  }
};

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");
    std::vector<std::vector<bool>> raw_map{};

    std::string line;
    size_t line_length = 0;
    while (std::getline(in_file, line)) {
      if (line.length() == 0) {
        continue;
      }
      if (line_length == 0) {
        line_length = line.length();
      } else if (line.length() != line_length) {
        throw std::invalid_argument("Inconsistent line lengths");
      }
      auto mapped = line
          | std::views::transform([](char c) { return c == '#'; })
          | std::ranges::to<std::vector<bool>>();
      raw_map.push_back(mapped);
    }

    TreeMap map{.map = raw_map, .width = line_length, .height = raw_map.size()};

    std::cout << "Part 1: " << map.count_squares_simple() << "\n";
    std::cout << "Part 2: " << map.count_squares_rotated() << "\n";

    return 0;

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
}