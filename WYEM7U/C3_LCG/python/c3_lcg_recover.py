#!/usr/bin/env python3
"""C3 - Wrong random number generator: LCG recovery from six consecutive outputs (WYEM7U).

Generator on the device:   R(n+1) = (x * R(n) + beta) mod N

Recovery, using only the six captured outputs R995..R1000:
  1. differences   t_i = R_(i+1) - R_i                 -> t_(i+1) = x * t_i (mod N)
  2. eliminations  u_i = t_(i+2) * t_i - t_(i+1)^2     -> u_i = 0 (mod N), so N divides every u_i
  3. modulus       N = gcd(u_0, u_1, u_2)              (checked: no smaller modulus is possible)
  4. multiplier    x = t_1 * t_0^(-1) mod N
  5. increment     beta = R_996 - x * R_995 mod N
  6. seed          R0 = step the generator backwards 995 times: R(n-1) = (R(n) - beta) * x^(-1) mod N
  7. prediction    R10000 by two independent methods:
                   (a) 9000 forward iterations from R1000
                   (b) affine "jump-ahead": compose the map (R -> xR + beta) with itself by
                       square-and-multiply, then apply it 10000 times to the seed R0 at once

Usage:
  python c3_lcg_recover.py                      # uses the six values from the challenge
  python c3_lcg_recover.py v995 v996 ... v1000  # any six consecutive outputs
  python c3_lcg_recover.py --file outputs.txt   # one value per line
  python c3_lcg_recover.py --first-index 995 --target 10000
"""
import argparse
import sys
from math import gcd

CAPTURED = [
    318299696046626711999483884417707397410,
    223126820549839627128440081760318882590,
    213779838576419924058445070747843858054,
    273896330851058260072572556597768371988,
    283300543419363368127996527206050875551,
    253788207843902719792307804826244049535,
]


def recover_modulus(r):
    t = [r[i + 1] - r[i] for i in range(len(r) - 1)]
    u = [t[i + 2] * t[i] - t[i + 1] ** 2 for i in range(len(t) - 2)]
    n = 0
    for value in u:
        n = gcd(n, abs(value))
    return t, u, n


def recover_parameters(r):
    t, u, n = recover_modulus(r)
    if n <= max(r):
        raise ValueError("gcd is not larger than the outputs - not enough data or not an LCG")
    if gcd(t[0], n) != 1:
        raise ValueError("t0 is not invertible modulo N")
    x = t[1] * pow(t[0], -1, n) % n
    beta = (r[1] - x * r[0]) % n
    return t, u, n, x, beta


def step_back(value, x, beta, n, steps):
    x_inv = pow(x, -1, n)
    for _ in range(steps):
        value = (value - beta) * x_inv % n
    return value


def iterate(value, x, beta, n, steps):
    for _ in range(steps):
        value = (x * value + beta) % n
    return value


def jump(x, beta, n, k):
    """Returns (A, C) such that applying the LCG k times equals R -> A*R + C (mod N)."""
    a_total, c_total = 1, 0
    a, c = x, beta
    while k:
        if k & 1:
            a_total, c_total = a * a_total % n, (a * c_total + c) % n
        a, c = a * a % n, (a * c + c) % n
        k >>= 1
    return a_total, c_total


def main():
    ap = argparse.ArgumentParser(description="Recover an LCG from six consecutive outputs")
    ap.add_argument("values", nargs="*", help="six consecutive outputs in decimal")
    ap.add_argument("--file", help="text file with one output per line")
    ap.add_argument("--first-index", type=int, default=995, help="index of the first value (default 995)")
    ap.add_argument("--target", type=int, default=10000, help="index to predict (default 10000)")
    args = ap.parse_args()

    try:
        if args.file:
            # utf-8-sig also accepts files saved by Windows editors with a BOM
            with open(args.file, encoding="utf-8-sig") as fh:
                r = [int(line.strip()) for line in fh if line.strip()]
        elif args.values:
            r = [int(v) for v in args.values]
        else:
            r = CAPTURED
    except (OSError, ValueError) as e:
        sys.exit(f"could not read input: {e}")
    if len(r) != 6:
        sys.exit("exactly six consecutive outputs are required")
    first = args.first_index

    print("=== Input: six consecutive outputs ===")
    for i, v in enumerate(r):
        print(f"R{first + i} = {v}  ({len(str(v))} digits)")

    try:
        t, u, n, x, beta = recover_parameters(r)
    except ValueError as e:
        sys.exit(f"recovery failed: {e}")
    print("\n=== Step 1: differences t_i = R_(i+1) - R_i ===")
    for i, v in enumerate(t):
        print(f"t{i} = {v}")
    print("\n=== Step 2: u_i = t_(i+2)*t_i - t_(i+1)^2  (all are multiples of N) ===")
    for i, v in enumerate(u):
        print(f"u{i} = {v}")
    print("\n=== Step 3: modulus N = gcd(u0, u1, u2) ===")
    print(f"N = {n}  ({n.bit_length()} bits)")
    print(f"largest output > N/2: {max(r) > n // 2}  -> N cannot be a multiple k*N' (k >= 2) of the real modulus")
    print("\n=== Step 4: multiplier x = t1 * t0^-1 mod N ===")
    print(f"t0^-1 mod N = {pow(t[0], -1, n)}")
    print(f"x = {x}")
    print("\n=== Step 5: increment beta = R_first+1 - x * R_first mod N ===")
    print(f"beta = {beta}")

    print("\n=== Verification: recovered parameters reproduce the capture in order ===")
    state = r[0]
    all_ok = True
    for i in range(1, 6):
        state = (x * state + beta) % n
        ok = state == r[i]
        all_ok &= ok
        print(f"(x*R{first + i - 1} + beta) mod N = {state}  {'OK' if ok else 'MISMATCH'}")
    if not all_ok:
        sys.exit("verification failed")

    seed = step_back(r[0], x, beta, n, first)
    print("\n=== Internal state ===")
    print(f"current state R{first + 5} = {r[5]}")
    print(f"seed R0 (stepped back {first} times) = {seed}")
    check = iterate(seed, x, beta, n, first)
    print(f"forward check R0 -> R{first}: {'OK' if check == r[0] else 'MISMATCH'}")

    last = first + 5
    method_a = iterate(r[5], x, beta, n, args.target - last)
    a_coef, c_coef = jump(x, beta, n, args.target)
    method_b = (a_coef * seed + c_coef) % n
    print(f"\n=== Prediction R{args.target} ===")
    print(f"method A, {args.target - last} forward iterations from R{last}: {method_a}")
    print(f"method B, jump-ahead from R0 (A*R0 + C mod N):      {method_b}")
    print(f"methods agree: {method_a == method_b}")
    print(f"\nR{args.target} = {method_a}")


if __name__ == "__main__":
    main()
