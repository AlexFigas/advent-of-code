# shellcheck shell=bash disable=SC2154 # $root comes from the sourcing script
# Shared by the scripts that send requests to adventofcode.com, which source
# this file after setting $root to the repository's root.

# Sets $session to your adventofcode.com session cookie: the first one found
# in $AOC_SESSION, an AOC_SESSION=... line in the repository's .env
# (gitignored) or ~/.config/aoc/session.
load_session() {
  session=${AOC_SESSION:-}
  if [[ -z $session && -r $root/.env ]]; then
    # Its last AOC_SESSION=... line, minus quotes and whitespace.
    session=$(sed -nE 's/^[[:space:]]*(export[[:space:]]+)?AOC_SESSION=//p' \
      "$root/.env" | tail -n 1 | tr -d "\"'[:space:]")
  fi
  local session_file=${XDG_CONFIG_HOME:-$HOME/.config}/aoc/session
  if [[ -z $session && -r $session_file ]]; then
    session=$(<"$session_file")
  fi
  if [[ -z $session ]]; then
    echo "Missing session cookie: set AOC_SESSION, add AOC_SESSION=... to $root/.env or save it in $session_file" >&2
    exit 1
  fi
}

# curl with the session cookie and a User-Agent saying who sends the request,
# as the Advent of Code automation rules ask. The cookie is passed through a
# file descriptor rather than an argument, so it doesn't show up in the
# process list.
aoc_curl() {
  local contact
  contact=$(git -C "$root" config user.email || true)
  curl --silent --show-error \
    --user-agent "github.com/AlexFigas/advent-of-code${contact:+ by $contact}" \
    --header @<(printf 'Cookie: session=%s\n' "$session") \
    "$@"
}
