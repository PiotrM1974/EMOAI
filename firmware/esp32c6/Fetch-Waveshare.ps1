[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$vendor = Join-Path $repo 'vendor'
$commit = '294543798f1a44e2f2c4d2976522323f2beee11d'
$destination = Join-Path $vendor 'waveshare'
$expected = Join-Path $destination 'waveshareteam-ESP32-C6-Touch-AMOLED-2.16-2945437'
if (Test-Path -LiteralPath (Join-Path $expected '02_Example/ESP-IDF-v5.5.3/07_Audio_Test/CMakeLists.txt')) {
    Write-Output "Źródła są już dostępne: $expected"
    exit 0
}
if (Test-Path -LiteralPath $expected) { throw 'Niekompletny katalog źródeł. Sprawdź go przed ponowieniem pobierania.' }
New-Item -ItemType Directory -Force -Path $vendor | Out-Null
$archive = Join-Path $vendor 'waveshare.zip'
Invoke-WebRequest -Uri "https://api.github.com/repos/waveshareteam/ESP32-C6-Touch-AMOLED-2.16/zipball/$commit" -OutFile $archive
# GitHub may regenerate an archive; commit pins source content, archive hash is
# recorded as evidence for this download, not treated as an immutable release hash.
$archiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
Expand-Archive -LiteralPath $archive -DestinationPath $destination
if (-not (Test-Path -LiteralPath (Join-Path $expected '02_Example/ESP-IDF-v5.5.3/07_Audio_Test/CMakeLists.txt'))) {
    throw 'Archiwum nie zawiera oczekiwanego przykładu Waveshare.'
}
@{ commit=$commit; archiveSha256=$archiveHash; downloadedAtUtc=[DateTime]::UtcNow.ToString('o') } |
    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $vendor 'source-manifest.json') -Encoding utf8
Write-Output "Pobrano oficjalne źródła Waveshare: $commit"
