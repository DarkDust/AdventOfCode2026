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
#include <vector>

enum class Tile : uint8_t { crystal, path, shelter, robot };

enum class Direction : uint8_t { north, east, south, west };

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

template <> struct std::hash<std::vector<Coordinate>> {
  auto operator()(const std::vector<Coordinate> &v) const noexcept -> size_t {
    constexpr size_t magic = 31;
    size_t total = 0;
    size_t mult = 1;
    for (auto c : v) {
      total += (c.x * magic + c.y) * mult;
      // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)
      mult += 100'000;
      // NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
    }
    return total;
  }
};

struct Robot {
  Coordinate start;
  Coordinate shelter;
};

class Map {
public:
  explicit Map(std::vector<std::vector<Tile>> map)
      : map(map), width(map.front().size()), height(map.size()),
        distance_to_shelter(height, std::vector<size_t>(width, unreachable)) {
    std::queue<Coordinate> frontier;
    for (size_t y = 0; y < height; ++y) {
      for (size_t x = 0; x < width; ++x) {
        if (map[y][x] == Tile::robot) {
          robot_starts.emplace_back(x, y);
        } else if (map[y][x] == Tile::shelter) {
          distance_to_shelter[y][x] = 0;
          frontier.emplace(x, y);
        }
      }
    }

    // Calculate a distance-to-shelter map so we can implement a better
    // `estimate_h` for the broadcast search.
    while (!frontier.empty()) {
      const auto current = frontier.front();
      frontier.pop();
      for (auto neighbor : get_neighbors(current)) {
        auto &distance = distance_to_shelter[neighbor.y][neighbor.x];
        if (distance == unreachable) {
          distance = distance_to_shelter[current.y][current.x] + 1;
          frontier.push(neighbor);
        }
      }
    }
  };

  auto get_robot_starts() -> std::vector<Coordinate> { return robot_starts; }

  auto add_robot(const Robot &robot) -> void { robots.push_back(robot); }

  auto get_robots() -> std::vector<Robot> { return robots; }

  [[nodiscard]] auto find_shelter(Coordinate start) const
      -> std::pair<size_t, Coordinate> {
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

    open_list.push(start);
    g_score[start] = 0;
    f_score[start] = estimate_h(start);

    while (!open_list.empty()) {
      auto current = open_list.top();
      open_list.pop();

      if (get(current) == Tile::shelter) {
        return {count_path(current, came_from), current};
      }

      for (auto neighbor : get_neighbors(current)) {
        auto tentative_g_score = get_g_score(current) + 1;
        if (tentative_g_score >= get_g_score(neighbor)) {
          continue;
        }

        came_from[neighbor] = current;
        g_score[neighbor] = tentative_g_score;
        f_score[neighbor] = tentative_g_score + estimate_h(neighbor);

        open_list.push(neighbor);
      }
    }

    throw std::logic_error("No shelter found");
  }

  auto find_shelters_broadcast() -> size_t {
    using Positions = std::vector<Coordinate>;
    struct Trace {
      Positions positions;
      size_t steps;
      size_t estimated_total;
    };

    std::unordered_map<Positions, size_t> f_score{};
    std::unordered_map<Positions, size_t> g_score{};

    auto get_f_score = [&f_score](const Positions &p) -> size_t {
      auto f = f_score.find(p);
      if (f != f_score.end()) {
        return (*f).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto get_g_score = [&g_score](const Positions &p) -> size_t {
      auto g = g_score.find(p);
      if (g != g_score.end()) {
        return (*g).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto all_have_sheltered = [this](const Trace &t) -> bool {
      for (auto pos : t.positions) {
        if (get(pos) != Tile::shelter) {
          return false;
        }
      }
      return true;
    };
    auto lower_priority = [&get_f_score](const Trace &a,
                                         const Trace &b) -> bool {
      if (a.estimated_total != b.estimated_total) {
        return a.estimated_total > b.estimated_total;
      }
      return a.steps < b.steps;
    };
    std::priority_queue<Trace, std::vector<Trace>, decltype(lower_priority)>
        open_list{lower_priority};

    auto start = robots
        | std::views::transform(
                     [](const Robot &r) -> Coordinate { return r.start; })
        | std::ranges::to<Positions>();

    open_list.push(
        {.positions = start, .steps = 0, .estimated_total = estimate_h(start)});
    g_score[start] = 0;
    f_score[start] = estimate_h(start);

    while (!open_list.empty()) {
      auto current = open_list.top();
      open_list.pop();

      if (all_have_sheltered(current)) {
        return current.steps;
      }

      for (auto dir : {Direction::north, Direction::east, Direction::south,
                       Direction::west}) {
        Positions next_pos{};
        next_pos.reserve(current.positions.size());
        for (auto c : current.positions) {
          next_pos.push_back(move(c, dir));
        }

        auto tentative_g_score = get_g_score(current.positions) + 1;
        if (tentative_g_score >= get_g_score(next_pos)) {
          continue;
        }

        auto h = estimate_h(next_pos);
        g_score[next_pos] = tentative_g_score;
        f_score[next_pos] = tentative_g_score + h;

        open_list.push({.positions = next_pos,
                        .steps = current.steps + 1,
                        .estimated_total = current.steps + 1 + h});
      }
    }

    throw std::logic_error("No instructions found");
  }

private:
  std::vector<std::vector<Tile>> map;
  size_t width, height;
  static constexpr size_t unreachable = std::numeric_limits<size_t>::max();
  std::vector<std::vector<size_t>> distance_to_shelter;
  std::vector<Coordinate> robot_starts;
  std::vector<Robot> robots{};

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

  [[nodiscard]] auto move(Coordinate coord, Direction dir) const -> Coordinate {
    Coordinate result = coord;
    switch (dir) {
    case Direction::north:
      result.y--;
      break;
    case Direction::east:
      result.x++;
      break;
    case Direction::south:
      result.y++;
      break;
    case Direction::west:
      result.x--;
      break;
    }

    return (get(result) == Tile::crystal) ? coord : result;
  }

  [[nodiscard]] constexpr auto estimate_h(Coordinate coordinate) const
      -> size_t {
    // Use the lower right corner as the likely target. Calculate Manhattan
    // distance.
    return (width - coordinate.x) + (height - coordinate.y);
  }

  [[nodiscard]] auto estimate_h(const std::vector<Coordinate> &coords) const
      -> size_t {
    size_t remaining = 0;
    for (auto coord : coords) {
      remaining = std::max(remaining, distance_to_shelter[coord.y][coord.x]);
    }
    return remaining;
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
      size_t total_length = 0;
      for (const auto start : map.get_robot_starts()) {
        auto [length, shelter] = map.find_shelter(start);
        map.add_robot({.start = start, .shelter = shelter});
        total_length += length;
      }
      instructions *= total_length;
    }
    std::println("Part 1: {}", instructions);

    size_t broadcast_instructions = 1;
    for (auto &map : maps) {
      broadcast_instructions *= map.find_shelters_broadcast();
    }
    std::println("Part 2: {}", broadcast_instructions);

  } catch (const std::exception &except) {
    std::println(std::cerr, "{}", except.what());
  }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
