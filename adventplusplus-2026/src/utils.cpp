#include "src/utils.h"

#include <cstdio>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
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
  return read_file(std::format("inputs/day{:02}_test.txt", day));
}

std::string read_test_input(int day, int n) {
  return read_file(std::format("inputs/day{:02}_test{}.txt", day, n));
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

}  // namespace
#endif
