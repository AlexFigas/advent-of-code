#include <algorithm>
#include <cstdint>
#include <functional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 1;

using Id = std::uint64_t;

// Product of the first three IDs when sorted by how often they appear, with
// `compare` ordering the counts.
template <typename Compare>
std::uint64_t product_of_first_three(std::string_view input, Compare compare) {
  std::unordered_map<Id, int> counts;
  for (const std::string_view id : aoc::split_whitespace(input)) {
    ++counts[aoc::parse<Id>(id)];
  }

  std::vector<std::pair<Id, int>> by_count(counts.begin(), counts.end());
  std::ranges::sort(by_count, compare, &std::pair<Id, int>::second);
  if (by_count.size() < 3 ||
      (by_count.size() > 3 && by_count[2].second == by_count[3].second)) {
    throw std::runtime_error("The three IDs are not uniquely determined");
  }
  return by_count[0].first * by_count[1].first * by_count[2].first;
}

// Product of the three IDs that appear most often.
std::uint64_t part1(std::string_view input) {
  return product_of_first_three(input, std::ranges::greater());
}

// Product of the three IDs that appear least often.
std::uint64_t part2(std::string_view input) {
  return product_of_first_three(input, std::ranges::less());
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 1` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day01, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 186276u);
}

TEST(Day01, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 1)), 193050u);
}

TEST(Day01, RejectsTieForThirdPlace) {
  EXPECT_THROW(part1(aoc::read_test_input(kDay, 2)), std::runtime_error);
  EXPECT_THROW(part2(aoc::read_test_input(kDay, 2)), std::runtime_error);
}

}  // namespace
#endif
