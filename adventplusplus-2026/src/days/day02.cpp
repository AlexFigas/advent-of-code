#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 2;

// Colors of the waypoints, in the order they repeat along the robot's path.
constexpr std::string_view kColors = "roygbv";

// Colors of the instructions in `program`, as indices into kColors.
std::vector<std::size_t> parse(std::string_view program) {
  std::vector<std::size_t> instructions;
  for (const char color : aoc::split_whitespace(program) | std::views::join) {
    const std::size_t index = kColors.find(color);
    if (index == std::string_view::npos) {
      throw std::invalid_argument(std::format("Unknown color {:?}", color));
    }
    instructions.push_back(index);
  }
  return instructions;
}

// Distance from a waypoint of color `from` to the next one of color `to`:
// 1 to 6 waypoints ahead.
std::uint64_t distance(std::size_t from, std::size_t to) {
  return (to + kColors.size() - from - 1) % kColors.size() + 1;
}

// Distance the robot travels following `program`, starting at a red waypoint.
std::uint64_t part1(std::string_view program) {
  std::uint64_t total = 0;
  std::size_t current = kColors.find('r');
  for (const std::size_t color : parse(program)) {
    total += distance(current, color);
    current = color;
  }
  return total;
}

// Distance the robot travels, starting at a red waypoint, when `program` is
// rearranged so that every instruction moves it as far as possible.
std::uint64_t part2(std::string_view program) {
  const std::vector<std::size_t> instructions = parse(program);
  std::array<std::size_t, kColors.size()> remaining{};
  for (const std::size_t color : instructions) {
    ++remaining[color];
  }
  const auto available = [&](std::size_t color) {
    return remaining[color] > 0;
  };

  std::uint64_t total = 0;
  std::size_t current = kColors.find('r');
  for (std::size_t moves = 0; moves < instructions.size(); ++moves) {
    const std::size_t next = std::ranges::max(
        std::views::iota(0uz, kColors.size()) | std::views::filter(available),
        {}, [&](std::size_t color) { return distance(current, color); });
    total += distance(current, next);
    --remaining[next];
    current = next;
  }
  return total;
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 2` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day02, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 16u);
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 2)), 11u);
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 3)), 30u);
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 4)), 35u);
}

TEST(Day02, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 5)), 32u);
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 6)), 33u);
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 7)), 55u);
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 8)), 103u);
}

TEST(Day02, IgnoresWhitespace) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 9)), 16u);
}

TEST(Day02, RejectsUnknownColors) {
  EXPECT_THROW(part1(aoc::read_test_input(kDay, 10)), std::invalid_argument);
}

}  // namespace
#endif
