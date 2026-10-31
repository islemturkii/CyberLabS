# C6 — Access Denied

Recover the valid password for user `ELTE_2026` from a recovered authentication routine, and explain why the construction permits recovery.

**Recovered password:** `aLkM8` (course evidence — not reused outside this exercise).

## The routine
```
rx = Crypt_SECRET_hash(passwd.input)              # one-way hash (SHA-256)
if b64.encode(hex.decode(rx)) == STORED           # two reversible encodings
    "Access granted!"
```
`STORED = "Ey7oBe1cuGLLD2hvwcR1L/bDRi+kvGdN3MkxFkyWLyY="`. Base64 and hex are reversible and undo to the 32-byte target digest `132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26`; the only one-way step is SHA-256.

## Files
- `routine.txt` — the recovered routine (the only authoritative artifact).
- `code/verifier.py` — re-implements the routine and prints every intermediate representation.
- `code/recover.py` — initial dictionary attack (documents why it fails).
- `code/recover_mask.py` — brute-force-by-length recovery that finds `aLkM8` (no external tools).
- `evidence/` — screenshots (`01`–`07`) and text transcripts.
- `report/C6_report.docx` / `C6_report.pdf` — full report (trace, recovery, verifier, remediation).

## Dependencies
Python 3 (standard library only). `hashcat` optional, for the fast recovery.

## Reproduce (from a clean checkout, inside this folder)
```
python code/verifier.py "aLkM8"     # -> Access granted!   (accepted branch)
python code/verifier.py "aLkM9"     # -> Access denied     (negative test, one char changed)
python code/recover_mask.py         # -> PASSWORD FOUND : 'aLkM8'
# optional fast recovery with hashcat:
echo 132ee805ed5cb862cb0f686fc1c4752ff6c3462fa4bc674ddcc931164c962f26 > target.hash
hashcat -m 1400 -a 3 -O target.hash --increment --increment-min 1 --increment-max 6 "?a?a?a?a?a?a"
```

## Design flaw / fix
Unsalted single-pass fast hash (SHA-256) wrapped in reversible encodings → trivial offline brute force of a short password. Fix: Argon2id (or scrypt/bcrypt) with a per-password random salt and tuned cost, constant-time comparison, rate limiting, and a minimum-length policy.
