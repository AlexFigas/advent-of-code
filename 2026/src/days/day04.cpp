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

constexpr int kDay = 4;

// Colors a barcode can have, and what it shows where a color can't be read.
constexpr std::string_view kColors = "roygbv";
constexpr char kIllegible = '?';

// The barcodes of the list, one per line.
std::vector<std::string_view> parse(std::string_view input) {
  const std::vector<std::string_view> barcodes = aoc::split_whitespace(input);
  for (const std::string_view barcode : barcodes) {
    for (const char c : barcode) {
      if (c != kIllegible && !kColors.contains(c)) {
        throw std::invalid_argument(
            std::format("Unknown barcode character {:?}", c));
      }
    }
  }
  return barcodes;
}

// Whether a printer repeating `length` instructions can print `barcode`: all
// the positions printed by the same instruction must allow the same color.
bool printable(std::string_view barcode, std::size_t length) {
  // An instruction stays kIllegible while none of its positions is legible.
  std::string instructions(length, kIllegible);
  for (std::size_t i = 0; i < barcode.size(); ++i) {
    char& instruction = instructions[i % length];
    if (barcode[i] == kIllegible) {
      continue;
    }
    if (instruction == kIllegible) {
      instruction = barcode[i];
    } else if (instruction != barcode[i]) {
      return false;
    }
  }
  return true;
}

// Fewest instructions the printer needs to print `barcode`.
std::size_t fewest_instructions(std::string_view barcode) {
  // One instruction per position always works, so this stops.
  std::size_t length = 1;
  while (!printable(barcode, length)) {
    ++length;
  }
  return length;
}

// Fewest instructions needed to reprint every barcode, in total.
std::uint64_t part1(std::string_view input) {
  std::uint64_t total = 0;
  for (const std::string_view barcode : parse(input)) {
    total += fewest_instructions(barcode);
  }
  return total;
}

// Fewest instructions needed to reprint the list as what it really is: one
// long barcode, once its newlines are removed.
std::uint64_t part2(std::string_view input) {
  const std::string barcode =
      parse(input) | std::views::join | std::ranges::to<std::string>();
  return fewest_instructions(barcode);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 4` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day04, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 16u);
}

TEST(Day04, FewestInstructionsOfEachBarcode) {
  const std::string example = aoc::read_test_input(kDay, 1);
  std::vector<std::size_t> counts;
  for (const std::string_view barcode : parse(example)) {
    counts.push_back(fewest_instructions(barcode));
  }
  EXPECT_EQ(counts, (std::vector<std::size_t>{3, 2, 5, 4, 1, 1}));
}

TEST(Day04, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 2)), 16u);
}

TEST(Day04, RejectsUnknownCharacters) {
  EXPECT_THROW(part1(aoc::read_test_input(kDay, 3)), std::invalid_argument);
  EXPECT_THROW(part2(aoc::read_test_input(kDay, 3)), std::invalid_argument);
}

}  // namespace
#endif
