$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$gxx=(Get-Command g++ -ErrorAction Stop).Source
if((& $gxx -dumpmachine) -notmatch 'x86_64.*mingw'){throw 'x64 MinGW-w64 compiler needed'}
function Call-Native($Program,$Arguments){
    & $Program @Arguments
    if($LASTEXITCODE -ne 0){throw "$Program failed ($LASTEXITCODE)"}
}
Call-Native python @('tools/prepare_directmic.py','build-directmic')
Call-Native python @('tools/prepare_directmic_admin.py','build-directmic/admin')
Call-Native python @('tests/DirectMicAdmin.py','build-directmic/admin')
$common=@('-std=c++20','-O2','-static','-static-libgcc','-static-libstdc++')
Call-Native $gxx ($common+@('-fno-exceptions','-shared','-o','build-directmic/XandMeDirectMic.dll','build-directmic/obmic.cpp','-lole32','-ladvapi32','-luuid'))
Call-Native $gxx ($common+@('-fno-exceptions','-o','build-directmic/testhost.exe','build-directmic/testhost.cpp','-lole32','-lwinmm','-luuid'))
Call-Native $gxx ($common+@('-Isrc','-o','build-directmic/probe.exe','tests/DirectMicProbe.cpp','src/DirectMicWin.cpp'))
Call-Native python @('tests/DirectMicIntegration.py','build-directmic')
Write-Host 'PASS: upstream admin and isolated APO transport validation'
