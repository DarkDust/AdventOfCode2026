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

  [[nodiscard]] auto build_pattern(size_t length) const -> std::vector<Color> {
    // I wish this was my idea...
    // Try to build a pattern of the given length by trying to fill in the known
    // colors at the corresponding positions in the pattern. If there is a
    // conflict, no pattern is possible at the given length.
    auto result = std::vector<Color>(length, Color::unknown);

    size_t filled_positions = 0;
    for (size_t i = 0; i < colors.size(); ++i) {
      // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
      auto color = colors[i];
      if (color == Color::unknown) {
        // Skip the unknowns, we want to look at the known colors here.
        continue;
      }

      const auto pos = i % length;
      const auto existing = result[pos];
      if (existing == Color::unknown) {
        // The pattern position is free, fill it.
        result[pos] = color;
        if (++filled_positions == length) {
          // Pattern is complete.
          return result;
        }
      } else if (existing != color) {
        // Conflict: the position in the pattern is already taken by a different
        // color.
        return {};
      }
      // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    }

    // Special case: all colors are `?`.
    if (filled_positions == 0) {
      return {length, Color::red};
    }

    return result;
  }

  [[nodiscard]] auto find_shortest_pattern() const -> size_t {
    for (size_t length = 1; length < colors.size(); ++length) {
      auto pattern = build_pattern(length);
      if (pattern.empty()) {
        continue;
      }

      if (pattern_matches(pattern)) {
        return length;
      }
    }

    return colors.size();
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
    while (std::getline(in_file, line)) {
      if (line.length() == 0) {
        continue;
      }
      auto mapped = line
          | std::views::transform(char_to_color)
          | std::ranges::to<std::vector<Color>>();

      const auto instructions = Instructions{mapped};
      sum += instructions.find_shortest_pattern();

      combined.append_range(mapped);
    }

    std::cout << "Part 1: " << sum << "\n";

    const auto combined_instructions = Instructions{{combined}};
    std::cout << "Part 2: " << combined_instructions.find_shortest_pattern()
              << "\n";

    return 0;

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
}