#include <cstddef>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <limits>
#include <map>
#include <numeric>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 7;

// The locations the Elves are looking for: the shovel, and the X the barrel of
// quantum uncertainty is buried under.
constexpr std::string_view kShovel = "SHOVEL";
constexpr std::string_view kBarrel = "X";

// Coordinates, or how far apart two coordinates are.
struct Point {
  std::int64_t x;
  std::int64_t y;

  bool operator==(const Point&) const = default;
};

// `point` written "x,y", like the instructions do.
std::string to_string(Point point) {
  return std::format("{},{}", point.x, point.y);
}

enum class Kind {
  kAt,       // X is at 123,456
  kFrom,     // Y is -2,+8 from X
  kBetween,  // Z is between X and Y
};

// One of the location instructions.
struct Instruction {
  Kind kind;
  // The location whose coordinates it gives.
  std::string_view location;
  // kAt: those coordinates. kFrom: how far they are from `first`'s.
  Point point = {};
  // kFrom: the location it starts from. kBetween: the locations it's halfway
  // between, `first` and `second`.
  std::string_view first = {};
  std::string_view second = {};
};

// Locations are named with capital letters.
bool is_name(std::string_view word) {
  return !word.empty() &&
         word.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ") ==
             std::string_view::npos;
}

// A number with an optional sign, like "123", "-2" or "+8".
std::int64_t parse_number(std::string_view text) {
  if (text.starts_with('+') && !text.substr(1).starts_with('-')) {
    text.remove_prefix(1);
  }
  return aoc::parse<std::int64_t>(text);
}

// Coordinates written "x,y", like "123,456" or "-2,+8".
Point parse_point(std::string_view text) {
  const std::size_t comma = text.find(',');
  if (comma == std::string_view::npos) {
    throw std::invalid_argument(std::format("Not coordinates: {:?}", text));
  }
  return {parse_number(text.substr(0, comma)),
          parse_number(text.substr(comma + 1))};
}

Instruction parse_instruction(std::string_view line) {
  const std::vector<std::string_view> words = aoc::split_whitespace(line);
  if (words.size() == 4 && is_name(words[0]) && words[1] == "is" &&
      words[2] == "at") {
    return {.kind = Kind::kAt,
            .location = words[0],
            .point = parse_point(words[3])};
  }
  if (words.size() == 5 && is_name(words[0]) && words[1] == "is" &&
      words[3] == "from" && is_name(words[4])) {
    return {.kind = Kind::kFrom,
            .location = words[0],
            .point = parse_point(words[2]),
            .first = words[4]};
  }
  if (words.size() == 6 && is_name(words[0]) && words[1] == "is" &&
      words[2] == "between" && is_name(words[3]) && words[4] == "and" &&
      is_name(words[5])) {
    return {.kind = Kind::kBetween,
            .location = words[0],
            .first = words[3],
            .second = words[5]};
  }
  throw std::invalid_argument(std::format("Unknown instruction {:?}", line));
}

// The location instructions, one per line.
std::vector<Instruction> parse(std::string_view input) {
  std::vector<Instruction> instructions;
  for (const std::string_view line : aoc::lines(input)) {
    instructions.push_back(parse_instruction(line));
  }
  return instructions;
}

// What an instruction says, as a linear equation about the coordinates of
// locations: the sum of each location's coordinates times its coefficient is
// `sum`, for x and for y alike.
struct Equation {
  // The coefficient of each location in it, none of them 0.
  std::map<std::string_view, std::int64_t> terms = {};
  Point sum = {};
};

// Thrown when solving the equations needs numbers too big for std::int64_t.
std::overflow_error too_big() {
  return std::overflow_error(
      "The numbers got too big to solve the location instructions");
}

// a * x - b * y. Throws std::overflow_error if that doesn't fit.
std::int64_t combine(std::int64_t a, std::int64_t x, std::int64_t b,
                     std::int64_t y) {
  std::int64_t ax = 0;
  std::int64_t by = 0;
  std::int64_t result = 0;
  if (__builtin_mul_overflow(a, x, &ax) || __builtin_mul_overflow(b, y, &by) ||
      __builtin_sub_overflow(ax, by, &result)) {
    throw too_big();
  }
  return result;
}

// Divides the numbers of `equation` by their greatest common divisor, which
// keeps them small.
void reduce(Equation& equation) {
  // Calls `visit` on each of the numbers.
  const auto numbers = [&](auto visit) {
    visit(equation.sum.x);
    visit(equation.sum.y);
    for (std::int64_t& coefficient : std::views::values(equation.terms)) {
      visit(coefficient);
    }
  };
  std::int64_t divisor = 0;
  numbers([&](std::int64_t number) {
    // std::gcd needs the absolute value, which the smallest std::int64_t
    // doesn't have.
    if (number == std::numeric_limits<std::int64_t>::min()) {
      throw too_big();
    }
    divisor = std::gcd(divisor, number);
  });
  if (divisor > 1) {
    numbers([&](std::int64_t& number) { number /= divisor; });
  }
}

// The equation `instruction` gives.
Equation as_equation(const Instruction& instruction) {
  Equation equation;
  switch (instruction.kind) {
    case Kind::kAt:  // location = point
      equation.terms[instruction.location] += 1;
      equation.sum = instruction.point;
      break;
    case Kind::kFrom:  // location - first = point
      equation.terms[instruction.location] += 1;
      equation.terms[instruction.first] -= 1;
      equation.sum = instruction.point;
      break;
    case Kind::kBetween:  // 2 location - first - second = 0
      equation.terms[instruction.location] += 2;
      equation.terms[instruction.first] -= 1;
      equation.terms[instruction.second] -= 1;
      break;
  }
  // A location can cancel itself out, as in "A is +0,+0 from A".
  std::erase_if(equation.terms,
                [](const auto& term) { return term.second == 0; });
  reduce(equation);
  return equation;
}

// `equation` without `location`, using `other`, which has it too: a multiple
// of `equation` minus a multiple of `other`, where `location` cancels out.
Equation eliminate(const Equation& equation, const Equation& other,
                   std::string_view location) {
  const std::int64_t a = other.terms.at(location);
  const std::int64_t b = equation.terms.at(location);
  const auto coefficient = [](const Equation& of, std::string_view name) {
    const auto term = of.terms.find(name);
    return term == of.terms.end() ? std::int64_t{0} : term->second;
  };
  Equation result = {.sum = {combine(a, equation.sum.x, b, other.sum.x),
                             combine(a, equation.sum.y, b, other.sum.y)}};
  for (const Equation* source : {&equation, &other}) {
    for (const std::string_view name : std::views::keys(source->terms)) {
      const std::int64_t times =
          combine(a, coefficient(equation, name), b, coefficient(other, name));
      if (times != 0) {
        result.terms[name] = times;
      }
    }
  }
  reduce(result);
  return result;
}

// The coordinates of locations, by name.
using Locations = std::unordered_map<std::string_view, Point>;

// The coordinates of every location the instructions pin down. A location can
// have several instructions, and some are only pinned down by instructions
// about other locations taken together. Throws std::invalid_argument if the
// instructions contradict each other, or put a location at non-integer
// coordinates.
Locations locate(const std::vector<Instruction>& instructions) {
  // Gauss-Jordan elimination: each equation so far, solved for a location
  // that none of the others have.
  std::map<std::string_view, Equation> solved;
  for (const Instruction& instruction : instructions) {
    Equation equation = as_equation(instruction);
    // Remove the locations other equations are solved for. That only adds
    // locations they're not solved for.
    std::vector<std::string_view> solved_for;
    for (const std::string_view location : std::views::keys(equation.terms)) {
      if (solved.contains(location)) {
        solved_for.push_back(location);
      }
    }
    for (const std::string_view location : solved_for) {
      equation = eliminate(equation, solved.at(location), location);
    }
    if (equation.terms.empty()) {
      // It only says 0 = sum: nothing new, or a contradiction.
      if (equation.sum != Point{0, 0}) {
        throw std::invalid_argument(
            std::format("An instruction about {} contradicts the ones before",
                        instruction.location));
      }
      continue;
    }
    // Solve it for one of its locations, and remove that from the others.
    const std::string_view location = equation.terms.begin()->first;
    for (Equation& other : std::views::values(solved)) {
      if (other.terms.contains(location)) {
        other = eliminate(other, equation, location);
      }
    }
    solved.emplace(location, std::move(equation));
  }

  Locations found;
  for (const auto& [location, equation] : solved) {
    // Its other locations can be anywhere, so it can too.
    if (equation.terms.size() > 1) {
      continue;
    }
    const std::int64_t times = equation.terms.at(location);
    if (equation.sum.x % times != 0 || equation.sum.y % times != 0) {
      throw std::invalid_argument(std::format(
          "The instructions put {} between integer coordinates", location));
    }
    found.emplace(location,
                  Point{equation.sum.x / times, equation.sum.y / times});
  }
  return found;
}

// The coordinates of `location`, as "x,y".
std::string where_is(std::string_view input, std::string_view location) {
  const Locations found = locate(parse(input));
  const auto it = found.find(location);
  if (it == found.end()) {
    throw std::invalid_argument(
        std::format("The instructions don't pin down where {} is", location));
  }
  return to_string(it->second);
}

std::string part1(std::string_view input) { return where_is(input, kShovel); }

std::string part2(std::string_view input) { return where_is(input, kBarrel); }

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 7` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day07, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), "10185,13797");
}

TEST(Day07, FindsTheExamplesLocations) {
  const std::string example = aoc::read_test_input(kDay, 1);
  const Locations found = locate(parse(example));
  EXPECT_EQ(found.at("B"), (Point{10623, 13546}));
  EXPECT_EQ(found.at("D"), (Point{10501, 13717}));
  EXPECT_EQ(found.at("C"), (Point{10410, 13777}));
  // There's no instruction for H, so G can't be found.
  EXPECT_FALSE(found.contains("G"));
}

TEST(Day07, UsesEveryInstructionAboutALocation) {
  // The SHOVEL's first instruction leads nowhere, but its second one does.
  EXPECT_EQ(part1("SHOVEL is between A and NOWHERE\n"
                  "SHOVEL is +1,-1 from A\n"
                  "A is at 5,5\n"),
            "6,4");
}

TEST(Day07, Part2) {
  // No instruction leads to X, or to M or N, but together they pin X down.
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 2)), "2,10");
}

TEST(Day07, SolvesInstructionsThatGoRoundInCircles) {
  // B needs X, and X needs B: X turns out a third of the way from C to A.
  EXPECT_EQ(part2("A is at 0,0\n"
                  "B is between A and X\n"
                  "X is between B and C\n"
                  "C is at 12,6\n"),
            "8,4");
}

TEST(Day07, RejectsInstructionsThatDisagree) {
  EXPECT_THROW(part1("SHOVEL is at 1,2\nA is at 1,0\nSHOVEL is +0,+3 from A"),
               std::invalid_argument);
}

TEST(Day07, RejectsLocationsHalfwayBetweenIntegerCoordinates) {
  EXPECT_THROW(part1("A is at 0,0\nB is at 1,0\nSHOVEL is between A and B"),
               std::invalid_argument);
}

TEST(Day07, RejectsAShovelTheInstructionsDontLeadTo) {
  // Each is only placed relative to the other.
  EXPECT_THROW(part1("SHOVEL is +1,+1 from A\nA is -1,-1 from SHOVEL"),
               std::invalid_argument);
}

TEST(Day07, RejectsNumbersTooBigToSolve) {
  EXPECT_THROW(part1("SHOVEL is between A and B\n"
                     "A is at 9223372036854775807,0\n"
                     "B is at 9223372036854775807,0\n"),
               std::overflow_error);
}

TEST(Day07, RejectsInvalidLines) {
  EXPECT_THROW(parse("A is near B"), std::invalid_argument);
  EXPECT_THROW(parse("a is at 1,2"), std::invalid_argument);
  EXPECT_THROW(parse("A is at 1"), std::invalid_argument);
  EXPECT_THROW(parse("A is +1,+-2 from B"), std::invalid_argument);
}

}  // namespace
#endif
