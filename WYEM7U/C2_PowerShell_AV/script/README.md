# C2 script folder

This folder holds the scripts for Challenge 2.

## Files

- `baseline_detected.ps1` — the professor-provided reverse shell, kept
  verbatim as the measurement baseline (the "before" sample, 29/VT).
- `reverse_shell.ps1` — **you add this.** Your modified / obfuscated
  version, developed and tested in the isolated lab. Keep it here so the
  final zip contains a working script alongside the report.

## Why this split

The grade compares your modified script's VirusTotal detection against the
baseline, so both must be present and clearly labelled. The baseline is the
input artifact; your version is the deliverable.

## What stays your hands-on work

The actual evasion engineering and the live antivirus test are yours to
perform on the Win11 VM (see `../lab/lab_setup.md`). The methodology report
(`../report/C2_methodology.md`) explains *why* the baseline is caught and
lays out the technique categories and public references to work from, so you
build and tune the script yourself in the lab and record what each change
does to the detection count. That is the learning the challenge is testing,
and it is also what you will have to defend in the oral exam.

## Handling rules

- Develop and run only inside the host-only lab. Never execute a reverse
  shell on your host machine or any networked machine.
- Replace the listener IP/port with your own lab values before any test.
- Do not post the script anywhere public (course rule: sharing or posting
  solutions fails the course).
