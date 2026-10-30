#!/usr/bin/env python3
"""
C5 - key recovery driver.

Usage
-----
  # 1) Prove the attack self-contained (local gateway, random secret):
  python recover_c5.py selftest

  # 2) Recover K1 from the real gateway over the network (one query):
  python recover_c5.py attack --host 127.0.0.1 --port 8080

  # 3) Recover K1 directly from a token you already captured:
  python recover_c5.py from-token --message 0011223344556677 --token <16 hex>

  # 4) Once K1 is known, reproduce the four observed examples exactly
  #    (auto-detects the gateway's bit-order / branch convention):
  python recover_c5.py verify --k1 <16 hex>

The four observed examples (all with transport key 133457799BBCDFF1) are
embedded below so `verify` is a single command.
"""

import argparse
import json
import socket
import sys

from legacy_auth import (
    SID,
    ATTACK_TRANSPORT_KEY,
    CANONICAL_WEAK_KEYS,
    authenticate,
    recover_k1_from_token,
    xor,
    E,
    D,
)

# message, token  (transport key is 133457799BBCDFF1 for all four)
OBSERVED_EXAMPLES = [
    ("0011223344556677", "5A5E9917B08C6D36"),
    ("0000000000000000", "8FAB2CA089FFF3C9"),
    ("FFFFFFFFFFFFFFFF", "E93AFFF46E882DFA"),
    ("0123456789ABCDEF", "75257F998AA73A2F"),
]
OBSERVED_K2 = bytes.fromhex("133457799BBCDFF1")


def net_query(host, port):
    """Return a query_fn that talks JSON to the real gateway."""

    def q(message_hex, transport_key_hex):
        req = {
            "op": "authenticate",
            "message": message_hex,
            "transport_key": transport_key_hex,
        }
        with socket.create_connection((host, port), timeout=10) as s:
            s.sendall((json.dumps(req) + "\n").encode())
            data = b""
            while b"\n" not in data:
                chunk = s.recv(4096)
                if not chunk:
                    break
                data += chunk
        resp = json.loads(data.decode().strip())
        # Accept a few plausible field names for the returned token.
        for k in ("token", "authentication_token", "auth_token", "result"):
            if k in resp:
                return resp[k]
        raise RuntimeError("no token field in gateway response: %r" % resp)

    return q


def cmd_selftest(_):
    import os

    secret = os.urandom(8)

    def local(m_hex, k2_hex):
        return authenticate(bytes.fromhex(m_hex), bytes.fromhex(k2_hex), secret).hex()

    from legacy_auth import attack

    k1, t = attack(local)
    print(json.dumps(t, indent=2))
    print("secret   K1:", secret.hex())
    print("recovered  :", k1.hex())
    print("SUCCESS" if k1 == secret else "FAILURE")
    return 0 if k1 == secret else 1


def cmd_attack(args):
    from legacy_auth import attack

    k1, t = attack(net_query(args.host, args.port))
    print(json.dumps(t, indent=2))
    print("recovered K1:", k1.hex())
    return 0


def cmd_from_token(args):
    m = bytes.fromhex(args.message)
    token = bytes.fromhex(args.token)
    k1 = recover_k1_from_token(token, m)
    print(json.dumps(
        {
            "message": m.hex(),
            "transport_key": ATTACK_TRANSPORT_KEY.hex(),
            "token": token.hex(),
            "SID": SID.hex(),
            "recovered_K1": k1.hex(),
            "formula": "K1 = token XOR message XOR SID",
        },
        indent=2,
    ))
    return 0


def _auth_variant(m, k2, k1, bit_order, enc_for_one):
    """Authenticator with selectable conventions, for calibration only."""
    if bit_order == "msb":
        bits = [(b >> (7 - i)) & 1 for b in k1 for i in range(8)]
    else:
        bits = [(b >> i) & 1 for b in k1 for i in range(8)]
    x = m
    for bit in bits:
        y = xor(xor(E(k2, x), D(k2, x)), x)
        one = E(k2, y) if enc_for_one else D(k2, y)
        zero = D(k2, y) if enc_for_one else E(k2, y)
        x = one if bit == 1 else zero
    return xor(xor(x, k1), SID)


def cmd_verify(args):
    k1 = bytes.fromhex(args.k1)
    examples = [(bytes.fromhex(m), bytes.fromhex(t)) for m, t in OBSERVED_EXAMPLES]

    # Default convention (matches legacy_auth.authenticate).
    default_ok = all(authenticate(m, OBSERVED_K2, k1) == t for m, t in examples)
    print("recovered K1          :", k1.hex())
    print("default convention    :", "reproduces all 4 examples" if default_ok
          else "does not match - searching conventions")

    if default_ok:
        for m, t in examples:
            got = authenticate(m, OBSERVED_K2, k1)
            print(f"  m={m.hex()}  token={got.hex()}  expected={t.hex()}  {'OK' if got==t else 'MISMATCH'}")
        return 0

    # Calibrate over the 4 possible pseudocode conventions.
    for bit_order in ("msb", "lsb"):
        for enc_for_one in (True, False):
            if all(_auth_variant(m, OBSERVED_K2, k1, bit_order, enc_for_one) == t
                   for m, t in examples):
                print(f"matched convention    : bit_order={bit_order}, "
                      f"x<-E(y) when k={'1' if enc_for_one else '0'}")
                for m, t in examples:
                    got = _auth_variant(m, OBSERVED_K2, k1, bit_order, enc_for_one)
                    print(f"  m={m.hex()}  token={got.hex()}  expected={t.hex()}  OK")
                return 0

    print("No convention reproduced the examples with this K1.")
    print("Either K1 is wrong or the gateway's E/D primitive differs from DES-ECB.")
    return 1


def cmd_proof(_):
    """Demonstrate why a weak-key query defeats all 64 rounds."""
    import os

    weak = bytes.fromhex("0101010101010101")  # canonical, blacklisted
    atk = ATTACK_TRANSPORT_KEY                 # 0000000000000000, NOT blacklisted
    print("Why the weak-key attack survives all 64 rounds")
    print("=" * 62)
    print("canonical weak key :", weak.hex(), "(blacklisted:",
          weak.hex() in CANONICAL_WEAK_KEYS, ")")
    print("attack key         :", atk.hex(), " (blacklisted:",
          atk.hex() in CANONICAL_WEAK_KEYS, ")")
    print()
    b = os.urandom(8)
    print("1) DES ignores key parity bits, so the two keys are the SAME cipher key:")
    print("   E_weak(b) =", E(weak, b).hex())
    print("   E_atk (b) =", E(atk, b).hex(), " equal:", E(weak, b) == E(atk, b))
    print()
    print("2) For the attack key, encryption == decryption (E == D):")
    print("   E(x)==D(x) over 1000 random x:",
          all(E(atk, (x := os.urandom(8))) == D(atk, x) for _ in range(1000)))
    print()
    print("3) Each round y = E(x) XOR D(x) XOR x = x, and both branches equal E(x),")
    print("   so the secret bit is never read. E is an involution, E(E(x))==x:")
    print("   E(E(x))==x over 1000 random x:",
          all(E(atk, E(atk, (x := os.urandom(8)))) == x for _ in range(1000)))
    print()
    x = x0 = os.urandom(8)
    for _ in range(64):
        x = E(atk, x)
    print("4) 64 rounds is even, so E^64(m) = m and token = m XOR K1 XOR SID:")
    print("   E^64(m) == m:", x == x0)
    return 0


def main():
    p = argparse.ArgumentParser(description="C5 legacy IoT key recovery")
    sub = p.add_subparsers(dest="cmd", required=True)

    sub.add_parser("selftest")

    a = sub.add_parser("attack")
    a.add_argument("--host", default="127.0.0.1")
    a.add_argument("--port", type=int, default=8080)

    f = sub.add_parser("from-token")
    f.add_argument("--message", default="0011223344556677")
    f.add_argument("--token", required=True)

    v = sub.add_parser("verify")
    v.add_argument("--k1", required=True)

    sub.add_parser("proof")

    args = p.parse_args()
    return {
        "selftest": cmd_selftest,
        "attack": cmd_attack,
        "from-token": cmd_from_token,
        "verify": cmd_verify,
        "proof": cmd_proof,
    }[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
