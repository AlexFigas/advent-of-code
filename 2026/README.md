# adventplusplus-2026

Advent of Code 2026 in C++23, built and tested with Bazel and a fully hermetic toolchain.

## Requirements

Only [Bazelisk](https://github.com/bazelbuild/bazelisk) installed as `bazel`, and [just](https://just.systems/) for the recipes below. Everything else is downloaded and verified by Bazel at pinned versions: Bazel itself (`.bazelversion`), the [hermetic LLVM toolchain](https://github.com/hermeticbuild/hermetic-llvm) (clang, lld, libc++) and GoogleTest (`MODULE.bazel` and `MODULE.bazel.lock`). Builds never use a compiler, header or library from the host; the binaries only need the system's glibc to run (libc++ is linked statically).

## Usage

From this folder (from the repository root, add the year: `just run 2026 1`):

```sh
just run 1        # day 1, optimized, downloading its input if needed
just test         # every test
just test 1       # day 1 tests
just check        # compare each day's output with answers/
just submit 1     # send day 1's next answer to Advent of Code, saving it in answers/ if it's right
```

The recipes run Bazel, which also works directly:

```sh
bazel run //:aoc -- 1          # day 1 (day 0 when omitted)
bazel run -c opt //:aoc -- 1   # day 1, optimized
bazel test //...               # every test
bazel test //:day01_test       # day 1 tests
```

## Adding a day

1. `just new NN` copies `src/days/day00.cpp` to `src/days/dayNN.cpp` and sets `kDay`. Its tests go in the `#ifdef AOC_TEST` section. Code that more than one day needs goes in `src/utils.h` and `src/utils.cpp`, with its tests in the `#ifdef AOC_TEST` section of `src/utils.cpp`.
2. `just run NN` downloads the puzzle input to `inputs/dayNN.txt` (gitignored). Save each text the tests use, inputs and the maps or grids they expect alike, in its own file: `examples/dayNN.txt` when there's just one (`aoc::read_test_input(day)`), otherwise `examples/dayNN_1.txt`, `examples/dayNN_2.txt`, … in the order they appear in the puzzle, followed by any extra cases (`aoc::read_test_input(day, n)`).
3. `just submit NN` sends Part 1's answer to Advent of Code and, if it's right, saves it in `answers/dayNN.txt` for `just check`; run it again for Part 2. If you submit on the website instead, `just record NN` saves the output once Advent of Code accepts it.

The `//:dayNN` and `//:dayNN_test` targets are created automatically, and the day is registered with `//:aoc`.

## Hermeticity

- `.bazelrc` disables detection of host C++ toolchains and runs every action and test in a sandbox without network access.
- `bazel test --config=hermetic //...` additionally hides the host filesystem from all actions and tests.
