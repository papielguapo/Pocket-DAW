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
$cc=Join-Path $GbdkRoot 'bin/lcc.exe'
$objs=@()
foreach ($unit in 'main','engine','songs','studio','synth','desktop','console','arrange','detail','width','library','flow','create','perform','visuals'){
    $obj="build/$unit.o"
    $deps=@(Get-Item "src/$unit.c","src/studio.h")
    if ($unit -in 'studio','desktop','console','arrange','songs','library') {$deps+=Get-Item src/lanes.h}
    if ($unit -in 'engine','studio','arrange','detail') {$deps+=Get-Item src/detail.h}
    if ($unit -in 'engine','library','songs','console','synth','arrange','detail','desktop','perform') {$deps+=Get-Item src/bass.h}
    if ($unit -eq 'detail') {$deps+=Get-Item src/lanes.h,src/breaks.h,src/lane_art.h}
    if ($unit -eq 'create') {$deps+=Get-Item src/designer.h,src/bass.h}
    if ($unit -eq 'engine') {$deps+=Get-Item src/arp_table.h}
    if ($unit -eq 'visuals') {$deps+=Get-Item src/monitor.h,src/bass.h}
    if ($unit -eq 'library') {$deps+=Get-Item src/backstack.h}
    if ($unit -eq 'console') {$deps+=Get-Item src/fruit.h}
    if ($unit -eq 'songs') {$deps+=Get-Item src/midi_rx.h}
    if ($unit -eq 'main') {$deps+=Get-ChildItem src/*.h -Exclude backstack.h,designer.h,arp_table.h,theme.h,splash.h,midi_rx.h,fruit.h,monitor.h,lanes.h,lane_art.h,breaks.h}
    if (!(Test-Path $obj) -or ($deps | Where-Object LastWriteTime -gt (Get-Item $obj).LastWriteTime)){
        $extraFlags=@()
        if($unit -in 'width','create','perform'){$extraFlags=@('-Wf--nogcse','-Wf--noinduction','-Wf--noloopreverse')}
        & $cc @extraFlags -Wf--opt-code-size -Wf--max-allocs-per-node -Wf1000 -c -o $obj "src/$unit.c"
        if ($LASTEXITCODE) {throw "Compile failed for $unit"}
    }
    $objs+=$obj
}
& $cc -Wm-yc -Wm-yt0x1B -Wm-ya16 -Wm-yo32 -Wm-ynPOCKETDAW -Wl-m -Wl-j -o build/pocket-daw.gb @objs
if ($LASTEXITCODE -ne 0) { throw 'ROM compilation failed' }
python tools/bank.py @args
if ($LASTEXITCODE) {throw "Bank failed"}
python tools/check_rom.py build/pocket-daw.gb
if ($LASTEXITCODE -ne 0) { throw 'ROM header check failed' }
Write-Output 'Built build/pocket-daw.gb (DMG + CGB, MBC5 + RAM + battery)'


