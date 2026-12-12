#pragma once

#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace aoc {

// Lets the solutions find their inputs (Bazel runfiles) when the binary is
// started directly instead of through `bazel run`. Call it first in main().
void init(const char* argv0);

// Puzzle input of `day`: inputs/dayNN.txt.
std::string read_input(int day);

// Test input of `day`, when it has just one: examples/dayNN.txt.
std::string read_test_input(int day);

// Test input `n` of `day`, when it has several: examples/dayNN_N.txt.
std::string read_test_input(int day, int n);

// Lines of `text` without their "\n" or "\r\n" terminators.
std::vector<std::string_view> lines(std::string_view text);

// Words of `text`, separated by any amount of whitespace.
std::vector<std::string_view> split_whitespace(std::string_view text);

// Parts of `text` between each `delimiter`, like Python's str.split: "a,,b"
// split at "," is "a", "" and "b".
std::vector<std::string_view> split(std::string_view text,
                                    std::string_view delimiter);

// Whether `text` isn't empty and is made only of characters in `characters`.
bool consists_of(std::string_view text, std::string_view characters);

// Runs of consecutive lines of `text` that aren't empty, separated by empty
// lines.
std::vector<std::vector<std::string_view>> paragraphs(std::string_view text);

// `text` as a number, like Rust's str::parse. Throws std::invalid_argument
// unless all of `text` is a number that fits in T.
template <typename T>
T parse(std::string_view text) {
  T value{};
  const char* const end = text.data() + text.size();
  const auto [ptr, ec] = std::from_chars(text.data(), end, value);
  if (ec != std::errc() || ptr != end) {
    throw std::invalid_argument(std::format("Not a valid number: \"{}\"", text));
  }
  return value;
}

// a + b, a - b and a * b. Throw std::overflow_error if that doesn't fit in T.
template <std::integral T>
T checked_add(T a, T b) {
  T sum{};
  if (__builtin_add_overflow(a, b, &sum)) {
    throw std::overflow_error(std::format("{} + {} overflows", a, b));
  }
  return sum;
}

template <std::integral T>
T checked_subtract(T a, T b) {
  T difference{};
  if (__builtin_sub_overflow(a, b, &difference)) {
    throw std::overflow_error(std::format("{} - {} overflows", a, b));
  }
  return difference;
}

template <std::integral T>
T checked_multiply(T a, T b) {
  T product{};
  if (__builtin_mul_overflow(a, b, &product)) {
    throw std::overflow_error(std::format("{} * {} overflows", a, b));
  }
  return product;
}

// A point of a plane, or how far apart two points are. std::format writes it
// "x,y".
struct Point {
  std::int64_t x;
  std::int64_t y;

  Point operator+(Point other) const { return {x + other.x, y + other.y}; }
  Point operator-(Point other) const { return {x - other.x, y - other.y}; }
  friend Point operator*(std::int64_t times, Point point) {
    return {times * point.x, times * point.y};
  }
  bool operator==(const Point&) const = default;
};

// Throws std::invalid_argument unless the rows of `grid` are all as long as
// the first one, and made only of characters in `tiles`.
void check_grid(const std::vector<std::string_view>& grid,
                std::string_view tiles);

// Ways to go from a tile of a grid to the next one.
enum class Direction { kUp, kDown, kLeft, kRight };

inline constexpr std::array<Direction, 4> kDirections = {
    Direction::kUp, Direction::kDown, Direction::kLeft, Direction::kRight};

// The tile next to `tile` in `direction`, in a grid `width` tiles wide and
// `height` tall, with its tiles numbered row by row from 0; std::nullopt past
// the edges of the grid.
std::optional<std::size_t> next_tile(std::size_t width, std::size_t height,
                                     std::size_t tile, Direction direction);

// Stands for the nodes a search can't reach.
inline constexpr std::int64_t kUnreachable =
    std::numeric_limits<std::int64_t>::max();

// The fewest steps from any of `starts` to each of `nodes` nodes, numbered
// from 0, going breadth-first: for_each_next(node, visit) calls visit(next)
// for each node one step from `node`. kUnreachable for the nodes it can't
// reach.
template <typename ForEachNext>
std::vector<std::int64_t> bfs(std::size_t nodes,
                              const std::vector<std::size_t>& starts,
                              ForEachNext for_each_next) {
  std::vector<std::int64_t> steps(nodes, kUnreachable);
  std::vector<std::size_t> reached;
  for (const std::size_t start : starts) {
    if (steps[start] == kUnreachable) {
      steps[start] = 0;
      reached.push_back(start);
    }
  }
  // Breadth-first, so nodes are reached closest first.
  for (std::size_t i = 0; i < reached.size(); ++i) {
    const std::size_t node = reached[i];
    for_each_next(node, [&](std::size_t next) {
      if (steps[next] == kUnreachable) {
        steps[next] = steps[node] + 1;
        reached.push_back(next);
      }
    });
  }
  return steps;
}

// bfs() on the tiles of `grid`, its rows of characters, with its tiles
// numbered row by row from 0: each step goes up, down, left or right onto a
// tile for which walkable(character) is true.
template <typename Grid, typename Walkable>
std::vector<std::int64_t> grid_bfs(const Grid& grid,
                                   const std::vector<std::size_t>& starts,
                                   Walkable walkable) {
  const std::size_t height = grid.size();
  const std::size_t width = height == 0 ? 0 : grid[0].size();
  return bfs(width * height, starts, [&](std::size_t tile, auto visit) {
    for (const Direction direction : kDirections) {
      const std::optional<std::size_t> next =
          next_tile(width, height, tile, direction);
      if (next && walkable(grid[*next / width][*next % width])) {
        visit(*next);
      }
    }
  });
}

using Solution = void (*)();

// Makes `run` the solution of `day` for `bazel run //:aoc -- <day>`. Call it
// once per day, from a namespace-scope initializer in src/days/dayNN.cpp.
bool register_day(int day, Solution run);

// Runs the solution registered for `day`; returns false if there is none.
bool run_day(int day);

}  // namespace aoc

template <>
struct std::formatter<aoc::Point> {
  constexpr auto parse(std::format_parse_context& context) {
    return context.begin();
  }
  auto format(const aoc::Point& point, std::format_context& context) const {
    return std::format_to(context.out(), "{},{}", point.x, point.y);
  }
};
