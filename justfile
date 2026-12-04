# Advent of Code: each year folder is a standalone project whose justfile has
# the same recipes, so these only pass the year along. Inside a year folder,
# leave the year out: `cd 2026 && just run 3`.

# List the recipes
default:
    @just --list --unsorted

# Run a day, downloading its input if needed: just run 2026 3
run year day:
    @just --justfile {{ year }}/justfile run {{ day }}

# Run a year's tests, or one day's: just test 2026 [3]
test year day="":
    @just --justfile {{ year }}/justfile test {{ day }}

# Run the tests of every year
test-all:
    #!/usr/bin/env bash
    set -euo pipefail
    for justfile in 20[0-9][0-9]/justfile; do
        echo "=== ${justfile%/justfile}"
        just --justfile "$justfile" test
    done

# Start a day from the year's template: just new 2026 4
new year day:
    @just --justfile {{ year }}/justfile new {{ day }}

# Download a day's puzzle input, unless it's already there: just fetch 2026 4
fetch year day:
    @just --justfile {{ year }}/justfile fetch {{ day }}

# Compare a year's outputs, or one day's, with its answers/: just check 2026 [3]
check year day="":
    @just --justfile {{ year }}/justfile check {{ day }}

# Save a day's output once Advent of Code accepts it: just record 2026 3
record year day:
    @just --justfile {{ year }}/justfile record {{ day }}

# Send a day's next answer, or part's, to Advent of Code, saving it if it's right: just submit 2026 3 [2]
submit year day part="":
    @just --justfile {{ year }}/justfile submit {{ day }} {{ part }}
