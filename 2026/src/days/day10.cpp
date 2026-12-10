#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <format>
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

constexpr int kDay = 10;

constexpr char kCrystal = '#';
constexpr char kRobot = '@';
constexpr char kShelter = 'S';

// The instructions: up, down, left and right.
constexpr std::size_t kInstructions = 4;

// A region's map, row by row.
using Region = std::vector<std::string_view>;

// The regions of the map, separated by blank lines.
std::vector<Region> parse(std::string_view input) {
  std::vector<Region> regions;
  Region region;
  const auto add_region = [&] {
    if (region.empty()) {
      throw std::invalid_argument("A region of the map is empty");
    }
    for (const std::string_view row : region) {
      if (row.size() != region.front().size()) {
        throw std::invalid_argument(std::format(
            "Region {} of the map is not rectangular", regions.size() + 1));
      }
      const std::size_t col = row.find_first_not_of("#.@S");
      if (col != std::string_view::npos) {
        throw std::invalid_argument(std::format("Unknown tile {:?}", row[col]));
      }
    }
    regions.push_back(std::exchange(region, {}));
  };
  for (const std::string_view row : aoc::lines(input)) {
    if (row.empty()) {
      add_region();
    } else {
      region.push_back(row);
    }
  }
  add_region();
  return regions;
}

// The tile next to `tile` of `region` that each instruction moves a robot to,
// unless a crystal or the edge of the region is in the way.
std::array<std::optional<std::size_t>, kInstructions> next_tiles(
    const Region& region, std::size_t tile) {
  const std::size_t width = region.front().size();
  std::array<std::optional<std::size_t>, kInstructions> next;
  if (tile >= width) {
    next[0] = tile - width;
  }
  if (tile + width < region.size() * width) {
    next[1] = tile + width;
  }
  if (tile % width > 0) {
    next[2] = tile - 1;
  }
  if (tile % width + 1 < width) {
    next[3] = tile + 1;
  }
  for (std::optional<std::size_t>& to : next) {
    if (to && region[*to / width][*to % width] == kCrystal) {
      to.reset();
    }
  }
  return next;
}

// Stands for a tile a robot can't reach.
constexpr std::int64_t kUnreachable = std::numeric_limits<std::int64_t>::max();

// How many instructions a robot needs to go from tile `start` of `region` to
// each of its tiles, numbered row by row, if no other robot were in the way.
std::vector<std::int64_t> distances(const Region& region, std::size_t start) {
  const std::size_t width = region.front().size();
  std::vector<std::int64_t> distance(region.size() * width, kUnreachable);
  distance[start] = 0;
  // Breadth-first, so tiles are reached closest first.
  std::vector<std::size_t> reached = {start};
  for (std::size_t i = 0; i < reached.size(); ++i) {
    const std::size_t tile = reached[i];
    for (const std::optional<std::size_t> next : next_tiles(region, tile)) {
      if (next && distance[*next] == kUnreachable) {
        distance[*next] = distance[tile] + 1;
        reached.push_back(*next);
      }
    }
  }
  return distance;
}

// The least total cost of giving each robot a shelter of its own, where
// cost[robot][shelter] is what giving that robot that shelter costs, or
// kUnreachable if it can't have it. std::nullopt if there's no way to.
//
// The Hungarian algorithm, in O(robots² shelters): it adds the robots one at a
// time, each time finding the cheapest way to give the new robot a shelter,
// which can move the robots before it to other shelters. Potentials on the
// robots and shelters keep the costs it compares from being negative.
std::optional<std::int64_t> cheapest_assignment(
    const std::vector<std::vector<std::int64_t>>& cost) {
  const std::size_t robots = cost.size();
  const std::size_t shelters = robots == 0 ? 0 : cost.front().size();
  if (robots > shelters) {
    return std::nullopt;
  }
  // Costs more than any way of giving each robot a shelter it can reach, so
  // that a robot only gets one it can't reach when there's no other way.
  std::int64_t largest = 0;
  for (const std::vector<std::int64_t>& row : cost) {
    for (const std::int64_t price : row) {
      if (price != kUnreachable) {
        largest = std::max(largest, price);
      }
    }
  }
  const std::int64_t unreachable_cost =
      1 + static_cast<std::int64_t>(robots) * largest;
  // Robots and shelters are numbered from 1 here: shelter 0 stands for the
  // robot being added, before it has a shelter.
  const auto cost_of = [&](std::size_t robot, std::size_t shelter) {
    const std::int64_t price = cost[robot - 1][shelter - 1];
    return price == kUnreachable ? unreachable_cost : price;
  };
  constexpr std::int64_t kInfinity = std::numeric_limits<std::int64_t>::max();
  std::vector<std::int64_t> robot_potential(robots + 1);
  std::vector<std::int64_t> shelter_potential(shelters + 1);
  // The robot given each shelter, or 0.
  std::vector<std::size_t> owner(shelters + 1);
  // The shelter before each one on the cheapest way found to it.
  std::vector<std::size_t> previous(shelters + 1);
  for (std::size_t robot = 1; robot <= robots; ++robot) {
    owner[0] = robot;
    std::size_t shelter = 0;
    // The cheapest way found to each shelter, minus the potentials.
    std::vector<std::int64_t> slack(shelters + 1, kInfinity);
    std::vector<bool> reached(shelters + 1);
    // Until the way reaches a shelter no robot has yet.
    do {
      reached[shelter] = true;
      const std::size_t from = owner[shelter];
      std::int64_t delta = kInfinity;
      std::size_t closest = 0;
      for (std::size_t next = 1; next <= shelters; ++next) {
        if (reached[next]) {
          continue;
        }
        const std::int64_t reduced = cost_of(from, next) -
                                     robot_potential[from] -
                                     shelter_potential[next];
        if (reduced < slack[next]) {
          slack[next] = reduced;
          previous[next] = shelter;
        }
        if (slack[next] < delta) {
          delta = slack[next];
          closest = next;
        }
      }
      for (std::size_t next = 0; next <= shelters; ++next) {
        if (reached[next]) {
          robot_potential[owner[next]] += delta;
          shelter_potential[next] -= delta;
        } else {
          slack[next] -= delta;
        }
      }
      shelter = closest;
    } while (owner[shelter] != 0);
    // Move each robot on the way to the shelter after it.
    do {
      const std::size_t before = previous[shelter];
      owner[shelter] = owner[before];
      shelter = before;
    } while (shelter != 0);
  }

  std::int64_t total = 0;
  for (std::size_t shelter = 1; shelter <= shelters; ++shelter) {
    if (owner[shelter] != 0) {
      const std::int64_t price = cost[owner[shelter] - 1][shelter - 1];
      if (price == kUnreachable) {
        return std::nullopt;
      }
      total += price;
    }
  }
  return total;
}

// The fewest instructions that move every robot in `region` onto a shelter of
// its own: the least total distance from the robots to their shelters, over
// every way of giving each robot its own shelter.
//
// No fewer can do, as each instruction moves one robot one tile, which brings
// that total down by at most 1. And robots never cost more by getting in each
// other's way: when a robot stands on another one's shortest path to its
// shelter, it can go on to that shelter instead, and the other one take over
// its shelter, for no more instructions in total.
std::uint64_t fewest_instructions(const Region& region) {
  const std::size_t width = region.front().size();
  std::vector<std::size_t> robots;
  std::vector<std::size_t> shelters;
  for (std::size_t tile = 0; tile < region.size() * width; ++tile) {
    const char at = region[tile / width][tile % width];
    if (at == kRobot) {
      robots.push_back(tile);
    } else if (at == kShelter) {
      shelters.push_back(tile);
    }
  }
  std::vector<std::vector<std::int64_t>> cost;
  for (const std::size_t robot : robots) {
    const std::vector<std::int64_t> distance = distances(region, robot);
    cost.push_back(shelters | std::views::transform([&](std::size_t shelter) {
                     return distance[shelter];
                   }) |
                   std::ranges::to<std::vector>());
  }
  const std::optional<std::int64_t> fewest = cheapest_assignment(cost);
  if (!fewest) {
    throw std::invalid_argument(
        "The robots can't each reach a shelter of their own");
  }
  return static_cast<std::uint64_t>(*fewest);
}

// The fewest instructions each region needs, multiplied together.
std::uint64_t part1(std::string_view input) {
  std::uint64_t product = 1;
  for (const Region& region : parse(input)) {
    if (__builtin_mul_overflow(product, fewest_instructions(region),
                               &product)) {
      throw std::overflow_error("The product doesn't fit in 64 bits");
    }
  }
  return product;
}

// Part 2: broadcast mode.

// A robot in broadcast mode, alone in its part of the region, whose tiles are
// numbered from 0, the one it starts on.
struct Robot {
  // The tile each instruction takes the robot to, from each tile.
  std::vector<std::array<std::uint32_t, kInstructions>> step;
  std::vector<bool> shelter;
};

// The robots of `region`, in broadcast mode. Throws std::invalid_argument
// unless each one is alone in its part of the region, with a shelter: in
// broadcast mode, it isn't clear what robots in each other's way would do.
std::vector<Robot> broadcast_robots(const Region& region) {
  const std::size_t width = region.front().size();
  const std::size_t tiles = region.size() * width;
  const auto at = [&](std::size_t tile) {
    return region[tile / width][tile % width];
  };
  constexpr std::uint32_t kNotReached =
      std::numeric_limits<std::uint32_t>::max();
  std::vector<Robot> robots;
  for (std::size_t start = 0; start < tiles; ++start) {
    if (at(start) != kRobot) {
      continue;
    }
    // Number the tiles the robot can reach, breadth-first.
    std::vector<std::uint32_t> number(tiles, kNotReached);
    number[start] = 0;
    std::vector<std::size_t> reached = {start};
    for (std::size_t i = 0; i < reached.size(); ++i) {
      if (i > 0 && at(reached[i]) == kRobot) {
        throw std::invalid_argument(
            "In broadcast mode, each robot must be alone in its part of the "
            "region");
      }
      for (const std::optional<std::size_t> next :
           next_tiles(region, reached[i])) {
        if (next && number[*next] == kNotReached) {
          number[*next] = static_cast<std::uint32_t>(reached.size());
          reached.push_back(*next);
        }
      }
    }
    Robot robot;
    for (const std::size_t tile : reached) {
      const std::array<std::optional<std::size_t>, kInstructions> next =
          next_tiles(region, tile);
      std::array<std::uint32_t, kInstructions> step;
      for (std::size_t instruction = 0; instruction < kInstructions;
           ++instruction) {
        // A robot that can't follow an instruction stays where it is.
        step[instruction] = number[next[instruction].value_or(tile)];
      }
      robot.step.push_back(step);
      robot.shelter.push_back(at(tile) == kShelter);
    }
    if (!std::ranges::contains(robot.shelter, true)) {
      throw std::invalid_argument("A robot can't reach any shelter");
    }
    robots.push_back(std::move(robot));
  }
  return robots;
}

// The fewest instructions that bring a group of robots onto shelters
// together, from every combination of their tiles: a pattern database.
class GroupDistances {
 public:
  // Stands for no way to bring the group onto shelters together.
  static constexpr std::uint16_t kNever =
      std::numeric_limits<std::uint16_t>::max();

  GroupDistances(const std::vector<Robot>& robots,
                 std::vector<std::size_t> group)
      : group_(std::move(group)) {
    // A combination of tiles is numbered with a digit per robot of the group:
    // the kth one's tile, times stride_[k].
    std::size_t combinations = 1;
    for (const std::size_t robot : group_) {
      stride_.push_back(combinations);
      combinations *= robots[robot].step.size();
    }
    fewest_.assign(combinations, kNever);

    // For each robot of the group: its shelters, and the tiles from which
    // each instruction takes it to each tile.
    std::vector<std::vector<std::uint32_t>> shelters(group_.size());
    std::vector<
        std::vector<std::array<std::vector<std::uint32_t>, kInstructions>>>
        from(group_.size());
    for (std::size_t k = 0; k < group_.size(); ++k) {
      const Robot& robot = robots[group_[k]];
      from[k].resize(robot.step.size());
      for (std::uint32_t tile = 0; tile < robot.step.size(); ++tile) {
        if (robot.shelter[tile]) {
          shelters[k].push_back(tile);
        }
        for (std::size_t instruction = 0; instruction < kInstructions;
             ++instruction) {
          from[k][robot.step[tile][instruction]][instruction].push_back(tile);
        }
      }
    }

    // Breadth-first, backward from every combination of shelters.
    std::vector<std::size_t> reached;
    std::vector<const std::vector<std::uint32_t>*> options(group_.size());
    for (std::size_t k = 0; k < group_.size(); ++k) {
      options[k] = &shelters[k];
    }
    for_each_combination(options, [&](std::size_t combination) {
      fewest_[combination] = 0;
      reached.push_back(combination);
    });
    std::vector<std::size_t> tiles(group_.size());
    for (std::size_t i = 0; i < reached.size(); ++i) {
      const std::size_t combination = reached[i];
      if (fewest_[combination] + 1 == kNever) {
        throw std::overflow_error("Too many instructions to count");
      }
      for (std::size_t k = 0; k < group_.size(); ++k) {
        tiles[k] = combination / stride_[k] % from[k].size();
      }
      for (std::size_t instruction = 0; instruction < kInstructions;
           ++instruction) {
        for (std::size_t k = 0; k < group_.size(); ++k) {
          options[k] = &from[k][tiles[k]][instruction];
        }
        for_each_combination(options, [&](std::size_t before) {
          if (fewest_[before] == kNever) {
            fewest_[before] =
                static_cast<std::uint16_t>(fewest_[combination] + 1);
            reached.push_back(before);
          }
        });
      }
    }
  }

  // The fewest instructions for the group, when each robot i is on tiles[i].
  std::uint16_t fewest(const std::vector<std::uint32_t>& tiles) const {
    std::size_t combination = 0;
    for (std::size_t k = 0; k < group_.size(); ++k) {
      combination += tiles[group_[k]] * stride_[k];
    }
    return fewest_[combination];
  }

 private:
  // Calls `visit` with every combination of a tile from *options[k] for each
  // robot k of the group.
  template <typename Visit>
  void for_each_combination(
      const std::vector<const std::vector<std::uint32_t>*>& options,
      Visit visit) const {
    if (std::ranges::any_of(options,
                            [](const std::vector<std::uint32_t>* tiles) {
                              return tiles->empty();
                            })) {
      return;
    }
    std::vector<std::size_t> choice(options.size());
    while (true) {
      std::size_t combination = 0;
      for (std::size_t k = 0; k < options.size(); ++k) {
        combination += (*options[k])[choice[k]] * stride_[k];
      }
      visit(combination);
      // The next choice, counting with a digit per robot.
      std::size_t k = 0;
      while (k < options.size() && ++choice[k] == options[k]->size()) {
        choice[k++] = 0;
      }
      if (k == options.size()) {
        return;
      }
    }
  }

  std::vector<std::size_t> group_;
  std::vector<std::size_t> stride_;
  std::vector<std::uint16_t> fewest_;
};

// The most combinations of tiles a pattern database covers: bigger ones make
// better estimates, but take longer to fill in than they save.
constexpr std::size_t kLargestGroup = std::size_t{1} << 16;

// The fewest instructions, broadcast to every robot of `region` at once, that
// bring them all onto shelters together.
//
// A* search over where the robots all are. It estimates how many more
// instructions they need with pattern databases: it splits the robots into
// groups small enough to work out how many instructions each group needs from
// every combination of its tiles. All the robots need at least as many as any
// group, so the estimate is never too high, and the first time A* finds the
// robots all on shelters, it's with the fewest instructions.
std::uint64_t fewest_broadcasts(const Region& region) {
  const std::vector<Robot> robots = broadcast_robots(region);

  // Where the robots all are, as a state of 64 bits: robot i's tile is in the
  // bits from shift[i] on.
  std::vector<int> shift;
  int bits = 0;
  for (const Robot& robot : robots) {
    shift.push_back(bits);
    bits += std::bit_width(robot.step.size() - 1);
  }
  if (bits > 64) {
    throw std::overflow_error(
        "Too many robots to search: where they are doesn't fit in 64 bits");
  }
  const auto pack = [&](const std::vector<std::uint32_t>& tiles) {
    std::uint64_t state = 0;
    for (std::size_t i = 0; i < tiles.size(); ++i) {
      state |= std::uint64_t{tiles[i]} << shift[i];
    }
    return state;
  };
  const auto unpack = [&](std::uint64_t state,
                          std::vector<std::uint32_t>& tiles) {
    for (std::size_t i = 0; i < tiles.size(); ++i) {
      const int end = i + 1 < shift.size() ? shift[i + 1] : bits;
      tiles[i] = static_cast<std::uint32_t>(
          (state >> shift[i]) & ((std::uint64_t{1} << (end - shift[i])) - 1));
    }
  };

  std::vector<GroupDistances> databases;
  std::vector<std::size_t> group;
  std::size_t combinations = 1;
  for (std::size_t robot = 0; robot < robots.size(); ++robot) {
    const std::size_t tiles = robots[robot].step.size();
    if (!group.empty() && combinations * tiles > kLargestGroup) {
      databases.emplace_back(robots, std::exchange(group, {}));
      combinations = 1;
    }
    group.push_back(robot);
    combinations *= tiles;
  }
  if (!group.empty()) {
    databases.emplace_back(robots, std::move(group));
  }
  const auto estimate = [&](const std::vector<std::uint32_t>& tiles) {
    std::uint16_t most = 0;
    for (const GroupDistances& database : databases) {
      most = std::max(most, database.fewest(tiles));
    }
    return most;
  };

  // The fewest instructions found to each state so far.
  std::unordered_map<std::uint64_t, std::uint32_t> fewest;
  // The states to expand, with the instructions that reached them, by the
  // estimated total: those instructions plus the estimate.
  std::vector<std::vector<std::pair<std::uint64_t, std::uint32_t>>> to_expand;
  const auto reach = [&](const std::vector<std::uint32_t>& tiles,
                         std::uint32_t count) {
    const auto [it, added] = fewest.try_emplace(pack(tiles), count);
    if (!added) {
      if (it->second <= count) {
        return;
      }
      it->second = count;
    }
    const std::uint16_t left = estimate(tiles);
    // Unless some group can't get there anymore.
    if (left != GroupDistances::kNever) {
      const std::size_t total = std::size_t{count} + left;
      if (total >= to_expand.size()) {
        to_expand.resize(total + 1);
      }
      to_expand[total].emplace_back(it->first, count);
    }
  };

  // Every robot starts on its tile 0.
  std::vector<std::uint32_t> tiles(robots.size(), 0);
  reach(tiles, 0);
  std::vector<std::uint32_t> next(robots.size());
  for (std::size_t total = 0; total < to_expand.size(); ++total) {
    while (!to_expand[total].empty()) {
      const auto [state, count] = to_expand[total].back();
      to_expand[total].pop_back();
      // Unless it has been reached with fewer instructions since.
      if (fewest.at(state) < count) {
        continue;
      }
      unpack(state, tiles);
      bool sheltered = true;
      for (std::size_t i = 0; i < robots.size(); ++i) {
        sheltered = sheltered && robots[i].shelter[tiles[i]];
      }
      if (sheltered) {
        return count;
      }
      if (count == std::numeric_limits<std::uint32_t>::max()) {
        throw std::overflow_error("Too many instructions to count");
      }
      for (std::size_t instruction = 0; instruction < kInstructions;
           ++instruction) {
        for (std::size_t i = 0; i < robots.size(); ++i) {
          next[i] = robots[i].step[tiles[i]][instruction];
        }
        reach(next, count + 1);
      }
    }
  }
  throw std::invalid_argument(
      "No instructions bring the robots onto shelters together");
}

// The fewest broadcast instructions each region needs, multiplied together.
std::uint64_t part2(std::string_view input) {
  std::uint64_t product = 1;
  for (const Region& region : parse(input)) {
    if (__builtin_mul_overflow(product, fewest_broadcasts(region), &product)) {
      throw std::overflow_error("The product doesn't fit in 64 bits");
    }
  }
  return product;
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 10` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day10, Part1) { EXPECT_EQ(part1(aoc::read_test_input(kDay)), 48384u); }

TEST(Day10, Part2) { EXPECT_EQ(part2(aoc::read_test_input(kDay)), 11424u); }

TEST(Day10, FewestBroadcastsForEachRegion) {
  std::vector<std::uint64_t> fewest;
  for (const Region& region : parse(aoc::read_test_input(kDay))) {
    fewest.push_back(fewest_broadcasts(region));
  }
  EXPECT_EQ(fewest, (std::vector<std::uint64_t>{21, 16, 34}));
}

TEST(Day10, BroadcastsCanUseAnyShelterARobotReaches) {
  // Moving the top robot right takes the bottom one to its right shelter: it
  // could never be on its left shelter at the same time.
  EXPECT_EQ(part2("@.S##\n"
                  "#####\n"
                  "S.@.S"),
            2u);
}

TEST(Day10, RejectsRobotsThatCanReachEachOtherInBroadcastMode) {
  EXPECT_EQ(part1("#@@SS#"), 4u);
  EXPECT_THROW(part2("#@@SS#"), std::invalid_argument);
}

TEST(Day10, RejectsRobotsThatCantAllBeOnSheltersTogether) {
  // The robots move the same way in the same corridor, so the top one can't
  // get to the right of the bottom one, though each can reach its shelter.
  EXPECT_EQ(part1("@.S\n"
                  "###\n"
                  "S.@"),
            4u);
  EXPECT_THROW(part2("@.S\n"
                     "###\n"
                     "S.@"),
               std::invalid_argument);
  EXPECT_THROW(part2("@#S"), std::invalid_argument);
}

TEST(Day10, RejectsTooManyRobotsToSearch) {
  // Each of these robots' tiles takes 1 bit of a 64-bit state.
  std::string robots;
  for (int i = 0; i < 65; ++i) {
    robots += "#@S";
  }
  EXPECT_THROW(part2(robots), std::overflow_error);
}

TEST(Day10, FewestInstructionsForEachRegion) {
  std::vector<std::uint64_t> fewest;
  for (const Region& region : parse(aoc::read_test_input(kDay))) {
    fewest.push_back(fewest_instructions(region));
  }
  EXPECT_EQ(fewest, (std::vector<std::uint64_t>{28, 36, 48}));
}

TEST(Day10, GivesEachRobotTheShelterThatsBestForAll) {
  // The left robot's closest shelter is the one on its right, but that one is
  // best left to the right robot: 2 + 6 instructions, not 1 + 9.
  EXPECT_EQ(part1("############\n"
                  "#S.@S.....@#\n"
                  "############"),
            8u);
  // A robot can leave shelters empty.
  EXPECT_EQ(part1("#######\n"
                  "#S@.SS#\n"
                  "#######"),
            1u);
}

TEST(Day10, FindsTheCheapestAssignment) {
  // Giving the first robot the second shelter frees the first shelter, which
  // saves 1 for the second robot.
  EXPECT_EQ(cheapest_assignment({{1, 1}, {0, 1}}), 1);
}

TEST(Day10, RobotsInTheWayCostNoInstructions) {
  // The robots can't pass each other, and don't need to.
  EXPECT_EQ(part1("########\n"
                  "#@@..SS#\n"
                  "########"),
            8u);
}

TEST(Day10, RobotsOnlyGetSheltersTheyCanReach) {
  // Crossing over would be shorter, if the crystals didn't block the way.
  EXPECT_EQ(part1("#########\n"
                  "#@..S#S@#\n"
                  "#########"),
            4u);
}

TEST(Day10, RobotsStayInTheirRegion) {
  // Not 1, by moving right off the first row onto the S.
  EXPECT_EQ(part1("..@\n"
                  "S.."),
            3u);
}

TEST(Day10, RejectsProductsTooBigFor64Bits) {
  // A region that takes 1000 instructions.
  const std::string region = "@" + std::string(999, '.') + "S\n";
  const auto regions = [&](int count) {
    std::string input = region;
    for (int i = 1; i < count; ++i) {
      input += "\n" + region;
    }
    return input;
  };
  EXPECT_EQ(part1(regions(6)), 1'000'000'000'000'000'000u);
  EXPECT_THROW(part1(regions(7)), std::overflow_error);
}

TEST(Day10, RejectsRobotsThatCantEachReachTheirOwnShelter) {
  EXPECT_THROW(part1("#####\n#@@S#\n#####"), std::invalid_argument);
  EXPECT_THROW(part1("#####\n#@#S#\n#####"), std::invalid_argument);
  // Two shelters, but only one that the robots can reach.
  EXPECT_THROW(part1("#######\n#@S@#S#\n#######"), std::invalid_argument);
}

TEST(Day10, RejectsInvalidMaps) {
  EXPECT_THROW(parse(""), std::invalid_argument);
  EXPECT_THROW(parse("#@S#\n\n\n#@S#"), std::invalid_argument);
  EXPECT_THROW(parse("#@S#\n#@S"), std::invalid_argument);
  EXPECT_THROW(parse("#@S#\n#@X#"), std::invalid_argument);
}

}  // namespace
#endif
