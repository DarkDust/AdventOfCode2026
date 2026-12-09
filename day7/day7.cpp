#include <charconv>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <print>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include <z3++.h>

struct Coordinate {
  int x, y;
};

enum class How : uint8_t { at, between, relation };

class Instruction {
public:
  Instruction(std::string what, const Coordinate &coord)
      : how(How::at), what(std::move(what)), relation1(), relation2(),
        coord(coord) {};
  Instruction(std::string what, std::string relation, const Coordinate &offset)
      : how(How::relation), what(std::move(what)),
        relation1(std::move(relation)), relation2(), coord(offset) {};
  Instruction(std::string what, std::string first, std::string second)
      : how(How::between), what(std::move(what)), relation1(std::move(first)),
        relation2(std::move(second)), coord() {};

  [[nodiscard]] auto get_how() const -> How { return how; }
  [[nodiscard]] auto get_what() const -> const std::string & { return what; }
  [[nodiscard]] auto get_coordinate() const -> Coordinate { return coord; }
  [[nodiscard]] auto get_relation1() const -> const std::string & {
    return relation1;
  }
  [[nodiscard]] auto get_relation2() const -> const std::string & {
    return relation2;
  }

  [[nodiscard]] auto create_expr(z3::solver &solver,
                                 z3::context &context) const {
    auto name_x = context.real_const((what + "_x").c_str());
    auto name_y = context.real_const((what + "_y").c_str());

    switch (how) {
    case How::at: {
      solver.add(name_x == coord.x);
      solver.add(name_y == coord.y);
      break;
    }

    case How::between: {
      auto r1_x = context.real_const((relation1 + "_x").c_str());
      auto r1_y = context.real_const((relation1 + "_y").c_str());
      auto r2_x = context.real_const((relation2 + "_x").c_str());
      auto r2_y = context.real_const((relation2 + "_y").c_str());
      solver.add(2 * name_x == r1_x + r2_x);
      solver.add(2 * name_y == r1_y + r2_y);
      break;
    }

    case How::relation: {
      auto r1_x = context.real_const((relation1 + "_x").c_str());
      auto r1_y = context.real_const((relation1 + "_y").c_str());
      solver.add(name_x == r1_x + coord.x);
      solver.add(name_y == r1_y + coord.y);
      break;
    }
    }
  }

private:
  How how;
  std::string what;
  std::string relation1;
  std::string relation2;
  Coordinate coord;
};

static auto string_to_int(const std::string &str) -> int {
  int result{};
  int offset = str.starts_with('+') ? 1 : 0;
  auto begin = std::to_address(str.begin() + offset);
  auto end = std::to_address(str.end());
  std::from_chars(begin, end, result);
  return result;
}

static auto parse_instruction(const std::string &line) -> const Instruction {
  static auto at_regex =
      std::regex(R"(^(\w+) is at ([-+[:digit:]]+),([-+[:digit:]]+))");
  static auto between_regex =
      std::regex(R"(^(\w+) is between (\w+) and (\w+))");
  static auto relation_regex =
      std::regex(R"(^(\w+) is ([-+[:digit:]]+),([-+[:digit:]]+) from (\w+))");

  auto at_match = std::sregex_iterator(line.begin(), line.end(), at_regex);
  if (at_match != std::sregex_iterator{}) {
    auto what = at_match->str(1);
    auto x = string_to_int(at_match->str(2));
    auto y = string_to_int(at_match->str(3));
    return Instruction(what, Coordinate{.x = x, .y = y});
  }

  auto between_match =
      std::sregex_iterator(line.begin(), line.end(), between_regex);
  if (between_match != std::sregex_iterator{}) {
    auto what = between_match->str(1);
    auto first = between_match->str(2);
    auto second = between_match->str(3);
    return Instruction(what, first, second);
  }

  auto relation_match =
      std::sregex_iterator(line.begin(), line.end(), relation_regex);
  if (relation_match != std::sregex_iterator{}) {
    auto what = relation_match->str(1);
    auto x = string_to_int(relation_match->str(2));
    auto y = string_to_int(relation_match->str(3));
    auto relation = relation_match->str(4);
    return Instruction(what, relation, Coordinate{.x = x, .y = y});
  }

  throw std::invalid_argument("invalid instruction");
}

class Resolver {
public:
  Resolver(std::vector<Instruction> instructions)
      : instructions(std::move(instructions)) {};

  auto resolve() {
    auto unresolved = instructions;
    while (!unresolved.empty()) {
      std::vector<Instruction> still_unresolved = {};

      for (const auto &instr : unresolved) {
        if (!resolve(instr)) {
          still_unresolved.push_back(instr);
        }
      }

      if (still_unresolved.size() == unresolved.size()) {
        // Unresolvable instructions found.
        break;
      }

      unresolved = still_unresolved;
    }
  }

  auto get_shovel() -> Coordinate {
    auto shovel = coordinates.find("SHOVEL");
    if (shovel == coordinates.end()) {
      throw std::logic_error("there is no shovel");
    }
    return shovel->second;
  }

  auto get_x() -> Coordinate {
    z3::context context{};
    z3::solver solver{context};

    for (const auto &instr : instructions) {
      instr.create_expr(solver, context);
    }

    auto result = solver.check();
    switch (result) {
    case z3::sat:
      break;

    case z3::unsat:
      std::println("Unsatisfied.");
      return {};

    case z3::unknown:
      std::println("Unknown.");
      return {};
    }

    const auto &model = solver.get_model();
    const auto &eval_x = model.eval(context.real_const("X_x"));
    const auto &eval_y = model.eval(context.real_const("X_y"));
    return {.x = eval_x.get_numeral_int(), .y = eval_y.get_numeral_int()};
  }

private:
  std::vector<Instruction> instructions;
  std::unordered_map<std::string, Coordinate> coordinates;

  auto resolve_at(const Instruction &instr) -> bool {
    coordinates.emplace(instr.get_what(), instr.get_coordinate());
    return true;
  }

  auto resolve_between(const Instruction &instr) -> bool {
    const auto &relation1 = instr.get_relation1();
    const auto &relation2 = instr.get_relation2();
    auto ci = coordinates.find(instr.get_what());
    auto c1 = coordinates.find(relation1);
    auto c2 = coordinates.find(relation2);
    const auto &end = coordinates.end();

    if (ci == end && c1 != end && c2 != end) {
      // The "expected" case.
      auto x = (c1->second.x + c2->second.x) / 2;
      auto y = (c1->second.y + c2->second.y) / 2;
      coordinates.emplace(instr.get_what(), Coordinate{.x = x, .y = y});
      return true;
    }

    if (ci != end && c1 != end && c2 == end) {
      // "Inverse" case 1.
      auto dx = (ci->second.x - c1->second.x);
      auto dy = (ci->second.y - c1->second.y);
      auto x = ci->second.x + dx;
      auto y = ci->second.y + dy;
      coordinates.emplace(relation2, Coordinate{.x = x, .y = y});
      return true;
    }

    if (ci != end && c1 == end && c2 != end) {
      // "Inverse" case 1.
      auto dx = (ci->second.x - c2->second.x);
      auto dy = (ci->second.y - c2->second.y);
      auto x = ci->second.x + dx;
      auto y = ci->second.y + dy;
      coordinates.emplace(relation1, Coordinate{.x = x, .y = y});
      return true;
    }

    if (ci != end && c1 != end && c2 != end) {
      // All three coordinates are already known.
      return true;
    }

    return false;
  }

  auto resolve_relation(const Instruction &instr) -> bool {
    const auto &relation1 = instr.get_relation1();
    auto c1 = coordinates.find(relation1);
    if (c1 == coordinates.end()) {
      // Check the inverse!
      auto inv = coordinates.find(instr.get_what());
      if (inv == coordinates.end()) {
        return false;
      }

      // Yup, it's an inverse instruction.
      auto c2 = instr.get_coordinate();

      auto x = inv->second.x - c2.x;
      auto y = inv->second.y - c2.y;
      coordinates.emplace(relation1, Coordinate{.x = x, .y = y});

      return true;
    }

    auto c2 = instr.get_coordinate();

    auto x = c1->second.x + c2.x;
    auto y = c1->second.y + c2.y;
    coordinates.emplace(instr.get_what(), Coordinate{.x = x, .y = y});
    return true;
  }

  auto resolve(const Instruction &instr) -> bool {
    switch (instr.get_how()) {
    case How::at:
      return resolve_at(instr);

    case How::between:
      return resolve_between(instr);

    case How::relation:
      return resolve_relation(instr);
    }
  }
};

auto main(int argc, char **argv) -> int {
  try {
    auto in_file = std::ifstream("input.txt");

    std::vector<Instruction> instructions{};
    std::string line{};
    while (std::getline(in_file, line)) {
      if (line.empty()) {
        continue;
      }

      auto instr = parse_instruction(line);
      instructions.push_back(instr);
    }

    std::println("{} instructions", instructions.size());

    Resolver resolver(instructions);
    resolver.resolve();
    auto shovel = resolver.get_shovel();
    std::println("Part 1: {},{}", shovel.x, shovel.y);

    auto x = resolver.get_x();
    std::println("Part 2: {},{}", x.x, x.y);

  } catch (const std::exception &except) {
    std::cerr << except.what() << "\n";
    return 1;
  }
  return 0;
}