#!/bin/bash

# Example script for Bitcoin Puzzle #80
# This is a 79-bit key in the range [0x80000000000000000000, 0xffffffffffffffffffff]

./FractionKangaroo \
  -gpu -gpuid 0 -g 88,128 \
  -dp 16 -maxm 2 -dbit 6 \
  -pk 80000000000000000000 \
  -pke ffffffffffffffffffff \
  -pb 037e1238f7b1ce757df94faa9a2eb261bf0aeb9f84dbf81212104e78931c2a19dc

echo "Search complete. Check win.txt for results."
