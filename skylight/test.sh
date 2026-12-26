#!/bin/bash
set -eu
out=$(mktemp -d ./checks-XXXXXX)
for f in flexible test mobile day status; do
  g++ -std=c++17 -Wall -O2 -Itests/mock -ISkylight tests/$f.cpp -o "$out/$f"
  "$out/$f"
done
