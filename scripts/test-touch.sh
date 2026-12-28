#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
command -v g++ >/dev/null
TMP="$(mktemp -d)"
trap 'rm -rf -- "$TMP"' EXIT
g++ -std=c++17 -O1 -Wall -Wextra -Werror \
  "$ROOT/tests/test_multitouch.cpp" -o "$TMP/test_multitouch"
"$TMP/test_multitouch"
echo "PASS: TouchTracker unit tests."
