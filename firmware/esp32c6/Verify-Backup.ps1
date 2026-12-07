[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$BackupDirectory)
$ErrorActionPreference = 'Stop'
$backup = (Resolve-Path -LiteralPath $BackupDirectory).Path
$first = Join-Path $backup 'original-jtag-01.bin'
$second = Join-Path $backup 'original-jtag-02.bin'
$manifestPath = Join-Path $backup 'manifest.json'
foreach ($number in '01','02') {
    $log = Get-Content -LiteralPath (Join-Path $backup "jtag-read-$number.log") -Raw
    if ($log -notmatch 'esp_usb_jtag: serial \(84:C7:BB:3D:7A:A0\)') {
        throw "Odczyt $number nie potwierdza tożsamości EMOAI."
    }
    if ($log -notmatch 'shutdown command invoked' -or $log -notmatch 'PROF: Data transferred' -or $log -match '(?m)^Error\s*:') {
        throw "Odczyt JTAG $number nie zakończył się poprawnie."
    }
}
foreach ($file in $first,$second) {
    if ((Get-Item -LiteralPath $file).Length -ne 16777216) { throw "Niepełna kopia: $file" }
}
$hash1 = (Get-FileHash -LiteralPath $first -Algorithm SHA256).Hash
$hash2 = (Get-FileHash -LiteralPath $second -Algorithm SHA256).Hash
if ($hash1 -cne $hash2) {
    throw 'Kopie różnią się. Nie wolno wgrywać firmware. Zachowaj oba obrazy i wykonaj dwa odczyty bez uruchamiania programu pomiędzy nimi.'
}
[ordered]@{
    deviceSerial = '84:C7:BB:3D:7A:A0'
    chip = 'ESP32-C6 rev 0.2'
    sizeBytes = 16777216
    transport = 'USB JTAG; adapter serial explicitly pinned'
    doubleReadVerified = $true
    sha256 = $hash1
    files = @('original-jtag-01.bin','original-jtag-02.bin')
    verifiedAtUtc = [DateTime]::UtcNow.ToString('o')
    secureBoot = $false
    flashEncryption = $false
    restoreTested = $false
} | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding utf8
Write-Output "Dwie zgodne kopie po 16777216 bajtów. SHA256=$hash1"
