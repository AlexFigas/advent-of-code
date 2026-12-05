#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 5;

// What the microwave's screen displays.
using Value = std::uint64_t;

// The most the screen can display in Part 2: four digits.
constexpr Value kFourDigits = 9999;

// Enough presses to reach every value a screen with a limit can display.
constexpr int kAnyNumberOfPresses = std::numeric_limits<int>::max();

enum class Kind {
  kAppend,     // [A]
  kMultiply,   // [*A]
  kDivide,     // [/A]
  kReplace,    // [A->B]
  kOctal,      // [oct]
  kBackspace,  // [bksp]
};

struct Button {
  Kind kind;
  // A of [A] and [A->B], as written.
  std::string digits = {};
  // B of [A->B], as written.
  std::string replacement = {};
  // A of [*A] and [/A].
  Value operand = 0;
};

bool is_digits(std::string_view text) {
  return !text.empty() &&
         text.find_first_not_of("0123456789") == std::string_view::npos;
}

Button parse_button(std::string_view word) {
  if (word.size() >= 2 && word.starts_with('[') && word.ends_with(']')) {
    const std::string_view label = word.substr(1, word.size() - 2);
    if (label == "oct") {
      return {.kind = Kind::kOctal};
    }
    if (label == "bksp") {
      return {.kind = Kind::kBackspace};
    }
    if (label.starts_with('*')) {
      return {.kind = Kind::kMultiply,
              .operand = aoc::parse<Value>(label.substr(1))};
    }
    if (label.starts_with('/')) {
      const Value divisor = aoc::parse<Value>(label.substr(1));
      if (divisor == 0) {
        throw std::invalid_argument("Can't divide by 0");
      }
      return {.kind = Kind::kDivide, .operand = divisor};
    }
    if (const std::size_t arrow = label.find("->");
        arrow != std::string_view::npos) {
      const std::string_view from = label.substr(0, arrow);
      const std::string_view to = label.substr(arrow + 2);
      if (is_digits(from) && is_digits(to)) {
        return {.kind = Kind::kReplace,
                .digits = std::string(from),
                .replacement = std::string(to)};
      }
    } else if (is_digits(label)) {
      return {.kind = Kind::kAppend, .digits = std::string(label)};
    }
  }
  throw std::invalid_argument(std::format("Unknown button {:?}", word));
}

// The microwave's buttons, separated by whitespace.
std::vector<Button> parse(std::string_view input) {
  std::vector<Button> buttons;
  for (const std::string_view word : aoc::split_whitespace(input)) {
    buttons.push_back(parse_button(word));
  }
  return buttons;
}

// The number written with `digits`, unless it's more than `max`. Leading
// zeros go away, like the 0 that [A] replaces.
std::optional<Value> read_digits(std::string_view digits, Value max) {
  Value value = 0;
  const std::from_chars_result read =
      std::from_chars(digits.data(), digits.data() + digits.size(), value);
  if (read.ec != std::errc() || value > max) {
    return std::nullopt;
  }
  return value;
}

// `text` with every `from` replaced with `to`, from left to right.
std::string replace_all(std::string text, std::string_view from,
                        std::string_view to) {
  for (std::size_t i = text.find(from); i != std::string::npos;
       i = text.find(from, i + to.size())) {
    text.replace(i, from.size(), to);
  }
  return text;
}

// What pressing `button` turns `value` into, unless that's more than `max`.
std::optional<Value> after_press(const Button& button, Value value, Value max) {
  switch (button.kind) {
    case Kind::kAppend:
      return read_digits(std::format("{}{}", value, button.digits), max);
    case Kind::kMultiply:
      if (button.operand != 0 && value > max / button.operand) {
        return std::nullopt;
      }
      return value * button.operand;
    case Kind::kDivide:
      return value / button.operand;
    case Kind::kReplace:
      return read_digits(replace_all(std::format("{}", value), button.digits,
                                     button.replacement),
                         max);
    case Kind::kOctal:
      return read_digits(std::format("{:o}", value), max);
    case Kind::kBackspace:
      return value / 10;
  }
  std::unreachable();
}

// What the screen displays once `button` is pressed while it displays `value`.
// If it can display at most `limit`, a button that would make it display more
// does nothing. Without a limit, a value too large for Value is an error.
Value press(const Button& button, Value value, std::optional<Value> limit) {
  if (const std::optional<Value> pressed = after_press(
          button, value, limit.value_or(std::numeric_limits<Value>::max()))) {
    return *pressed;
  }
  if (!limit) {
    throw std::overflow_error(
        std::format("Pressing a button on {} overflows", value));
  }
  return value;
}

// Every value the screen can display after at most `presses` presses, if it
// displays at most `limit`.
std::unordered_set<Value> reachable(const std::vector<Button>& buttons,
                                    int presses, std::optional<Value> limit) {
  std::unordered_set<Value> seen = {0};
  // The values that take `pressed` presses to reach, and no fewer.
  std::vector<Value> newest = {0};
  for (int pressed = 0; pressed < presses && !newest.empty(); ++pressed) {
    std::vector<Value> next;
    for (const Value value : newest) {
      for (const Button& button : buttons) {
        const Value shown = press(button, value, limit);
        if (seen.insert(shown).second) {
          next.push_back(shown);
        }
      }
    }
    newest = std::move(next);
  }
  return seen;
}

Value sum(const std::unordered_set<Value>& values) {
  Value total = 0;
  for (const Value value : values) {
    total += value;
  }
  return total;
}

Value part1(std::string_view input) {
  return sum(reachable(parse(input), 3, /*limit=*/std::nullopt));
}

Value part2(std::string_view input) {
  return sum(reachable(parse(input), kAnyNumberOfPresses, kFourDigits));
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 5` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using ::testing::UnorderedElementsAreArray;

// What the screen displays after each of `buttons`, pressed from `value`.
std::vector<Value> press_all(std::string_view buttons, Value value,
                             std::optional<Value> limit = std::nullopt) {
  std::vector<Value> values;
  for (const Button& button : parse(buttons)) {
    value = press(button, value, limit);
    values.push_back(value);
  }
  return values;
}

TEST(Day05, Buttons) {
  EXPECT_EQ(press_all("[3] [3]", 0), (std::vector<Value>{3, 33}));
  EXPECT_EQ(press_all("[*11]", 0), (std::vector<Value>{0}));
  EXPECT_EQ(press_all("[*11]", 123), (std::vector<Value>{1353}));
  EXPECT_EQ(press_all("[/7] [/7]", 118), (std::vector<Value>{16, 2}));
  EXPECT_EQ(press_all("[1->8]", 101), (std::vector<Value>{808}));
  EXPECT_EQ(press_all("[0->8]", 0), (std::vector<Value>{8}));
  EXPECT_EQ(press_all("[oct] [oct]", 123), (std::vector<Value>{173, 255}));
  EXPECT_EQ(press_all("[bksp] [bksp] [bksp]", 26),
            (std::vector<Value>{2, 0, 0}));
}

TEST(Day05, ButtonsThatWouldExceedFourDigitsDoNothing) {
  EXPECT_EQ(press_all("[*2] [*2]", 4096, kFourDigits),
            (std::vector<Value>{8192, 8192}));
  EXPECT_EQ(press_all("[9] [oct] [1->99]", 1001, kFourDigits),
            (std::vector<Value>{1001, 1751, 1751}));
}

TEST(Day05, OverflowingWithoutALimitIsAnError) {
  EXPECT_THROW(press_all("[*2]", std::numeric_limits<Value>::max()),
               std::overflow_error);
  EXPECT_THROW(press_all("[9]", std::numeric_limits<Value>::max()),
               std::overflow_error);
}

TEST(Day05, ReachableInThreePresses) {
  EXPECT_THAT(reachable(parse(aoc::read_test_input(kDay, 1)), 3, std::nullopt),
              UnorderedElementsAreArray<Value>(
                  {0,  1,  2,  4,  5,   8,   9,   11,  13,  36,  40,
                   49, 81, 89, 99, 119, 121, 143, 729, 819, 891, 999}));
}

TEST(Day05, Part1) { EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 4268u); }

TEST(Day05, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 1)), 35332647u);
}

TEST(Day05, RejectsUnknownButtons) {
  EXPECT_THROW(part1(aoc::read_test_input(kDay, 2)), std::invalid_argument);
  EXPECT_THROW(parse("[/0]"), std::invalid_argument);
}

}  // namespace
#endif
