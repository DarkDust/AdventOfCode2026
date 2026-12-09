#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <print>
#include <ranges>
#include <string>
#include <utility>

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

static auto cycle_finder(const std::string &str,
                         std::string::size_type &last_length)
    -> std::string::size_type {
  const auto max_length = str.size() / 2;

  for (auto len = last_length; len <= max_length; len++) {
    if (str.compare(0, len, str, len, len) == 0) {
      // Cycle found!
      last_length = len;
      return len;
    }
  }

  last_length = max_length + 1;
  return 0;
}

static auto derive_password_cycle(const std::string &seed, int64_t start,
                                  int64_t length) -> std::string {
  std::string buffer = seed;
  auto required_length = start + length;

  int64_t pos = 0;
  int64_t count = 1;
  std::string::size_type cycle_len = 0;
  std::string::size_type last_check = 1;

  while (std::cmp_less(buffer.size(), required_length) && cycle_len == 0) {
    auto intermediate = buffer.substr(pos, count);
    for (char ch : std::views::reverse(intermediate)) {
      buffer.push_back(ch);
    }
    pos++;
    count++;

    cycle_len = cycle_finder(buffer, last_check);
  }

  std::println("Found cycle of length {}", cycle_len);
  auto offset =
      static_cast<std::string::size_type>(required_length) % cycle_len;

  return buffer.substr(offset + start - 1, length);
}

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.sample");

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
    std::println("Part 1: {}", derive_password(seed, start, length));

    // const int64_t offset = 100000000000000;
    // std::println("Part 2: {}",
    //              derive_password_cycle(seed, start + offset, length));
  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }

  return 0;
}