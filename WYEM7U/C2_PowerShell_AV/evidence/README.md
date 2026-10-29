# C2 evidence

Curated screenshots for the Challenge 2 report. Target machine: Windows 11
**26H2 (Build 26300.9457)**, Microsoft Defender real-time protection on.

## Environment and Defender status
- `01_win11_version.png` - `winver` on the target (Windows 11 26H2, Build 26300.9457).
- `02_defender_status.png` - `Get-MpComputerStatus`: real-time protection True, signature + engine + product versions.
- `03_defender_signature_update.png` - Defender signature update confirming current definitions.

## Isolated lab
- `04_lab_kali_ip.png` - Kali `ip a` (attacker, 192.168.56.2).
- `05_lab_win11_ip.png` - Win11 `ipconfig` (target, 192.168.56.3).
- `06_lab_hostonly_adapter.png` - VirtualBox host-only adapter settings.
- `07_lab_connectivity.png` - ping confirming the two VMs reach each other.

## Baseline (provided script, detected)
- `08_baseline_amsi_block.png` - AMSI blocking the original script at the parser level.
- `09_baseline_quarantine.png` - Windows Security quarantining the baseline.

## Iteration log (attempts that were blocked)
- `10_iter_v2_blocked.png` ... `14_iter_v6_blocked.png` - versions v2-v6, each blocked by Defender.
- `15_amsi_bypass_generator.png` - AMSI bypass template generator used as a reference.
- `16_disk_execution_blocked.png` - the final script blocked when run from disk (why fileless execution is required).

## Successful bypass
- `17_kali_payload_server.png` - Kali python HTTP server delivering payload.txt.
- `18_reverse_shell_connection.png` - Kali netcat catching the reverse shell from the target.
- `19_shell_commands.png` - `whoami` / `hostname` returning from the target over the shell.
- `20_virustotal_final.png` - VirusTotal result for the final script (11/62; Microsoft Defender not among detectors).

## Still to add
- A Settings > Windows Update "You're up to date" screenshot (patch-level proof).
- A VirusTotal result for the baseline script (the before number, for a clean before/after).

The 20-second demo MP4 is kept in the challenge folder and added to the final
WYEM7U.zip by hand (large media is gitignored).
