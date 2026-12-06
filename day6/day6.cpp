#include <algorithm>
#include <cassert>
#include <charconv>
#include <fstream>
#include <iostream>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

class Node {
public:
  explicit Node(int id) : id(id), connections() {};

  auto get_id() { return id; }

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
  std::vector<std::shared_ptr<Node>> connections;
};

using NodePtr = std::shared_ptr<Node>;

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

  auto remove_node(NodePtr &node) -> void {
    auto connections = node->get_connections();
    for (auto conn : connections) {
      conn->remove_connection(node);
      node->remove_connection(conn);
    }
    map.erase(node->get_id());
  }
};

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    Map map{};
    std::string line{};
    while (std::getline(in_file, line)) {
      if (!line.empty()) {
        map.parse_line(line);
      }
    }

    std::cout << "Part 1: " << map.find_center() << "\n";

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }

  return 0;
}