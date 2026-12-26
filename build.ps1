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
foreach ($unit in 'main','engine','songs','studio','synth','desktop','console','arrange','detail','width','library','flow','create','perform','visuals','pcm_fx','workflow','polish','sampler','kit_store','fruit','live_edit','wave_pad','wave_pro','production','personal','storage38','transform','solo_edit'){
    $obj="build/$unit.o"
    $deps=@(Get-Item "src/$unit.c","src/studio.h")
    if ($unit -in 'studio','desktop','console','arrange','songs','library') {$deps+=Get-Item src/lanes.h}
    if ($unit -in 'engine','studio','arrange','detail') {$deps+=Get-Item src/detail.h}
    if ($unit -in 'engine','library','songs','console','synth','arrange','detail','desktop','perform','live_edit') {$deps+=Get-Item src/bass.h}
    if ($unit -in 'production','synth','engine','main','songs') {$deps+=Get-Item src/production.h}
    if ($unit -eq 'synth') {$deps+=Get-Item src/pitch_bands.h}
    if ($unit -in 'fruit','personal','transform') {$deps+=Get-Item src/worm_tiles.h}
    if ($unit -eq 'wave_pro') {$deps+=Get-Item src/bass.h}
    if ($unit -eq 'detail') {$deps+=Get-Item src/lanes.h,src/lane_art.h}
    if ($unit -eq 'transform') {$deps+=Get-Item src/detail.h,src/smp_save.h,src/bass.h}
    if ($unit -eq 'storage38') {$deps+=Get-Item src/pool38.h,src/smp_save.h,src/production.h}
    if ($unit -eq 'personal') {$deps+=Get-Item src/custom_patch.h,src/bass.h,src/song_builder.h}
    if ($unit -in 'live_edit','workflow') {$deps+=Get-Item src/redo_store.h}
    if ($unit -eq 'live_edit') {$deps+=Get-Item src/brushes.h,src/detail.h}
    if ($unit -eq 'production') {$deps+=Get-Item src/menu_order.h,src/ui_parts.h,src/designer.h,src/detail.h,src/bass.h}
    if ($unit -eq 'create') {$deps+=Get-Item src/designer.h,src/bass.h}
    if ($unit -in 'songs','workflow','sampler','polish','live_edit') {$deps+=Get-Item src/smp_save.h}
    if ($unit -eq 'sampler') {$deps+=Get-Item src/detail.h,src/bass.h,src/live_scope.h}
    if ($unit -eq 'engine') {$deps+=Get-Item src/arp_table.h,src/mod_grid.h}
    if ($unit -eq 'visuals') {$deps+=Get-Item src/monitor.h,src/bass.h}
    if ($unit -eq 'library') {$deps+=Get-Item src/backstack.h}
    if ($unit -eq 'pcm_fx') {$deps+=Get-Item src/menu_order.h,src/produce.h,src/rack_panels.h,src/detail.h,src/bass.h}
    if ($unit -eq 'polish') {$deps+=Get-Item src/detail.h,src/bass.h}
    if ($unit -eq 'workflow') {$deps+=Get-Item src/piano_polish.h,src/playlist_polish.h,src/detail.h,src/bass.h}
    if ($unit -in 'songs','console','studio','library','synth','pcm_fx') {$deps+=Get-Item src/ui_parts.h}
    if ($unit -eq 'songs') {$deps+=Get-Item src/midi_rx.h,src/ui_art.h}
    if ($unit -eq 'fruit') {$deps+=Get-Item src/pulse_roles.h,src/smp_save.h,src/bass.h}
    if ($unit -eq 'main') {$deps+=Get-ChildItem src/*.h -Exclude worm_tiles.h,pitch_bands.h,menu_order.h,song_builder.h,ui_parts.h,ui_art.h,live_scope.h,piano_polish.h,playlist_polish.h,rack_panels.h,produce.h,backstack.h,designer.h,arp_table.h,mod_grid.h,theme.h,splash.h,midi_rx.h,monitor.h,lanes.h,lane_art.h,breaks.h}
    if (!(Test-Path $obj) -or ($deps | Where-Object LastWriteTime -gt (Get-Item $obj).LastWriteTime)){
        $extraFlags=@()
        if($unit -in 'width','create','perform','workflow'){$extraFlags=@('-Wf--nogcse','-Wf--noinduction','-Wf--noloopreverse')}
        & $cc @extraFlags -Wf--opt-code-size -Wf--max-allocs-per-node -Wf1000 -c -o $obj "src/$unit.c"
        if ($LASTEXITCODE) {throw "Compile failed for $unit"}
    }
    $objs+=$obj
}
& $cc -Wm-yc -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -Wm-ynPOCKETDAW -Wl-m -Wl-j -o build/pocket-daw.gb @objs
if ($LASTEXITCODE -ne 0) { throw 'ROM compilation failed' }
# Shared SDCC helpers are copied into every switchable code bank.
# Move them past the largest bank when the fixed code ends earlier.
$symbols=Get-Content build/pocket-daw.noi
$shared=($symbols | Select-String '^DEF __divsuchar 0x([0-9A-Fa-f]+)').Matches[0].Groups[1].Value
$largest=($symbols | Select-String '^DEF l__CODE_\d+ 0x([0-9A-Fa-f]+)' | ForEach-Object {[Convert]::ToInt32($_.Matches[0].Groups[1].Value,16)} | Measure-Object -Maximum).Maximum
# The linker cannot see the 78 PCM previews packed into bank 12 by tools/bank.py.
$largest=[Math]::Max([int]$largest,0x36e0+6*13*16)
$gap=0x4001+$largest-[Convert]::ToInt32($shared,16)
if($gap -gt 0){
    "const unsigned char bank_padding[$gap]={0};" | Set-Content build/bank_padding.c -Encoding ASCII
    & $cc -c -o build/bank_padding.o build/bank_padding.c
    if($LASTEXITCODE){throw 'Bank alignment failed'}
    & $cc -Wm-yc -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -Wm-ynPOCKETDAW -Wl-m -Wl-j -o build/pocket-daw.gb @objs build/bank_padding.o
    if($LASTEXITCODE){throw 'ROM relink failed'}
}
# pcm_decode uses low-byte offsets for the 16-entry gain tables.
$symbols = Get-Content build/pocket-daw.noi -Raw
foreach ($table in '_amp','_drum_amp') {
    if ($symbols -notmatch "DEF $table 0x([0-9A-Fa-f]+)\b" -or ([Convert]::ToInt32($Matches[1],16) -band 255) -gt 240) {
        throw "PCM gain table missing or crosses page boundary: $table"
    }
}
if ($symbols -notmatch 'DEF _pcm_blocks 0x([0-9A-Fa-f]+)\b' -or ([Convert]::ToInt32($Matches[1],16) -band 255) -gt 192) {
    throw 'PCM mixer requires all four blocks in a single page'
}
python tools/bank.py @args
if ($LASTEXITCODE) {throw "Bank failed"}
python tools/check_rom.py build/pocket-daw.gb
if ($LASTEXITCODE -ne 0) { throw 'ROM header check failed' }
Write-Output 'Built build/pocket-daw.gb (DMG + CGB, MBC5 + RAM + battery)'


