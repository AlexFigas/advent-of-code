#include <algorithm>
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

constexpr int kDay = 8;

// The seed, and where the password is once it's extended.
struct Parameters {
  std::string_view seed;
  // The password's first letter, counting from 1.
  std::uint64_t start;
  // How many letters the password has.
  std::uint64_t length;
};

// What the recent change to the security protocol adds to the password start.
constexpr std::uint64_t kStartChange = 100'000'000'000'000;

// What follows `label` on `line`.
std::string_view value(std::string_view line, std::string_view label) {
  if (!line.starts_with(label)) {
    throw std::invalid_argument(
        std::format("Expected {:?} to start with {:?}", line, label));
  }
  return line.substr(label.size());
}

// Lines like "Seed: abcde", "Password start: 60" and "Password length: 8".
Parameters parse(std::string_view input) {
  const std::vector<std::string_view> lines = aoc::lines(input);
  if (lines.size() != 3) {
    throw std::invalid_argument(
        std::format("Expected 3 lines, not {}", lines.size()));
  }
  const Parameters parameters = {
      .seed = value(lines[0], "Seed: "),
      .start = aoc::parse<std::uint64_t>(value(lines[1], "Password start: ")),
      .length = aoc::parse<std::uint64_t>(value(lines[2], "Password length: ")),
  };
  constexpr std::string_view kLetters =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
  if (parameters.seed.empty() ||
      parameters.seed.find_first_not_of(kLetters) != std::string_view::npos) {
    throw std::invalid_argument(
        std::format("The seed {:?} isn't letters", parameters.seed));
  }
  if (parameters.start == 0) {
    throw std::invalid_argument("Letters are counted from 1");
  }
  return parameters;
}

// Thrown for letters too far into the extended seed to find.
std::overflow_error too_far() {
  return std::overflow_error("That letter is too far into the extended seed");
}

// a + b. Throws std::overflow_error if that doesn't fit.
std::uint64_t add(std::uint64_t a, std::uint64_t b) {
  std::uint64_t sum = 0;
  if (__builtin_add_overflow(a, b, &sum)) {
    throw too_far();
  }
  return sum;
}

// How many letters steps 1 to `steps` append to the seed, together.
std::uint64_t appended_by(std::uint64_t steps) {
  return steps * (steps + 1) / 2;
}

// The most steps appended_by() counts the letters of without overflowing.
constexpr std::uint64_t kMaxSteps = (std::uint64_t{1} << 32) - 1;

// The step that appends the letter `index` letters after the seed, counting
// from 0: the first step after which more than `index` letters are appended.
std::uint64_t step_appending(std::uint64_t index) {
  if (index >= appended_by(kMaxSteps)) {
    throw too_far();
  }
  const auto steps = std::views::iota(std::uint64_t{1}, kMaxSteps + 1);
  return *std::ranges::partition_point(
      steps, [&](std::uint64_t step) { return appended_by(step) <= index; });
}

// The letter at `index`, counting from 0, once `seed` is extended far enough.
// Every letter a step appends is a copy of an earlier one, so this follows the
// copies back to the seed instead of extending it.
char letter_at(std::string_view seed, std::uint64_t index) {
  while (index >= seed.size()) {
    const std::uint64_t step = step_appending(index - seed.size());
    // Step N copies the letters from index N - 1 to 2N - 2 to the end, in
    // reverse order: the first letter it appends is a copy of the one at
    // 2N - 2, the next one of the one at 2N - 3, and so on.
    const std::uint64_t before = seed.size() + appended_by(step - 1);
    const std::uint64_t first_copied = 2 * step - 2;
    if (first_copied >= before) {
      throw std::invalid_argument(
          std::format("The seed {:?} is too short: step {} has nothing to copy",
                      seed, step));
    }
    index = first_copied - (index - before);
  }
  return seed[index];
}

// The `length` letters from the `start`th one, counting from 1, once `seed` is
// extended far enough.
std::string password(std::string_view seed, std::uint64_t start,
                     std::uint64_t length) {
  const std::uint64_t end = add(start - 1, length);
  std::string letters;
  for (std::uint64_t index = start - 1; index < end; ++index) {
    letters += letter_at(seed, index);
  }
  return letters;
}

std::string part1(std::string_view input) {
  const Parameters parameters = parse(input);
  return password(parameters.seed, parameters.start, parameters.length);
}

std::string part2(std::string_view input) {
  const Parameters parameters = parse(input);
  return password(parameters.seed, add(parameters.start, kStartChange),
                  parameters.length);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 8` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day08, Part1) { EXPECT_EQ(part1(aoc::read_test_input(kDay)), "dceacbed"); }

TEST(Day08, Part2) { EXPECT_EQ(part2(aoc::read_test_input(kDay)), "edebcaac"); }

TEST(Day08, ExtendsTheSeedLikeTheExample) {
  // Every letter of the example after step 11.
  EXPECT_EQ(password("abcde", 1, 71),
            "abcdeacbedccaedebcaecdebcaaccdebcdeaccdebbedeaccdeacbedeaccdceacbe"
            "deacc");
}

TEST(Day08, RejectsSeedsTooShortToExtend) {
  // Step 1 makes "aa", but step 2 needs 2 letters from the 2nd one.
  EXPECT_EQ(part1("Seed: a\nPassword start: 2\nPassword length: 1"), "a");
  EXPECT_THROW(part1("Seed: a\nPassword start: 3\nPassword length: 1"),
               std::invalid_argument);
}

TEST(Day08, RejectsLettersTooFarToFind) {
  // More than 2^63 letters after the seed.
  EXPECT_THROW(part1("Seed: abcde\nPassword start: 10000000000000000000\n"
                     "Password length: 1"),
               std::overflow_error);
  // Past 2^64.
  EXPECT_THROW(part1("Seed: abcde\nPassword start: 18446744073709551615\n"
                     "Password length: 2"),
               std::overflow_error);
  EXPECT_THROW(part2("Seed: abcde\nPassword start: 18446744073709551615\n"
                     "Password length: 1"),
               std::overflow_error);
}

TEST(Day08, RejectsInvalidParameters) {
  EXPECT_THROW(parse("Seed: abcde\nPassword start: 60"), std::invalid_argument);
  EXPECT_THROW(parse("Seed: abc1e\nPassword start: 60\nPassword length: 8"),
               std::invalid_argument);
  EXPECT_THROW(parse("Seed: \nPassword start: 60\nPassword length: 8"),
               std::invalid_argument);
  EXPECT_THROW(parse("Seed: abcde\nPassword end: 60\nPassword length: 8"),
               std::invalid_argument);
  EXPECT_THROW(parse("Seed: abcde\nPassword start: 0\nPassword length: 8"),
               std::invalid_argument);
  EXPECT_THROW(parse("Seed: abcde\nPassword start: 60\nPassword length: -8"),
               std::invalid_argument);
}

}  // namespace
#endif
