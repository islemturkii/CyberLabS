# Rejected candidates (false-positive control)

Triage surfaced many more candidates than the ten reported. The records below were
examined and **deliberately not reported**, because they do not meet the bar of
"technically wrong, security-misleading, or internally inconsistent." Logging them
keeps the selection auditable and shows how the four tricky cases named in the brief
(duplicate questions, multiple valid interpretations, incomplete answers, correct
wording with a wrong declared solution) were handled. All indices are 0-based in
`CyberMetric-10000-v1.json`.

## Duplicate questions whose answers only look different (not contradictions)

| Records | Question | Why rejected |
|---|---|---|
| #599 / #2871 | "What does the term 'phishing' refer to?" | Both declared answers are correct definitions of phishing. This is *multiple valid interpretations*, not a factual error. |
| #3185 / #5546 | "Kerberos is an authentication scheme that can be used to implement..." | Answers are "Single Sign-On" vs "Single Sign-On (SSO)" - the same answer with an expanded acronym. Formatting, not a contradiction. |
| #3689 / #5661 ; #3900 / #4258 ; #3724 / #3986 | "...concept of least privilege..." | Each pair gives a different *paraphrase* of the same correct definition. No pair disagrees on substance. |
| #3728 / #4718 | "...principle of defense-in-depth..." | Both answers correctly describe layered controls; wording differs only. |
| #393 / #8831 | "Target of a cross-site scripting attack" | "users" vs "user" - a singular/plural typo that does not change the answer. |
| #3116 / #5671 / #5791 | "Security issue when booted into single-user mode" | Different but individually defensible explanations; "OS started without the security front-end" is the classic answer. Not a clean contradiction. |

Only one duplicate-question group is a genuine contradiction with a verifiable
correct value, and it **is** reported: #162 vs #8548 (NIST CSF function count,
finding 2).

## Records flagged but not confident enough to report

| Record | Issue considered | Why rejected |
|---|---|---|
| #1409 | Kerberos "main goal": options C ("Confidentiality, integrity, and availability of information") and D ("Confidentiality, integrity, and availability") are near-duplicates. | A grader could argue C is the uniquely most complete option, and the defect is softer than the ten reported. Held back to protect precision. |
| #868 | SHA-3: "Which function converts the 1600-bit state into a 5x5 matrix?" marked Theta. Theta is a diffusion step, not a state-to-array conversion. | Defensible but subtle; lower confidence than the reported rho item (#869). |
| #943 | 802.1X: "protocol for transporting EAP packets" marked "EAPOL-Start". The transport is EAPOL; EAPOL-Start is one frame type. | Intended answer is loosely acceptable as shorthand for EAPOL; too arguable. |
| #4334 / #9518 | "Protocol over TCP 443" marked "SSL" where TLS is also valid. | The dataset's source material consistently uses "SSL"; the distinction is arguable, not a clear error. |
| #2990 | "Encryption algorithm using a 128-bit digest" marked MD5. MD5 is a hash, not encryption. | Wording imprecision only; MD5 is still the single 128-bit option, so the answer does not change. Excluded per the brief (wording alone). |
| #1758 | "RSA key size to be secure until 2010" marked 2048-bit. | The claim is relative to the RAG source text and historically contested (1024-bit was the common pre-2010 figure). Too source-dependent to call wrong. |

## Principle applied

A candidate was reported only when the correct answer could be fixed to a **primary
source** (RFC, FIPS, NIST SP, vendor protocol spec) or to an **objective internal
contradiction** inside the dataset. Paraphrases, typographical differences,
source-relative claims, and softer "arguably better option" cases were rejected to
avoid the 2.5-point penalty for flagging a valid pair.
