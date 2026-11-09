#!/usr/bin/env python3
"""
C7 CyberMetric audit - triage harness.

Purpose: narrow the 10,180 records of CyberMetric-10000 down to a small pool of
candidate records that are worth manual verification. Triage only PRIORITISES
records; it is never the evidence by itself. Every reported finding was checked
by hand against a primary source (see evidence/findings.json and the report).

Signals produced:
  1. duplicate / near-duplicate questions whose declared answer TEXT disagrees
     (objective internal inconsistency);
  2. high-verifiability records: questions that pin a checkable fact
     (ports, RFC/FIPS numbers, bit/key sizes, OSI layers, protocol facts),
     where a wrong declared answer can be confirmed against a standard;
  3. records whose answer options contain two textually equivalent choices
     (a multiple-choice item cannot have two correct answers).

Usage:
    python3 triage.py ../dataset/CyberMetric-10000-v1.json
"""
import sys, json, re, collections


def norm(q: str) -> str:
    return re.sub(r"[^a-z0-9 ]", "", re.sub(r"\s+", " ", q.strip().lower()))


def load(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)["questions"]


def conflicting_duplicates(records):
    """Groups of records with the same question text but different chosen-answer text."""
    idx = collections.defaultdict(list)
    for i, r in enumerate(records):
        chosen = r["answers"][r["solution"]].strip().rstrip(".").lower()
        idx[norm(r["question"])].append((i, r["solution"], chosen))
    out = []
    for q, lst in idx.items():
        if len(lst) > 1 and len({c for *_, c in lst}) > 1:
            out.append((q, lst))
    return out


def high_verifiability(records):
    """Records that assert a checkable fact; candidates for manual verification."""
    pat = re.compile(
        r"(\bport\b|\bRFC\s*\d|\bFIPS\b|\d{2,4}[ -]?bit|key (size|length)|"
        r"SHA-?\d|\bMD5\b|three-way|handshake|loopback|private address|"
        r"OSI (model|layer)|which layer|number of (rounds|functions)|"
        r"how many (rounds|functions|keys|layers)|Diffie|VPN protocol)",
        re.I,
    )
    return [(i, r) for i, r in enumerate(records) if pat.search(r["question"])]


def duplicate_options(records):
    """Records where two answer options are textually equivalent."""
    out = []
    for i, r in enumerate(records):
        vals = [v.strip().rstrip(".").lower().replace("-", "") for v in r["answers"].values()]
        if len(vals) != len(set(vals)):
            out.append((i, r))
    return out


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "../dataset/CyberMetric-10000-v1.json"
    records = load(path)
    print(f"Loaded {len(records)} records from {path}\n")

    conflicts = conflicting_duplicates(records)
    print(f"[1] Duplicate questions with conflicting declared answers: {len(conflicts)}")
    for q, lst in conflicts:
        print("    Q:", q[:90])
        for i, s, c in lst:
            print(f"        #{i} SOL={s}: {c!r}")

    hv = high_verifiability(records)
    print(f"\n[2] High-verifiability candidate records: {len(hv)} "
          f"(manually reviewed; see evidence/findings.json)")

    dup = duplicate_options(records)
    print(f"\n[3] Records with two textually equivalent options: {len(dup)}")
    for i, r in dup[:20]:
        print(f"    #{i} SOL={r['solution']}: {r['question'][:80]}")


if __name__ == "__main__":
    main()
