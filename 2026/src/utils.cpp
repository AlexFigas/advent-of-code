#include "src/utils.h"

#include <cstdio>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "rules_cc/cc/runfiles/runfiles.h"

namespace aoc {
namespace {

using ::rules_cc::cc::runfiles::Runfiles;

std::string& program_path() {
  static std::string path;
  return path;
}

const Runfiles& runfiles() {
  static const std::unique_ptr<const Runfiles> instance = [] {
    std::string error;
    const Runfiles* runfiles =
        std::getenv("TEST_SRCDIR") != nullptr
            ? Runfiles::CreateForTest(BAZEL_CURRENT_REPOSITORY, &error)
            : Runfiles::Create(program_path(), BAZEL_CURRENT_REPOSITORY,
                               &error);
    if (runfiles == nullptr) {
      throw std::runtime_error("Failed to locate the runfiles: " + error);
    }
    return std::unique_ptr<const Runfiles>(runfiles);
  }();
  return *instance;
}

std::string read_file(const std::string& path) {
  std::ifstream file(runfiles().Rlocation("_main/" + path), std::ios::binary);
  if (!file) {
    throw std::runtime_error("Failed to read " + path);
  }
  return {std::istreambuf_iterator<char>(file),
          std::istreambuf_iterator<char>()};
}

std::map<int, Solution>& solutions() {
  static std::map<int, Solution> solutions;
  return solutions;
}

}  // namespace

void init(const char* argv0) { program_path() = argv0; }

std::string read_input(int day) {
  return read_file(std::format("inputs/day{:02}.txt", day));
}

std::string read_test_input(int day) {
  return read_file(std::format("examples/day{:02}.txt", day));
}

std::string read_test_input(int day, int n) {
  return read_file(std::format("examples/day{:02}_{}.txt", day, n));
}

std::vector<std::string_view> lines(std::string_view text) {
  std::vector<std::string_view> result;
  while (!text.empty()) {
    const std::size_t newline = text.find('\n');
    if (newline == std::string_view::npos) {
      result.push_back(text);
      break;
    }
    std::string_view line = text.substr(0, newline);
    if (line.ends_with('\r')) {
      line.remove_suffix(1);
    }
    result.push_back(line);
    text.remove_prefix(newline + 1);
  }
  return result;
}

std::vector<std::string_view> split_whitespace(std::string_view text) {
  constexpr std::string_view kWhitespace = " \t\n\v\f\r";
  std::vector<std::string_view> words;
  std::size_t start = text.find_first_not_of(kWhitespace);
  while (start != std::string_view::npos) {
    const std::size_t end = text.find_first_of(kWhitespace, start);
    words.push_back(text.substr(start, end - start));
    start = text.find_first_not_of(kWhitespace, end);
  }
  return words;
}

std::vector<std::string_view> split(std::string_view text,
                                    std::string_view delimiter) {
  if (delimiter.empty()) {
    throw std::invalid_argument("Can't split at an empty delimiter");
  }
  std::vector<std::string_view> parts;
  for (std::size_t at = text.find(delimiter); at != std::string_view::npos;
       at = text.find(delimiter)) {
    parts.push_back(text.substr(0, at));
    text.remove_prefix(at + delimiter.size());
  }
  parts.push_back(text);
  return parts;
}

bool consists_of(std::string_view text, std::string_view characters) {
  return !text.empty() &&
         text.find_first_not_of(characters) == std::string_view::npos;
}

std::vector<std::vector<std::string_view>> paragraphs(std::string_view text) {
  std::vector<std::vector<std::string_view>> result;
  bool in_paragraph = false;
  for (const std::string_view line : lines(text)) {
    if (line.empty()) {
      in_paragraph = false;
      continue;
    }
    if (!in_paragraph) {
      result.emplace_back();
      in_paragraph = true;
    }
    result.back().push_back(line);
  }
  return result;
}

void check_grid(const std::vector<std::string_view>& grid,
                std::string_view tiles) {
  for (std::size_t row = 0; row < grid.size(); ++row) {
    if (grid[row].size() != grid.front().size()) {
      throw std::invalid_argument(
          std::format("Row {} is {} long, not {} like the first one", row + 1,
                      grid[row].size(), grid.front().size()));
    }
    if (const std::size_t col = grid[row].find_first_not_of(tiles);
        col != std::string_view::npos) {
      throw std::invalid_argument(
          std::format("Unknown tile {:?} in row {}", grid[row][col], row + 1));
    }
  }
}

std::optional<std::size_t> next_tile(std::size_t width, std::size_t height,
                                     std::size_t tile, Direction direction) {
  const std::size_t row = tile / width;
  const std::size_t col = tile % width;
  switch (direction) {
    case Direction::kUp:
      return row > 0 ? std::optional(tile - width) : std::nullopt;
    case Direction::kDown:
      return row + 1 < height ? std::optional(tile + width) : std::nullopt;
    case Direction::kLeft:
      return col > 0 ? std::optional(tile - 1) : std::nullopt;
    case Direction::kRight:
      return col + 1 < width ? std::optional(tile + 1) : std::nullopt;
  }
  std::unreachable();
}

bool register_day(int day, Solution run) {
  if (!solutions().emplace(day, run).second) {
    std::println(stderr, "Day {} is registered more than once", day);
    std::abort();
  }
  return true;
}

bool run_day(int day) {
  const auto it = solutions().find(day);
  if (it == solutions().end()) {
    return false;
  }
  it->second();
  return true;
}

}  // namespace aoc

#ifdef AOC_TEST
#include <cstdint>
#include <limits>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;

TEST(Lines, SplitsOnLfAndCrLf) {
  EXPECT_THAT(aoc::lines("a\nb\r\nc"), ElementsAre("a", "b", "c"));
}

TEST(Lines, IgnoresFinalTerminator) {
  EXPECT_THAT(aoc::lines("a\n\nb\n"), ElementsAre("a", "", "b"));
  EXPECT_THAT(aoc::lines("a\r\n"), ElementsAre("a"));
  EXPECT_THAT(aoc::lines(""), IsEmpty());
}

TEST(SplitWhitespace, SkipsRunsOfWhitespace) {
  EXPECT_THAT(aoc::split_whitespace("  C++ is\t\tawesome\r\n"),
              ElementsAre("C++", "is", "awesome"));
  EXPECT_THAT(aoc::split_whitespace(" \n "), IsEmpty());
}

TEST(Parse, AcceptsOnlyWholeNumbersThatFit) {
  EXPECT_EQ(aoc::parse<int>("-42"), -42);
  EXPECT_THROW(aoc::parse<int>("42x"), std::invalid_argument);
  EXPECT_THROW(aoc::parse<int>(""), std::invalid_argument);
  EXPECT_THROW(aoc::parse<std::uint8_t>("256"), std::invalid_argument);
}

TEST(Split, KeepsEmptyParts) {
  EXPECT_THAT(aoc::split("5-7,6,2", ","), ElementsAre("5-7", "6", "2"));
  EXPECT_THAT(aoc::split("1->8", "->"), ElementsAre("1", "8"));
  EXPECT_THAT(aoc::split(",a,,", ","), ElementsAre("", "a", "", ""));
  EXPECT_THAT(aoc::split("", ","), ElementsAre(""));
  EXPECT_THROW(aoc::split("a", ""), std::invalid_argument);
}

TEST(ConsistsOf, NeedsSomeCharactersAndOnlyThose) {
  EXPECT_TRUE(aoc::consists_of("2026", "0123456789"));
  EXPECT_FALSE(aoc::consists_of("20x6", "0123456789"));
  EXPECT_FALSE(aoc::consists_of("", "0123456789"));
}

TEST(Paragraphs, SkipsAnyNumberOfEmptyLines) {
  EXPECT_THAT(
      aoc::paragraphs("\na\nb\n\n\nc\r\n\r\nd\n"),
      ElementsAre(ElementsAre("a", "b"), ElementsAre("c"), ElementsAre("d")));
  EXPECT_THAT(aoc::paragraphs("\n\n"), IsEmpty());
}

TEST(CheckedArithmetic, RejectsResultsThatDontFit) {
  constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
  constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
  EXPECT_EQ(aoc::checked_add(kMax - 1, std::int64_t{1}), kMax);
  EXPECT_THROW(aoc::checked_add(kMax, std::int64_t{1}), std::overflow_error);
  EXPECT_EQ(aoc::checked_subtract(std::int64_t{-1}, kMax), kMin);
  EXPECT_THROW(aoc::checked_subtract(std::int64_t{0}, kMin),
               std::overflow_error);
  EXPECT_THROW(aoc::checked_subtract(std::uint64_t{0}, std::uint64_t{1}),
               std::overflow_error);
  EXPECT_EQ(aoc::checked_multiply(std::int64_t{-3}, std::int64_t{7}), -21);
  EXPECT_THROW(aoc::checked_multiply(kMax / 2 + 1, std::int64_t{2}),
               std::overflow_error);
}

TEST(Point, AddsSubtractsScalesAndFormats) {
  EXPECT_EQ((aoc::Point{1, 2} + aoc::Point{3, -4}), (aoc::Point{4, -2}));
  EXPECT_EQ((aoc::Point{1, 2} - aoc::Point{3, -4}), (aoc::Point{-2, 6}));
  EXPECT_EQ((3 * aoc::Point{1, -2}), (aoc::Point{3, -6}));
  EXPECT_EQ(std::format("{}", aoc::Point{-12, 22}), "-12,22");
}

TEST(CheckGrid, AcceptsOnlyRectanglesOfTheTiles) {
  EXPECT_NO_THROW(aoc::check_grid({"#..", "..#"}, "#."));
  EXPECT_NO_THROW(aoc::check_grid({}, "#."));
  EXPECT_THROW(aoc::check_grid({"#..", ".#"}, "#."), std::invalid_argument);
  EXPECT_THROW(aoc::check_grid({"#..", "..x"}, "#."), std::invalid_argument);
}

TEST(NextTile, StopsAtTheEdges) {
  // 0 1 2
  // 3 4 5
  using enum aoc::Direction;
  EXPECT_EQ(aoc::next_tile(3, 2, 4, kUp), 1u);
  EXPECT_EQ(aoc::next_tile(3, 2, 1, kDown), 4u);
  EXPECT_EQ(aoc::next_tile(3, 2, 4, kLeft), 3u);
  EXPECT_EQ(aoc::next_tile(3, 2, 4, kRight), 5u);
  EXPECT_EQ(aoc::next_tile(3, 2, 2, kUp), std::nullopt);
  EXPECT_EQ(aoc::next_tile(3, 2, 4, kDown), std::nullopt);
  EXPECT_EQ(aoc::next_tile(3, 2, 3, kLeft), std::nullopt);
  EXPECT_EQ(aoc::next_tile(3, 2, 2, kRight), std::nullopt);
}

TEST(Bfs, CountsStepsFromTheNearestStart) {
  // 0 - 1 - 2 - 3 - 4, and 5 on its own.
  const auto line = [](std::size_t node, auto visit) {
    if (node > 0 && node < 5) {
      visit(node - 1);
    }
    if (node < 4) {
      visit(node + 1);
    }
  };
  EXPECT_THAT(aoc::bfs(6, {0, 4}, line),
              ElementsAre(0, 1, 2, 1, 0, aoc::kUnreachable));
}

TEST(GridBfs, StepsOnlyOntoWalkableTiles) {
  const std::vector<std::string_view> grid = {"..#", "#..", "..."};
  EXPECT_THAT(
      aoc::grid_bfs(grid, {0}, [](char tile) { return tile == '.'; }),
      ElementsAre(0, 1, aoc::kUnreachable, aoc::kUnreachable, 2, 3, 4, 3, 4));
}

}  // namespace
#endif
