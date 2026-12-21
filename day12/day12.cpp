// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <print>
#include <ranges>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

enum class Connection : uint8_t {
  northSouth,
  northEast,
  westNorth,
  westEast,
  westSouth,
  southEast,
  count
};

enum class Direction : uint8_t { north, east, south, west };

using Costs = std::array<uint64_t, std::to_underlying(Connection::count)>;

class Room {
public:
  Room(std::vector<std::vector<char>> recursive,
       std::vector<std::vector<bool>> mundane)
      : recursive(std::move(recursive)), mundane(std::move(mundane)) {
    const auto width = this->mundane.begin()->size();
    const auto height = this->mundane.size();

    south = height - 1;
    east = width - 1;

    trace_mundane();
  }

  auto costs_string(size_t offset = 0) -> std::string {
    using enum Connection;

    std::string result{};
    auto append = [&result](const std::string &name, size_t cost) -> void {
      if (!result.empty()) {
        result.append(", ");
      }
      result.append(std::format("{}: {}", name, cost));
    };

    if (auto cost = costs[std::to_underlying(westEast)]; cost > 0) {
      append("west-east", cost - offset);
    }
    if (auto cost = costs[std::to_underlying(westNorth)]; cost > 0) {
      append("west-north", cost - offset);
    }
    if (auto cost = costs[std::to_underlying(westSouth)]; cost > 0) {
      append("west-south", cost - offset);
    }
    if (auto cost = costs[std::to_underlying(northSouth)]; cost > 0) {
      append("north-south", cost - offset);
    }
    if (auto cost = costs[std::to_underlying(northEast)]; cost > 0) {
      append("north-east", cost - offset);
    }
    if (auto cost = costs[std::to_underlying(southEast)]; cost > 0) {
      append("south-east", cost - offset);
    }

    return result;
  }

  auto trace_recursive(std::unordered_map<char, Room> &map) -> void {
    trace_recursive_from(map, west, (south / 2), Direction::east,
                         Direction::west, 0);
    trace_recursive_from(map, (east / 2), north, Direction::south,
                         Direction::north, 0);
    trace_recursive_from(map, (east / 2), south, Direction::north,
                         Direction::south, 0);
  }

  auto commit() -> void {
    costs = next_costs;
    next_costs = {};
  }

private:
  enum class Start : uint8_t { west, north, south };

  std::vector<std::vector<char>> recursive;
  std::vector<std::vector<bool>> mundane;
  Costs costs{};
  Costs next_costs{};
  size_t north{};
  size_t south;
  size_t west{};
  size_t east;

  auto trace_mundane() -> void {
    // Assumptions: each room has at most 4 (connected) exits, and they all sit
    // in the middle of each side.

    // In the worst case (Room "T") this is doing much extra work. In the end,
    // it shouldn't matter much.

    trace_mundane_from(west, (south / 2), west, (south / 2), 1, Start::west);
    trace_mundane_from((east / 2), north, (east / 2), north, 1, Start::north);
    trace_mundane_from((east / 2), south, (east / 2), south, 1, Start::south);
  }

  auto trace_mundane_recursive(size_t x, size_t y, size_t prev_x, size_t prev_y,
                               size_t steps, const Start start) -> void {

    using enum Connection;
    if (!mundane[y][x])
      return;

    if (x == east) {
      if (start == Start::west) {
        costs[std::to_underlying(westEast)] = steps;
      } else if (start == Start::north) {
        costs[std::to_underlying(northEast)] = steps;
      } else if (start == Start::south) {
        costs[std::to_underlying(southEast)] = steps;
      }
      return;
    }
    if (y == north) {
      if (start == Start::west) {
        costs[std::to_underlying(westNorth)] = steps;
      } else if (start == Start::north) {
        return;
      } else if (start == Start::south) {
        costs[std::to_underlying(northSouth)] = steps;
      }
      return;
    }
    if (y == south) {
      if (start == Start::west) {
        costs[std::to_underlying(westSouth)] = steps;
      } else if (start == Start::north) {
        costs[std::to_underlying(northSouth)] = steps;
      } else if (start == Start::south) {
        return;
      } else {
        throw std::invalid_argument("unknown start");
      }
      return;
    }

    trace_mundane_from(x, y, prev_x, prev_y, steps, start);
  };

  auto trace_mundane_from(size_t x, size_t y, size_t prev_x, size_t prev_y,
                          size_t steps, const Start start) -> void {
    auto recurse = [&](auto cx, auto cy) -> void {
      if (!(cx == prev_x && cy == prev_y)) {
        trace_mundane_recursive(cx, cy, x, y, steps + 1, start);
      }
    };
    if (x != west) {
      recurse(x - 1, y);
    }
    if (x != east) {
      recurse(x + 1, y);
    }
    if (y != north) {
      recurse(x, y - 1);
    }
    if (y != south) {
      recurse(x, y + 1);
    }
  }

  auto trace_recursive_from(std::unordered_map<char, Room> &map, size_t x,
                            size_t y, Direction dir, Direction start,
                            size_t steps) -> void {
    using enum Connection;
    auto room_name = this->recursive[y][x];
    auto &room = map.at(room_name);
    std::vector<std::tuple<Direction, size_t>> candidates{};

    switch (dir) {
    case Direction::east:
      if (auto cost = room.costs[std::to_underlying(westEast)]; cost > 0) {
        candidates.emplace_back(Direction::east, cost);
      }
      if (auto cost = room.costs[std::to_underlying(westNorth)]; cost > 0) {
        candidates.emplace_back(Direction::north, cost);
      }
      if (auto cost = room.costs[std::to_underlying(westSouth)]; cost > 0) {
        candidates.emplace_back(Direction::south, cost);
      }
      break;

    case Direction::west:
      if (auto cost = room.costs[std::to_underlying(westEast)]; cost > 0) {
        candidates.emplace_back(Direction::west, cost);
      }
      if (auto cost = room.costs[std::to_underlying(northEast)]; cost > 0) {
        candidates.emplace_back(Direction::north, cost);
      }
      if (auto cost = room.costs[std::to_underlying(southEast)]; cost > 0) {
        candidates.emplace_back(Direction::south, cost);
      }
      break;

    case Direction::south:
      if (auto cost = room.costs[std::to_underlying(northSouth)]; cost > 0) {
        candidates.emplace_back(Direction::south, cost);
      }
      if (auto cost = room.costs[std::to_underlying(westNorth)]; cost > 0) {
        candidates.emplace_back(Direction::west, cost);
      }
      if (auto cost = room.costs[std::to_underlying(northEast)]; cost > 0) {
        candidates.emplace_back(Direction::east, cost);
      }
      break;

    case Direction::north:
      if (auto cost = room.costs[std::to_underlying(northSouth)]; cost > 0) {
        candidates.emplace_back(Direction::north, cost);
      }
      if (auto cost = room.costs[std::to_underlying(southEast)]; cost > 0) {
        candidates.emplace_back(Direction::east, cost);
      }
      if (auto cost = room.costs[std::to_underlying(westSouth)]; cost > 0) {
        candidates.emplace_back(Direction::west, cost);
      }
      break;
    }

    for (auto instr : candidates) {
      auto next_x = x;
      auto next_y = y;
      auto dir = std::get<0>(instr);
      auto cost = std::get<1>(instr);
      switch (dir) {
      case Direction::east:
        if (x == east) {
          switch (start) {
          case Direction::west:
            next_costs[std::to_underlying(Connection::westEast)] = steps + cost;
            return;
          case Direction::south:
            next_costs[std::to_underlying(Connection::southEast)] =
                steps + cost;
            return;
          case Direction::north:
            next_costs[std::to_underlying(Connection::northEast)] =
                steps + cost;
            return;
          case Direction::east:
            throw std::logic_error("invalid state");
          }
        }
        next_x++;
        break;

      case Direction::west:
        if (x == west) {
          // Ignore. We should have this path through other means.
          return;
        }
        next_x--;
        break;

      case Direction::north:
        if (y == north) {
          switch (start) {
          case Direction::west:
            next_costs[std::to_underlying(Connection::westNorth)] =
                steps + cost;
            return;
          case Direction::south:
            next_costs[std::to_underlying(Connection::northSouth)] =
                steps + cost;
            return;
          case Direction::east:
          case Direction::north:
            throw std::logic_error("invalid state");
          }
        }
        next_y--;
        break;

      case Direction::south:
        if (y == south) {
          switch (start) {
          case Direction::west:
            next_costs[std::to_underlying(Connection::westSouth)] =
                steps + cost;
            return;
          case Direction::north:
            next_costs[std::to_underlying(Connection::northSouth)] =
                steps + cost;
            return;
          case Direction::east:
          case Direction::south:
            throw std::logic_error("invalid state");
          }
        }
        next_y++;
        break;
      }

      trace_recursive_from(map, next_x, next_y, dir, start, steps + cost);
    }
  }
};

auto main(int argc, char **argv) -> int {
  enum class ParserState : uint8_t {
    expectRoom,
    expectRecursive,
    expectMundane,
    expectIntermediate
  };
  using enum ParserState;

  try {
    auto in_file = std::ifstream("input.txt");
    const auto room_re = std::regex(R"|(Room "(.)")|");
    std::string line;
    std::unordered_map<char, Room> rooms{};
    ParserState state = expectRoom;
    char name{};
    std::vector<std::vector<char>> recursive{};
    std::vector<std::vector<bool>> mundane{};

    while (std::getline(in_file, line)) {
      if (line.empty()) {
        switch (state) {
        case expectRoom:
          state = expectRecursive;
          break;
        case expectRecursive:
          state = expectMundane;
          break;
        case expectMundane:
          state = expectIntermediate;
          break;
        case expectIntermediate:
          rooms.insert_or_assign(name, Room(recursive, mundane));
          recursive = {};
          mundane = {};
          state = expectRoom;
          break;
        }
        continue;
      }

      switch (state) {
      case expectRoom: {
        auto match = std::sregex_iterator(line.begin(), line.end(), room_re);
        if (match == std::sregex_iterator{}) {
          throw std::invalid_argument("Invalid room line!");
        }
        name = *match->str(1).begin();
        break;
      }
      case expectRecursive:
        recursive.push_back(line | std::ranges::to<std::vector<char>>());
        break;
      case expectMundane:
        mundane.push_back(line
                          | std::views::transform(
                              [](const char c) -> bool { return c == '.'; })
                          | std::ranges::to<std::vector<bool>>());
        break;
      case expectIntermediate:
        throw std::invalid_argument("Should not get data in this state");
      };
    };

    rooms.insert_or_assign(name, Room(recursive, mundane));

    for (auto [name, room] : rooms) {
      std::println("{}: {}", name, room.costs_string());
    }

    for (int i = 0; i < 9; i++) {
      for (auto &[name, room] : rooms) {
        room.trace_recursive(rooms);
      }
      for (auto &[name, room] : rooms) {
        room.commit();
      }
    }
    std::println("T: {}", rooms.at('T').costs_string(1));

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
  return 0;
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)