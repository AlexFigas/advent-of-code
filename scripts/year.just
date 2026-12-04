# Recipes every year shares: each <year>/justfile imports this file and
# adds its own `run`, `test` and, while the year is in progress, `new`.

year := file_name(justfile_directory())
scripts := source_directory()

# Download a day's puzzle input, unless it's already there: just fetch 4
fetch day:
    @{{ quote(scripts) }}/fetch-input {{ year }} {{ day }}

# Compare the output of every day, or one, with answers/: just check [3]
check day="":
    @JUST={{ quote(just_executable()) }} {{ quote(scripts) }}/check-answers {{ year }} {{ day }}

# Save a day's output in answers/ once Advent of Code accepts it: just record 3
record day:
    #!/usr/bin/env bash
    set -euo pipefail
    output=$({{ quote(just_executable()) }} --justfile {{ quote(justfile()) }} run {{ day }})
    file=answers/$(printf 'day%02d' $((10#{{ day }}))).txt
    mkdir -p answers
    printf '%s\n' "$output" > "$file"
    echo "Saved $file:"
    cat "$file"

# Send a day's next answer, or part's, to Advent of Code, saving it in answers/ if it's right: just submit 3 [2]
submit day part="":
    @JUST={{ quote(just_executable()) }} {{ quote(scripts) }}/submit-answer {{ year }} {{ day }} {{ part }}
