# C2 - Red Teaming and Antivirus Bypass

Mandatory challenge. 25 points, minimum 15 required. Authorized ELTE
coursework, isolated lab only.

## Result

The provided PowerShell reverse shell (detected by 29 engines on VirusTotal)
was modified to bypass Microsoft Defender on a fully patched Windows 11 26H2
virtual machine. The working script (`script/final.ps1`) combines an
obfuscated AMSI reflection bypass with an obfuscated download cradle, run
fileless. It established a reverse shell to the Kali attacker and scored
11 of 62 on VirusTotal, with Microsoft Defender not among the detectors.

## Layout

- `report/C2_report.pdf` - the full report (methodology, detection log,
  winning script, VirusTotal analysis, defensive recommendations) with all
  evidence embedded. `C2_report.docx` is the editable source.
- `script/` - `original.ps1` (baseline), `payload.txt` (hosted reverse
  shell), `final.ps1` (working bypass), `baseline_detected.ps1` (reference).
- `evidence/` - 22 numbered screenshots, indexed in `evidence/README.md`.
- `lab/lab_setup.md` - the isolated Win11 + Kali host-only lab notes.

## Status

- [x] Modified script runs on patched Win11 with Defender on, VirusTotal 11/62
- [x] Obfuscation (case randomization + string splitting), functionality preserved
- [x] Tested on updated Windows 11 26H2 VM
- [x] Report (PDF) with methodology, detection impact and working script
- [x] Evidence screenshots
- [ ] 20-second demo MP4 (recorded; added to the final zip by hand, gitignored)
- [ ] Baseline VirusTotal before-number screenshot (optional, brief cites 29)
- [ ] 15-minute presentation MP4
