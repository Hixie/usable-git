#!/bin/bash

program=${0##*/}
separate=0
revision=
parse_options=1
declare -a arguments
declare -a commits

usage() {
  cat <<EOF
Usage: $program [REVISION | FIRST..LAST] [--separate] [git-arguments]
       $program --separate [git-arguments]

Show the combined diff for an inclusive commit range. A single revision is an
inclusive range containing only that commit.

With --separate, show each commit in the range separately. With no revision,
show every commit reachable from HEAD that is not reachable from upstream/main,
or origin/main when there is no upstream remote. Set MAIN to use another main
branch name.

Output goes through git's pager, which is \$PAGER unless GIT_PAGER or
core.pager names another.
EOF
}

die() {
  echo "$program: $1" >&2
  exit 2
}

for argument in "$@"; do
  if (( parse_options )) && [[ $argument == -- ]]; then
    parse_options=0
    arguments+=("$argument")
    continue
  fi
  case $argument in
    --separate) if (( parse_options )); then
      separate=1
      continue
    fi ;;
    -h|--help) if (( parse_options )); then
      usage
      exit 0
    fi ;;
  esac
  arguments+=("$argument")
done

if (( ${#arguments[@]} > 0 )) && [[ ${arguments[0]} != -* ]]; then
  revision=${arguments[0]}
else
  for argument in "${arguments[@]}"; do
    [[ $argument == -- ]] && break
    [[ $argument == -* ]] || die "put the revision before git arguments"
  done
fi

if [[ $revision == *..* && $revision != *...* ]]; then
  first=${revision%%..*}
  last=${revision#*..}
  [[ -n $first && -n $last && $last != *..* ]] ||
    die "invalid inclusive range: $revision"
else
  first=$revision
  last=$revision
fi

if [[ -n $revision ]]; then
  first_commit=$(git rev-parse --verify "$first^{commit}") || exit
  last_commit=$(git rev-parse --verify "$last^{commit}") || exit
  if [[ $first_commit != "$last_commit" ]] &&
    ! git merge-base --is-ancestor "$first_commit" "$last_commit"; then
    die "$first is not an ancestor of $last"
  fi

  if (( separate )); then
    while IFS= read -r commit; do
      commits+=("$commit")
    done < <(git rev-list "$last_commit" --not "$first_commit")
    commits+=("$first_commit")
    git show --first-parent "${commits[@]}" "${arguments[@]:1}"
  elif [[ $first_commit == "$last_commit" ]]; then
    git show --first-parent "$first_commit" "${arguments[@]:1}"
  else
    parent=$(git rev-parse --quiet --verify "$first_commit^") ||
      parent=$(git hash-object -t tree /dev/null)
    git diff "$parent" "$last_commit" "${arguments[@]:1}"
  fi
  exit
fi

if (( separate )); then
  . "$(dirname "$0")/base-branch"

  git rev-parse --git-dir >/dev/null || exit
  git rev-parse --verify HEAD >/dev/null 2>&1 || exit 0
  git rev-parse --quiet --verify "$BASE_REF" >/dev/null ||
    die "there is no $BASE_REF to compare with"
  while IFS= read -r commit; do
    commits+=("$commit")
  done < <(git rev-list HEAD --not "$BASE_REF")
  (( ${#commits[@]} > 0 )) || exit 0
  git show --first-parent "${commits[@]}" "${arguments[@]}"
  exit
fi

git show "${arguments[@]}"
