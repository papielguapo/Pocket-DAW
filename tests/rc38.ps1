# Run only against scratch RAM in binjgb. No desktop ROMs or saves are written.
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot)
$oldStream=$env:POCKET_STREAM38
$oldRom=$env:POCKET_TEST_ROM
$oldNoi=$env:POCKET_TEST_NOI
try {
    $cc=Join-Path (Get-Content tools/local.json -Raw|ConvertFrom-Json).gbdk 'bin/lcc.exe'
    $d='build/stream38'
    New-Item -ItemType Directory -Force "$d/build" | Out-Null
    foreach($dir in 'src','tools','assets'){Copy-Item $dir $d -Recurse -Force}
    # Keep the test-only compile flag away from all production objects.
    $script=Get-Content build.ps1 -Raw
    $script.Replace('-Wf--opt-code-size','-DSTREAM38_TEST -Wf--opt-code-size') | Set-Content "$d/build.ps1"
    Push-Location $d
    try { & ./build.ps1 } finally { Pop-Location }
    & $cc -Wm-yc -Wm-yt0x1B -Wm-ya16 -Wm-yo2 -Wl-j -o build/pool38.gb tests/pool38.c
    if($LASTEXITCODE){throw 'Pool build failed'}
    foreach($m in 'dmg','cgb'){
        $env:POCKET_TEST_ROM='build/pool38.gb'
        $env:POCKET_TEST_NOI='build/pool38.noi'
        node tests/emulate.cjs $m pool38
        if($LASTEXITCODE){throw 'Pool checks failed'}
        $env:POCKET_TEST_ROM="$d/build/pocket-daw.gb"
        $env:POCKET_TEST_NOI="$d/build/pocket-daw.noi"
        node tests/emulate.cjs $m stepClock stream38
        if($LASTEXITCODE){throw 'Playback checks failed'}
    }
    $env:POCKET_STREAM38="1"
    python tests/edit_clock.py --jobs 3 > build/stream38-edits.log
    if($LASTEXITCODE){throw 'Edit or memory check failed'}
    python tests/check_latency.py build/stream38-edits.log
    if($LASTEXITCODE){throw 'Latency ceiling exceeded'}
} finally {
    $env:POCKET_STREAM38=$oldStream
    $env:POCKET_TEST_ROM=$oldRom
    $env:POCKET_TEST_NOI=$oldNoi
    Pop-Location
}
