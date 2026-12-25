#!/bin/sh
# Builds and runs the host unit tests.
set -e
cd "$(dirname "$0")"
mkdir -p build
c++ -std=c++20 -Wall -Wextra -Wno-format-extra-args -Wno-format-security \
  -fsanitize=address,undefined -I../main \
  test_core.cc ../main/beacon_tracker.cc -o build/test_core
./build/test_core
