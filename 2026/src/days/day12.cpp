#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <limits>
#include <map>
#include <print>
#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 12;

// The whole workshop: room T, deployed in recursive mode and expanded eight
// times.
constexpr char kWorkshop = 'T';
constexpr int kExpansions = 8;

constexpr char kEmpty = '.';

bool empty(char tile) { return tile == kEmpty; }

// The sides of a room, or of a block of rooms, clockwise from the north.
constexpr std::size_t kNorth = 0;
constexpr std::size_t kEast = 1;
constexpr std::size_t kSouth = 2;
constexpr std::size_t kWest = 3;
constexpr std::size_t kSides = 4;

// A type of room: the rooms it's filled with in recursive mode, and its walls
// and empty space in mundane mode.
struct Room {
  std::vector<std::string_view> recursive;
  std::vector<std::string_view> mundane;
};

// The types of rooms, by name.
using Schematic = std::map<char, Room>;

// Throws std::invalid_argument unless the rooms fit together: square
// diagrams with a middle, the same size for every room, rooms that are in the
// schematic, and a single doorway in the middle of each wall.
void check(const Schematic& schematic) {
  if (schematic.empty()) {
    throw std::invalid_argument("The schematic has no rooms");
  }
  const std::size_t recursive_size = schematic.begin()->second.recursive.size();
  const std::size_t mundane_size = schematic.begin()->second.mundane.size();
  const auto square = [](const std::vector<std::string_view>& diagram,
                         std::size_t size) {
    return size % 2 == 1 && diagram.size() == size &&
           std::ranges::all_of(diagram, [&](std::string_view row) {
             return row.size() == size;
           });
  };
  for (const auto& [name, room] : schematic) {
    if (!square(room.recursive, recursive_size) ||
        !square(room.mundane, mundane_size)) {
      throw std::invalid_argument(std::format(
          "The diagrams of room {:?} aren't squares with a middle, the size "
          "of the other rooms'",
          name));
    }
    for (const std::string_view row : room.recursive) {
      for (const char other : row) {
        if (!schematic.contains(other)) {
          throw std::invalid_argument(std::format(
              "Room {:?} is filled with room {:?}, which isn't in the "
              "schematic",
              name, other));
        }
      }
    }
    aoc::check_grid(room.mundane, "#.");
    const std::size_t last = mundane_size - 1;
    for (std::size_t i = 0; i < mundane_size; ++i) {
      const bool doorways = i == mundane_size / 2;
      if ((room.mundane[0][i] == kEmpty) != doorways ||
          (room.mundane[last][i] == kEmpty) != doorways ||
          (room.mundane[i][0] == kEmpty) != doorways ||
          (room.mundane[i][last] == kEmpty) != doorways) {
        throw std::invalid_argument(std::format(
            "Room {:?} needs a single doorway, in the middle, on each wall",
            name));
      }
    }
  }
}

// Lines like 'Room "T":', followed by the room's diagram in recursive mode and
// then in mundane mode, each after a blank line.
Schematic parse(std::string_view input) {
  const std::vector<std::vector<std::string_view>> paragraphs =
      aoc::paragraphs(input);
  Schematic schematic;
  for (std::size_t i = 0; i < paragraphs.size(); i += 3) {
    const std::string_view header = paragraphs[i].front();
    if (header.size() != 9 || !header.starts_with("Room \"") ||
        !header.ends_with("\":")) {
      throw std::invalid_argument(
          std::format("Expected a room's name, not {:?}", header));
    }
    const char name = header[6];
    if (paragraphs[i].size() != 1 || i + 2 >= paragraphs.size()) {
      throw std::invalid_argument(std::format(
          "Room {:?} needs a diagram in each mode, after blank lines", name));
    }
    if (!schematic
             .emplace(name, Room{.recursive = paragraphs[i + 1],
                                 .mundane = paragraphs[i + 2]})
             .second) {
      throw std::invalid_argument(
          std::format("Room {:?} is in the schematic twice", name));
    }
  }
  check(schematic);
  return schematic;
}

// The fewest steps between the doorways in the middle of each two sides of a
// room or block of rooms, without leaving it, or aoc::kUnreachable.
using Crossings = std::array<std::array<std::int64_t, kSides>, kSides>;

// The crossings of a room deployed in mundane mode, step by step.
Crossings mundane_crossings(const std::vector<std::string_view>& room) {
  const std::size_t size = room.size();
  const std::size_t middle = size / 2;
  // The doorways' tiles, numbered row by row.
  std::array<std::size_t, kSides> doorways;
  doorways[kNorth] = middle;
  doorways[kEast] = middle * size + size - 1;
  doorways[kSouth] = (size - 1) * size + middle;
  doorways[kWest] = middle * size;
  Crossings crossings;
  for (std::size_t from = 0; from < kSides; ++from) {
    const std::vector<std::int64_t> steps =
        aoc::grid_bfs(room, {doorways[from]}, empty);
    for (std::size_t to = 0; to < kSides; ++to) {
      crossings[from][to] = steps[doorways[to]];
    }
  }
  return crossings;
}

// The crossings of each room deployed in recursive mode and expanded
// `expansions` times, given those of the rooms expanded once fewer, or of the
// rooms deployed in mundane mode for 0 expansions: the room's recursive
// diagram, with each room in it replaced by its block from `below`.
//
// Doorways are in the middle of the rooms' walls, so they meet when rooms are
// next to each other, and so do the doorways in the middle of the sides of
// blocks the same size. But a block has a doorway on its side for each room
// along it, and the crossings only count the one in the middle. So this also
// checks that the others lead to no doorway on the block's sides: then they
// lead nowhere useful, and the crossings are all it takes to cross the block.
std::map<char, Crossings> expand(const Schematic& schematic,
                                 const std::map<char, Crossings>& below,
                                 int expansions) {
  std::map<char, Crossings> crossings;
  for (const auto& [name, room] : schematic) {
    const std::vector<std::string_view>& blocks = room.recursive;
    const std::size_t size = blocks.size();
    const std::size_t middle = size / 2;
    // The doorways in the middle of the sides of the blocks in the diagram, as
    // ports: the side of the block, plus kSides times the block, row by row.
    const auto port = [&](std::size_t row, std::size_t col, std::size_t side) {
      return (row * size + col) * kSides + side;
    };
    const std::size_t ports = size * size * kSides;
    // Calls visit(next, steps) for each port one crossing or step from `from`.
    const auto for_each_next = [&](std::size_t from, auto visit) {
      const std::size_t side = from % kSides;
      const std::size_t row = from / kSides / size;
      const std::size_t col = from / kSides % size;
      const Crossings& block = below.at(blocks[row][col]);
      for (std::size_t other = 0; other < kSides; ++other) {
        if (other != side && block[side][other] != aoc::kUnreachable) {
          visit(from - side + other, block[side][other]);
        }
      }
      // One step through the doorway, into the next block's doorway.
      if (side == kNorth && row > 0) {
        visit(port(row - 1, col, kSouth), std::int64_t{1});
      } else if (side == kSouth && row + 1 < size) {
        visit(port(row + 1, col, kNorth), std::int64_t{1});
      } else if (side == kWest && col > 0) {
        visit(port(row, col - 1, kEast), std::int64_t{1});
      } else if (side == kEast && col + 1 < size) {
        visit(port(row, col + 1, kWest), std::int64_t{1});
      }
    };
    // The doorways on the block's sides: position i along side s.
    const auto outside = [&](std::size_t side, std::size_t i) {
      switch (side) {
        case kNorth:
          return port(0, i, kNorth);
        case kEast:
          return port(i, size - 1, kEast);
        case kSouth:
          return port(size - 1, i, kSouth);
        default:
          return port(i, 0, kWest);
      }
    };

    // Which doorways lead to which: the ports in each connected group.
    constexpr std::size_t kUnseen = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> group(ports, kUnseen);
    for (std::size_t start = 0; start < ports; ++start) {
      if (group[start] != kUnseen) {
        continue;
      }
      group[start] = start;
      std::vector<std::size_t> to_visit = {start};
      while (!to_visit.empty()) {
        const std::size_t from = to_visit.back();
        to_visit.pop_back();
        for_each_next(from, [&](std::size_t next, std::int64_t) {
          if (group[next] == kUnseen) {
            group[next] = start;
            to_visit.push_back(next);
          }
        });
      }
    }
    std::vector<int> outside_in_group(ports);
    for (std::size_t side = 0; side < kSides; ++side) {
      for (std::size_t i = 0; i < size; ++i) {
        ++outside_in_group[group[outside(side, i)]];
      }
    }
    for (std::size_t side = 0; side < kSides; ++side) {
      for (std::size_t i = 0; i < size; ++i) {
        if (i != middle && outside_in_group[group[outside(side, i)]] > 1) {
          throw std::invalid_argument(std::format(
              "The block of room {:?}, expanded {} times, can be crossed away "
              "from the middle of its sides",
              name, expansions));
        }
      }
    }

    // Dijkstra's algorithm from the doorway in the middle of each side.
    Crossings& block = crossings[name];
    for (std::size_t from = 0; from < kSides; ++from) {
      std::vector<std::int64_t> steps(ports, aoc::kUnreachable);
      using Reached = std::pair<std::int64_t, std::size_t>;
      std::priority_queue<Reached, std::vector<Reached>, std::greater<>>
          to_expand;
      const std::size_t start = outside(from, middle);
      steps[start] = 0;
      to_expand.emplace(0, start);
      while (!to_expand.empty()) {
        const auto [so_far, port_reached] = to_expand.top();
        to_expand.pop();
        if (so_far > steps[port_reached]) {
          continue;
        }
        for_each_next(port_reached, [&](std::size_t next, std::int64_t more) {
          const std::int64_t total = aoc::checked_add(so_far, more);
          if (total < steps[next]) {
            steps[next] = total;
            to_expand.emplace(total, next);
          }
        });
      }
      for (std::size_t to = 0; to < kSides; ++to) {
        block[from][to] = steps[outside(to, middle)];
      }
    }
  }
  return crossings;
}

// The fewest steps from any empty space in the leftmost column to any in the
// rightmost column of the workshop made of room `workshop`, deployed in
// recursive mode, expanded `expansions` times, and then deployed in mundane
// mode.
std::int64_t fewest_steps(const Schematic& schematic, char workshop,
                          int expansions) {
  if (!schematic.contains(workshop)) {
    throw std::invalid_argument(
        std::format("There's no room {:?} in the schematic", workshop));
  }
  std::map<char, Crossings> crossings;
  for (const auto& [name, room] : schematic) {
    crossings.emplace(name, mundane_crossings(room.mundane));
  }
  // Rooms deployed in mundane mode first, then in recursive mode, expanded
  // more and more.
  for (int expanded = 0; expanded <= expansions; ++expanded) {
    crossings = expand(schematic, crossings, expanded);
  }
  // The other empty spaces on the left lead nowhere, as expand() checked.
  const std::int64_t steps = crossings.at(workshop)[kWest][kEast];
  if (steps == aoc::kUnreachable) {
    throw std::invalid_argument("There's no way across the workshop");
  }
  return steps;
}

std::int64_t part1(std::string_view input) {
  return fewest_steps(parse(input), kWorkshop, kExpansions);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
}

// Makes `bazel run //:aoc -- 12` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using ::testing::ElementsAreArray;

// The map of the workshop made of room `workshop`, deployed in recursive
// mode, expanded `expansions` times, and then deployed in mundane mode.
std::vector<std::string> draw(const Schematic& schematic, char workshop,
                              int expansions) {
  if (expansions < 0) {
    const std::vector<std::string_view>& room = schematic.at(workshop).mundane;
    return {room.begin(), room.end()};
  }
  std::vector<std::string> map;
  for (const std::string_view row : schematic.at(workshop).recursive) {
    std::vector<std::vector<std::string>> blocks;
    for (const char room : row) {
      blocks.push_back(draw(schematic, room, expansions - 1));
    }
    for (std::size_t line = 0; line < blocks.front().size(); ++line) {
      std::string& drawn = map.emplace_back();
      for (const std::vector<std::string>& block : blocks) {
        drawn += block[line];
      }
    }
  }
  return map;
}

// The fewest steps across `map`, from any empty space in its leftmost column
// to any in its rightmost one, searching every tile; aoc::kUnreachable if
// there's no way.
std::int64_t search(const std::vector<std::string>& map) {
  const std::size_t cols = map.front().size();
  std::vector<std::size_t> left;
  for (std::size_t row = 0; row < map.size(); ++row) {
    if (empty(map[row][0])) {
      left.push_back(row * cols);
    }
  }
  const std::vector<std::int64_t> steps = aoc::grid_bfs(map, left, empty);
  std::int64_t fewest = aoc::kUnreachable;
  for (std::size_t row = 0; row < map.size(); ++row) {
    fewest = std::min(fewest, steps[row * cols + cols - 1]);
  }
  return fewest;
}

TEST(Day12, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 19472200);
}

TEST(Day12, DrawsTheExamplesMap) {
  const std::string input = aoc::read_test_input(kDay, 1);
  const std::string drawn = aoc::read_test_input(kDay, 2);
  EXPECT_THAT(draw(parse(input), kWorkshop, 0),
              ElementsAreArray(aoc::lines(drawn)));
}

TEST(Day12, CrossesLikeSearchingTheWholeMap) {
  const std::string input = aoc::read_test_input(kDay, 1);
  const Schematic schematic = parse(input);
  // 25, 125 and 625 tiles wide.
  for (int expansions = 0; expansions <= 2; ++expansions) {
    EXPECT_EQ(fewest_steps(schematic, kWorkshop, expansions),
              search(draw(schematic, kWorkshop, expansions)))
        << expansions;
  }
  EXPECT_EQ(fewest_steps(schematic, kWorkshop, 0), 40);
}

TEST(Day12, CrossesDeepWorkshops) {
  // A corridor from west to east, made of three of itself between rooms with
  // no way through: 5 * 3^(expansions + 1) - 1 steps.
  const std::string corridor = aoc::read_test_input(kDay, 3);
  EXPECT_EQ(fewest_steps(parse(corridor), '-', 0), 14);
  EXPECT_EQ(fewest_steps(parse(corridor), '-', 37), 6754258588364960444);
  EXPECT_THROW(fewest_steps(parse(corridor), '-', 38), std::overflow_error);
  // A room filled with only itself stays the same.
  const std::string room = aoc::read_test_input(kDay, 4);
  EXPECT_EQ(fewest_steps(parse(room), 'T', 0), 2);
  EXPECT_EQ(fewest_steps(parse(room), 'T', 100), 2);
}

TEST(Day12, RejectsBlocksCrossedAwayFromTheMiddleOfTheirSides) {
  // Each room in the block connects all its doorways, so the block's top
  // corners connect to each other.
  EXPECT_THROW(fewest_steps(parse(aoc::read_test_input(kDay, 5)), 'T', 0),
               std::invalid_argument);
}

TEST(Day12, RejectsWorkshopsWithNoWayAcross) {
  const std::string corridor = aoc::read_test_input(kDay, 3);
  EXPECT_THROW(fewest_steps(parse(corridor), '9', 0), std::invalid_argument);
  EXPECT_THROW(fewest_steps(parse(corridor), 'T', 0), std::invalid_argument);
}

TEST(Day12, RejectsInvalidSchematics) {
  // No rooms, a header that isn't one, a room twice, a room that isn't in the
  // schematic, diagrams that aren't the same squares, an unknown tile, and
  // doorways away from the middle, or more than one on a wall.
  for (int input = 6; input <= 15; ++input) {
    EXPECT_THROW(parse(aoc::read_test_input(kDay, input)),
                 std::invalid_argument)
        << input;
  }
}

}  // namespace
#endif
