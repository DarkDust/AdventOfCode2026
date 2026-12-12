// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
#include <array>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

enum class Tile : uint8_t { crystal, path, shelter, robot };
struct Coordinate {
  size_t x, y;

  auto operator==(const Coordinate &) const -> bool = default;
};

template <> struct std::hash<Coordinate> {
  auto operator()(const Coordinate &c) const noexcept -> size_t {
    constexpr size_t magic = 31;
    return c.x * magic + c.y;
  }
};

class Map {
public:
  explicit Map(std::vector<std::vector<Tile>> map)
      : map(map), width(map.front().size()), height(map.size()) {
    for (size_t y = 0; y < height; ++y) {
      for (size_t x = 0; x < width; ++x) {
        if (map[y][x] == Tile::robot) {
          robots.emplace_back(x, y);
        }
      }
    }
  };

  auto shelter_instructions() -> size_t {
    size_t res = 0;

    for (auto robot : robots) {
      auto instructions = find_shelter(robot);
      res += instructions;
    }

    return res;
  }

private:
  std::vector<std::vector<Tile>> map;
  size_t width, height;
  std::vector<Coordinate> robots;

  [[nodiscard]] auto find_shelter(Coordinate start) const -> size_t {
    std::unordered_map<Coordinate, size_t> f_score{};
    std::unordered_map<Coordinate, size_t> g_score{};
    std::unordered_map<Coordinate, Coordinate> came_from{};

    auto get_f_score = [&f_score](Coordinate c) -> size_t {
      auto f = f_score.find(c);
      if (f != f_score.end()) {
        return (*f).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto get_g_score = [&g_score](Coordinate c) -> size_t {
      auto g = g_score.find(c);
      if (g != g_score.end()) {
        return (*g).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto lower_priority = [&get_f_score](const Coordinate &a,
                                         const Coordinate &b) -> bool {
      return get_f_score(a) > get_f_score(b);
    };
    std::priority_queue<Coordinate, std::vector<Coordinate>,
                        decltype(lower_priority)>
        open_list{lower_priority};
    std::unordered_set<Coordinate> closed_set{};

    open_list.push(start);
    g_score[start] = 0;
    f_score[start] = estimate_h(start);

    while (!open_list.empty()) {
      auto current = open_list.top();
      open_list.pop();

      if (get(current) == Tile::shelter) {
        return count_path(current, came_from);
      }

      closed_set.insert(current);

      for (auto neighbor : get_neighbors(current)) {
        auto tentative_g_score = get_g_score(current) + 1;
        if (tentative_g_score > get_g_score(neighbor)) {
          continue;
        }

        came_from[neighbor] = current;
        g_score[neighbor] = tentative_g_score;
        f_score[neighbor] = tentative_g_score + estimate_h(neighbor);

        if (!closed_set.contains(neighbor)) {
          open_list.push(neighbor);
        }
      }
    }

    return 0;
  }

  [[nodiscard]] auto
  count_path(Coordinate coordinate,
             const std::unordered_map<Coordinate, Coordinate> &came_from) const
      -> size_t {
    size_t count = 0;

    auto it = came_from.find(coordinate);
    while (it != came_from.end()) {
      count++;
      coordinate = it->second;
      it = came_from.find(coordinate);
    }

    return count;
  }

  [[nodiscard]] auto get_neighbors(Coordinate coordinate) const
      -> std::vector<Coordinate> {
    std::vector<Coordinate> result{};
    auto up = Coordinate(coordinate.x, coordinate.y - 1);
    auto right = Coordinate(coordinate.x + 1, coordinate.y);
    auto down = Coordinate(coordinate.x, coordinate.y + 1);
    auto left = Coordinate(coordinate.x - 1, coordinate.y);

    for (const auto c : std::array{up, right, down, left}) {
      if (get(c) != Tile::crystal) {
        result.push_back(c);
      }
    }

    return result;
  }

  [[nodiscard]] constexpr auto estimate_h(Coordinate coordinate) const
      -> size_t {
    // Use the lower right corner as the likely target. Calculate Manhattan
    // distance.
    return (width - coordinate.x) + (height - coordinate.y);
  }

  [[nodiscard]] constexpr auto get(Coordinate coordinate) const -> Tile {
    return map[coordinate.y][coordinate.x];
  }
};

auto main(int argc, char **argv) -> int {
  try {
    std::vector<Map> maps{};
    auto in_file = std::ifstream("input.txt");
    std::vector<std::vector<Tile>> current;
    std::string line;

    while (std::getline(in_file, line)) {
      if (line.empty()) {
        maps.emplace_back(current);
        current.clear();
        continue;
      }

      auto tiles = line
          | std::views::transform([](const char c) -> Tile {
                     switch (c) {
                     case '#':
                       return Tile::crystal;
                     case '@':
                       return Tile::robot;
                     case '.':
                       return Tile::path;
                     case 'S':
                       return Tile::shelter;
                     default:
                       throw std::invalid_argument("invalid tile");
                     }
                   })
          | std::ranges::to<std::vector<Tile>>();
      current.push_back(tiles);
    }

    if (!current.empty()) {
      maps.emplace_back(current);
    }

    size_t instructions = 1;
    for (auto &map : maps) {
      instructions *= map.shelter_instructions();
    }
    std::println("Part 1: {}", instructions);

  } catch (const std::exception &except) {
    std::println(std::cerr, "{}", except.what());
  }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
