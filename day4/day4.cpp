#include <algorithm>
#include <cassert>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <ranges>
#include <span>
#include <vector>

enum class Color : uint8_t {
  red,
  orange,
  yellow,
  green,
  blue,
  violet,
  unknown
};

struct Instructions {
  std::span<Color> colors;

  [[nodiscard]] auto
  pattern_matches_part(const std::span<const Color> &pattern,
                       const std::span<const Color> &part) const -> bool {
    const auto len = std::min(pattern.size(), part.size());
    for (size_t i = 0; i < len; ++i) {
      // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
      auto expected = pattern[i];
      auto actual = part[i];
      // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
      if (actual == Color::unknown) {
        continue;
      }
      if (actual != expected) {
        return false;
      }
    }
    return true;
  }

  [[nodiscard]] auto pattern_matches(const std::span<const Color> &pattern,
                                     size_t starting_at = 0) const -> bool {
    if (pattern.size() > colors.size()) {
      return false;
    }
    for (size_t offset = starting_at; offset < colors.size();
         offset += pattern.size()) {
      size_t len = std::min(pattern.size(), colors.size() - offset);
      if (!pattern_matches_part(pattern, colors.subspan(offset, len))) {
        return false;
      }
    }

    return true;
  }

  [[nodiscard]] auto find_shortest_pattern(
      std::vector<Color> &candidate, size_t offset = 0,
      size_t shortest_match = std::numeric_limits<size_t>::max()) const
      -> size_t {
    if (offset >= colors.size() || offset + 1 >= shortest_match) {
      return colors.size();
    }

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto color = colors[offset];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

    if (color != Color::unknown) {
      candidate.push_back(color);
      size_t result{};
      if (pattern_matches(candidate, candidate.size())) {
        result = candidate.size();
      } else {
        result = find_shortest_pattern(candidate, offset + 1, shortest_match);
      }
      candidate.pop_back();
      if (result < shortest_match) {
        shortest_match = result;
      }
      return result;
    }

    const auto sub_colors = colors.subspan(0, candidate.size() + 1);
    for (auto candidate_color : {Color::red, Color::orange, Color::yellow,
                                 Color::green, Color::blue, Color::violet}) {
      candidate.push_back(candidate_color);

      if (pattern_matches(candidate, candidate.size())) {
        // Direct hit!
        auto result = candidate.size();
        candidate.pop_back();
        if (result < shortest_match) {
          shortest_match = result;
        }
        return result;
      } else {
        auto result =
            find_shortest_pattern(candidate, offset + 1, shortest_match);
        candidate.pop_back();
        if (result < shortest_match) {
          shortest_match = result;
        }
      }
    }

    return shortest_match;
  }
};

auto char_to_color(char c) -> Color {
  switch (c) {
  case 'r':
    return Color::red;
  case 'o':
    return Color::orange;
  case 'y':
    return Color::yellow;
  case 'g':
    return Color::green;
  case 'b':
    return Color::blue;
  case 'v':
    return Color::violet;
  default:
    return Color::unknown;
  }
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    std::vector<Color> combined{};
    std::string line;
    size_t sum = 0;
    std::vector<Color> accumulator{};
    while (std::getline(in_file, line)) {
      if (line.length() == 0) {
        continue;
      }
      auto mapped = line
          | std::views::transform(char_to_color)
          | std::ranges::to<std::vector<Color>>();

      const auto instructions = Instructions{mapped};
      sum += instructions.find_shortest_pattern(accumulator);
      assert(accumulator.empty());

      combined.append_range(mapped);
    }

    std::cout << "Part 1: " << sum << "\n";

    // const auto combined_instructions = Instructions{{combined}};
    // std::cout << "Part 2: "
    //           << combined_instructions.find_shortest_pattern(accumulator)
    //           << "\n";
    // assert(accumulator.empty());

    return 0;

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
}