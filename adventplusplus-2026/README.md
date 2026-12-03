# adventplusplus-2026

Advent of Code 2026 in C++23, built and tested with Bazel and a fully hermetic toolchain.

## Requirements

Only [Bazelisk](https://github.com/bazelbuild/bazelisk) installed as `bazel`. Everything else is downloaded and verified by Bazel at pinned versions: Bazel itself (`.bazelversion`), the [hermetic LLVM toolchain](https://github.com/hermeticbuild/hermetic-llvm) (clang, lld, libc++) and GoogleTest (`MODULE.bazel` and `MODULE.bazel.lock`). Builds never use a compiler, header or library from the host; the binaries only need the system's glibc to run (libc++ is linked statically).

## Usage

```sh
bazel run //:aoc -- 1          # day 1 (day 0 when omitted)
bazel run -c opt //:aoc -- 1   # day 1, optimized
bazel test //...               # every test
bazel test //:day01_test       # day 1 tests
```

## Adding a day

1. Copy `src/days/day00.cpp` to `src/days/dayNN.cpp` and set `kDay`. Its tests go in the `#ifdef AOC_TEST` section.
2. Save the puzzle input as `inputs/dayNN.txt`, and each input the tests use in its own file: `inputs/dayNN_test.txt` when there's just one (`aoc::read_test_input(day)`), otherwise `inputs/dayNN_test1.txt`, `inputs/dayNN_test2.txt`, … in the order they appear in the puzzle, followed by any extra cases (`aoc::read_test_input(day, n)`).

The `//:dayNN` and `//:dayNN_test` targets are created automatically, and the day is registered with `//:aoc`.

## Hermeticity

- `.bazelrc` disables detection of host C++ toolchains and runs every action and test in a sandbox without network access.
- `bazel test --config=hermetic //...` additionally hides the host filesystem from all actions and tests.
