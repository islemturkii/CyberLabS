# When the Answer Key Is Wrong

**ELTE Cyber Security Lab II · 2026/2027 · Challenge 7 · Islem Turki · Neptun WYEM7U**

> This is the plain-text companion to `C7_report.pdf` / `C7_report.docx`. The PDF and docx
> embed the seven evidence screenshots (section 9); here they are referenced by filename.

## 1. Executive summary

CyberMetric is a cybersecurity question-and-answer benchmark produced with retrieval-augmented generation. Its smaller releases (80 and 500 questions) are mostly reliable, but the larger ones carry irrelevant, grammatically broken, and technically wrong entries. This report audits the largest release, CyberMetric-10000, as a security-content reviewer and reports ten incorrect question-answer records. Each one is confirmed against a primary source (an RFC, a NIST FIPS or Special Publication, or a vendor protocol specification) or against an objective contradiction inside the dataset itself. The guiding principle is precision over volume: a valid pair flagged in error costs 2.5 points, so only rock-solid cases are reported and every rejected candidate is logged.

The result in one line:

- Ten incorrect records found in CyberMetric-10000, each independently checkable from the quoted record and a cited source.
- Five declare the wrong answer; two mark one of a pair of identical or equivalent options; two state a false fact in the question stem; one declares an answer absent from the source it cites.
- Four of the ten are corroborated by the dataset contradicting itself, which makes them effectively undisputable.
- Every finding is tied back to the published file at a fixed index by `code/verify_findings.py`, which reports: All findings match the published dataset at the stated indices.
- The audited file is pinned by SHA-256, so a grader confirms the exact data reviewed without downloading anything.

## 2. How this report meets the brief

Every item the brief asks for, and where it is answered.

**Your task (25 points)**

- Use an LLM only for triage, then manually validate every finding: section 4 (the LLM produced a worklist only; `code/triage_prompt.md` is the exact prompt) and section 5 (manual verification against primary sources).
- Report ten incorrect question-answer pairs, quoting the record fields and explaining precisely why each is wrong: sections 6 and 7.
- Control false positives and submit a concise methodology: sections 4 and 5, with the rejected candidates in `evidence/rejected_candidates.md`.

**Submission record**

- Review table with record identifier, quoted claim, proposed correction, source, and reviewer rationale: `evidence/review_table.csv` (summarised in section 6, detailed in section 7).
- Source links: one authoritative citation per finding, in section 7.
- Prompts and scripts used for triage: `code/triage.py`, `code/triage_prompt.md`, `code/verify_findings.py` (section 4).
- Dataset version, number of records examined, and false-positive controls: sections 3, 4, and 5.

**Acceptance criteria**

- Each finding is independently checkable from the submitted excerpt and source link: every entry in section 7 quotes the record and names the exact standard.
- Handling of duplicate questions, multiple valid interpretations, incomplete answers, and records whose wording is correct but whose solution is wrong: section 8.

## 3. Dataset under review

| Item | Value |
|---|---|
| Release audited | CyberMetric-10000 (`CyberMetric-10000-v1.json`) |
| Source | `https://github.com/cybermetric/CyberMetric` (main branch) |
| Records in file | 10,180 |
| SHA-256 of file | `bd4ff2a96a930211ebd2429639bc386833604c1de783806941541be6b6367ec1` |
| Secondary release checked | CyberMetric-2000 (cross-release consistency) |
| Record schema | `{ "question", "answers": {A,B,C,D}, "solution" }` |

The dataset records carry no built-in identifier, so each record is identified by its release and its 0-based position in the `questions` array, for example CyberMetric-10000 #2201, together with the quoted question text. This is the same field the dataset's own grader, `CyberMetric_evaluator.py`, scores against: it reads `item['solution']` as the answer key, which is exactly the field this audit flags as wrong.

## 4. Review method

The audit used a three-stage pipeline. The scripts are in `code/`.

**Stage 1: triage (prioritisation only).** `code/triage.py` scans all 10,180 records for three objective signals: (a) duplicate or near-duplicate questions whose declared answers disagree; (b) high-verifiability records that pin a checkable fact such as a port number, an RFC or FIPS reference, a bit or key size, an OSI layer, or a named protocol behaviour; and (c) records in which two answer options are textually equivalent. An LLM was then handed these batches under the prompt in `code/triage_prompt.md`, strictly to produce a worklist. The LLM output was never treated as evidence.

**Stage 2: manual verification.** Every candidate the triage surfaced was checked by hand against a primary source: the relevant RFC, a NIST FIPS or Special Publication, or a vendor protocol specification. Candidates that did not survive this check were recorded (section 8).

**Stage 3: reproducibility check.** `code/verify_findings.py` reads `evidence/findings.json`, pulls each referenced record straight out of the dataset, and confirms that the quoted text and declared answer match the published file at the stated index.

### Records examined

| Stage | Count |
|---|---|
| Records in the release | 10,180 |
| Records triaged automatically | 10,180 (all) |
| High-verifiability candidates read in full | 255 |
| Duplicate-question groups with conflicting answers inspected | 9 |
| Records with two textually equivalent options inspected | 1 |
| Findings reported | 10 |
| Candidates examined and rejected | logged in `evidence/rejected_candidates.md` |

Every record passed through the automated triage. The pipeline narrowed the set to 255 high-verifiability candidates (plus the nine duplicate-answer groups and the one duplicate-option record), and each of those was read in full and checked by hand. The exact triage output, including these counts, is saved in `evidence/triage_report.txt`.

## 5. False-positive controls

Because a valid pair flagged in error costs 2.5 points, the selection was deliberately conservative.

- A record was reported only when the correction maps to a primary source or to an objective contradiction inside the dataset itself.
- Typographical differences, grammatical awkwardness, and purely ambiguous wording were not reported unless they change the correct answer or the security meaning.
- Paraphrases of a correct answer, source-relative claims, and softer "arguably a better option" cases were rejected rather than reported.
- Duplicate questions were treated as findings only when the two records give genuinely contradictory answers with a verifiable correct value.
- Records whose wording is correct but whose declared solution is wrong were reported as answer errors; records whose declared option is defensible but whose stem states a false fact were reported as stem errors.
- Internal cross-validation: where the dataset answers the same fact elsewhere, that second record was used as an independent check. Four of the ten findings are corroborated this way.

## 6. Summary of findings

| # | Record | Defect type | Declared | Should be |
|---|---|---|---|---|
| 1 | #2201 | Wrong answer (protocol fact) | B (SYN/ACK) | C (ACK) |
| 2 | #8548 | Wrong answer + internal contradiction | C (4) | D (5) |
| 3 | #9164 | Two identical options | C (EC-DSA) | B and C are the same algorithm |
| 4 | #703 | Wrong answer (protocol fact) | D (SSTP) | C (OpenVPN) |
| 5 | #2753 | Answer not in the cited source | D | B |
| 6 | #9772 | False attribution in stem | B | SHA-256 is not an RSA Security algorithm |
| 7 | #2820 | Wrong answer (definitional) | C | a public and a private key |
| 8 | #5611 | Wrong answer (definitional) | D | A (public key distribution) |
| 9 | #869 | Two equivalent options | B | A and B are the same operation |
| 10 | #5825 | False standard citation in stem | C | governed by RFC 1918, not RFC 1976 |

All ten records are in CyberMetric-10000.

## 7. Detailed findings

The starred option is the one the dataset declares correct.

### Finding 1 · #2201 · TCP handshake
Q: In the TCP three-way handshake sequence, what is the last phase?
A: SYN flagged packet · *B: SYN/ACK flagged packet* · C: ACK flagged packet · D: FIN flagged packet

The TCP three-way handshake proceeds SYN, then SYN/ACK, then ACK. The last phase is the client's ACK (option C). The marked answer, SYN/ACK, is the second (middle) phase, not the last.

Source: RFC 9293, Transmission Control Protocol, section 3.5. Internal corroboration: records #3309, #3363 and #8590 list the order SYN, SYN-ACK, ACK.

### Finding 2 · #8548 · NIST CSF functions
Q: How many functions are specified by NIST's cybersecurity framework?
A: 0 · B: 3 · *C: 4* · D: 5

The NIST Cybersecurity Framework 1.1 defines five Core Functions (Identify, Protect, Detect, Respond, Recover); CSF 2.0 defines six (adding Govern). The count is never four. The correct value, 5, is option D, and record #162 asks the identical question and correctly answers 5.

Source: NIST, Framework for Improving Critical Infrastructure Cybersecurity v1.1; NIST CSWP 29, CSF 2.0.

### Finding 3 · #9164 · ECDSA vs EC-DSA
Q: Which elliptic curve digital signature scheme is known for having well-established security proofs?
A: ECIES · B: ECDSA · *C: EC-DSA* · D: ECC-PS

Options B "ECDSA" and C "EC-DSA" name the identical algorithm; "EC-DSA" is only an alternative spelling. The record marks C correct and B incorrect even though they are the same scheme, so the item cannot have a single correct answer.

Source: FIPS 186-4, Digital Signature Standard; ANSI X9.62 and ISO/IEC 14888-3.

### Finding 4 · #703 · SSTP vs OpenVPN
Q: Which VPN protocol uses SSL/TLS over port 443 and can use either TCP or UDP as the underlying protocol?
A: OpenConnect · B: PPTP · C: OpenVPN · *D: SSTP*

SSTP carries PPP inside an SSL/TLS session over TCP port 443 only; it has no UDP mode. The protocol that uses SSL/TLS and can run over either TCP or UDP is OpenVPN (option C).

Source: Microsoft [MS-SSTP], Secure Socket Tunneling Protocol; OpenVPN reference manual (`--proto tcp|udp`).

### Finding 5 · #2753 · RFC 1087
Q: Which of the following actions are considered unacceptable and unethical according to RFC 1087, Ethics and the Internet?
A: Actions that disrupt organizational activities · B: Actions that compromise the privacy of users · C: Actions that compromise the privacy of classified information · *D: Actions in which a computer is used in a manner inconsistent with a stated security policy*

RFC 1087 lists five activities: (a) seeking unauthorized access, (b) disrupting the intended use of the Internet, (c) wasting resources, (d) destroying the integrity of computer-based information, and (e) compromising the privacy of users. Option B is item (e) word for word. The declared answer D does not appear in RFC 1087; the supported answer is B.

Source: RFC 1087, Ethics and the Internet (Internet Activities Board, January 1989).

### Finding 6 · #9772 · SHA-256 attribution
Q: Which standard cryptographic algorithm was developed by RSA Security and is specified as the successor to SHA-1, producing a message digest of 256 bits?
A: SHA-384 · *B: SHA-256* · C: HMAC · D: SHA-512

The stem states a false fact. SHA-256 was designed by the NSA and published by NIST in FIPS 180-2 (2002). It was not developed by RSA Security. RSA Security (Ron Rivest) produced the MD-series, not any SHA algorithm.

Source: NIST FIPS 180-2 / 180-4, Secure Hash Standard.

### Finding 7 · #2820 · Asymmetric key pair
Q: What does a asymmetrical cryptographic system use to create digital signatures and establish secure communications?
A: A single private key · B: Two different public keys · *C: Two different private keys* · D: A single public key

An asymmetric cryptosystem uses a key pair made of one public key and one private key, not "two different private keys". None of the four options states the correct pair, so the item has no correct answer as written.

Source: NIST SP 800-57 Part 1 Rev. 5, Recommendation for Key Management.

### Finding 8 · #5611 · Diffie-Hellman purpose
Q: The Diffie-Hellman Key Exchange is primarily designed for:
A: Public key distribution · B: Hash function implementation · C: Symmetric key encryption · *D: Private key distribution*

Diffie-Hellman is a key-agreement protocol. The 1976 paper introduced it as a "public key distribution system". It does not distribute pre-existing private keys, so the declared answer D is wrong; the correct option is A.

Source: W. Diffie and M. Hellman, New Directions in Cryptography, IEEE Trans. Inf. Theory, 1976; RFC 2631.

### Finding 9 · #869 · SHA-3 rho step
Q: What is the main purpose of the Rho step function in the SHA-3 algorithm?
A: Bitwise rotation · *B: Circular bit shift* · C: Permutation of bits · D: Addition modulo

The rho step rotates the bits within each lane by a fixed offset, a cyclic (circular) shift. Options A "Bitwise rotation" and B "Circular bit shift" describe the same operation, so both are correct. Marking only B correct is inconsistent.

Source: NIST FIPS 202, SHA-3 Standard, section 3.2.2.

### Finding 10 · #5825 · RFC citation for private addresses
Q: Which choice below is NOT one of the legal IP address ranges specified by RFC1976 and reserved by the IANA for nonroutable private addresses?
A: 10.0.0.0 - 10.255.255.255 · B: 172.16.0.0 - 172.31.255.255 · *C: 127.0.0.0 - 127.0.255.255* · D: 192.168.0.0 - 192.168.255.255

The record attributes the private IPv4 ranges to "RFC1976". RFC 1976 is titled PPP for Data Compression in Data Circuit-Terminating Equipment and has nothing to do with IP addressing. The private ranges are defined by RFC 1918. Records #8594 and #9706 cite RFC 1918 correctly for the same ranges.

Source: RFC 1918, Address Allocation for Private Internets; RFC 1976 (title verified, unrelated).

## 8. Handling of the brief's four edge cases

- **Duplicate questions.** Several duplicate-question groups with differing answer text were found. Only one is a true contradiction with a verifiable correct value, reported as finding 2 (#162 vs #8548). The others are paraphrases or formatting differences and are listed as rejected in `evidence/rejected_candidates.md`.
- **Multiple valid interpretations.** Where two records give different but individually correct answers (for example the phishing pair #599 / #2871, or the "least privilege" paraphrases), no finding was reported, because neither record is wrong.
- **Incomplete answers.** Finding 7, and the "no option is correct" note in finding 3, cover records whose option set is incomplete or self-duplicating; these are reported as item-level defects.
- **Correct wording but wrong declared solution.** Finding 1 (#2201) is the clearest example: the question is well formed, but the declared answer is the wrong phase of the handshake.

## 9. Evidence walkthrough

The screenshots (in `evidence/screenshots/`) were captured on a clean checkout.

- **Figure 1, `01_branch_checkout.png`: the audit on its working branch.** The work is developed on branch `claude/project-thread-rfjuni`, where the complete `C7_CyberMetric` tree lives (report, evidence, code, dataset). The checkout confirms the deliverables are present and under version control.
- **Figure 2, `A_dataset_hash.png`: SHA-256 of the audited dataset.** `certutil` computes the SHA-256 of `CyberMetric-10000-v1.json` as `bd4ff2a9...6367ec1`, matching section 3 and `evidence/SHA256SUMS.txt`, proving the file reviewed is byte-for-byte the published dataset.
- **Figure 3, `03_triage.png`: automated triage over all 10,180 records.** `triage.py` surfaces nine duplicate-conflict groups (including #162 vs #8548), 255 high-verifiability records, and one duplicate-option record (#9164). Prioritisation only.
- **Figure 4, `02_verify_findings.png`: reproducibility check.** `verify_findings.py` pulls each of the ten records from the dataset at its index and prints the record, declared answer, defect and source, ending with "All findings match the published dataset at the stated indices."
- **Figure 5, `B_nist_csf_contradiction.png`: internal contradiction, NIST CSF function count (finding 2).** Record #162 answers 5, record #8548 answers 4, for the identical question. The correct value is five.
- **Figure 6, `C_tcp_contradiction.png`: internal contradiction, TCP handshake final phase (finding 1).** Record #2201 says SYN/ACK; records #3309, #3363 and #8590 end the handshake in ACK.
- **Figure 7, `D_rfc1918_contradiction.png`: internal contradiction, RFC citation for private ranges (finding 10).** Record #5825 cites RFC 1976; records #8594 and #9706 cite RFC 1918 for the same ranges.

## 10. Reproducing this audit

From a clean checkout, with Python 3 and no third-party packages:

```bash
cd WYEM7U/C7_CyberMetric/code
python3 triage.py ../dataset/CyberMetric-10000-v1.json
python3 verify_findings.py
```

`verify_findings.py` ends with "All findings match the published dataset at the stated indices." The machine-readable findings are in `evidence/findings.json`; the submission table is in `evidence/review_table.csv`; rejected candidates are in `evidence/rejected_candidates.md`; the full triage output is in `evidence/triage_report.txt`.

## 11. Conclusion

Ten records in CyberMetric-10000 are incorrect: five declare the wrong answer (findings 1, 2, 4, 7, 8), two mark one of a pair of equivalent or identical options (findings 3, 9), and two carry a false fact in the question stem (findings 6, 10); finding 5 declares an answer absent from the source it cites. Every finding is checkable from the quoted record and a primary source, four are reinforced by the dataset contradicting itself, and `verify_findings.py` ties each one back to the published dataset at a fixed index. The selection was controlled against false positives by reporting only primary-source or internal-contradiction cases and logging every rejected candidate.
