# pyvent-2024

Advent of Code 2024 in Python.

## Requirements

[uv](https://docs.astral.sh/uv/getting-started/installation/), which installs the Python version in `.python-version` and the packages locked in `uv.lock` on first run, and [just](https://just.systems/) for the recipes below.

## Usage

From this folder (from the repository root, add the year: `just run 2024 7`):

```sh
just run 7        # both parts of day 7, downloading its input if needed
just test         # check that every solution compiles (there are no unit tests)
just check        # compare each day's output with answers/
```

Or directly, from this folder: `uv run python solutions/day07/part1.py`.

## Layout

Each `solutions/dayNN/partN.py` is a standalone script that reads `inputs/dayNN.txt`, relative to this folder. Days 5 to 7 first print their result for the puzzle's example, from `examples/`.

Day 20 has no recorded answer: its `part1.py` is an early attempt at day 21 (it reads day 21's input), which replaced the original in the "Day 21 and 22" commit.
