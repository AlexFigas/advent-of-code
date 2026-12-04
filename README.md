# Advent of Code 🎄✨

Welcome to my solutions for [Advent of Code](https://adventofcode.com/), in a different language every year.

| Year | Language | Built with |
| --- | --- | --- |
| [2026](2026) | C++23 | Bazel, with a hermetic LLVM toolchain |
| [2025](2025) | Rust | Cargo |
| [2024](2024) | Python | uv |

## Usage

Install [just](https://just.systems/man/en/packages.html) and the tool each year needs (its README says which), then from the repository root:

```sh
just run 2026 3       # run day 3 of 2026, downloading its input if needed
just test 2026        # run 2026's tests (just test 2026 3: only day 3's)
just check 2026       # compare each day's output with its recorded answer
just record 2026 3    # save day 3's output as its answer, once Advent of Code accepts it
just submit 2026 3    # send day 3's next answer to Advent of Code, saving it if it's right
just new 2026 4       # start day 4 from the year's template
just test-all         # run every year's tests
```

Inside a year folder, leave the year out: `cd 2026 && just run 3`.

## Puzzle inputs and answers

Advent of Code [asks](https://adventofcode.com/about#faq_copying) not to publish puzzle inputs, so the `inputs/` folders are gitignored, and [`scripts/fetch-input`](scripts/fetch-input) downloads each input the first time its day runs. It needs your session cookie: once logged in to adventofcode.com, copy the value of the `session` cookie from your browser's developer tools into one of these, checked in this order: the `AOC_SESSION` environment variable, a line `AOC_SESSION=<value>` in a `.env` file at the repository root (gitignored), or `~/.config/aoc/session`. It lasts about a month.

With the same cookie, [`scripts/submit-answer`](scripts/submit-answer) (`just submit`) sends the answer from the day's `Part N: …` line: for the first part not saved in `answers/` yet, or the part you give (`just submit 2026 3 2`). A right answer is saved in `answers/`. Each run sends at most one request and never retries on its own, and every verdict is logged in `~/.local/state/aoc/submissions.tsv`, so an answer that was already rejected isn't sent again.

## Layout

Each year is a standalone project in that year's language, with its toolchain pinned, so a finished year keeps working without changes. Years share no code, only these conventions:

```
<year>/
├── README.md     # language, requirements and notes
├── justfile      # run and test (and new, while the year is in progress)
├── inputs/       # my puzzle inputs, dayNN.txt (gitignored)
├── examples/     # the tests' inputs: the puzzles' examples and my own cases
└── answers/      # what `just run <day>` prints for my input
```

The root only holds what doesn't depend on a language: the [justfile](justfile), which passes the year along to `<year>/justfile`, the [scripts](scripts) all years share, and one [CI workflow](.github/workflows) per year, which only runs when that year changes.

## Adding a year

1. Create the year's folder with the language's usual project setup, pinning the toolchain version and committing the lockfile.
2. Read puzzle inputs from `inputs/dayNN.txt` and the tests' inputs from `examples/`, relative to the year's folder.
3. Write `<year>/justfile`, importing `../scripts/year.just` and adding:
   - `run day: (fetch day)`, printing `Part 1: …` and `Part 2: …`
   - `test day=""`, which only uses `examples/`, so it passes on a fresh clone
   - `new day`, creating a day from a `day00` template
4. Copy a workflow in [.github/workflows](.github/workflows) and change its toolchain setup.
5. Add the year to the table above.

## 🎯 About Advent of Code

Advent of Code is an annual programming event that takes place in December, where each day unlocks a new challenge. The problems are designed to be fun, varied, and thought-provoking, offering both beginner-friendly tasks and complex puzzles.
