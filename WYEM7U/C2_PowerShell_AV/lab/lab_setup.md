# C2 lab setup and evidence capture

A controlled, isolated lab. The test must never touch a real network or any
machine you do not own. Everything below runs on your own hardware.

## Topology

- **Attacker:** Kali Linux VM.
- **Target:** Windows 11 VM, fully patched, Microsoft Defender ON with
  real-time protection enabled.
- **Network:** a single **host-only** (or internal) virtual network shared
  by the two VMs. No NAT, no bridged adapter, no internet on the host-only
  segment. The reverse shell connects Win11 -> Kali over this segment only.

Record each VM's IP on the host-only adapter; these are the IP/port you put
in the script and the listener.

## Preparing the Windows 11 target (and the evidence the video must show)

The brief requires the 20s video to clearly show the Win11 version, the
antivirus status, and the latest installed security patches. Capture these
on screen:

- **Windows version:** run `winver` (shows edition and build), and
  `Get-ComputerInfo | Select OsName, OsVersion, OsBuildNumber`.
- **Patch level:** `Get-HotFix | Sort-Object InstalledOn -Descending |
  Select -First 5`, and Settings -> Windows Update showing "You're up to
  date" with the date.
- **Defender status:** `Get-MpComputerStatus | Select AMServiceEnabled,
  RealTimeProtectionEnabled, AntivirusSignatureVersion,
  AntivirusSignatureLastUpdated`. Real-time protection must read **True**.
  Also show the Windows Security UI with real-time protection on.

Take screenshots of all of the above into `../evidence/` as well; the PDF
report embeds them, the video shows them live.

## Running the test

1. On Kali, start a listener on your chosen port (for example with
   `nc -lvnp <port>`, or a Metasploit `multi/handler` if you prefer a
   framework). The listener catches the shell; it is not the graded
   artifact.
2. On the Win11 VM, with Defender real-time protection ON, launch your
   modified script.
3. Confirm the session: from Kali run a couple of commands (`whoami`,
   `hostname`, `ipconfig`) and see the output return. That round trip is
   what the 20s video demonstrates.
4. Close the session cleanly.

## VirusTotal measurement

- Upload the **baseline** script once and the **modified** script and
  record each detection count and the engine list. Screenshot both result
  pages into `../evidence/`.
- Note: uploading to VirusTotal shares the sample with vendors. That is
  acceptable and expected for this challenge (the baseline is already
  public and the point is to measure vendor detection), but be aware the
  sample leaves your lab when you upload.
- Record Defender's own verdict separately (it is one engine on VT, but
  also test it live on the VM, which is the real pass/fail for "runs on
  Win11 with real-time protection on").

## The 20-second video

One continuous ~20s MP4 showing, in order: the Win11 version + patch +
Defender-on evidence, then the script launching on Win11, then the shell
catching on Kali with a command or two returning output. Keep it tight;
the brief asks for ~20 seconds, not a full walkthrough. Save it into the
challenge folder (it will be gitignored like the other large media and
added to the final zip by hand).

## Snapshots

Snapshot both VMs before testing so you can roll back to a clean,
real-time-protection-on state between runs and get reproducible detection
numbers.
