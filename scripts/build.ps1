param([switch]$FixturesOnly,[switch]$HostOnly)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
New-Item -ItemType Directory -Path dist -Force | Out-Null
function Invoke-BuildStep {
    param([string]$Program, [string[]]$Options)
    & $Program @Options
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
if(!$FixturesOnly){
Invoke-BuildStep cmake @('-S','.','-B','build','-A','x64','-DXM_DESKTOP=ON','-DXM_FIXTURES=ON')
Invoke-BuildStep cmake @('--build','build','--config','Release','--target','core_tests','direct_mic_contract_tests','audio_lease_tests','bridge_protocol_tests','--parallel','3')
Invoke-BuildStep ctest @('--test-dir','build','-C','Release','-V','--output-log','dist/core.log')

Copy-Item -LiteralPath build/Release/core_tests.exe -Destination dist/
Invoke-BuildStep cmake @('--build','build','--config','Release','--target','XandMe','--parallel','3')
$app=(Resolve-Path -LiteralPath 'build/XandMe_artefacts/Release/XandMe Equalizer.exe').Path
Copy-Item -LiteralPath $app -Destination dist/
Copy-Item -LiteralPath LICENSE-Lucide.txt -Destination dist/
Copy-Item -LiteralPath obs/XandMe-OBS.lua -Destination dist/
} else {
    $app=(Resolve-Path -LiteralPath 'dist/XandMe Equalizer.exe').Path
}
function Invoke-AppCheck([string[]]$AppArgs,[int]$Expected=0) {
    $info=[Diagnostics.ProcessStartInfo]::new($app)
    $info.UseShellExecute=$false
    foreach($arg in $AppArgs) { $info.ArgumentList.Add($arg) }
    $process=[Diagnostics.Process]::Start($info)
    if(-not $process.WaitForExit(60000)) { $process.Kill($true); throw "Timeout for $AppArgs" }
    if($process.ExitCode -ne $Expected) { throw "App check $AppArgs returned $($process.ExitCode)" }
}
if(!$FixturesOnly){
$snapshots=Join-Path $PWD 'dist\ui'
$status=$null
try { Invoke-AppCheck @('--check',$snapshots) } catch { $status=$_;Write-Warning "$_" }
if(Test-Path (Join-Path $snapshots 'results.txt')){Get-Content -LiteralPath (Join-Path $snapshots 'results.txt')}
$nsis=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'NSIS\makensis.exe'
if(!(Test-Path -LiteralPath $nsis)){$nsis=(Get-Command makensis.exe -ErrorAction Stop).Source}
Invoke-BuildStep $nsis @('/V3','packaging\Setup.nsi')
if ($env:GITHUB_ACTIONS -eq 'true') { & ./scripts/uninstall-test.ps1 }
if($status){throw $status}
}
if($HostOnly){return}
$report=Join-Path $PWD 'dist\plugins.txt'
if($env:GITHUB_ACTIONS -eq 'true'){
    $invalid=Join-Path $env:RUNNER_TEMP 'XandMe-bad-fixture.vst3'
    Set-Content -LiteralPath $invalid -Value 'Deliberately not a VST3' -NoNewline
    Invoke-AppCheck @('--verify-plugin',$invalid,$report) 24
    Write-Output 'Rejected malformed VST3 in child process, host returned expected error.'
}
$issues=@()
foreach($name in 'GainPlugin','NoiseGatePlugin') {
    try {
    Invoke-BuildStep cmake @('--build','build','--config','Release','--target',($name+'_VST3'),'--parallel','3')
    $bundle=(Resolve-Path -LiteralPath "build\$($name)_artefacts\Release\VST3\$name.vst3").Path
    Invoke-AppCheck @('--verify-plugin',$bundle,$report)
    Get-Content -LiteralPath $report
    } catch {$issues+="$name $_"; Write-Warning "$_"}
}
if($issues.Count){throw ($issues -join [Environment]::NewLine)}
