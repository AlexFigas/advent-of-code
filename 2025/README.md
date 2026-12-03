# rusty-advent-of-code-2025

Advent of Code 2025 in Rust.

## Requirements

[rustup](https://rustup.rs/), then `rustup install` in this folder to get the Rust version pinned in `rust-toolchain.toml`, and [just](https://just.systems/) for the recipes below.

## Usage

From this folder (from the repository root, add the year: `just run 2025 1`):

```sh
just run 1        # day 1, optimized, downloading its input if needed
just test         # every test
just test 1       # day 1 tests
just check        # compare each day's output with answers/
```

Or with Cargo directly: `cargo run --release -- 1`, `cargo test`.

## Layout

Each `src/days/dayNN.rs` has a `run()` printing both parts, and tests that read `examples/dayNN.txt`, or `examples/dayNN_1.txt`, `examples/dayNN_2.txt`, … when there are several (`read_test_input(day)` and `read_test_input_part(day, n)`). [`src/main.rs`](src/main.rs) calls the `run()` of the day given on the command line.
