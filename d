#!/bin/bash

set -e

. "$(dirname "$0")/base-branch"

if START=$(git merge-base "$BASE_REF" HEAD); then
  :
else
  MERGE_BASE_STATUS=$?
  if [ "$MERGE_BASE_STATUS" -ne 1 ]; then
    exit "$MERGE_BASE_STATUS"
  fi
  START=$(git hash-object -t tree /dev/null)
fi

git diff --minimal --find-copies-harder --ignore-space-change --inter-hunk-context=25 --color=auto --unified=50 "$START" HEAD "$@"
