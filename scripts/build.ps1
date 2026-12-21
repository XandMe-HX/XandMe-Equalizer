$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
New-Item -ItemType Directory -Path dist -Force | Out-Null
function Invoke-BuildStep {
    param([string]$Program, [string[]]$Options)
    & $Program @Options
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
Invoke-BuildStep cmake @('-S','.','-B','build','-A','x64','-DXM_DESKTOP=ON','-DXM_FIXTURES=ON')
Invoke-BuildStep cmake @('--build','build','--config','Release','--target','core_tests','--parallel','3')
Invoke-BuildStep ctest @('--test-dir','build','-C','Release','-V','--output-log','dist/core.log')

Copy-Item -LiteralPath build/Release/core_tests.exe -Destination dist/
Invoke-BuildStep cmake @('--build','build','--config','Release','--target','XandMe','--parallel','3')
$app=(Resolve-Path -LiteralPath 'build/XandMe_artefacts/Release/XandMe Equalizer.exe').Path
Copy-Item -LiteralPath $app -Destination dist/
function Invoke-AppCheck([string[]]$AppArgs) {
    $info=[Diagnostics.ProcessStartInfo]::new($app)
    $info.UseShellExecute=$false
    foreach($arg in $AppArgs) { $info.ArgumentList.Add($arg) }
    $process=[Diagnostics.Process]::Start($info)
    if(-not $process.WaitForExit(60000)) { $process.Kill($true); throw "Timeout for $AppArgs" }
    if($process.ExitCode -ne 0) { throw "App check $AppArgs returned $($process.ExitCode)" }
}
$report=Join-Path $PWD 'dist\plugins.txt'
foreach($name in 'GainPlugin','NoiseGatePlugin') {
    Invoke-BuildStep cmake @('--build','build','--config','Release','--target',($name+'_VST3'),'--parallel','3')
    $bundle=(Resolve-Path -LiteralPath "build\$($name)_artefacts\Release\VST3\$name.vst3").Path
    Invoke-AppCheck @('--verify-plugin',$bundle,$report)
    Get-Content -LiteralPath $report
}
