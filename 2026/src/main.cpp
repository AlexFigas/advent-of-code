#include <charconv>
#include <cstdio>
#include <exception>
#include <optional>
#include <print>
#include <string_view>
#include <system_error>

#include "src/utils.h"

namespace {

// Day given as the first argument; day 0 when there is none.
std::optional<int> parse_day(int argc, char* argv[]) {
  if (argc < 2) {
    return 0;
  }
  const std::string_view arg = argv[1];
  int day = 0;
  const auto [end, ec] =
      std::from_chars(arg.data(), arg.data() + arg.size(), day);
  if (ec != std::errc() || end != arg.data() + arg.size()) {
    return std::nullopt;
  }
  return day;
}

}  // namespace

int main(int argc, char* argv[]) {
  aoc::init(argv[0]);

  const std::optional<int> day = parse_day(argc, argv);
  try {
    if (day && aoc::run_day(*day)) {
      return 0;
    }
  } catch (const std::exception& e) {
    std::println(stderr, "Error: {}", e.what());
    return 1;
  }
  std::println(stderr, "Usage: bazel run //:aoc -- <day>");
  return 1;
}
