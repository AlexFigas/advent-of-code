#include "src/utils.h"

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

}  // namespace
