#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <ranges>
#include <unordered_map>
#include <vector>

enum class Color : uint8_t { red, orange, yellow, green, blue, violet };

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");
    std::vector<Color> instructions{};
    // clang-format off
    std::unordered_map<Color, size_t> counts {
        {Color::red, 0},
        {Color::orange, 0},
        {Color::yellow, 0},
        {Color::green, 0},
        {Color::blue, 0},
        {Color::violet, 0},
    };
    // clang-format on

    char c{};
    while (in_file.get(c)) {
      switch (c) {
      case 'r':
        instructions.push_back(Color::red);
        counts[Color::red] += 1;
        break;
      case 'o':
        instructions.push_back(Color::orange);
        counts[Color::orange] += 1;
        break;
      case 'y':
        instructions.push_back(Color::yellow);
        counts[Color::yellow] += 1;
        break;
      case 'g':
        instructions.push_back(Color::green);
        counts[Color::green] += 1;
        break;
      case 'b':
        instructions.push_back(Color::blue);
        counts[Color::blue] += 1;
        break;
      case 'v':
        instructions.push_back(Color::violet);
        counts[Color::violet] += 1;
        break;
      default:
        break;
      }
    }

    // clang-format off
    auto endless_colors = std::views::repeat(std::array{
        Color::red,
        Color::orange,
        Color::yellow,
        Color::green,
        Color::blue,
        Color::violet
    }) | std::views::join;
    // clang-format on

    auto endless_it = endless_colors.begin();
    size_t steps = 0;
    for (const auto &instr : instructions) {
      if (instr == *endless_it) {
        // Already on the same color but we need to advance to the _next_ one.
        steps++;
        endless_it++;
      }
      while (instr != *endless_it) {
        steps++;
        endless_it++;
      }
    }

    std::cout << "Part 1: " << steps << "\n";

    // For part 2, instead of rearranging and evaluating the instructions,
    // directly calculate the length using the number of times each instruction
    // appears and the number of steps it takes to the next instruction.
    size_t longer = 0;
    const size_t num_colors = 6;
    size_t offset = num_colors - 1;
    if (counts[Color::red] > 0) {
      longer += counts[Color::red] * num_colors;
    } else {
      offset -= 1;
    }
    for (const auto &color : {Color::violet, Color::blue, Color::green,
                              Color::yellow, Color::orange}) {
      if (counts[color] > 0) {
        longer += offset;
        longer += (counts[color] - 1) * num_colors;
        offset = num_colors - 1;
      } else {
        offset -= 1;
      }
    }

    std::cerr << "Part 2: " << longer << "\n";

    return 0;

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
}