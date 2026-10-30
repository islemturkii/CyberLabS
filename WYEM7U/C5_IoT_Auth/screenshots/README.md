# C5 screenshots - capture runbook

Run from `WYEM7U/C5_IoT_Auth/code`. Capture each step as a PNG with the name
shown. The recovery is text-based, so clean terminal captures are the evidence.

| # | Name | Command | What it proves |
|---|------|---------|----------------|
| 1 | `01_setup.png` | `pip install -r requirements.txt` | Environment ready (pycryptodome installed) |
| 2 | `02_proof.png` | `python recover_c5.py proof` | The flaw: parity variant bypasses the blacklist; E=D; E(E(x))=x; E^64=identity |
| 3 | `03_selftest.png` | `python recover_c5.py selftest` | Blind recovery of a random secret key (prints SUCCESS) |
| 4 | `04_gateway.png` | `python gateway_server.py --port 8080` | Gateway live: banner DES-AUTH-2026, SID, secret K1 (operator view). Leave running. |
| 5 | `05_attack.png` | `python attack_client.py --port 8080` (second terminal) | Weak key refused, crafted key accepted, K1 recovered, second message confirms. This is the MP4. |
| 6 | `06_live_recover.png` | `python recover_c5.py attack --host <real host> --port <port>` | Real K1 from the professor's gateway (only if there is a live service) |
| 7 | `07_verify.png` | `python recover_c5.py verify --k1 <real K1>` | Recovered key reproduces the four published token examples (needs the real K1) |

Steps 1-5 work entirely offline and are the complete demonstration. Steps 6-7
need the professor's live gateway and are done once it is available.
