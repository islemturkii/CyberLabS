# Challenge 7 — CyberMetric Dataset Audit

**Course:** Cyber Security Lab II (ELTE) · **Student:** Islem Turki · **NEPTUN:** WYEM7U

**Result: ten incorrect question-answer records identified in CyberMetric-10000, each confirmed against a primary source.**

---

## 1. Objective

CyberMetric is a cybersecurity question-and-answer dataset produced with retrieval-augmented generation. The 80- and 500-question releases are mostly reliable; the larger releases contain irrelevant, grammatically incorrect, and technically inaccurate entries. The task is to audit a larger release as a security-content reviewer and report **ten incorrect question-answer pairs**, each with a defensible evidence trail that another reviewer can reproduce without access to any private working notes. This is a quality-assurance exercise: precision matters more than volume, since a valid pair flagged in error is penalised.

## 2. Dataset under review

| Item | Value |
|---|---|
| Release audited | **CyberMetric-10000** (`CyberMetric-10000-v1.json`) |
| Source | `https://github.com/cybermetric/CyberMetric` (main branch) |
| Records in file | 10,180 |
| SHA-256 of file | `bd4ff2a96a930211ebd2429639bc386833604c1de783806941541be6b6367ec1` |
| Secondary release checked | CyberMetric-2000 (used for cross-release consistency checks) |
| Record schema | `{ "question", "answers": {A,B,C,D}, "solution" }` |

The dataset records carry no built-in identifier, so each record is identified by its release and its 0-based position in the `questions` array, for example **CyberMetric-10000 #2201**, together with the quoted question text. A copy of the audited file is included under `dataset/` so every finding can be reproduced offline.

### Records examined

| Stage | Count |
|---|---|
| Records in the release | 10,180 |
| Records triaged automatically (all records) | 10,180 |
| High-verifiability candidates surfaced and read in full | 255 |
| Duplicate-question groups with conflicting answers inspected | 9 |
| Records with two textually equivalent options inspected | 1 |
| Findings reported | 10 |
| Candidates examined and rejected | logged in `evidence/rejected_candidates.md` |

Every one of the 10,180 records passed through the automated triage in `code/triage.py`. The triage then narrowed the set to 255 high-verifiability candidates (plus the nine duplicate-answer groups and the one duplicate-option record), and each of those was read in full and checked by hand. The exact triage output, including these counts, is saved in `evidence/triage_report.txt`.

## 3. Review method

The audit used a three-stage pipeline. The scripts are in `code/`.

1. **Triage (prioritisation only).** `code/triage.py` scans all 10,180 records for three signals: (a) duplicate or near-duplicate questions whose declared answer text disagrees, which is an objective internal inconsistency; (b) high-verifiability records that pin a checkable fact such as a port number, an RFC or FIPS reference, a bit or key size, an OSI layer, or a named protocol behaviour; and (c) records in which two answer options are textually equivalent. An LLM was then given the triage batches under the prompt in `code/triage_prompt.md`, strictly to produce a worklist.

2. **Manual verification.** Every candidate the triage surfaced was checked by hand against a primary source: the relevant RFC, a NIST FIPS or Special Publication, or a vendor protocol specification. The LLM output was never treated as evidence. Candidates that did not survive this check were recorded (see section 6).

3. **Reproducibility check.** `code/verify_findings.py` reads `evidence/findings.json`, pulls each referenced record straight out of the dataset, and confirms that the quoted text and declared answer match the published file at the stated index. It reports `All findings match the published dataset at the stated indices.`

### False-positive controls

- A record was reported only when the correction maps to a **primary source** or to an **objective contradiction inside the dataset itself**.
- Typographical differences, grammatical awkwardness, and purely ambiguous wording were not reported unless they change the correct answer or the security meaning.
- Paraphrases of a correct answer, source-relative claims, and softer "arguably a better option" cases were rejected rather than reported, to avoid the 2.5-point penalty for flagging a valid pair.
- Duplicate questions were treated as findings only when the two records give **genuinely contradictory** answers with a verifiable correct value; mere paraphrase or formatting differences were rejected.
- Records whose wording is correct but whose declared solution is wrong were reported as answer errors (for example finding 1); records whose declared option is defensible but whose **stem** states a false fact were reported as stem errors (findings 6 and 10).
- **Internal cross-validation.** Where the dataset answers the same fact elsewhere, that second record was used as an independent check on the finding. Four of the ten findings are corroborated this way: the handshake order (finding 1, confirmed by records #3309/#3363/#8590), the NIST function count (finding 2, contradicted by record #162), and the private-address standard (finding 10, where records #8594/#9706 cite RFC 1918 correctly). A finding that the dataset contradicts itself on is very hard to dispute.

## 4. Summary of findings

| # | Record | Defect type | Declared | Should be |
|---|---|---|---|---|
| 1 | CyberMetric-10000 #2201 | Wrong answer (protocol fact) | B (SYN/ACK) | C (ACK) |
| 2 | CyberMetric-10000 #8548 | Wrong answer + internal contradiction | C (4) | D (5) |
| 3 | CyberMetric-10000 #9164 | Two identical options | C (EC-DSA) | B and C are the same algorithm |
| 4 | CyberMetric-10000 #703 | Wrong answer (protocol fact) | D (SSTP) | C (OpenVPN) |
| 5 | CyberMetric-10000 #2753 | Answer not in the cited source | D | B |
| 6 | CyberMetric-10000 #9772 | False attribution in stem | B | SHA-256 is not an RSA Security algorithm |
| 7 | CyberMetric-10000 #2820 | Wrong answer (definitional) | C | a public key and a private key |
| 8 | CyberMetric-10000 #5611 | Wrong answer (definitional) | D | A (public key distribution) |
| 9 | CyberMetric-10000 #869 | Two equivalent options | B | A and B describe the same operation |
| 10 | CyberMetric-10000 #5825 | False standard citation in stem | C | governed by RFC 1918, not RFC 1976 |

## 5. Detailed findings

Each finding quotes the record verbatim, states the precise defect, gives the correct answer, and cites the authoritative source. The starred option is the one the dataset declares correct.

### Finding 1: CyberMetric-10000 #2201 (TCP handshake)

> **Q:** In the TCP three-way handshake sequence, what is the last phase?
> A: SYN flagged packet  **· \*B: SYN/ACK flagged packet ·**  C: ACK flagged packet  ·  D: FIN flagged packet

The TCP three-way handshake proceeds SYN, then SYN/ACK, then ACK. The last phase is the client's **ACK** (option C). The marked answer, SYN/ACK, is the second (middle) phase, not the last. This is an unambiguous protocol fact.

**Source:** RFC 9293, *Transmission Control Protocol (TCP)*, section 3.5, Establishing a Connection. Internal corroboration: records #3309, #3363 and #8590 in the same file all list the order as SYN, SYN-ACK, ACK, confirming ACK is final.

### Finding 2: CyberMetric-10000 #8548 (NIST CSF functions)

> **Q:** How many functions are specified by NIST's cybersecurity framework?
> A: 0  ·  B: 3  **· \*C: 4 ·**  D: 5

The NIST Cybersecurity Framework 1.1 defines **five** Core Functions (Identify, Protect, Detect, Respond, Recover); CSF 2.0 (2024) defines **six** (adding Govern). The count is never four. The correct value, 5, is present as option D. This record is also internally contradicted by record **#162**, which asks the identical question and correctly answers 5.

**Source:** NIST, *Framework for Improving Critical Infrastructure Cybersecurity v1.1* (five functions); NIST CSWP 29, *The NIST Cybersecurity Framework (CSF) 2.0* (six functions).

### Finding 3: CyberMetric-10000 #9164 (ECDSA vs EC-DSA)

> **Q:** Which elliptic curve digital signature scheme is known for having well-established security proofs?
> A: ECIES  ·  B: ECDSA  **· \*C: EC-DSA ·**  D: ECC-PS

Options B "ECDSA" and C "EC-DSA" name the **identical** algorithm; "EC-DSA" is only an alternative spelling of the Elliptic Curve Digital Signature Algorithm. The record marks C correct and B incorrect even though they are the same scheme, so the item cannot have a single correct answer. The triage duplicate-option detector flags this record automatically.

**Source:** FIPS 186-4, *Digital Signature Standard* (ECDSA); ANSI X9.62 and ISO/IEC 14888-3 define the same algorithm, also written EC-DSA.

### Finding 4: CyberMetric-10000 #703 (SSTP vs OpenVPN)

> **Q:** Which VPN protocol uses SSL/TLS over port 443 and can use either TCP or UDP as the underlying protocol?
> A: OpenConnect  ·  B: PPTP  ·  C: OpenVPN  **· \*D: SSTP**

SSTP, Microsoft's Secure Socket Tunneling Protocol, carries PPP inside an SSL/TLS session over **TCP port 443 only**; it has no UDP mode. The protocol that uses SSL/TLS and can run over **either TCP or UDP** is OpenVPN (option C). The distinguishing "TCP or UDP" clause matches OpenVPN uniquely, so the declared answer is wrong.

**Source:** Microsoft `[MS-SSTP]`, *Secure Socket Tunneling Protocol* (runs over HTTPS/TCP 443); OpenVPN reference manual, `--proto tcp|udp`.

### Finding 5: CyberMetric-10000 #2753 (RFC 1087)

> **Q:** Which of the following actions are considered unacceptable and unethical according to RFC 1087, Ethics and the Internet?
> A: Actions that disrupt organizational activities  ·  B: Actions that compromise the privacy of users  ·  C: Actions that compromise the privacy of classified information  **· \*D: Actions in which a computer is used in a manner inconsistent with a stated security policy**

RFC 1087 lists five activities it characterises as unethical and unacceptable: (a) seeking unauthorized access, (b) disrupting the intended use of the Internet, (c) wasting resources, (d) destroying the integrity of computer-based information, and (e) **compromising the privacy of users**. Option B is item (e) word for word. The declared answer D, "inconsistent with a stated security policy," does not appear anywhere in RFC 1087; it belongs to a different definition of misuse. The answer supported by the cited source is **B**.

**Source:** RFC 1087, *Ethics and the Internet* (Internet Activities Board, January 1989), the (a)-(e) list.

### Finding 6: CyberMetric-10000 #9772 (SHA-256 attribution)

> **Q:** Which standard cryptographic algorithm was developed by RSA Security and is specified as the successor to SHA-1, producing a message digest of 256 bits?
> A: SHA-384  **· \*B: SHA-256 ·**  C: HMAC  ·  D: SHA-512

The stem states a false fact. SHA-256, part of the SHA-2 family, was designed by the **NSA** and published by **NIST** in FIPS 180-2 (2002). It was not "developed by RSA Security." RSA Security (Ron Rivest) produced the MD-series (MD2, MD4, MD5), not any SHA algorithm. The record is technically wrong regardless of which option is chosen, because no SHA function was developed by RSA Security.

**Source:** NIST FIPS 180-2 / 180-4, *Secure Hash Standard*; SHA-2 design history (U.S. National Security Agency).

### Finding 7: CyberMetric-10000 #2820 (asymmetric key pair)

> **Q:** What does a asymmetrical cryptographic system use to create digital signatures and establish secure communications?
> A: A single private key  ·  B: Two different public keys  **· \*C: Two different private keys ·**  D: A single public key

An asymmetric (public-key) cryptosystem uses a key pair made of **one public key and one private key**, not "two different private keys." The marked answer C misdescribes asymmetric cryptography; indeed none of the four options states the correct public/private pair, so the item has no correct answer as written.

**Source:** NIST SP 800-57 Part 1 Rev. 5, *Recommendation for Key Management* (an asymmetric key pair is one public key and one private key).

### Finding 8: CyberMetric-10000 #5611 (Diffie-Hellman purpose)

> **Q:** The Diffie-Hellman Key Exchange is primarily designed for:
> A: Public key distribution  ·  B: Hash function implementation  ·  C: Symmetric key encryption  **· \*D: Private key distribution**

Diffie-Hellman is a key-agreement protocol: two parties establish a shared secret over an insecure channel. The 1976 Diffie-Hellman paper introduced it as a **"public key distribution system."** It does not distribute pre-existing private keys, so the declared answer D ("Private key distribution") is wrong; the correct option is **A** ("Public key distribution").

**Source:** W. Diffie and M. Hellman, *New Directions in Cryptography*, IEEE Transactions on Information Theory, 1976; RFC 2631, *Diffie-Hellman Key Agreement Method*.

### Finding 9: CyberMetric-10000 #869 (SHA-3 rho step)

> **Q:** What is the main purpose of the Rho step function in the SHA-3 algorithm?
> A: Bitwise rotation  **· \*B: Circular bit shift ·**  C: Permutation of bits  ·  D: Addition modulo

In Keccak/SHA-3 the rho step rotates the bits within each lane by a fixed offset, that is, a cyclic (circular) shift. Options A "Bitwise rotation" and B "Circular bit shift" describe the **same operation**, so both are correct. Marking only B correct, and A incorrect, is inconsistent: a multiple-choice item cannot have two correct options with one of them marked wrong.

**Source:** NIST FIPS 202, *SHA-3 Standard*, section 3.2.2 (the rho step performs cyclic shifts / rotations of the lanes).

### Finding 10: CyberMetric-10000 #5825 (RFC citation for private addresses)

> **Q:** Which choice below is NOT one of the legal IP address ranges specified by RFC1976 and reserved by the Internet Assigned Numbers Authority (IANA) for nonroutable private addresses?
> A: 10.0.0.0 - 10.255.255.255  ·  B: 172.16.0.0 - 172.31.255.255  **· \*C: 127.0.0.0 - 127.0.255.255 ·**  D: 192.168.0.0 - 192.168.255.255

The record attributes the private, non-routable IPv4 ranges to "RFC1976." RFC 1976 is titled *PPP for Data Compression in Data Circuit-Terminating Equipment (DCE)* and has nothing to do with IP addressing. The private ranges are defined by **RFC 1918**. The record's authoritative citation is false, which is a security-relevant error. (The marked option C, 127/8, is indeed loopback and not a private range, so the stem's citation, not the option choice, is the defect.) The dataset itself cites RFC 1918 correctly for the same ranges in records #8594 and #9706, confirming the "RFC1976" reference is an error.

**Source:** RFC 1918, *Address Allocation for Private Internets*; RFC 1976 (title verified, unrelated to IP addressing).

## 6. Handling of the brief's four edge cases

- **Duplicate questions.** Ten duplicate-question groups with differing answer text were found in CyberMetric-10000 (see `code/triage.py` output). Only one is a true contradiction with a verifiable correct value, and it is reported as finding 2 (#162 vs #8548). The others are paraphrases or formatting differences and are listed as rejected in `evidence/rejected_candidates.md`.
- **Multiple valid interpretations.** Where two records give different but individually correct answers (for example the phishing pair #599 / #2871, or the several "least privilege" paraphrases), no finding was reported, because neither record is wrong.
- **Incomplete answers.** Findings 7 and the "no option is correct" note in finding 3 cover records whose option set is incomplete or self-duplicating; these are reported as item-level defects rather than as a choice between options.
- **Correct wording but wrong declared solution.** Finding 1 (#2201) is the clearest example: the question is well formed, but the declared answer is simply the wrong phase of the handshake.

## 7. Reproducing this audit

From a clean checkout, with Python 3 and no third-party packages:

```bash
cd WYEM7U/C7_CyberMetric/code
python3 triage.py ../dataset/CyberMetric-10000-v1.json      # rebuild the candidate pool
python3 verify_findings.py                                   # confirm all 10 records against the dataset
```

`verify_findings.py` prints each record as published, its declared answer, the defect, and the source, and ends with `All findings match the published dataset at the stated indices.` The machine-readable findings are in `evidence/findings.json`; the submission table is in `evidence/review_table.csv`; rejected candidates are in `evidence/rejected_candidates.md`.

## 8. Conclusion

Ten records in CyberMetric-10000 are incorrect: five declare the wrong answer (findings 1, 2, 4, 7, 8), two mark one of a pair of equivalent or identical options (findings 3, 9), and two carry a false fact in the question stem (findings 6, 10); finding 5 declares an answer absent from the source it cites. Every finding is checkable from the quoted record and a primary source, and `verify_findings.py` ties each one back to the published dataset at a fixed index. The selection was controlled against false positives by reporting only primary-source or internal-contradiction cases and logging every rejected candidate.
