#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
count=0
for test in tests/*.c; do
    "${CC:-cc}" -Wall -Wextra -Werror "$test" src/morse.c -o "$tmp/test"
    "$tmp/test"
    printf 'OK  %s\n' "$test"
    count=$((count+1))
done
printf '%d host tests passed\n' "$count"
