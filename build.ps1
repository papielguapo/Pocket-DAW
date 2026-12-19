param([string]$GbdkRoot = $env:GBDK_ROOT)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!$GbdkRoot -and (Test-Path tools/local.json)) {
    $GbdkRoot = (Get-Content tools/local.json -Raw | ConvertFrom-Json).gbdk
}
if (!$GbdkRoot -or !(Test-Path (Join-Path $GbdkRoot 'bin/lcc.exe'))) {
    throw 'Set GBDK_ROOT to your GBDK directory, or set gbdk in tools/local.json. See README.md.'
}
python tools/assets.py
if ($LASTEXITCODE -ne 0) { throw 'Asset generation failed' }
New-Item -ItemType Directory -Force build | Out-Null
& (Join-Path $GbdkRoot 'bin/lcc.exe') -Wm-yc -Wm-yt0x1B -Wm-ya1 -Wm-yo4 -Wm-ynPOCKETDAW -Wl-m -Wl-j -o build/pocket-daw.gb src/main.c
if ($LASTEXITCODE -ne 0) { throw 'ROM compilation failed' }
python tools/bank.py @args
if ($LASTEXITCODE) {throw "Bank failed"}
python tools/check_rom.py build/pocket-daw.gb
if ($LASTEXITCODE -ne 0) { throw 'ROM header check failed' }
Write-Output 'Built build/pocket-daw.gb (DMG + CGB, MBC5 + RAM + battery)'
