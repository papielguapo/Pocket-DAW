Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
if (!(Test-Path -LiteralPath 'build/pocket-daw.noi')) {
    throw 'Build the ROM with ./build.ps1 first. Studio needs its linker symbols to render audio.'
}
& "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /out:build/StudioIcon.exe tools\StudioIcon.cs
if ($LASTEXITCODE) {throw 'Logo compilation failed'}
& ./build/StudioIcon.exe
if ($LASTEXITCODE) {throw 'Logo generation failed'}
& "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:winexe /codepage:65001 /optimize+ /resource:build/pocket-daw.gb,factory.gb /resource:build/studio-badge.png,badge.png /resource:build\pocket-daw.noi,pocket-daw.noi /resource:tools\render.cjs,render.cjs /resource:mobile\binjgb.js,binjgb.js /resource:mobile\binjgb.wasm,binjgb.wasm /resource:mobile\binjgb-LICENSE.txt,binjgb-LICENSE.txt /win32icon:build/studio.ico /out:build/SampleStudio.exe SampleStudio.cs StudioAudio.cs StudioDesk.cs StudioSkin.cs ProjectTools.cs MidiImport.cs Lsdj.cs FlProject.cs Render.cs
if ($LASTEXITCODE) {throw 'Compilation failed'}
