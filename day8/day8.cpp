#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <print>
#include <ranges>
#include <string>
#include <utility>

// 0 = 5
// 1 = 6  1
// 2 = 8  3
// 3 = 11 6
// 4 = 15 10
// 5 = 20 15 (x * (x+1)) / 2

// 0 = abcde
// 1 = abcdea
//          0 6-x
// 2 = abcdeacb
//          021 9-x
// 3 = abcdeacbedc 13-x
//          021432
// 4 = abcdeacbedccaed
//          0214322043
// 5 = abcdeacbebccaedebcae

static auto derive_password(const std::string &seed, int64_t start,
                            int64_t length) -> std::string {
  std::string buffer = seed;
  auto required_length = start + length;

  int64_t pos = 0;
  int64_t count = 1;
  while (std::cmp_less(buffer.size(), required_length)) {
    auto intermediate = buffer.substr(pos, count);
    for (char ch : std::views::reverse(intermediate)) {
      buffer.push_back(ch);
    }
    pos++;
    count++;
  }

  return buffer.substr(start - 1, length);
}

auto find_generation(int64_t at_least) -> std::pair<int64_t, int64_t> {
  for (int64_t generation = 1;; generation++) {
    int64_t length = (generation * (generation + 1)) / 2;
    if (length >= at_least) {
      return {length, generation};
    }
  }
}

auto find_seed_index(int64_t index, int64_t seed_length) -> int64_t {
  while (index > seed_length) {
    auto [length, generation] = find_generation(index - seed_length);
    auto intermediate = (length + seed_length) - index;
    index = generation + intermediate;
  }

  return index - 1;
}

auto calculate_password(const std::string &seed, int64_t start, int64_t length)
    -> std::string {
  std::string result{};
  auto seed_length = static_cast<int64_t>(seed.length());
  for (int64_t i = start; i < start + length; i++) {
    auto index = find_seed_index(i, seed_length);
    result += seed.at(index);
  }
  return result;
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    std::string dummy{};
    std::string seed{};
    int64_t start = 0;
    int64_t length = 0;

    in_file >> dummy;
    in_file >> seed;

    in_file >> dummy;
    in_file >> dummy;
    in_file >> start;

    in_file >> dummy;
    in_file >> dummy;
    in_file >> length;

    std::println("Seed: {}, start: {}, length: {}", seed, start, length);
    std::println("Part 1: {}", calculate_password(seed, start, length));

    const int64_t offset = 100000000000000;
    std::println("Part 2: {}",
                 calculate_password(seed, start + offset, length));
  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }

  return 0;
}