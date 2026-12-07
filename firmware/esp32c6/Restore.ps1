[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$BackupDirectory,
    [Parameter(Mandatory=$true)][switch]$Restore,
    [string]$OpenOcdRoot='C:/Espressif/tools/openocd-esp32/v0.12.0-esp32-20250707/openocd-esp32'
)
$ErrorActionPreference='Stop'
if (-not $Restore) { throw 'Wymagany jawny przełącznik -Restore.' }
$backup=(Resolve-Path -LiteralPath $BackupDirectory).Path
$manifest=Get-Content -LiteralPath (Join-Path $backup 'manifest.json') -Raw | ConvertFrom-Json
if ($manifest.deviceSerial -cne '84:C7:BB:3D:7A:A0' -or -not $manifest.doubleReadVerified) { throw 'Niezweryfikowana kopia EMOAI.' }
$image=Join-Path $backup 'original-jtag-01.bin'
if ((Get-Item -LiteralPath $image).Length -ne 16777216) { throw 'Niepełny obraz Flash.' }
if ((Get-FileHash -LiteralPath $image -Algorithm SHA256).Hash -ne $manifest.sha256) { throw 'Niezgodna suma SHA-256.' }
$devices=Get-PnpDevice -PresentOnly
if (-not ($devices | Where-Object { $_.InstanceId -ceq 'USB\VID_303A&PID_1001\84:C7:BB:3D:7A:A0' })) { throw 'Brak właściwej płytki EMOAI.' }
Push-Location -LiteralPath $backup
try {
    & "$OpenOcdRoot/bin/openocd.exe" -s "$OpenOcdRoot/share/openocd/scripts" -f board/esp32c6-builtin.cfg -c 'adapter serial 84:C7:BB:3D:7A:A0' -c 'adapter speed 6000' -c 'gdb port disabled' -c 'tcl port disabled' -c 'telnet port disabled' -c 'init; reset halt; flash write_image erase original-jtag-01.bin 0 bin; verify_image original-jtag-01.bin 0 bin; reset run; shutdown' *> restore.log
    if ($LASTEXITCODE -ne 0) { throw 'Przywracanie nie zostało potwierdzone. Sprawdź restore.log; nie odłączaj urządzenia.' }
} finally { Pop-Location }
Write-Output 'OpenOCD zakończył zapis i weryfikację obrazu. Sprawdź działanie oryginalnego programu na ekranie.'
