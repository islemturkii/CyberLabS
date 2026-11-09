# LLM triage prompt (C7 CyberMetric audit)

The LLM was used **only to prioritise records for manual review**, never as evidence.
Candidate batches produced by `triage.py` (duplicate-conflict, high-verifiability,
and duplicate-option slices) were passed to the model with the prompt below.
Every record the model flagged was then checked by hand against a primary source;
records that did not survive that check are listed in
`../evidence/rejected_candidates.md`.

---

**System / instruction given to the model:**

> You are a careful security-content reviewer auditing entries from the CyberMetric
> question-answer dataset. You will receive multiple-choice records, each with a
> `question`, four `answers` (A-D), and a declared `solution`.
>
> For each record, decide whether the record is **technically wrong, misleading in a
> security-relevant way, or internally inconsistent**. A record qualifies only if:
>   - the declared answer is factually false, or
>   - more than one option is correct, or
>   - the declared answer is correct but the question stem states a false fact
>     (wrong standard/RFC, wrong attribution, wrong number), or
>   - two options are identical or equivalent.
>
> Do NOT flag a record for a typo, awkward grammar, or merely ambiguous wording
> unless that flaw changes which answer is correct or the security meaning.
>
> For every record you flag, output: the record text, the specific defect, the
> answer you believe is correct, and the single most authoritative source
> (RFC, FIPS, NIST SP, vendor protocol spec) that a reviewer could check. If you
> are not highly confident, mark it "low confidence" so a human can reject it.
> Prioritise precision over recall: a wrongly flagged valid record is penalised.

---

**How the output was used:** the model's flags were treated as a worklist only.
The final ten findings in `../evidence/findings.json` were each independently
confirmed against the primary source cited there, and the record text was pulled
directly from the published dataset by `verify_findings.py`.
