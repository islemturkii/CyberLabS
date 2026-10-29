# C2 scripts

- `original.ps1` - the provided baseline reverse shell (detected); only the
  target address was changed to the lab listener for testing.
- `baseline_detected.ps1` - the same provided baseline, kept verbatim as the
  measurement reference.
- `payload.txt` - the plain reverse shell hosted on the Kali web server and
  pulled down by the cradle.
- `final.ps1` - the working script: an obfuscated AMSI reflection bypass plus
  an obfuscated download cradle, run fileless on the Windows 11 target.

Authorized coursework. Run only inside the isolated host-only lab described
in `../lab/lab_setup.md`. The methodology, evidence and results are in
`../report/C2_report.pdf`.
