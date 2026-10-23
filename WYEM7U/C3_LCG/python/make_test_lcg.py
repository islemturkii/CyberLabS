#!/usr/bin/env python3
"""Generates test_other_lcg.txt: six outputs R995..R1000 of an LCG with KNOWN parameters,
used to check that both recoverers work on a generator other than the challenge one.

Known parameters (what the recoverers must print back):
  N = 2^127 - 1, x = 987654321987654321987654321, beta = 123456789123456789,
  seed R0 = 424242424242424242424242

Usage:  python make_test_lcg.py > ../test_other_lcg.txt
"""
N = 2**127 - 1
X = 987654321987654321987654321
BETA = 123456789123456789
SEED = 424242424242424242424242

r = SEED
for i in range(1, 1001):
    r = (X * r + BETA) % N
    if i >= 995:
        print(r)
