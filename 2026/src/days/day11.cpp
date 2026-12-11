#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 11;

// The item number of the official North Pole hard copy of pi.
constexpr std::int64_t kPi = 2026;

enum class Operation {
  kAdd,       // acc = acc + X
  kSubtract,  // acc = X - acc
};

enum class Condition {
  kAlways,
  kLess,     // ... if acc < Y
  kGreater,  // ... if acc > Y
};

// An instruction of the logistics software.
struct Instruction {
  Operation operation;
  std::int64_t x;
  Condition condition = Condition::kAlways;
  std::int64_t y = 0;
};

// Lines like "acc = acc + 48 if acc < 460" or "acc = 1538 - acc".
Instruction parse_instruction(std::string_view line) {
  const std::vector<std::string_view> words = aoc::split_whitespace(line);
  const auto unknown = [&] {
    return std::invalid_argument(std::format("Unknown instruction {:?}", line));
  };
  if ((words.size() != 5 && words.size() != 9) || words[0] != "acc" ||
      words[1] != "=") {
    throw unknown();
  }
  Instruction instruction;
  if (words[2] == "acc" && words[3] == "+") {
    instruction = {.operation = Operation::kAdd,
                   .x = aoc::parse<std::int64_t>(words[4])};
  } else if (words[3] == "-" && words[4] == "acc") {
    instruction = {.operation = Operation::kSubtract,
                   .x = aoc::parse<std::int64_t>(words[2])};
  } else {
    throw unknown();
  }
  if (words.size() == 9) {
    if (words[5] != "if" || words[6] != "acc") {
      throw unknown();
    }
    if (words[7] == "<") {
      instruction.condition = Condition::kLess;
    } else if (words[7] == ">") {
      instruction.condition = Condition::kGreater;
    } else {
      throw unknown();
    }
    instruction.y = aoc::parse<std::int64_t>(words[8]);
  }
  return instruction;
}

// The logistics software, one instruction per line.
std::vector<Instruction> parse(std::string_view input) {
  std::vector<Instruction> program;
  for (const std::string_view line : aoc::lines(input)) {
    program.push_back(parse_instruction(line));
  }
  return program;
}

// Whether `instruction` runs when the accumulator holds `acc`.
bool runs(const Instruction& instruction, std::int64_t acc) {
  switch (instruction.condition) {
    case Condition::kAlways:
      return true;
    case Condition::kLess:
      return acc < instruction.y;
    case Condition::kGreater:
      return acc > instruction.y;
  }
  std::unreachable();
}

// Thrown for numbers too big for 64 bits.
std::overflow_error too_big() {
  return std::overflow_error("The numbers get too big for 64 bits");
}

// a + b and a - b. Throw std::overflow_error if that doesn't fit in T.
template <typename T>
T add(T a, T b) {
  T sum{};
  if (__builtin_add_overflow(a, b, &sum)) {
    throw too_big();
  }
  return sum;
}

template <typename T>
T subtract(T a, T b) {
  T difference{};
  if (__builtin_sub_overflow(a, b, &difference)) {
    throw too_big();
  }
  return difference;
}

// What `instruction` changes the accumulator to from `acc`, when it runs.
std::int64_t apply(const Instruction& instruction, std::int64_t acc) {
  return instruction.operation == Operation::kAdd
             ? add(acc, instruction.x)
             : subtract(instruction.x, acc);
}

// What the accumulator held if `instruction` ran and changed it to `acc`.
std::int64_t undo(const Instruction& instruction, std::int64_t acc) {
  return instruction.operation == Operation::kAdd
             ? subtract(acc, instruction.x)
             : subtract(instruction.x, acc);
}

// What the accumulator holds after `program` runs, starting from `acc`.
// Throws std::overflow_error if a value doesn't fit in 64 bits.
std::int64_t run(const std::vector<Instruction>& program, std::int64_t acc) {
  for (const Instruction& instruction : program) {
    if (runs(instruction, acc)) {
      acc = apply(instruction, acc);
    }
  }
  return acc;
}

// The location ID the software reports for pi.
std::int64_t part1(std::string_view input) { return run(parse(input), kPi); }

// How many integers a program changes into each value: a step function, with
// count[i] for the values from start[i - 1] to start[i] - 1, where start[-1]
// stands for minus infinity and start[start.size()] for infinity.
struct PreimageCounts {
  std::vector<std::int64_t> start;
  std::vector<std::uint64_t> count;

  std::uint64_t of(std::int64_t value) const {
    const auto above = std::ranges::upper_bound(start, value);
    return count[static_cast<std::size_t>(above - start.begin())];
  }
};

// The counts once `instruction` runs too, given those before it does: the
// values it doesn't run on stay, and those it runs on move. A value can then
// come from two values, one that stays and one that moves, so the counts can
// double, but they still only change at a few values.
PreimageCounts after(const Instruction& instruction,
                     const PreimageCounts& before) {
  // The values v where something the count depends on can change between
  // v - 1 and v: the counts before, and whether the instruction runs.
  std::vector<std::int64_t> sources = before.start;
  if (instruction.condition == Condition::kLess) {
    sources.push_back(instruction.y);
  } else if (instruction.condition == Condition::kGreater) {
    sources.push_back(add(instruction.y, std::int64_t{1}));
  }
  // So the count can change there, and where the instruction moves those
  // values: v - 1 and v move to consecutive values, in either order.
  std::vector<std::int64_t> changes;
  for (const std::int64_t source : sources) {
    changes.push_back(source);
    changes.push_back(apply(instruction, subtract(source, std::int64_t{1})));
    changes.push_back(apply(instruction, source));
  }
  std::ranges::sort(changes);
  const auto repeated = std::ranges::unique(changes);
  changes.erase(repeated.begin(), repeated.end());

  // The count of `value`: its own, unless the instruction moves it away, and
  // that of the value the instruction changes into it, if any.
  const auto count_of = [&](std::int64_t value) {
    std::uint64_t count = runs(instruction, value) ? 0 : before.of(value);
    if (const std::int64_t from = undo(instruction, value);
        runs(instruction, from)) {
      count = add(count, before.of(from));
    }
    return count;
  };
  // The count is the same for every value below the first change.
  PreimageCounts counts = {
      .start = {},
      .count = {count_of(
          changes.empty() ? 0 : subtract(changes.front(), std::int64_t{1}))}};
  for (const std::int64_t change : changes) {
    const std::uint64_t count = count_of(change);
    if (count != counts.count.back()) {
      counts.start.push_back(change);
      counts.count.push_back(count);
    }
  }
  return counts;
}

// How many integers `program` changes into `value`. Throws
// std::overflow_error if some of them, or the values on their way, don't fit
// in 64 bits.
std::uint64_t preimages(const std::vector<Instruction>& program,
                        std::int64_t value) {
  // Before any instruction runs, each value only comes from itself.
  PreimageCounts counts = {.start = {}, .count = {1}};
  for (const Instruction& instruction : program) {
    counts = after(instruction, counts);
  }
  return counts.of(value);
}

// How many location IDs the software, which really turns location IDs into
// item numbers, turns into pi's item number.
std::uint64_t part2(std::string_view input) {
  return preimages(parse(input), kPi);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 11` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <map>

#include <gtest/gtest.h>

namespace {

TEST(Day11, Part1) { EXPECT_EQ(part1(aoc::read_test_input(kDay)), 3545); }

TEST(Day11, Part2) { EXPECT_EQ(part2(aoc::read_test_input(kDay)), 40u); }

TEST(Day11, FindsTheExamplesLocations) {
  // Every location ID that produces pi is within 10000 of it.
  const std::vector<Instruction> program = parse(aoc::read_test_input(kDay));
  std::vector<std::int64_t> locations;
  for (std::int64_t location = -10000; location <= 10000; ++location) {
    if (run(program, location) == kPi) {
      locations.push_back(location);
    }
  }
  EXPECT_EQ(locations, (std::vector<std::int64_t>{
                           412, 415, 416, 421, 422, 423, 424, 429, 430, 433,
                           438, 441, 442, 447, 448, 449, 450, 455, 456, 459,
                           460, 463, 464, 469, 470, 471, 472, 477, 478, 481,
                           486, 489, 490, 495, 496, 497, 498, 503, 504, 507}));
}

TEST(Day11, CountsLikeRunningEveryLocation) {
  // The example's numbers add up to less than 23000, so every location ID
  // that produces a value up to 5000 is within 28000 of 0.
  const std::vector<Instruction> program = parse(aoc::read_test_input(kDay));
  std::map<std::int64_t, std::uint64_t> produced;
  for (std::int64_t location = -28000; location <= 28000; ++location) {
    ++produced[run(program, location)];
  }
  for (std::int64_t value = -100; value <= 5000; ++value) {
    EXPECT_EQ(preimages(program, value), produced[value]) << value;
  }
}

TEST(Day11, CountsLocationsAnywhere) {
  // Folding the values above 5 onto those below gives 2 of each.
  const std::vector<Instruction> fold = parse("acc = 10 - acc if acc > 5");
  EXPECT_EQ(preimages(fold, -1000), 2u);
  EXPECT_EQ(preimages(fold, 4), 2u);
  EXPECT_EQ(preimages(fold, 5), 1u);
  EXPECT_EQ(preimages(fold, 6), 0u);
  // Location -2031.
  EXPECT_EQ(preimages(parse("acc = -5 - acc"), kPi), 1u);
  // 0 stays, and nothing becomes 1.
  const std::vector<Instruction> shift = parse("acc = acc + 1 if acc > 0");
  EXPECT_EQ(preimages(shift, 0), 1u);
  EXPECT_EQ(preimages(shift, 1), 0u);
  EXPECT_EQ(preimages(shift, kPi), 1u);
}

TEST(Day11, RejectsLocationsTooFarFor64Bits) {
  // Location IDs from 2^63 on produce values from 1 on.
  EXPECT_THROW(
      preimages(parse("acc = acc + -9223372036854775807 if acc > 0"), 6),
      std::overflow_error);
}

TEST(Day11, RunsInstructionsLikeThePuzzle) {
  EXPECT_EQ(run(parse("acc = acc + -3"), 11), 8);
  EXPECT_EQ(run(parse("acc = acc + -3\nacc = 93 - acc"), 11), 85);
  // Only while the accumulator is less than 100.
  EXPECT_EQ(run(parse("acc = acc + 10 if acc < 100"), 90), 100);
  EXPECT_EQ(run(parse("acc = acc + 10 if acc < 100\n"
                      "acc = acc + 10 if acc < 100"),
                90),
            100);
  EXPECT_EQ(run(parse("acc = 7 - acc if acc > 5"), 6), 1);
  EXPECT_EQ(run(parse("acc = 7 - acc if acc > 5"), 5), 5);
}

TEST(Day11, RejectsAccumulatorsThatOverflow) {
  constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
  constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
  EXPECT_EQ(run(parse("acc = acc + 1"), kMax - 1), kMax);
  EXPECT_THROW(run(parse("acc = acc + 1"), kMax), std::overflow_error);
  EXPECT_EQ(run(parse("acc = -1 - acc"), kMin), kMax);
  EXPECT_THROW(run(parse("acc = 0 - acc"), kMin), std::overflow_error);
}

TEST(Day11, RejectsInvalidInstructions) {
  EXPECT_THROW(parse("acc = acc - 3"), std::invalid_argument);
  EXPECT_THROW(parse("acc = 3 + acc"), std::invalid_argument);
  EXPECT_THROW(parse("acc = acc + 3 if acc = 4"), std::invalid_argument);
  EXPECT_THROW(parse("acc = acc + 3 when acc < 4"), std::invalid_argument);
  EXPECT_THROW(parse("acc = acc + 3 if acc <"), std::invalid_argument);
  EXPECT_THROW(parse("acc = acc + x"), std::invalid_argument);
}

}  // namespace
#endif
