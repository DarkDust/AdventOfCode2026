#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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

class Node {
public:
  explicit Node(int id) : id(id), connections(), coord{} {};

  auto get_id() { return id; }

  auto get_coordinate() -> Coordinate { return coord; }

  auto set_coordinate(const Coordinate &coord) -> void { this->coord = coord; }

  auto num_connections() { return connections.size(); }

  auto get_connections() -> const std::vector<std::shared_ptr<Node>> & {
    return connections;
  };

  auto add_connection(std::shared_ptr<Node> &other) {
    if (!std::ranges::contains(connections, other->id, &Node::id)) {
      connections.push_back(other);
    }
  }

  auto remove_connection(std::shared_ptr<Node> &other) {
    auto it = std::ranges::find(connections, other->id, &Node::id);
    if (it != connections.end()) {
      connections.erase(it);
    }
  }

private:
  int id;
  Coordinate coord;
  std::vector<std::shared_ptr<Node>> connections;
};

using NodePtr = std::shared_ptr<Node>;

template <> struct std::hash<NodePtr> {
  auto operator()(const NodePtr &c) const noexcept -> size_t {
    return c->get_id();
  }
};

class Map {
public:
  Map() : map() {};

  auto add_connection(int from, int to) {
    auto from_node = get_or_create_node(from);
    auto to_node = get_or_create_node(to);

    from_node->add_connection(to_node);
    to_node->add_connection(from_node);
  }

  auto parse_line(const std::string &line) {
    const auto dash = line.find('-');
    if (dash == std::string_view::npos) {
      throw std::invalid_argument("missing '-'");
    }

    auto from = parse_int(line.substr(0, dash));
    const auto to_string = line.substr(dash + 1);
    const auto to_vector = to_string
        | std::views::split(',')
        | std::views::transform([this](const auto &part) -> int {
                             return parse_int(std::string_view(part));
                           })
        | std::ranges::to<std::vector<int>>();

    for (int to : to_vector) {
      add_connection(from, to);
    }
  }

  auto find_center() -> int {
    while (map.size() > 1) {
      auto borders = find_borders();
      for (auto &node : borders) {
        remove_node(node);
      }
    }

    assert(map.size() == 1);
    return map.begin()->second->get_id();
  }

  auto get(int id) -> std::optional<NodePtr> {
    auto it = map.find(id);
    if (it != map.end()) {
      return it->second;
    }
    return std::nullopt;
  }

  auto unfold() -> void {
    auto a = map.at(1);
    auto b = map.at(2);
    auto c = map.at(3);
    auto ca = a->get_coordinate();
    auto cb = b->get_coordinate();
    auto cc = c->get_coordinate();

    auto n2026 = map.at(2026);
    auto da = distance(n2026, a);
    auto db = distance(n2026, b);
    auto dc = distance(n2026, c);

    auto candidates = coordinates_with_distance(ca, da);
    candidates = intersect(candidates, coordinates_with_distance(cb, db));
    candidates = intersect(candidates, coordinates_with_distance(cc, dc));

    std::deque<NodePtr> queue{};
    queue.append_range(a->get_connections());
    queue.append_range(b->get_connections());
    queue.append_range(c->get_connections());

    while (!queue.empty()) {
      auto node = queue.front();
      queue.pop_front();
      auto coord = node->get_coordinate();
      if (coord.x != 0 || coord.y != 0) {
        continue;
      }

      auto da = static_cast<ssize_t>(distance(node, a));
      auto db = static_cast<ssize_t>(distance(node, b));
      auto dc = static_cast<ssize_t>(distance(node, c));
      auto result = calc_coordinate(ca, da, cb, db, cc, dc);
      if (result == std::nullopt) {
        continue;
      }

      node->set_coordinate(*result);
      queue.append_range(node->get_connections());

      auto dist = distance(n2026, node);
      candidates =
          intersect(candidates, coordinates_with_distance(*result, dist));
      switch (candidates.size()) {
      case 0:
        throw std::logic_error("no more solution");
      case 1: {
        auto coord = *candidates.begin();
        std::println("Part 2: {}, {}", coord.x, coord.y);
        return;
      }
      default:
        continue;
      }
    }
  }

private:
  std::unordered_map<int, NodePtr> map;

  [[nodiscard]] auto get_or_create_node(int id) -> NodePtr {
    auto &node = map[id];
    if (!node) {
      node = std::make_shared<Node>(id);
    }
    return node;
  }

  [[nodiscard]] auto parse_int(std::string_view text) const -> int {
    if (text.empty()) {
      throw std::invalid_argument("missing number");
    }

    int value{};
    const char *begin = std::to_address(text.cbegin());
    const char *end = std::to_address(text.cend());
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end) {
      throw std::invalid_argument("invalid number");
    }
    return value;
  }

  [[nodiscard]] auto find_borders() -> std::vector<NodePtr> {
    std::vector<NodePtr> result{};

    for (auto &[key, node] : map) {
      if (node->num_connections() < 4) {
        result.push_back(node);
      }
    }

    return result;
  }

  [[nodiscard]] auto find_corners() -> std::vector<NodePtr> {
    std::vector<NodePtr> result{};

    for (auto &[key, node] : map) {
      if (node->num_connections() == 2) {
        result.push_back(node);
      }
    }

    return result;
  }

  auto remove_node(NodePtr &node) -> void {
    auto connections = node->get_connections();
    for (auto conn : connections) {
      conn->remove_connection(node);
      node->remove_connection(conn);
    }
    map.erase(node->get_id());
  }

  [[nodiscard]] auto distance(NodePtr &start, NodePtr &target) const -> size_t {
    std::unordered_map<NodePtr, size_t> f_score{};
    std::unordered_map<NodePtr, size_t> g_score{};
    std::unordered_map<NodePtr, NodePtr> came_from{};

    auto get_f_score = [&f_score](const NodePtr &c) -> size_t {
      auto f = f_score.find(c);
      if (f != f_score.end()) {
        return (*f).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto get_g_score = [&g_score](const NodePtr &c) -> size_t {
      auto g = g_score.find(c);
      if (g != g_score.end()) {
        return (*g).second;
      }
      return std::numeric_limits<size_t>::max();
    };
    auto lower_priority = [&get_f_score](const NodePtr &a,
                                         const NodePtr &b) -> bool {
      return get_f_score(a) > get_f_score(b);
    };
    std::priority_queue<NodePtr, std::vector<NodePtr>, decltype(lower_priority)>
        open_list{lower_priority};

    open_list.push(start);
    g_score[start] = 0;
    f_score[start] = estimate_h(start, target);

    while (!open_list.empty()) {
      auto current = open_list.top();
      open_list.pop();

      if (current->get_id() == target->get_id()) {
        return count_path(current, came_from);
      }

      for (const auto &neighbor : current->get_connections()) {
        auto tentative_g_score = get_g_score(current) + 1;
        if (tentative_g_score >= get_g_score(neighbor)) {
          continue;
        }

        came_from[neighbor] = current;
        g_score[neighbor] = tentative_g_score;
        f_score[neighbor] = tentative_g_score + estimate_h(neighbor, target);

        open_list.push(neighbor);
      }
    }

    return 0;
  }

  [[nodiscard]] constexpr auto manhattan(Coordinate a, Coordinate b) const
      -> size_t {
    return (std::max(a.x, b.x) - std::min(a.x, b.x))
        + (std::max(a.y, b.y) - std::min(a.y, b.y));
  }

  [[nodiscard]] constexpr auto estimate_h(const NodePtr &cur,
                                          const NodePtr &target) const
      -> size_t {
    // auto c_cur = cur->get_coordinate();
    // auto c_target = target->get_coordinate();
    // return manhattan(c_cur, c_target);
    return 0;
  }

  [[nodiscard]] auto
  count_path(NodePtr node,
             const std::unordered_map<NodePtr, NodePtr> &came_from) const
      -> size_t {
    size_t count = 0;

    auto it = came_from.find(node);
    while (it != came_from.end()) {
      count++;
      node = it->second;
      it = came_from.find(node);
    }

    return count;
  }

  [[nodiscard]] auto calc_coordinate(Coordinate ca, ssize_t da, Coordinate cb,
                                     ssize_t db, Coordinate cc, ssize_t dc)
      -> std::optional<Coordinate> {
    std::vector<Coordinate> matches;

    auto set_a = coordinates_with_distance(ca, da);
    auto set_b = coordinates_with_distance(cb, db);
    auto set_c = coordinates_with_distance(cc, dc);

    auto inter_d = intersect(set_a, set_b);
    auto inter_e = intersect(inter_d, set_c);
    if (inter_e.size() == 1) {
      return *inter_e.begin();
    }
    return std::nullopt;
  }

  auto coordinates_with_distance(Coordinate center, size_t distance)
      -> std::unordered_set<Coordinate> {
    std::unordered_set<Coordinate> result{};

    for (size_t x = 0; x <= distance; x++) {
      auto d = (distance - x);
      result.emplace(center.x + x, center.y + d);
      result.emplace(center.x - x, center.y + d);
      result.emplace(center.x + x, center.y - d);
      result.emplace(center.x - x, center.y - d);
    }

    return result;
  }

  auto intersect(const std::unordered_set<Coordinate> &set_a,
                 const std::unordered_set<Coordinate> &set_b)
      -> std::unordered_set<Coordinate> {
    std::unordered_set<Coordinate> result{};

    for (auto x : set_a) {
      if (set_b.contains(x)) {
        result.insert(x);
      }
    }

    return result;
  }
};

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    Map map1{};
    Map map2{};
    std::string line{};
    while (std::getline(in_file, line)) {
      if (!line.empty()) {
        map1.parse_line(line);
        map2.parse_line(line);
      }
    }

    std::cout << "Part 1: " << map1.find_center() << "\n";

    (*map2.get(1))->set_coordinate({.x = 47, .y = 30});
    (*map2.get(2))->set_coordinate({.x = 29, .y = 59});
    (*map2.get(3))->set_coordinate({.x = 56, .y = 35});
    map2.unfold();

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }

  return 0;
}