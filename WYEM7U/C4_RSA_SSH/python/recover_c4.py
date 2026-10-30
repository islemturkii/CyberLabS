#!/usr/bin/env python3
"""
C4 - I Lost My SSH Private Key
Recover an RSA private key from a public key whose primes were generated badly.

Weakness: one prime p was generated so that (p - 1) is "smooth", i.e. it factors
entirely into small primes. A prime whose p-1 has no large factor is broken by
Pollard's p-1 algorithm, which recovers p directly from the modulus N alone.

Usage:
    python3 recover_c4.py [public_key.pem]

Dependency: cryptography  (pip install cryptography)
Everything else is Python standard library.
"""
import sys
from math import gcd
from cryptography.hazmat.primitives.serialization import (
    load_pem_public_key, load_pem_private_key,
    Encoding, PrivateFormat, PublicFormat, NoEncryption,
)
from cryptography.hazmat.primitives.asymmetric import rsa


def is_probable_prime(n, rounds=(2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)):
    """Deterministic Miller-Rabin for the bases that cover all 64-bit n and are
    overwhelmingly reliable for large n."""
    if n < 2:
        return False
    for sp in rounds:
        if n % sp == 0:
            return n == sp
    d, r = n - 1, 0
    while d % 2 == 0:
        d //= 2
        r += 1
    for a in rounds:
        x = pow(a, d, n)
        if x in (1, n - 1):
            continue
        for _ in range(r - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def pollard_pm1(n, b1=200000):
    """Pollard's p-1 factorization.

    If a prime factor p of n has (p - 1) that is b1-smooth, then for
    a = 2 raised to lcm(1..b1), a == 1 (mod p), so gcd(a - 1, n) reveals p.
    We accumulate the exponent prime by prime and test the gcd periodically.
    """
    a = 2
    j = 2
    while j <= b1:
        a = pow(a, j, n)
        if j % 10000 == 0:
            g = gcd(a - 1, n)
            if 1 < g < n:
                return g
        j += 1
    g = gcd(a - 1, n)
    return g if 1 < g < n else None


def smoothness_profile(m, bound=3_000_000):
    """Trial-factor m up to `bound`; return {prime: exp} and the leftover cofactor."""
    factors = {}
    x = m
    d = 2
    while d < bound and d * d <= x:
        while x % d == 0:
            factors[d] = factors.get(d, 0) + 1
            x //= d
        d += 1 if d == 2 else 2
    return factors, x


def main():
    pem_path = sys.argv[1] if len(sys.argv) > 1 else "public.pub"
    pub = load_pem_public_key(open(pem_path, "rb").read())
    n = pub.public_numbers().n
    e = pub.public_numbers().e

    print("[*] Loaded public key from", pem_path)
    print("    N bit length :", n.bit_length())
    print("    public exp e :", e)

    print("[*] Factoring N with Pollard's p-1 ...")
    p = pollard_pm1(n, b1=200000)
    if p is None:
        print("[!] p-1 with B1=200000 failed; retrying with B1=2000000 ...")
        p = pollard_pm1(n, b1=2_000_000)
    if p is None:
        print("[!] Could not factor with Pollard p-1.")
        sys.exit(1)
    q = n // p
    assert p * q == n, "product check failed"
    if p > q:
        p, q = q, p

    print("[+] Recovered factors:")
    print("    p prime?", is_probable_prime(p), "(", p.bit_length(), "bits )")
    print("    q prime?", is_probable_prime(q), "(", q.bit_length(), "bits )")

    # Show WHY it was weak: which prime has a smooth p-1.
    for name, val in (("p-1", p - 1), ("q-1", q - 1)):
        fac, cof = smoothness_profile(val)
        largest = max(fac) if fac else 1
        smooth = cof == 1 or (cof > 1 and is_probable_prime(cof) and cof < 10 ** 6)
        lab = "SMOOTH (weak)" if smooth and (cof == 1 or cof < 10 ** 6) else "has a large prime factor (strong)"
        biggest = cof if cof > largest else largest
        print(f"    {name}: largest prime factor = {biggest if cof>1 else largest}"
              f"  -> {lab}")

    # Reconstruct the private key.
    phi = (p - 1) * (q - 1)
    d = pow(e, -1, phi)
    dmp1 = d % (p - 1)
    dmq1 = d % (q - 1)
    iqmp = pow(q, -1, p)
    priv = rsa.RSAPrivateNumbers(
        p, q, d, dmp1, dmq1, iqmp, rsa.RSAPublicNumbers(e, n)
    ).private_key()

    print("[+] Reconstructed private key:")
    print("    phi(N) bits :", phi.bit_length())
    print("    d bits      :", d.bit_length())

    # Validate: modulus identity + encrypt/decrypt round-trip + public match.
    assert p * q == n
    m = 0x1234567890ABCDEF1337CAFEBABE
    assert pow(pow(m, e, n), d, n) == m, "round-trip failed"
    derived_pub = priv.public_key().public_bytes(
        Encoding.PEM, PublicFormat.SubjectPublicKeyInfo
    )
    orig_pub = pub.public_bytes(Encoding.PEM, PublicFormat.SubjectPublicKeyInfo)
    print("    modulus identical to input :", p * q == n)
    print("    encrypt/decrypt round-trip :", pow(pow(m, e, n), d, n) == m)
    print("    derived public key matches :", derived_pub == orig_pub)

    # Emit the key material.
    pem = priv.private_bytes(Encoding.PEM, PrivateFormat.TraditionalOpenSSL, NoEncryption())
    open("recovered_key.pem", "wb").write(pem)
    openssh = priv.private_bytes(Encoding.PEM, PrivateFormat.OpenSSH, NoEncryption())
    open("id_rsa", "wb").write(openssh)
    pub_ssh = priv.public_key().public_bytes(Encoding.OpenSSH, PublicFormat.OpenSSH)
    open("id_rsa.pub", "wb").write(pub_ssh + b" recovered@cyberlab2\n")
    print("[+] Wrote recovered_key.pem, id_rsa (OpenSSH), id_rsa.pub")


if __name__ == "__main__":
    main()
