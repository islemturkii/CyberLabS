#!/usr/bin/env python3
"""
C5 - Legacy IoT Authentication

Reference implementation of the gateway's "IoT Device Authentication Algorithm"
(Algorithm 2 in the brief) and the single-query key-recovery attack.

The gateway holds a secret 64-bit embedded key K1. For a message m and a
caller-supplied DES key K2 it computes a token:

    x <- m
    for each bit k_i of K1, left to right:          # 64 iterations
        y <- E_K2(x) XOR D_K2(x) XOR x
        x <- E_K2(y) if k_i == 1 else D_K2(y)
    token <- x XOR K1 XOR SID

where E / D are DES encrypt / decrypt of a single 8-byte block (ECB, no
padding), and SID is the public sensor identifier. The gateway refuses any K2
that is literally one of the four canonical DES weak keys.

Dependency: pycryptodome  (pip install pycryptodome)

Both the authenticator and the attack take the four captured examples / the six
style inputs as plain 16-hex-character strings, exactly as the gateway shows
them.
"""

from Crypto.Cipher import DES

# Public sensor identifier returned by the gateway: hex 53454E534F522D31 = "SENSOR-1"
SID = bytes.fromhex("53454E534F522D31")

# The four canonical DES weak keys (odd parity), as the gateway's blacklist
# stores them. A weak key K has the property DES_E_K == DES_D_K.
CANONICAL_WEAK_KEYS = {
    "0101010101010101",
    "fefefefefefefefe",
    "e0e0e0e0f1f1f1f1",
    "1f1f1f1f0e0e0e0e",
}


def _des(key8):
    return DES.new(key8, DES.MODE_ECB)


def E(key8, block8):
    """DES encryption of one 8-byte block."""
    return _des(key8).encrypt(block8)


def D(key8, block8):
    """DES decryption of one 8-byte block."""
    return _des(key8).decrypt(block8)


def xor(a, b):
    return bytes(x ^ y for x, y in zip(a, b))


def is_blacklisted(k2_bytes):
    """Reproduce the gateway's (flawed) weak-key check: literal membership only."""
    return k2_bytes.hex() in CANONICAL_WEAK_KEYS


def _bits_msb_first(key8):
    """64 bits of K1, most-significant bit of byte 0 first ('left to right')."""
    return [(byte >> (7 - i)) & 1 for byte in key8 for i in range(8)]


def authenticate(m, k2, k1, *, enforce_weak_check=True):
    """Run Algorithm 2. m, k2, k1 are 8-byte values.

    Returns the 8-byte token. Raises ValueError if k2 is blacklisted and
    enforce_weak_check is on (mirrors the real gateway's line 1).
    """
    if enforce_weak_check and is_blacklisted(k2):
        raise ValueError("transport_key rejected: canonical DES weak key")

    x = m
    for bit in _bits_msb_first(k1):
        y = xor(xor(E(k2, x), D(k2, x)), x)
        x = E(k2, y) if bit == 1 else D(k2, y)
    return xor(xor(x, k1), SID)


# --------------------------------------------------------------------------
# The attack
# --------------------------------------------------------------------------
#
# A DES key's low bit in each byte is a parity bit that the cipher ignores.
# So 0x00 and 0x01 bytes give the identical 56-bit DES key: 0000000000000000
# behaves exactly like the weak key 0101010101010101 (E == D) but is NOT on
# the blacklist. Any such parity variant of a weak key bypasses line 1.
#
# With a weak K2, E_K2 == D_K2, so each round's
#     y = E(x) XOR D(x) XOR x = E(x) XOR E(x) XOR x = x
# and then x = E(y) = D(y) = E(x) regardless of the secret bit k_i. A weak key
# is an involution (E(E(x)) == x), and there are 64 rounds (even), so the whole
# loop returns x_final = m. The token collapses to:
#
#     token = m XOR K1 XOR SID   =>   K1 = token XOR m XOR SID
#
# One query with any message recovers the full 64-bit embedded key.

# A weak-key parity variant that is NOT a canonical weak key. 0x00 bytes share
# the 7 high bits of 0x01, so this is the weak key 0101010101010101 in disguise.
ATTACK_TRANSPORT_KEY = bytes.fromhex("0000000000000000")


def recover_k1_from_token(token, m):
    """Recover the embedded key from one weak-key query: K1 = token XOR m XOR SID."""
    return xor(xor(token, m), SID)


def attack(query_fn, message=bytes.fromhex("0011223344556677")):
    """Perform the attack using a callable gateway.

    query_fn(message_hex, transport_key_hex) -> token_hex, mirroring the
    network service. Returns (k1_bytes, transcript_dict).
    """
    m_hex = message.hex()
    k2_hex = ATTACK_TRANSPORT_KEY.hex()
    token_hex = query_fn(m_hex, k2_hex)
    token = bytes.fromhex(token_hex)
    k1 = recover_k1_from_token(token, message)
    transcript = {
        "request": {"op": "authenticate", "message": m_hex, "transport_key": k2_hex},
        "token": token_hex,
        "SID": SID.hex(),
        "recovered_K1": k1.hex(),
        "formula": "K1 = token XOR message XOR SID",
    }
    return k1, transcript


if __name__ == "__main__":
    import os

    # Self-test: stand up a local gateway with a random secret key and break it.
    secret = os.urandom(8)

    def local_gateway(message_hex, transport_key_hex):
        return authenticate(
            bytes.fromhex(message_hex), bytes.fromhex(transport_key_hex), secret
        ).hex()

    k1, t = attack(local_gateway)
    print("secret embedded K1 :", secret.hex())
    print("recovered K1       :", k1.hex())
    print("attack succeeded   :", k1 == secret)
    print("transport_key used :", t["request"]["transport_key"], "(weak-key parity variant, not blacklisted)")
