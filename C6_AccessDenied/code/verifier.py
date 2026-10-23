#!/usr/bin/env python3
"""C6 - verifier: re-implements the recovered authentication routine exactly.

Recovered routine:
    rx = Crypt_SECRET_hash(passwd.input)       # one-way hash -> hex string
    if b64.encode(hex.decode(rx)) == STORED:   # two reversible encodings
        "Access granted!"

Crypt_SECRET_hash is a 256-bit hash (the stored value decodes to 32 bytes).
Task 2 confirms it is SHA-256; pass --algo to try another.

Usage:
    python verifier.py "<password>"            # test one password
    python verifier.py "<password>" --algo sha3_256
"""
import argparse, base64, hashlib

STORED = "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="   # expected value from the brief

def routine(password: str, algo: str):
    h = hashlib.new(algo)
    h.update(password.encode("utf-8"))      # input: UTF-8 bytes of the password
    rx = h.hexdigest()                      # Crypt_SECRET_hash -> 64-char hex STRING
    raw = bytes.fromhex(rx)                 # hex.decode(rx)     -> 32 raw BYTES
    b64 = base64.b64encode(raw).decode()    # b64.encode(...)    -> Base64 STRING
    return rx, raw, b64

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("password")
    ap.add_argument("--algo", default="sha256")
    args = ap.parse_args()

    rx, raw, b64 = routine(args.password, args.algo)
    granted = (b64 == STORED)

    print(f"Input (password)      : {args.password}")
    print(f"Input bytes (UTF-8)   : {args.password.encode('utf-8').hex()}")
    print(f"Hash algorithm        : {args.algo}")
    print(f"rx = hash hex (64)    : {rx}")
    print(f"hex.decode(rx) bytes  : {raw.hex()}")
    print(f"b64.encode(...)       : {b64}")
    print(f"Expected (STORED)     : {STORED}")
    print(f"Comparison            : {'EQUAL' if granted else 'different'}")
    print(f"Result                : {'Access granted!' if granted else 'Access denied'}")

if __name__ == "__main__":
    main()
