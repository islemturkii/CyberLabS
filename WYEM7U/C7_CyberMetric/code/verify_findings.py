#!/usr/bin/env python3
"""
C7 CyberMetric audit - reproduce every reported finding.

Reads evidence/findings.json and, for each finding, pulls the referenced record
straight out of the dataset and prints it next to the audit judgement. This lets
another reviewer confirm, without any private chat history, that:
  - the quoted record matches the published dataset at the stated index, and
  - the declared answer is the one the audit says it is.

Usage:
    python3 verify_findings.py \
        --dataset ../dataset/CyberMetric-10000-v1.json \
        --findings ../evidence/findings.json
"""
import argparse, json, sys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dataset", default="../dataset/CyberMetric-10000-v1.json")
    ap.add_argument("--findings", default="../evidence/findings.json")
    args = ap.parse_args()

    with open(args.dataset, encoding="utf-8") as fh:
        records = json.load(fh)["questions"]
    with open(args.findings, encoding="utf-8") as fh:
        findings = json.load(fh)["findings"]

    ok = True
    for n, f in enumerate(findings, 1):
        rec = records[f["index"]]
        match_q = rec["question"].strip() == f["question"].strip()
        match_sol = rec["solution"] == f["declared"]
        status = "OK" if (match_q and match_sol) else "MISMATCH"
        if status != "OK":
            ok = False
        print(f"=== Finding {n}: {f['id']}  [{status}] ===")
        print(f"category : {f['category']}")
        print(f"question : {rec['question']}")
        for k in sorted(rec["answers"]):
            tag = "*" if k == rec["solution"] else " "
            print(f"   {tag}{k}: {rec['answers'][k]}")
        print(f"declared : {rec['solution']} (dataset) vs {f['declared']} (finding)")
        print(f"correct  : {f['correct']}")
        print(f"defect   : {f['defect']}")
        print("sources  :")
        for s in f["sources"]:
            print(f"   - {s}")
        print()

    print(f"TOTAL findings: {len(findings)}")
    if not ok:
        print("WARNING: at least one finding did not match the dataset.", file=sys.stderr)
        sys.exit(1)
    print("All findings match the published dataset at the stated indices.")


if __name__ == "__main__":
    main()
