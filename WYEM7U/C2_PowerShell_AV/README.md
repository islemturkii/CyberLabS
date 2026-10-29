# C2 - Red Teaming and Antivirus Bypass

Mandatory challenge. 25 points, minimum 15 required. Authorized ELTE
coursework, isolated lab only.

## Task (from the brief)

The course provides a plaintext PowerShell TCP reverse shell detected by 29
antivirus engines (VirusTotal, 10 Sep 2026). Modify and obfuscate it so it
runs on a fully patched Windows 11 with Microsoft Defender enabled while
minimizing detection (0.0% VT earns a 50% bonus), test it on an updated
Win11 VM, document methodology / techniques / detection impact with the
working script, and record a ~20s MP4 demo between Windows 11 and Kali Linux
showing the Win11 version, antivirus status, and patch level.

Scoring: modify to run with minimal detection (10), obfuscation preserving
functionality (5), test on updated Win11 VM (5), documentation + working
script (5), plus the 20s video evidence.

## Layout

- `script/baseline_detected.ps1` — the provided detected script (baseline).
- `script/reverse_shell.ps1` — your modified/obfuscated version (you add it).
- `report/C2_methodology.md` — report body: why it is detected, technique
  map with references, functionality preservation, detection measurement,
  defensive analysis, results table. Converts to the final PDF.
- `lab/lab_setup.md` — isolated Win11 + Kali host-only lab, what to capture
  for the video, and the VirusTotal measurement steps.
- `evidence/` — screenshots the report embeds; the MP4 sits in this folder
  and is added to the final zip by hand.

## Division of work

The scaffold, the analysis of why the baseline is caught, the technique
categories with public references, the lab and measurement methodology, and
the defensive write-up are prepared here. The hands-on part is turki's: build
and tune the modified script in the lab, run the live Win11-with-Defender
test, measure the detection impact, and record the demo. That is the learning
the challenge grades and what the oral exam will probe.

## Status

- [x] Scaffold, methodology, lab notes, defensive write-up
- [ ] Modified script built and functional in lab
- [ ] Live Win11 (Defender on) test + VT measurement
- [ ] Results table + conclusion filled in
- [ ] 20s MP4 recorded
- [ ] Methodology exported to PDF (house style)
