& "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:winexe /out:build/SampleStudio.exe SampleStudio.cs ProjectTools.cs MidiImport.cs Lsdj.cs
if ($LASTEXITCODE) {throw 'Compilation failed'}
