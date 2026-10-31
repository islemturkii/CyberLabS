# Challenge 6 — Access Denied

**Course:** Cyber Security Lab II (ELTE) · **Student:** Islem Turki · **NEPTUN:** WYEM7U

**Recovered password for `ELTE_2026`: `aLkM8`** (course evidence — not reused outside this exercise)

---

## 1. Objective

An internal authentication service lost its password database; only its validation routine survives:

```
AuthClass ELTE_2026_university
{
    self.username = ELTE_2026
    rx = Crypt_SECRET_hash(passwd.input)
    if b64.encode(hex.decode(rx)) == "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="
        { "Access granted!" }
}
```

The routine is the only authoritative artifact. The task is to reproduce the transformation, recover a password that returns *Access granted!*, and explain why the construction permits recovery.

## 2. Trace of the routine (5 pts)

Reading the routine from the **stored value backwards** to the **password forwards**, there are exactly three operations between the input and the comparison. Each is classified as a reversible encoding, a one-way transformation, or a comparison.

| # | Operation in the routine | Type | Byte order / representation | Reversible from the stored value? |
|---|---|---|---|---|
| 1 | `rx = Crypt_SECRET_hash(passwd.input)` | **One-way cryptographic hash** (SHA-256; see §3) | input = UTF-8 bytes of the password; output `rx` = 64-character lowercase **hex string** of a 256-bit digest | **No** — a hash cannot be inverted |
| 2 | `hex.decode(rx)` | **Reversible encoding** | 64 hex chars → 32 **raw bytes** (the digest itself) | Yes |
| 3 | `b64.encode(...)` | **Reversible encoding** | 32 raw bytes → 44-character **Base64 string** | Yes |
| — | `== "Ey7o…WLyY="` | **String comparison** | compares the Base64 string to the stored constant | — |

**Undoing the encodings (steps 3 → 2) to expose the one-way target:**

```
STORED  = "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="   (Base64, 44 chars)
base64_decode(STORED) = 32 bytes
  = 132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26   (hex)
```

These 32 bytes **are** `rx` interpreted as raw bytes — i.e. the SHA-256 digest of the password. Base64 and hex are pure representation changes (no key, no secret), so anyone holding the stored value trivially recovers the digest. **The only protection in the whole routine is the hash in step 1.** That is the point at which password protection begins and ends.

## 3. Recovering the password (10 pts)

### 3.1 Confirming the hash

The stored value decodes to exactly 32 bytes = 256 bits, identifying a 256-bit digest. SHA-256 is the natural candidate, and recovery (§3.3) confirms it: `SHA-256("aLkM8")` reproduces the stored value bit-for-bit. (SHA3-256, Keccak-256, BLAKE2s, BLAKE3 and SHA-512/256 were also tested and ruled out.)

### 3.2 Why a dictionary attack is not enough

Because the hash is unsalted and fast, the standard approach is an offline guessing attack: hash each candidate and compare to the target digest. A large dictionary attack was run first and **failed**:

- Full **rockyou** (14.3M) — plain, with best64/dive rules, UTF-8 **and** UTF-16, and salted with the username / class name / "SECRET".
- English, German and Hungarian dictionaries and a "most-probable passwords" list, with case/suffix mutations.
- ~**16.4M** additional leaked passwords (xato-net, openwall, dutch, 000webhost, bt4, md5decryptor).
- All of the above across SHA-256, SHA3-256, Keccak-256, BLAKE2s, BLAKE3 and SHA-512/256.

Nothing matched, because **`aLkM8` is not a real-world password** — it is a short, random-looking mixed-case string that appears in no leak corpus.

### 3.3 The attack that works: incremental brute force

A short secret behind a fast unsalted hash falls to an **exhaustive search by length** over the character set, independent of any wordlist:

```bash
echo 132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26 > target.hash
hashcat -m 1400 -a 3 -O target.hash --increment --increment-min 1 --increment-max 6 '?a?a?a?a?a?a'
hashcat -m 1400 target.hash --show
#  132ee805…962f26:aLkM8
```

`-m 1400` = raw SHA-256, `-a 3` = mask/brute-force, `?a` = the full printable ASCII set, `--increment` = try lengths 1,2,3,… in turn. The five-character password is found in **seconds**. A tool-free equivalent is provided in `code/recover_mask.py` (pure-Python incremental search over the same character set).

**Recovered password: `aLkM8`** — UTF-8 bytes `61 4c 6b 4d 38`.

## 4. The compatible verifier (5 pts)

`code/verifier.py` re-implements the recovered routine **without altering its behaviour** and prints every intermediate representation. It depends only on the Python 3 standard library (`base64`, `hashlib`) and runs from a clean checkout.

**Accepted branch** — `python3 code/verifier.py "aLkM8"`:

```
Input (password)      : aLkM8
Input bytes (UTF-8)   : 614c6b4d38
Hash algorithm        : sha256
rx = hash hex (64)    : 132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26
hex.decode(rx) bytes  : 132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26
b64.encode(...)       : Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY=
Expected (STORED)     : Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY=
Comparison            : EQUAL
Result                : Access granted!
```

**Negative test, one character changed** (`8` → `9`) — `python3 code/verifier.py "aLkM9"`:

```
rx = hash hex (64)    : 408278a50a8159e5d4fc729c536ffa2ff98fd56e5558e26fe42c3f80f98ebe0c
b64.encode(...)       : QIJ4pQqBWeXU/HKcU2/6L/mP1W5VWOJv5Cw/gPmOvgw=
Expected (STORED)     : Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY=
Comparison            : different
Result                : Access denied
```

**Which intermediate value changes:** flipping the last character changes `rx` — the SHA-256 digest — *completely* (the avalanche effect). Because `hex.decode(rx)` and `b64.encode(...)` are deterministic functions of `rx`, they change too, and the comparison fails. The username and the two encodings are unchanged; only the hash output and everything derived from it differ. Recovery is reproducible: a second run of the verifier with no manual editing of the intermediates re-accepts `aLkM8` and re-rejects `aLkM9`. Full transcript: `evidence/transcript.txt`.

## 5. Design flaw and remediation (5 pts)

**Flaw.** The routine protects the password with a **single pass of an unsalted, general-purpose fast hash (SHA-256)**, then wraps it in reversible encodings. This fails on three counts:

1. **No salt** — identical passwords yield identical digests; the stored value can be attacked with precomputed/rainbow tables and the work is not per-user.
2. **Fast hash** — SHA-256 is designed to be cheap, so a GPU tries billions of guesses per second. A short secret like a 5-character password is exhausted almost instantly (as shown).
3. **Reversible wrapping adds nothing** — Base64 and hex are encodings, not secrets, so they give an attacker who holds the stored value the raw digest for free.

Password protection effectively stops at the hash: against a short input it provides no meaningful resistance.

**Remediation — a modern password-verification design:**

- Store `Argon2id` (or scrypt / bcrypt) output, **not** a bare SHA-256 digest. Use a **unique random salt per password** and tuned cost parameters (e.g. Argon2id ~64–256 MiB memory, a few iterations) so each guess is expensive.
- **Compare in constant time** and compare the KDF output directly — never wrap it in reversible encodings and never do a short-circuiting string compare.
- Add defence in depth: server-side **pepper** in an HSM/secret store, **rate limiting**/lockout and monitoring on the login path, and enforce minimum password length/entropy so short secrets like `aLkM8` can't be chosen.
- Example: `password_hash($pw, PASSWORD_ARGON2ID)` / `password_verify(...)` in PHP, or `argon2` / `passlib` in Python.

With a per-password salt and a memory-hard KDF, the same offline brute force that recovered `aLkM8` in seconds becomes computationally infeasible.

## 6. Reproducibility

- **Dependencies:** Python 3 (standard library only) for `verifier.py` and `recover_mask.py`; `hashcat` (optional) for the fast recovery in §3.3.
- **From a clean checkout:**
  `python3 code/verifier.py "aLkM8"` → *Access granted!* · `python3 code/verifier.py "aLkM9"` → *Access denied* · `python3 code/recover_mask.py` → re-derives `aLkM8`.

## 7. Deliverables in this folder

- `routine.txt` — the original recovered routine.
- `code/verifier.py` — compatible verifier (prints all intermediates).
- `code/recover.py` — initial dictionary attack (documents why it fails).
- `code/recover_mask.py` — the brute-force recovery that finds `aLkM8`.
- `evidence/transcript.txt` — accepted + negative-test transcript.
- `evidence/02_hashcat_recovery.txt` — hashcat recovery transcript.
- `report/C6_report.md` — this report.
