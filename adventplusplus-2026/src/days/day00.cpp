#include <print>
#include <string>
#include <string_view>

#include "src/utils.h"

namespace {

constexpr int kDay = 0;

std::string part1(std::string_view input) {
  return std::string(aoc::split_whitespace(input).front());
}

std::string part2(std::string_view input) {
  return std::string(aoc::split_whitespace(input).back());
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 0` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day00, Part1) { EXPECT_EQ(part1(aoc::read_test_input(kDay)), "C++"); }

TEST(Day00, Part2) { EXPECT_EQ(part2(aoc::read_test_input(kDay)), "awesome"); }

}  // namespace
#endif
