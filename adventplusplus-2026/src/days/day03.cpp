#include <cstddef>
#include <cstdint>
#include <format>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 3;

// Rows of the map, where '#' is a tree and '.' is ground.
std::vector<std::string_view> parse(std::string_view input) {
  const std::vector<std::string_view> rows = aoc::lines(input);
  for (const std::string_view row : rows) {
    if (row.size() != rows.front().size()) {
      throw std::invalid_argument("The map is not rectangular");
    }
    const std::size_t col = row.find_first_not_of("#.");
    if (col != std::string_view::npos) {
      throw std::invalid_argument(
          std::format("Unknown map character {:?}", row[col]));
    }
  }
  return rows;
}

// Number of squares with a tree at each of their corners. Only grid-aligned
// squares count unless `rotated`.
std::uint64_t count_squares(std::string_view input, bool rotated) {
  const std::vector<std::string_view> map = parse(input);
  const auto tree = [&](std::ptrdiff_t row, std::ptrdiff_t col) {
    return row >= 0 && row < std::ssize(map) && col >= 0 &&
           col < std::ssize(map[row]) && map[row][col] == '#';
  };

  std::vector<std::pair<std::ptrdiff_t, std::ptrdiff_t>> trees;
  for (std::ptrdiff_t row = 0; row < std::ssize(map); ++row) {
    for (std::ptrdiff_t col = 0; col < std::ssize(map[row]); ++col) {
      if (tree(row, col)) {
        trees.emplace_back(row, col);
      }
    }
  }

  // Going clockwise around a square, exactly one of its sides points right
  // and not up, and it's only horizontal for grid-aligned squares. Count each
  // square once, from that side.
  std::uint64_t squares = 0;
  for (const auto [row1, col1] : trees) {
    for (const auto [row2, col2] : trees) {
      const std::ptrdiff_t down = row2 - row1;
      const std::ptrdiff_t right = col2 - col1;
      if (right <= 0 || down < 0 || (!rotated && down != 0)) {
        continue;
      }
      // The other two corners are a quarter turn clockwise from these.
      if (tree(row2 + right, col2 - down) && tree(row1 + right, col1 - down)) {
        ++squares;
      }
    }
  }
  return squares;
}

std::uint64_t part1(std::string_view input) {
  return count_squares(input, /*rotated=*/false);
}

std::uint64_t part2(std::string_view input) {
  return count_squares(input, /*rotated=*/true);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 3` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day03, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input_part(kDay, 1)), 5u);
}

TEST(Day03, Part1MapsWithOneSquare) {
  EXPECT_EQ(part1("#...#\n"
                  ".....\n"
                  ".....\n"
                  ".....\n"
                  "#...#\n"),
            1u);
  EXPECT_EQ(part1(".#..#\n"
                  ".....\n"
                  ".....\n"
                  ".#..#\n"
                  ".....\n"),
            1u);
  EXPECT_EQ(part1(".....\n"
                  ".....\n"
                  ".##..\n"
                  ".##..\n"
                  ".....\n"),
            1u);
  // Its tilted squares don't count.
  EXPECT_EQ(part1("#.###\n"
                  ".##.#\n"
                  "##.##\n"
                  ".#.#.\n"
                  ".##.#\n"),
            1u);
}

TEST(Day03, Part1MapsWithTwoSquares) {
  EXPECT_EQ(part1("#..#\n"
                  ".##.\n"
                  ".##.\n"
                  "#..#\n"),
            2u);
  EXPECT_EQ(part1("#...#\n"
                  ".....\n"
                  "..#.#\n"
                  ".....\n"
                  "#.#.#\n"),
            2u);
  EXPECT_EQ(part1("#...#..\n"
                  ".......\n"
                  "..#...#\n"
                  ".......\n"
                  "#...#..\n"
                  ".......\n"
                  "..#...#\n"),
            2u);
  EXPECT_EQ(part1(".##..\n"
                  ".##.#\n"
                  ".....\n"
                  "#.##.\n"
                  "..##.\n"),
            2u);
}

TEST(Day03, Part1MapFullOfTrees) {
  EXPECT_EQ(part1("#####\n"
                  "#####\n"
                  "#####\n"
                  "#####\n"
                  "#####\n"),
            30u);
}

TEST(Day03, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input_part(kDay, 2)), 6u);
}

TEST(Day03, Part2MapsWithOneSquare) {
  EXPECT_EQ(part2("#...#\n"
                  ".....\n"
                  ".....\n"
                  ".....\n"
                  "#...#\n"),
            1u);
  EXPECT_EQ(part2(".#...\n"
                  "....#\n"
                  ".....\n"
                  "#....\n"
                  "...#.\n"),
            1u);
  EXPECT_EQ(part2("..#..\n"
                  ".....\n"
                  "#...#\n"
                  ".....\n"
                  "..#..\n"),
            1u);
  EXPECT_EQ(part2("....#..\n"
                  ".......\n"
                  "#......\n"
                  ".......\n"
                  "......#\n"
                  ".......\n"
                  "..#....\n"),
            1u);
}

TEST(Day03, Part2MoreExamples) {
  EXPECT_EQ(part2("..#....\n"
                  "....#..\n"
                  ".#....#\n"
                  "...#...\n"
                  "#....#.\n"
                  "..#....\n"
                  "....#..\n"),
            6u);
  // Now its tilted squares count too.
  EXPECT_EQ(part2("#.###\n"
                  ".##.#\n"
                  "##.##\n"
                  ".#.#.\n"
                  ".##.#\n"),
            5u);
  EXPECT_EQ(part2("#######\n"
                  "#######\n"
                  "#######\n"
                  "#######\n"
                  "#######\n"
                  "#######\n"
                  "#######\n"),
            196u);
}

TEST(Day03, RejectsInvalidMaps) {
  EXPECT_THROW(part1("#.#\n##\n"), std::invalid_argument);
  EXPECT_THROW(part1("#.#\n#T#\n"), std::invalid_argument);
}

}  // namespace
#endif
