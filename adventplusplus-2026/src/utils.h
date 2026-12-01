#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace aoc {

// Lets the solutions find their inputs (Bazel runfiles) when the binary is
// started directly instead of through `bazel run`. Call it first in main().
void init(const char* argv0);

// Puzzle input of `day`: inputs/dayNN.txt.
std::string read_input(int day);

// Example input of `day`: inputs/dayNN_test.txt.
std::string read_test_input(int day);

// Example input of one `part` of `day`, for days whose parts use different
// examples: inputs/dayNN_testP.txt.
std::string read_test_input_part(int day, int part);

// Lines of `text` without their "\n" or "\r\n" terminators.
std::vector<std::string_view> lines(std::string_view text);

// Words of `text`, separated by any amount of whitespace.
std::vector<std::string_view> split_whitespace(std::string_view text);

using Solution = void (*)();

// Makes `run` the solution of `day` for `bazel run //:aoc -- <day>`. Call it
// once per day, from a namespace-scope initializer in src/days/dayNN.cpp.
bool register_day(int day, Solution run);

// Runs the solution registered for `day`; returns false if there is none.
bool run_day(int day);

}  // namespace aoc
