# Run after building the matching ROM. Studio UI tests render to offscreen bitmaps.
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if(!(Test-Path build/migrate38.sav)){
    python tools/convert38.py Pocket-DAW-Playlist.sav build/migrate38.sav
    if($LASTEXITCODE){throw "Could not prepare compressed fixture"}
}
& ./editor.ps1
$compiler=Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$files=@('SampleStudio.cs','StudioAudio.cs','StudioDesk.cs','StudioSkin.cs','ProjectTools.cs','MidiImport.cs','Lsdj.cs','FlProject.cs','Render.cs')
foreach($entry in 'StudioAudioTests','VerifyDesk','VerifySaveIntegrity','VerifySampleLocks','VerifyPacked41'){
    $test=@{StudioAudioTests='StudioAudioTests';VerifyDesk='StudioDeskTests';VerifySaveIntegrity='SaveIntegrity';VerifySampleLocks='SampleLocks';VerifyPacked41='Packed41'}[$entry]
    & $compiler /nologo /target:exe /codepage:65001 /optimize+ /resource:build/pocket-daw.gb,factory.gb /resource:build/studio-badge.png,badge.png "/main:$entry" "/out:build/$entry.exe" $files "tests\$test.cs"
    if($LASTEXITCODE){throw "Compilation failed for $entry"}
    & "./build/$entry.exe"
    if($LASTEXITCODE){throw "$entry failed"}
}
