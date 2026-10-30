# C5 - Legacy IoT Authentication

Recover the private 64-bit embedded key `K1` from a black-box sensor gateway
(firmware `DES-AUTH-2026`) using only normal authentication queries.

## Result

| Item | Value |
|------|-------|
| Public SID | `53454E534F522D31` (ASCII `SENSOR-1`) |
| Design error | Weak-key blacklist checks the *literal* key, but DES ignores parity bits |
| Attack key `K2` | `0000000000000000` (parity variant of weak key `0101010101010101`, not blacklisted) |
| Effect | With a weak `K2`, `E = D` so every round collapses to the identity; 64 rounds leave `x_final = m` |
| Recovery | `K1 = token XOR message XOR SID`, from a single query with any message |
| Queries needed | 1 |

The real embedded `K1` is a high-entropy 64-bit value, so it is obtained by
sending one crafted query to the live gateway (see **Recover the real key**).
The attack, the reference gateway, and the client-server demo are all verified
and reproducible offline.

## The flaw in one paragraph

The gateway refuses a transport key only if it is *literally* one of the four
canonical DES weak keys (`0101010101010101`, `FEFEFEFEFEFEFEFE`,
`E0E0E0E0F1F1F1F1`, `1F1F1F1F0E0E0E0E`). But DES treats the low bit of every key
byte as a parity bit and ignores it, so `0000000000000000` is the *same* 56-bit
key as `0101010101010101`: it is cryptographically weak (`E == D`) yet is not on
the blacklist, so it is accepted. For a weak key each round computes
`y = E(x) XOR D(x) XOR x = x`, and `x <- E(y) = D(y) = E(x)` no matter what the
secret bit is, so the 64 secret bits of `K1` never influence the state. A weak
key is its own inverse and 64 is even, so the loop returns `x_final = m` and the
token degenerates to `token = m XOR K1 XOR SID`. One query reveals `K1`.

## Layout

```
code/
  legacy_auth.py       reference authenticator (Algorithm 2) + attack core
  recover_c5.py        CLI: selftest | attack | from-token | verify
  gateway_server.py    socket model of the gateway (client-server demo, server)
  attack_client.py     socket attack client (client-server demo, client)
  requirements.txt     pycryptodome
evidence/
  01_selftest.txt              blind recovery of a random secret key
  02_gateway_operator.txt      server log (knows K1; client never sees it)
  03_attack_client.txt         full attack over sockets, blacklist refusal shown
  04_from_token.txt            recovery straight from a captured token
  05_reproduction_selfcheck.txt forward algorithm is deterministic/stable
  06_weakkey_proof.txt         parity equivalence, E=D, involution, E^64 = id
report/
  C5_report.docx / .pdf        full write-up (flaw, method, verification, fix, figures)
screenshots/
  01..NN                       annotated run captures
```

## Reproduce (offline, no live service)

```bash
cd code
pip install -r requirements.txt

# Prove the attack blind: random secret -> recovered, with no prior knowledge
python recover_c5.py selftest

# Full client-server demonstration (two terminals):
python gateway_server.py --port 8080            # terminal A (prints its secret K1)
python attack_client.py  --port 8080            # terminal B (recovers it in one query)
```

## Recover the real key (one live query)

Point the attack at the professor's gateway. It sends exactly one crafted
request and prints `K1`:

```bash
cd code
python recover_c5.py attack --host 127.0.0.1 --port 8080
```

If you already captured a token from the gateway for the crafted request
(`message=0011223344556677`, `transport_key=0000000000000000`):

```bash
python recover_c5.py from-token --message 0011223344556677 --token <16-hex token>
```

Then confirm the recovered key reproduces the four published examples
(auto-detects the gateway's bit-order / branch convention):

```bash
python recover_c5.py verify --k1 <recovered 16-hex K1>
```

## Secure fix

- Do not invent bespoke authenticators from raw DES. Retire single DES (56-bit).
- Authenticate with a standard keyed MAC over the message and SID, e.g.
  `HMAC-SHA-256` or `AES-CMAC`, with a 128-bit random key from a CSPRNG.
- If a weak-key screen is ever needed, normalise parity first and compare the
  effective key, never the raw bytes; better still, use a primitive with no weak
  keys. A MAC's output must not be a reversible XOR of the key and public data.
