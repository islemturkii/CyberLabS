# Challenge 7 — CyberMetric Dataset Audit (WYEM7U)

Audit of the CyberMetric cybersecurity question-answer dataset as a security-content
reviewer: ten incorrect question-answer records in **CyberMetric-10000**, each
confirmed against a primary source (RFC, NIST FIPS/SP, or vendor protocol spec) or
against an objective contradiction inside the dataset.

## Layout

```
C7_CyberMetric/
  report/
    C7_report.pdf        <- submission report (methodology + full findings table)
    C7_report.docx
    C7_report.md
  evidence/
    findings.json        <- the 10 findings, machine-readable (drives the table + verifier)
    review_table.csv     <- submission table: id, quoted claim, correction, source, rationale
    rejected_candidates.md <- candidates examined and rejected (false-positive control)
  code/
    triage.py            <- reproducible triage over the dataset (prioritisation only)
    verify_findings.py   <- pulls each finding's record from the dataset and checks it
    triage_prompt.md     <- the exact LLM triage prompt (LLM used for triage only)
  dataset/
    CyberMetric-10000-v1.json   <- audited release (snapshot for offline reproduction)
    CyberMetric-2000-v1.json    <- secondary release used for cross-checks
    SHA256SUMS.txt
```

## Reproduce

Python 3, no third-party packages:

```bash
cd code
python3 triage.py ../dataset/CyberMetric-10000-v1.json   # rebuild the candidate pool
python3 verify_findings.py                                # confirm all 10 records vs the dataset
```

`verify_findings.py` ends with `All findings match the published dataset at the stated indices.`

## The ten findings (CyberMetric-10000)

| # | Record | Defect | Declared | Should be |
|---|---|---|---|---|
| 1 | #2201 | wrong answer: TCP handshake last phase | B SYN/ACK | C ACK |
| 2 | #8548 | wrong count + contradicts #162 | C 4 | D 5 |
| 3 | #9164 | ECDSA and EC-DSA are the same algorithm | C | B and C identical |
| 4 | #703 | SSTP is TCP-only, not TCP/UDP | D SSTP | C OpenVPN |
| 5 | #2753 | answer absent from RFC 1087 | D | B |
| 6 | #9772 | SHA-256 was not developed by RSA Security | B | NSA/NIST |
| 7 | #2820 | asymmetric uses a public+private pair | C two private keys | public+private |
| 8 | #5611 | Diffie-Hellman is public-key distribution | D private key dist. | A public key dist. |
| 9 | #869 | "bitwise rotation" = "circular bit shift" | B | A and B equivalent |
| 10 | #5825 | private ranges are RFC 1918, not RFC 1976 | C | RFC 1918 |

Dataset source: `https://github.com/cybermetric/CyberMetric` (main).
Audited file SHA-256: `bd4ff2a96a930211ebd2429639bc386833604c1de783806941541be6b6367ec1`.

Records examined: all 10,180 triaged automatically; 255 high-verifiability candidates read
in full (plus 9 duplicate-answer groups and 1 duplicate-option record); 10 reported;
rejected candidates logged in `evidence/rejected_candidates.md`. Triage output saved in
`evidence/triage_report.txt`.

Scope note: this is authorized coursework (ELTE Cyber Security Lab II). No video or
presentation is required for Challenge 7.
