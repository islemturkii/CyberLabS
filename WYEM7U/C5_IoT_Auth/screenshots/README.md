# C5 screenshots - what to capture

The recovery is text-based, so the evidence/ transcripts are the primary proof.
For the submission and the 20-second video, capture these runs as screenshots
(terminal, monospace, whole command + output visible):

1. `01_selftest.png` - `python recover_c5.py selftest`
   Blind recovery of a random secret key (prints secret, recovered, SUCCESS).

2. `02_gateway_up.png` - `python gateway_server.py --port 8080`
   Gateway listening, banner DES-AUTH-2026, SID, and its secret K1 (operator view).

3. `03_attack.png` - `python attack_client.py --port 8080` (second terminal)
   Canonical weak key refused, crafted key 0000000000000000 accepted, K1 recovered,
   second message confirms the same K1. This is the clip for the MP4.

4. `04_live_recover.png` - `python recover_c5.py attack --host 127.0.0.1 --port 8080`
   Against the professor's live gateway: the one real query and the recovered K1.

5. `05_verify.png` - `python recover_c5.py verify --k1 <recovered real K1>`
   The recovered key reproducing the four published token examples.

6. `06_weakkey_proof.png` - `python -c` run behind evidence/06_weakkey_proof.txt,
   or just screenshot that file: E=D, E(E(x))=x, E^64 = identity.
