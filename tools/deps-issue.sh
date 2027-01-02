#!/bin/bash
# Used by .github/workflows/deps.yml: keeps one issue about newer versions. Needs gh, GH_TOKEN and GITHUB_REPOSITORY.
#   tools/deps-issue.sh TABLE_FILE NEWER      NEWER: 1 if something newer exists, 0 if all is current
set -euo pipefail
title="Newer versions of what StickDesk is built with"; repo="repos/$GITHUB_REPOSITORY/issues"
table="$(sed '/^$/,$d' "$1")"
# Only issues this workflow made itself: anyone can open one with the same title.
last="$(gh api "$repo?state=all&creator=github-actions%5Bbot%5D&per_page=100" | jq -c --arg t "$title" '[.[] | select(.title == $t and (has("pull_request") | not))] | max_by(.number) // empty')"
number="$(jq -r '.number // empty' <<< "$last")"; state="$(jq -r '.state // empty' <<< "$last")"

if [ "$2" = 0 ]; then
  [ "$state" = open ] || { echo "All current, no open issue"; exit 0; }
  gh api "$repo/$number/comments" -f body="All of it is current now." > /dev/null
  gh api -X PATCH "$repo/$number" -f state=closed > /dev/null; echo "All current, closed #$number"; exit 0
fi

if [ -n "$number" ] && jq -e --arg t "$table" '(.body // "") | gsub("\r"; "") | contains($t)' <<< "$last" > /dev/null; then echo "Nothing new since #$number"; exit 0; fi

body="$(printf '```\n%s\n```\n\n- **behind**: a newer version in the same series, usually with fixes.\n- **new major**: a new series, which can need changes in the code.\n\nNewer is not always safer: read the [ESP-IDF advisories](https://github.com/espressif/esp-idf/security/advisories) first. An update is its own commit, tried on a real StickS3 through the test page before it is merged. See CLAUDE.md and BUILDING.md.\n\nNot updating now? Close this. You will hear about it again when a version changes.\n' "$table")"
if [ "$state" = open ]; then
  gh api -X PATCH "$repo/$number" -f body="$body" > /dev/null
  gh api "$repo/$number/comments" -f body="$(printf 'The versions changed:\n\n```\n%s\n```\n' "$table")" > /dev/null; echo "Updated #$number"   # an edit alone sends no notification
else
  echo "Opened #$(gh api "$repo" -f title="$title" -f body="$body" | jq -r .number)"
fi
