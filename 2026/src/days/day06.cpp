#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <limits>
#include <optional>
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

constexpr int kDay = 6;

// A light's ID.
using Id = std::uint32_t;

// The IDs of a grid's lights, row by row.
using Grid = std::vector<std::vector<Id>>;

// Stands for no light, or no way to reach one.
constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();

// The lights of an instruction manual and the wires between them, with the
// lights numbered in the order the manual first names them.
struct Wiring {
  // The ID of each light.
  std::vector<Id> ids;
  // The lights each light is wired to, in increasing order.
  std::vector<std::vector<std::size_t>> wires;
};

// Lines like "5-7,6,2": light 5 is wired to lights 7, 6 and 2. A wire can be
// listed from either of its ends, or both.
Wiring parse(std::string_view input) {
  Wiring wiring;
  std::unordered_map<Id, std::size_t> numbers;
  // The number of the light whose ID is `text`.
  const auto number = [&](std::string_view text) {
    const auto [it, added] =
        numbers.try_emplace(aoc::parse<Id>(text), wiring.ids.size());
    if (added) {
      wiring.ids.push_back(it->first);
      wiring.wires.emplace_back();
    }
    return it->second;
  };
  for (const std::string_view line : aoc::lines(input)) {
    const std::size_t dash = line.find('-');
    if (dash == std::string_view::npos) {
      throw std::invalid_argument(std::format("No '-' in {:?}", line));
    }
    const std::size_t light = number(line.substr(0, dash));
    for (const auto id : std::views::split(line.substr(dash + 1), ',')) {
      const std::size_t other = number(std::string_view(id.begin(), id.end()));
      wiring.wires[light].push_back(other);
      wiring.wires[other].push_back(light);
    }
  }
  for (std::vector<std::size_t>& wires : wiring.wires) {
    std::ranges::sort(wires);
    const auto repeated = std::ranges::unique(wires);
    wires.erase(repeated.begin(), repeated.end());
  }
  return wiring;
}

// How many wires away from `start` each light is, or kNone.
std::vector<std::size_t> distances(const Wiring& wiring, std::size_t start) {
  std::vector<std::size_t> distance(wiring.ids.size(), kNone);
  distance[start] = 0;
  // Breadth-first, so lights are reached closest first.
  std::vector<std::size_t> reached = {start};
  for (std::size_t i = 0; i < reached.size(); ++i) {
    const std::size_t light = reached[i];
    for (const std::size_t next : wiring.wires[light]) {
      if (distance[next] == kNone) {
        distance[next] = distance[light] + 1;
        reached.push_back(next);
      }
    }
  }
  return distance;
}

// The lights laid out as the square grid their wires form, in one of its 8
// orientations. Throws std::invalid_argument unless they form one.
Grid untangle(const Wiring& wiring) {
  const auto not_a_grid = [] {
    return std::invalid_argument("The wires don't form a square grid");
  };
  const std::size_t lights = wiring.ids.size();

  // Only the corners have 2 wires.
  std::vector<std::size_t> corners;
  for (std::size_t light = 0; light < lights; ++light) {
    if (wiring.wires[light].size() == 2) {
      corners.push_back(light);
    }
  }
  if (corners.size() != 4) {
    throw not_a_grid();
  }

  // Lights are as many wires apart as they are rows and columns apart, so the
  // corners nearest to a corner are on its sides, `side` wires away. Put the
  // first corner at the top left, and one of those at the top right.
  const std::vector<std::size_t> from_left = distances(wiring, corners[0]);
  const std::size_t top_right = *std::ranges::min_element(
      std::next(corners.begin()), corners.end(), std::ranges::less(),
      [&](std::size_t corner) { return from_left[corner]; });
  const std::size_t side = from_left[top_right];
  if (side == kNone || lights != (side + 1) * (side + 1)) {
    throw not_a_grid();
  }
  const std::size_t size = side + 1;
  const std::vector<std::size_t> from_right = distances(wiring, top_right);

  // Then the light at (row, col) is row + col wires away from the top left
  // corner, and row + side - col from the top right one.
  std::vector<std::vector<std::size_t>> layout(
      size, std::vector<std::size_t>(size, kNone));
  for (std::size_t light = 0; light < lights; ++light) {
    const std::size_t left = from_left[light];
    const std::size_t right = from_right[light];
    // Going through the other corner is never shorter than going straight,
    // so neither of these is negative.
    const std::size_t twice_row = left + right - side;
    const std::size_t twice_col = left + side - right;
    if (left == kNone || twice_row % 2 != 0 || twice_row / 2 >= size ||
        twice_col / 2 >= size) {
      throw not_a_grid();
    }
    std::size_t& cell = layout[twice_row / 2][twice_col / 2];
    if (cell != kNone) {
      throw not_a_grid();
    }
    cell = light;
  }

  // Now each cell has a light, which must be wired to the lights next to it,
  // and only to them.
  Grid grid(size, std::vector<Id>(size));
  for (std::size_t row = 0; row < size; ++row) {
    for (std::size_t col = 0; col < size; ++col) {
      std::vector<std::size_t> next_to;
      if (row > 0) {
        next_to.push_back(layout[row - 1][col]);
      }
      if (row < side) {
        next_to.push_back(layout[row + 1][col]);
      }
      if (col > 0) {
        next_to.push_back(layout[row][col - 1]);
      }
      if (col < side) {
        next_to.push_back(layout[row][col + 1]);
      }
      std::ranges::sort(next_to);
      if (next_to != wiring.wires[layout[row][col]]) {
        throw not_a_grid();
      }
      grid[row][col] = wiring.ids[layout[row][col]];
    }
  }
  return grid;
}

// The ID of the light exactly in the middle of the grid.
Id part1(std::string_view input) {
  const Grid grid = untangle(parse(input));
  if (grid.size() % 2 == 0) {
    throw std::invalid_argument(std::format(
        "A {0}x{0} grid has no light exactly in its middle", grid.size()));
  }
  const std::size_t middle = grid.size() / 2;
  return grid[middle][middle];
}

// Cartesian coordinates.
struct Point {
  std::int64_t x;
  std::int64_t y;

  Point operator+(Point other) const { return {x + other.x, y + other.y}; }
  Point operator-(Point other) const { return {x - other.x, y - other.y}; }
  friend Point operator*(std::int64_t times, Point point) {
    return {times * point.x, times * point.y};
  }
  bool operator==(const Point&) const = default;
};

// A light that has to go at given coordinates.
struct Anchor {
  Id id;
  Point at;
};

// Three lights whose coordinates fix the grid's orientation.
using Anchors = std::array<Anchor, 3>;

// Where the lighting system's method puts lights 1, 2 and 3.
constexpr Anchors kAnchors = {{{1, {47, 30}}, {2, {29, 59}}, {3, {56, 35}}}};

// The light whose coordinates the Elves want.
constexpr Id kWanted = 2026;

// The row and column of light `id` in `grid`.
std::pair<std::int64_t, std::int64_t> find_light(const Grid& grid, Id id) {
  for (std::size_t row = 0; row < grid.size(); ++row) {
    const auto col = std::ranges::find(grid[row], id);
    if (col != grid[row].end()) {
      return {static_cast<std::int64_t>(row), col - grid[row].begin()};
    }
  }
  throw std::invalid_argument(std::format("No light has ID {}", id));
}

// Where light `id` goes once `grid` is flipped, rotated and moved so that
// each anchor's light is at its coordinates.
Point locate(const Grid& grid, const Anchors& anchors, Id id) {
  // One step along an axis, either way.
  constexpr std::array<Point, 4> kSteps = {{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
  std::optional<Point> located;
  // Flipping and rotating the grid turns a step to the next row and a step to
  // the next column into any two perpendicular steps: its 8 orientations.
  for (const Point down : kSteps) {
    for (const Point right : kSteps) {
      if (down.x * right.x + down.y * right.y != 0) {
        continue;
      }
      // Where each light goes, before the grid is moved.
      const auto place = [&](Id light) {
        const auto [row, col] = find_light(grid, light);
        return row * down + col * right;
      };
      // Move the grid to put the first anchor's light in place: the others
      // must then be in place too.
      const Point move = anchors[0].at - place(anchors[0].id);
      if (!std::ranges::all_of(anchors, [&](const Anchor& anchor) {
            return place(anchor.id) + move == anchor.at;
          })) {
        continue;
      }
      const Point at = place(id) + move;
      if (located && *located != at) {
        throw std::invalid_argument(
            std::format("The anchors don't fix where light {} goes", id));
      }
      located = at;
    }
  }
  if (!located) {
    throw std::invalid_argument(
        "No way of flipping and rotating the grid lines up the anchors");
  }
  return *located;
}

// The coordinates of light `id`, as "x,y", once the grid is oriented so that
// each anchor's light is at its coordinates.
std::string part2(std::string_view input, const Anchors& anchors, Id id) {
  const Point at = locate(untangle(parse(input)), anchors, id);
  return std::format("{},{}", at.x, at.y);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input, kAnchors, kWanted));
}

// Makes `bazel run //:aoc -- 6` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day06, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 6u);
  // 7x7, with wires listed from both ends and lights listed on two lines.
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 2)), 3033u);
}

TEST(Day06, EvenGridsHaveNoMiddle) {
  const std::string input = aoc::read_test_input(kDay, 3);
  EXPECT_EQ(untangle(parse(input)).size(), 2u);
  EXPECT_THROW(part1(input), std::invalid_argument);
}

TEST(Day06, RejectsWiresThatDontFormASquareGrid) {
  // The first example without the wire between lights 1 and 4.
  EXPECT_THROW(part1(aoc::read_test_input(kDay, 4)), std::invalid_argument);
  // A triangle.
  EXPECT_THROW(part1("1-2,3\n2-3"), std::invalid_argument);
}

// The example's method: lights 1, 2 and 3 at 11,20, 10,22 and 12,20.
constexpr Anchors kExampleAnchors = {
    {{1, {11, 20}}, {2, {10, 22}}, {3, {12, 20}}}};

TEST(Day06, Part2) {
  const std::string example = aoc::read_test_input(kDay, 1);
  EXPECT_EQ(part2(example, kExampleAnchors, 7), "12,22");
  // The example as drawn, with x going right and y going down.
  EXPECT_EQ(part2(example, {{{1, {0, 1}}, {2, {2, 0}}, {3, {0, 2}}}}, 7),
            "2,2");
}

TEST(Day06, RejectsAnchorsThatDontFixTheOrientation) {
  const std::string example = aoc::read_test_input(kDay, 1);
  // Lights 1 and 3 are next to each other, not 2 apart.
  EXPECT_THROW(
      part2(example, {{{1, {11, 20}}, {2, {10, 22}}, {3, {13, 20}}}}, 7),
      std::invalid_argument);
  // Lights 4, 1 and 3 are in a line, and the grid could be mirrored across it.
  EXPECT_THROW(part2(example, {{{4, {0, 0}}, {1, {0, 1}}, {3, {0, 2}}}}, 7),
               std::invalid_argument);
  EXPECT_THROW(part2(example, kExampleAnchors, 10), std::invalid_argument);
}

TEST(Day06, RejectsInvalidLines) {
  EXPECT_THROW(parse("7-8\n6:9"), std::invalid_argument);
  EXPECT_THROW(parse("7-8,"), std::invalid_argument);
  EXPECT_THROW(parse("7-x"), std::invalid_argument);
}

}  // namespace
#endif
