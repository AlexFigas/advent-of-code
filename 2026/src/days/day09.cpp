#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <format>
#include <numeric>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "src/utils.h"

namespace {

constexpr int kDay = 9;

constexpr char kObstruction = '#';
constexpr char kDamaged = '.';

// Sides of a tile, as bits.
using Sides = std::uint8_t;
constexpr Sides kUp = 1;
constexpr Sides kRight = 2;
constexpr Sides kDown = 4;
constexpr Sides kLeft = 8;
constexpr Sides kAllSides = kUp | kRight | kDown | kLeft;

// Going from a tile to the next one, through one of its sides.
struct Direction {
  Sides side;
  // The side of the next tile it goes through.
  Sides opposite;
  std::ptrdiff_t rows;
  std::ptrdiff_t cols;
};

constexpr std::array<Direction, 4> kDirections = {{
    {kUp, kDown, -1, 0},
    {kRight, kLeft, 0, 1},
    {kDown, kUp, 1, 0},
    {kLeft, kRight, 0, -1},
}};

// A shape of trace: how it's drawn, the two sides it connects through, and how
// many microseconds it takes to print before the position factor.
struct Shape {
  char tile;
  Sides connects;
  std::uint64_t print_time;
};

constexpr std::array<Shape, 6> kShapes = {{
    {'|', kUp | kDown, 2},
    {'-', kLeft | kRight, 3},
    {'F', kDown | kRight, 5},
    {'7', kDown | kLeft, 7},
    {'L', kUp | kRight, 11},
    {'J', kUp | kLeft, 13},
}};

// The shape drawn as `tile`, unless it's an obstruction or a damaged trace.
const Shape* shape_drawn_as(char tile) {
  const auto shape = std::ranges::find(kShapes, tile, &Shape::tile);
  return shape == kShapes.end() ? nullptr : &*shape;
}

// The shape that connects through `sides`, if there's one.
const Shape* shape_connecting(Sides sides) {
  const auto shape = std::ranges::find(kShapes, sides, &Shape::connects);
  return shape == kShapes.end() ? nullptr : &*shape;
}

// The sketch of the mainboard, row by row.
std::vector<std::string_view> parse(std::string_view input) {
  const std::vector<std::string_view> rows = aoc::lines(input);
  if (rows.empty() || rows.front().empty()) {
    throw std::invalid_argument("The sketch is empty");
  }
  for (const std::string_view row : rows) {
    if (row.size() != rows.front().size()) {
      throw std::invalid_argument("The sketch is not rectangular");
    }
    const std::size_t col = row.find_first_not_of("#.|-F7LJ");
    if (col != std::string_view::npos) {
      throw std::invalid_argument(std::format("Unknown tile {:?}", row[col]));
    }
  }
  return rows;
}

// The traces of a mainboard, and which of their sides are known to connect to
// the next tile, or not to.
class Mainboard {
 public:
  // Deduces all it can from the sketch: what the undamaged traces show, that
  // nothing connects to obstructions or past the edge of the board, that each
  // trace connects in exactly two directions, and if `single_loop`, that the
  // traces form a single closed loop. Throws std::invalid_argument if they
  // can't.
  Mainboard(const std::vector<std::string_view>& sketch, bool single_loop)
      : sketch_(sketch),
        width_(sketch.front().size()),
        single_loop_(single_loop),
        connected_(sketch.size() * width_),
        unconnected_(sketch.size() * width_),
        other_end_(sketch.size() * width_),
        chain_size_(sketch.size() * width_, 1) {
    // Each trace starts as a chain of traces by itself.
    std::iota(other_end_.begin(), other_end_.end(), std::size_t{0});
    // First the sides with no trace next to them, so that these are known
    // before anything can connect through them.
    for (std::size_t tile = 0; tile < connected_.size(); ++tile) {
      if (at(tile) != kObstruction) {
        ++traces_;
        for (const Direction& direction : kDirections) {
          if (!next(tile, direction)) {
            decide(tile, direction, false);
          }
        }
      }
    }
    for (std::size_t tile = 0; tile < connected_.size(); ++tile) {
      if (const Shape* shape = shape_drawn_as(at(tile))) {
        for (const Direction& direction : kDirections) {
          decide(tile, direction, (shape->connects & direction.side) != 0);
        }
      }
    }
    deduce();
  }

  // The sketch, with each damaged trace whose shape is known drawn in.
  std::vector<std::string> draw() const {
    std::vector<std::string> board(sketch_.begin(), sketch_.end());
    for (std::size_t tile = 0; tile < connected_.size(); ++tile) {
      // Then two of its sides connect, or deduce() would have thrown.
      if (known(tile) == kAllSides) {
        board[tile / width_][tile % width_] =
            shape_connecting(connected_[tile])->tile;
      }
    }
    return board;
  }

 private:
  char at(std::size_t tile) const {
    return sketch_[tile / width_][tile % width_];
  }

  // Where `tile` is, for messages.
  std::string where(std::size_t tile) const {
    return std::format("row {}, column {}", tile / width_ + 1,
                       tile % width_ + 1);
  }

  // The sides of `tile` known to connect, or not to.
  Sides known(std::size_t tile) const {
    return connected_[tile] | unconnected_[tile];
  }

  // The trace next to `tile` in `direction`, unless it's an obstruction or
  // past the edge of the board.
  std::optional<std::size_t> next(std::size_t tile,
                                  const Direction& direction) const {
    const std::ptrdiff_t row =
        static_cast<std::ptrdiff_t>(tile / width_) + direction.rows;
    const std::ptrdiff_t col =
        static_cast<std::ptrdiff_t>(tile % width_) + direction.cols;
    if (row < 0 || row >= std::ssize(sketch_) || col < 0 ||
        col >= std::ssize(sketch_.front())) {
      return std::nullopt;
    }
    const std::size_t next_tile =
        static_cast<std::size_t>(row) * width_ + static_cast<std::size_t>(col);
    if (at(next_tile) == kObstruction) {
      return std::nullopt;
    }
    return next_tile;
  }

  // Records whether `tile` connects through the side of `direction`, and so
  // whether the next tile connects back.
  void decide(std::size_t tile, const Direction& direction, bool connects) {
    const std::optional<std::size_t> next_tile = next(tile, direction);
    if ((known(tile) & direction.side) != 0) {
      // deduce() only decides unknown sides, so this is an undamaged trace.
      if (((connected_[tile] & direction.side) != 0) != connects) {
        if (!next_tile) {
          throw std::invalid_argument(
              std::format("The {} at {} connects to an obstruction or past "
                          "the edge of the board",
                          at(tile), where(tile)));
        }
        throw std::invalid_argument(std::format(
            "The {} at {} doesn't connect the way the trace next to it does",
            at(tile), where(tile)));
      }
      return;
    }
    std::vector<Sides>& sides = connects ? connected_ : unconnected_;
    sides[tile] |= direction.side;
    to_check_.push_back(tile);
    if (next_tile) {
      sides[*next_tile] |= direction.opposite;
      to_check_.push_back(*next_tile);
      if (connects && single_loop_) {
        join(tile, *next_tile);
      }
    }
  }

  // Joins the chains of traces that `a` and `b` end into one, now that they
  // connect. Throws std::invalid_argument if that closes a loop that leaves
  // traces out.
  void join(std::size_t a, std::size_t b) {
    // A trace that connects in more than two directions doesn't end a chain,
    // and deduce() rejects it.
    if (std::popcount(connected_[a]) > 2 || std::popcount(connected_[b]) > 2) {
      return;
    }
    const std::size_t end_a = other_end_[a];
    const std::size_t end_b = other_end_[b];
    if (end_a == b) {
      if (chain_size_[a] < traces_) {
        throw std::invalid_argument(std::format(
            "The trace at {} closes a loop that leaves out other traces",
            where(a)));
      }
      return;
    }
    const std::size_t size = chain_size_[a] + chain_size_[b];
    other_end_[end_a] = end_b;
    other_end_[end_b] = end_a;
    chain_size_[end_a] = size;
    chain_size_[end_b] = size;
    // For avoid_early_loop().
    to_check_.push_back(end_a);
    to_check_.push_back(end_b);
  }

  // Keeps the chain of traces that `tile` ends, if it ends one, from closing
  // into a loop that leaves out other traces: from connecting to the chain's
  // other end, until the chain goes through every trace.
  void avoid_early_loop(std::size_t tile) {
    if (std::popcount(connected_[tile]) != 1 || chain_size_[tile] == traces_) {
      return;
    }
    for (const Direction& direction : kDirections) {
      if ((known(tile) & direction.side) == 0 &&
          next(tile, direction) == other_end_[tile]) {
        decide(tile, direction, false);
      }
    }
  }

  // Deduces the sides of the traces whose sides or chains changed, until none
  // can be: once two sides of a trace connect, the others can't, and once two
  // can't, the others must.
  void deduce() {
    while (!to_check_.empty()) {
      const std::size_t tile = to_check_.back();
      to_check_.pop_back();
      const int connected = std::popcount(connected_[tile]);
      const int unconnected = std::popcount(unconnected_[tile]);
      if (connected > 2 || unconnected > 2) {
        throw std::invalid_argument(std::format(
            "The trace at {} can't connect in exactly two directions",
            where(tile)));
      }
      if (connected == 2 || unconnected == 2) {
        for (const Direction& direction : kDirections) {
          if ((known(tile) & direction.side) == 0) {
            decide(tile, direction, /*connects=*/unconnected == 2);
          }
        }
      }
      if (single_loop_) {
        avoid_early_loop(tile);
      }
    }
  }

  std::vector<std::string_view> sketch_;
  std::size_t width_;
  bool single_loop_;
  std::size_t traces_ = 0;
  // The sides of each tile known to connect, and known not to.
  std::vector<Sides> connected_;
  std::vector<Sides> unconnected_;
  // For each trace at an end of a chain of connected traces, when
  // `single_loop_`: the trace at its other end, and how many traces it has.
  std::vector<std::size_t> other_end_;
  std::vector<std::size_t> chain_size_;
  // The tiles whose sides or chains changed since they were last checked.
  std::vector<std::size_t> to_check_;
};

// The sketch, with every damaged trace whose shape can be deduced drawn in. If
// `single_loop`, the traces form a single closed loop.
std::vector<std::string> repair(std::string_view input, bool single_loop) {
  return Mainboard(parse(input), single_loop).draw();
}

// How many microseconds printing the traces drawn on `board` takes.
std::uint64_t print_time(const std::vector<std::string>& board) {
  std::uint64_t total = 0;
  for (std::size_t row = 0; row < board.size(); ++row) {
    for (std::size_t col = 0; col < board[row].size(); ++col) {
      if (const Shape* shape = shape_drawn_as(board[row][col])) {
        // Times the position factor.
        total += shape->print_time * (1 + row + 1000 * col);
      }
    }
  }
  return total;
}

std::uint64_t part1(std::string_view input) {
  return print_time(repair(input, /*single_loop=*/false));
}

// How long printing the mainboard takes once every damaged trace is repaired
// so that the traces form a single closed loop.
std::uint64_t part2(std::string_view input) {
  const std::vector<std::string> board = repair(input, /*single_loop=*/true);
  if (std::ranges::any_of(board, [](const std::string& row) {
        return row.contains(kDamaged);
      })) {
    throw std::invalid_argument(
        "Can't deduce how to repair every damaged trace");
  }
  return print_time(board);
}

void run() {
  const std::string input = aoc::read_input(kDay);
  std::println("Part 1: {}", part1(input));
  std::println("Part 2: {}", part2(input));
}

// Makes `bazel run //:aoc -- 9` run this day.
const bool registered = aoc::register_day(kDay, run);

}  // namespace

#ifdef AOC_TEST
#include <gtest/gtest.h>

namespace {

TEST(Day09, Part1) {
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 1)), 290521u);
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 2)), 50104u);
  EXPECT_EQ(part1(aoc::read_test_input(kDay, 3)), 1853455u);
}

TEST(Day09, DeducesTheTracesTheExamplesDo) {
  EXPECT_EQ(repair(aoc::read_test_input(kDay, 1), /*single_loop=*/false),
            (std::vector<std::string>{"F-7#F7", "L.....", "F..JF.", "L..7..",
                                      "F.....", "L-J#LJ"}));
  EXPECT_EQ(repair(aoc::read_test_input(kDay, 3), /*single_loop=*/false),
            (std::vector<std::string>{"F7F-.....7", "|||F..|L..", "..||FJL-..",
                                      "...LJF-..J", "L..7#L..-7", "F..JF-.F7|",
                                      "|F7#L..|||", "|||F...JLJ", "||||..---7",
                                      "LJLJL----J"}));
}

TEST(Day09, Part2) {
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 1)), 662985u);
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 2)), 50104u);
  EXPECT_EQ(part2(aoc::read_test_input(kDay, 3)), 2663193u);
}

TEST(Day09, RepairsTheExamplesIntoASingleLoop) {
  EXPECT_EQ(repair(aoc::read_test_input(kDay, 1), /*single_loop=*/true),
            (std::vector<std::string>{"F-7#F7", "L7|FJ|", "FJLJFJ", "L7F7L7",
                                      "FJ|L7|", "L-J#LJ"}));
  EXPECT_EQ(repair(aoc::read_test_input(kDay, 3), /*single_loop=*/true),
            (std::vector<std::string>{"F7F-7F7F-7", "|||FJ||L7|", "||||FJL-J|",
                                      "|LJLJF---J", "L--7#L---7", "F--JF-7F7|",
                                      "|F7#L7||||", "|||F7|LJLJ", "|||||L---7",
                                      "LJLJL----J"}));
}

TEST(Day09, RejectsTracesThatFormMoreThanOneLoop) {
  // Two loops are fine for Part 1, which only deduces what it can.
  EXPECT_EQ(part1("F7F7\nLJLJ"), 112120u);
  EXPECT_THROW(part2("F7F7\nLJLJ"), std::invalid_argument);
}

TEST(Day09, RejectsDamagedTracesThatCantAllBeDeduced) {
  // There are 6 ways to make a single loop through every tile.
  EXPECT_THROW(part2("....\n....\n....\n...."), std::invalid_argument);
}

TEST(Day09, RejectsTracesThatCantConnectInExactlyTwoDirections) {
  // The F connects to an obstruction.
  EXPECT_THROW(part1("F#\nLJ"), std::invalid_argument);
  // The F connects to the | on its right, but the | doesn't connect back.
  EXPECT_THROW(part1("F--7\n|F||\n||||\nLJLJ"), std::invalid_argument);
  // The damaged trace has nothing to connect to.
  EXPECT_THROW(part1("F-7\n|.|\nL-J"), std::invalid_argument);
  // The damaged trace would connect in all four directions.
  EXPECT_THROW(part1("#F7\nF.J\nLJ#"), std::invalid_argument);
}

TEST(Day09, RejectsInvalidSketches) {
  EXPECT_THROW(parse(""), std::invalid_argument);
  EXPECT_THROW(parse("F7\nLJJ"), std::invalid_argument);
  EXPECT_THROW(parse("F7\nLS"), std::invalid_argument);
}

}  // namespace
#endif
