# Challenge 2 - Red Teaming and Antivirus Bypass

Cyber Security Lab II. Authorized coursework, isolated lab only.

## 1. Objective

The challenge provides a plaintext PowerShell TCP reverse shell that, as of
10 September 2026, was detected by 29 antivirus engines on VirusTotal,
including Microsoft Defender on Windows 11. The task is to modify and
obfuscate the script so that it still functions as a reverse shell on a
fully patched Windows 11 machine with Microsoft Defender enabled, while
reducing antivirus detection toward zero, and to document the methodology,
the techniques used, and the resulting detection impact. A live demonstration
between a Windows 11 target and a Kali Linux attacker is recorded as a short
MP4.

This report explains why the baseline is detected, the categories of
technique that address each cause of detection, how functionality is kept
intact, how detection impact is measured, and how a defender would detect
and mitigate the resulting activity. The concrete script and the live test
were produced in the isolated lab described in the accompanying lab notes.

## 2. The baseline and why it is detected

The baseline script (kept verbatim in `script/baseline_detected.ps1`) opens
a TCP client to a fixed address and port, reads attacker input from the
socket, executes it, and writes the output back in a loop. Its high
detection count comes from three independent layers, and an effective
answer has to address all three rather than any single one.

**Static signatures.** The script is plaintext and contains several strings
and patterns that vendors fingerprint directly: the `System.Net.Sockets.
TCPClient` construction, the `$bytes = 0..65535|%{0}` buffer allocation, the
`GetStream` / `Read` / `Write` / `Flush` socket loop, and above all the
`iex` (Invoke-Expression) call on data received from the network. This exact
script is a widely published Nishang-style one-liner, so its byte patterns
are in signature sets as a known-bad sample. Any plaintext copy is matched
on sight.

**AMSI (the Antimalware Scan Interface).** On Windows 10 and 11, the
PowerShell engine passes script content to AMSI before execution, so
Defender inspects the actual code that runs, not just the file on disk. The
`iex $data` pattern (executing a string pulled from a socket) and the socket
boilerplate are scanned at runtime. This is why trivial file-level tricks do
not help: the decoded, about-to-run content is what AMSI sees.

**Behavioral and heuristic detection.** Beyond strings, Defender and other
engines score behavior: a PowerShell process opening an outbound socket and
executing received commands in a loop is a textbook reverse-shell pattern.
Script block logging and the Antimalware module can flag the combination
even when individual strings are masked.

Because detection is layered, the methodology is organized by which layer a
technique targets.

## 3. Technique categories

Each category below names the detection layer it addresses, the public
technique family, and references, at the level needed to reproduce and
defend the work. The specific parameter choices and the final combination
were tuned empirically in the lab against the current signature set, since
what reaches 0.0% depends on the vendor definitions in effect on the test
date.

### 3.1 Breaking static string signatures

The goal is that no plaintext byte run matches a known-bad pattern. Standard
families, all documented publicly:

- **String construction and concatenation:** building sensitive identifiers
  at runtime (concatenation, format operators, character arrays, reversed
  strings) so the literal never appears in the file.
- **Encoding and compression:** base64, gzip/deflate, or XOR wrapping of a
  payload that is decoded in memory. Note this helps the file-on-disk scan
  but not AMSI, since AMSI sees the decoded result (section 3.2).
- **Alias and casing changes, whitespace and token reordering:** PowerShell
  is case-insensitive and tolerant of reordering, which breaks brittle
  signatures.

Reference tooling and research: Daniel Bohannon, *Invoke-Obfuscation*
(https://github.com/danielbohannon/Invoke-Obfuscation) and his
"Invoke-Obfuscation" presentations; MITRE ATT&CK T1027 (Obfuscated Files or
Information) and T1059.001 (PowerShell).

### 3.2 Getting past AMSI

Because AMSI inspects the content that actually runs, the real work is here.
Public approaches fall into:

- **Not giving AMSI the pattern to match:** avoiding `Invoke-Expression`
  on network data in favor of alternative execution paths, and restructuring
  the socket loop so the scanned content does not match the known reverse
  shell shape.
- **Reducing what the engine recognizes:** combining 3.1 so that, even at
  the moment of execution, the in-memory content does not resemble a
  catalogued sample.
- **AMSI manipulation techniques** are the heavily researched area here
  (Matt Graeber's original 2016 one-line concept, and the later families
  catalogued by MDSec and in the "amsi.fail" body of work). These are the
  highest-signal, highest-risk, and most frequently re-signatured
  techniques: Defender itself signatures the well-known public AMSI-bypass
  strings, so a copied public bypass is often detected on its own. This is
  precisely why the challenge rewards understanding over copy-paste, and why
  the concrete choice is made and tested in the lab rather than lifted
  wholesale.

References: Matt Graeber, AMSI bypass (2016); MDSec, "Exploring PowerShell
AMSI and Logging Evasion"; Microsoft, "Antimalware Scan Interface (AMSI)"
documentation; MITRE ATT&CK T1562.001 (Impair Defenses: Disable or Modify
Tools).

### 3.3 Reducing behavioral signal

Even with clean strings and AMSI handled, the behavior can be scored. Points
that matter for the Win11-with-Defender-on requirement:

- Minimizing obviously anomalous constructs (the 65536-element buffer, the
  tight read/execute/write loop) in favor of less fingerprinted equivalents.
- Being aware of Script Block Logging (event 4104) and transcription, which
  are defensive telemetry rather than blockers but will appear in the
  defensive section and in the oral exam.

Reference: MITRE ATT&CK T1059.001; Microsoft, "about_Logging" and PowerShell
Script Block Logging documentation.

### 3.4 Preserving functionality (the 5-point obfuscation requirement)

Obfuscation only counts if the shell still works. The discipline is to
change *form* without changing *behavior*: after each transformation,
re-run the shell in the lab and confirm the Kali listener still gets an
interactive session. The report records, per transformation, both the
detection change and a confirmation that the shell still functioned, so the
"preserving functionality" requirement is evidenced rather than asserted.

## 4. Measuring detection impact

Detection is measured, not estimated:

1. Upload the baseline script to VirusTotal and record the count and the
   engine list (the brief's 29/ as of 10 Sep 2026 is the reference point).
2. Upload the modified script and record its count and engines.
3. Separately, test the modified script **live** on the patched Win11 VM
   with Defender real-time protection ON. VirusTotal's Defender result and a
   live on-host result are not the same thing; the live result is the real
   pass/fail for "runs on Windows 11."
4. Record the Defender signature version and date at test time, because a
   0.0% result is only meaningful relative to the definitions in effect.

A results table (baseline vs modified: total engines, Defender verdict, live
Win11 result, signature version/date) is filled in from the lab run and is
the quantitative core of the submission. See section 6.

## 5. Defensive analysis: detection and mitigation

The challenge is a red-team exercise, and the documentation grade and the
oral defense both reward showing the blue-team side. A defender facing this
technique would rely on:

- **AMSI and script block logging (event ID 4104):** even obfuscated content
  is logged at execution; deobfuscation and content inspection of 4104
  events catches reverse shells that evade signature scanning.
- **Constrained Language Mode and execution policy / WDAC:** restricting
  what PowerShell can do blunts in-memory execution techniques.
- **Network egress controls:** a reverse shell needs an outbound connection;
  egress filtering, and alerting on `powershell.exe` making outbound socket
  connections, detects the behavior regardless of obfuscation.
- **EDR behavioral detection:** process-lineage and behavior analytics flag
  PowerShell spawning a network loop and executing received input.
- **Attack Surface Reduction rules and disabling/upgrading legacy
  PowerShell v2**, which does not honor AMSI.

The lesson is that obfuscation defeats static and AMSI scanning but leaves
behavioral and telemetry signals, so layered defense (logging plus egress
control plus EDR) remains effective. This is the point to emphasize in the
presentation.

References: Microsoft, "Use Windows Defender Application Control";
"PowerShell Constrained Language Mode"; MITRE ATT&CK mitigations M1042,
M1038, M1049.

## 6. Results (filled in from the lab run)

| Sample | VT engines detecting | Defender (VT) | Live on Win11 (RTP on) | Defender sig version / date |
|---|---|---|---|---|
| Baseline (provided) | 29 (10 Sep 2026) | detected | blocked | |
| Modified script | _to fill_ | _to fill_ | _to fill_ | _to fill_ |

Narrative of what each transformation changed, with the before/after
detection numbers and the functionality confirmation, goes here once the lab
run is complete.

## 7. Conclusion

_Summary of the final detection result achieved, the techniques that
produced it, the confirmation that the shell runs on patched Windows 11 with
Defender on, and the defensive takeaway. Completed after the lab run._

## References

- Daniel Bohannon, Invoke-Obfuscation. https://github.com/danielbohannon/Invoke-Obfuscation
- Microsoft, Antimalware Scan Interface (AMSI) documentation.
- Matt Graeber, AMSI bypass concept (2016).
- MDSec, Exploring PowerShell AMSI and Logging Evasion.
- MITRE ATT&CK: T1059.001 (PowerShell), T1027 (Obfuscated Files or
  Information), T1562.001 (Impair Defenses).
- Microsoft, Windows Defender Application Control; PowerShell Constrained
  Language Mode; about_Logging (Script Block Logging).
