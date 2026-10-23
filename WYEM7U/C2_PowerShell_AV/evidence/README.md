# C2 evidence

Place the screenshots and captures the report embeds here. Suggested set,
named so the order is clear:

- `01_winver.png` — `winver` on the Win11 target (edition + build).
- `02_windows_update.png` — Settings -> Windows Update showing up to date.
- `03_hotfix.png` — `Get-HotFix` latest patches.
- `04_defender_status.png` — `Get-MpComputerStatus` with RealTimeProtection
  True and the signature version/date.
- `05_vt_baseline.png` — VirusTotal result for the baseline script (the
  29/ reference count).
- `06_vt_modified.png` — VirusTotal result for the modified script.
- `07_shell_win11.png` — the script launching on Win11.
- `08_shell_kali.png` — the Kali listener catching the session with a
  command returning output.

The 20-second MP4 (`C2_demo.mp4`) lives in the challenge folder, not in git
(large media is gitignored like the other challenges' videos and is added to
the final WYEM7U.zip by hand).
