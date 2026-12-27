#!/usr/bin/env bash
set -euo pipefail
base=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$1"/sha256.{h,c} "$work/"
cp "$base/checks/verify-ps5-download.cpp" "$base/ps5/catalog.h" "$work/"
sed -e 's|/data/peppy-store-ps5|saidas|g' -e 's|/download0/|./|g' "$base/ps5/network.h" > "$work/network.h"
cd "$work"
gcc -c -O2 sha256.c
g++ -std=c++20 -O2 -Wall -Wextra -Werror verify-ps5-download.cpp sha256.o -pthread -o check-download
./check-download
