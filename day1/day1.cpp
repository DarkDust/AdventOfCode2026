#include <algorithm>
#include <charconv>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_map>
#include <vector>

int main(int argc, char **argv) {
  auto in_file = std::ifstream("input.txt");
  std::string line;

  // Gather all numbers and how often they occur.
  std::unordered_map<int, unsigned int> map{};
  while (std::getline(in_file, line)) {
    long value{};
    std::from_chars(line.data(), line.data() + line.size(), value);
    auto existing = map.find(value);
    if (existing != map.end()) {
      map[value] = existing->second + 1;
    } else {
      map[value] = 1;
    }
  }

  if (map.size() < 3) {
    std::cerr << "Invalid input!\n";
    return 1;
  }

  // Sort them by frequency.
  using Entry = std::pair<int, unsigned int>;
  std::vector<Entry> sorted(map.begin(), map.end());

  std::ranges::sort(
      sorted, [](const Entry a, const Entry b) { return a.second > b.second; });

  // Part 1: get the top 3.
  auto top_range = std::ranges::subrange(sorted.begin(), sorted.begin() + 3);
  int top_result = 1;
  for (const auto &[key, value] : top_range) {
    top_result *= key;
  }

  // Part 1: get the bottom 3.
  auto bottom_range = std::ranges::subrange(sorted.end() - 3, sorted.end());
  int bottom_result = 1;
  for (const auto &[key, value] : bottom_range) {
    bottom_result *= key;
  }

  std::cout << "Part 1: " << top_result << "\n";
  std::cout << "Part 2: " << bottom_result << "\n";

  return 0;
}