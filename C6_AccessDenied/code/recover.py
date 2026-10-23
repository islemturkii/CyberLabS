#!/usr/bin/env python3
"""C6 - recovery: reverse the encodings and crack the one-way hash with a wordlist.

Method:
  1. Base64-decode STORED  -> 32 raw bytes           (undo b64.encode)
  2. bytes -> hex          -> rx, the target digest  (undo hex.decode)
  3. For each word in the wordlist, hash it and compare the digest to rx.
     Try SHA-256 first, then SHA3-256 and BLAKE2s (all produce 256-bit digests).

Usage:
    python recover.py --wordlist rockyou.txt
    python recover.py --wordlist rockyou.txt --algos sha256,sha3_256,blake2s
"""
import argparse, base64, hashlib, sys, time

STORED = "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--wordlist", required=True)
    ap.add_argument("--algos", default="sha256,sha3_256,blake2s")
    args = ap.parse_args()

    raw = base64.b64decode(STORED)          # undo b64.encode  -> 32 bytes
    target_hex = raw.hex()                   # undo hex.decode  -> rx (the digest we must match)
    print(f"Stored (Base64)   : {STORED}")
    print(f"Decoded length    : {len(raw)} bytes ({len(raw)*8} bits)")
    print(f"Target rx (hex)   : {target_hex}")
    print(f"Wordlist          : {args.wordlist}")
    algos = [a.strip() for a in args.algos.split(",")]
    print(f"Trying algorithms : {', '.join(algos)}\n")

    start = time.time(); tried = 0
    with open(args.wordlist, "r", encoding="latin-1", errors="ignore") as f:
        for line in f:
            pw = line.rstrip("\r\n")
            tried += 1
            for algo in algos:
                if hashlib.new(algo, pw.encode("utf-8")).hexdigest() == target_hex:
                    dt = time.time() - start
                    print(f"[+] PASSWORD FOUND")
                    print(f"    password   : {pw}")
                    print(f"    algorithm  : {algo}")
                    print(f"    tried      : {tried:,} words in {dt:.1f}s")
                    print(f"\nVerify with: python verifier.py \"{pw}\" --algo {algo}")
                    return
            if tried % 1_000_000 == 0:
                print(f"    ... {tried:,} words tried", file=sys.stderr)
    print(f"[-] Not found after {tried:,} words. Try a bigger wordlist or rules "
          f"(e.g. hashcat -m 1400 with best64/dive, or masks around ELTE/2026).")

if __name__ == "__main__":
    main()
