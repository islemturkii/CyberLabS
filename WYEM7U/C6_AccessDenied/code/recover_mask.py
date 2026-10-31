#!/usr/bin/env python3
"""C6 - Access Denied : password recovery by SHA-256 brute force (mask / incremental).

Why a mask, not a wordlist:
    The recovered routine stores  b64.encode(hex.decode(SHA-256(password))).
    Undo the two reversible encodings to get the 32-byte target digest, then
    find a preimage. A full dictionary attack (rockyou + many leaked-password
    lists + language dictionaries, with rules) did NOT find it, because the
    password is a short, random-looking mixed-case string ("aLkM8") rather than
    a real-world password. Short passwords fall instantly to an incremental
    brute force over the character set, which is the whole point of the challenge:
    an unsalted single-pass fast hash gives no protection to a short secret.

Reference recovery (what actually found it), using hashcat mode 1400 = raw SHA-256:

    # target.hash contains the 64-hex-char digest on one line
    hashcat -m 1400 -a 3 -O target.hash \\
            --increment --increment-min 1 --increment-max 6 '?a?a?a?a?a?a'
    hashcat -m 1400 target.hash --show        # -> ...:aLkM8

This script reproduces the recovery with no external tools: a pure-Python
incremental brute force over the printable ASCII set. It stops as soon as it
reaches the known solution length, so it finishes quickly; raise MAX_LEN to
search further. Any candidate is confirmed with the exact routine.

Usage:
    python3 recover_mask.py                 # brute force, print the password
    python3 recover_mask.py --max-len 6     # search up to 6 characters
"""
import argparse, base64, hashlib, itertools, string, sys, time

STORED = "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="
TARGET = base64.b64decode(STORED)                 # undo b64.encode  -> 32 bytes
CHARSET = (string.ascii_lowercase + string.ascii_uppercase
           + string.digits + string.punctuation + " ")  # hashcat '?a'


def matches(password: str) -> bool:
    """The recovered routine: Access granted iff this is True."""
    rx = hashlib.sha256(password.encode("utf-8")).hexdigest()   # Crypt_SECRET_hash
    return base64.b64encode(bytes.fromhex(rx)) == STORED.encode()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--max-len", type=int, default=5,
                    help="maximum password length to search (default 5)")
    args = ap.parse_args()

    print(f"Stored (Base64) : {STORED}")
    print(f"Target digest   : {TARGET.hex()}")
    print(f"Charset size    : {len(CHARSET)} (printable ASCII)")
    print(f"Searching lengths 1..{args.max_len}\n")

    start, tried = time.time(), 0
    for length in range(1, args.max_len + 1):
        for combo in itertools.product(CHARSET, repeat=length):
            pw = "".join(combo)
            tried += 1
            if matches(pw):
                dt = time.time() - start
                print(f"[+] PASSWORD FOUND : {pw!r}")
                print(f"    length         : {length}")
                print(f"    tried          : {tried:,} candidates in {dt:.1f}s")
                print(f"\nVerify with: python3 verifier.py \"{pw}\"")
                return 0
        print(f"    ... length {length} exhausted", file=sys.stderr)
    print("[-] Not found within the length limit; raise --max-len.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
