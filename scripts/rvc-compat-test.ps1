# Compatibility test only: no model, Python runtime, or redistributable plugin package.
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$commit='18fe9fc8e820b9845cdfdb3b20409f5f4b17113c'
function Step([string]$Exe,[string[]]$Arguments) {
    & $Exe @Arguments
    if($LASTEXITCODE -ne 0){throw "$Exe failed ($LASTEXITCODE)"}
}
$app=(Resolve-Path -LiteralPath 'dist/XandMe Equalizer.exe').Path
$report=Join-Path $PWD 'dist/rvc-compat.txt'
$up=Join-Path $env:RUNNER_TEMP ('xm-rvc-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $up | Out-Null
Step git @('-C',$up,'init')
Step git @('-C',$up,'remote','add','origin','https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI.git')
Step git @('-C',$up,'fetch','--depth','1','origin',$commit)
Step git @('-C',$up,'checkout','--detach','FETCH_HEAD')
$actual=(& git -C $up rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0 -or $actual -ne $commit){throw 'Unexpected RVC revision'}
Step git @('-C',$up,'submodule','update','--init','--depth','1','--','RVCRealtimeVST/third_party/iPlug2','RVCRealtimeVST/third_party/vst3sdk','RVCRealtimeVST/third_party/vst2sdk')
$root=Join-Path $up 'RVCRealtimeVST'
& (Join-Path $root 'scripts/prepare-dependencies.ps1')
$build=Join-Path $root 'build'
Step cmake @('-S',$root,'-B',$build,'-G','Visual Studio 17 2022','-A','x64','-DRVC_BUILD_SMOKE_TEST=OFF')
# The upstream configure requires its locked compatibility headers, but build ONLY VST3.
Step cmake @('--build',$build,'--config','Release','--target','RVCRealtime-vst3','--parallel','3')
$bundle=Join-Path $build 'out/RVCRealtime.vst3'
if(!(Test-Path -LiteralPath (Join-Path $bundle 'Contents/x86_64-win/RVCRealtime.vst3') -PathType Leaf)){throw 'RVC VST3 bundle missing'}
$worker=Join-Path $bundle 'Contents/Resources/worker'
New-Item -ItemType Directory -Force -Path $worker | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'worker/rvc_worker.py') -Destination $worker
Set-Content -LiteralPath $report -Value "RVC upstream commit $commit; no model/runtime; host interoperability only."
$info=[Diagnostics.ProcessStartInfo]::new($app)
$info.UseShellExecute=$false
foreach($arg in @('--verify-plugin',$bundle,$report)){$info.ArgumentList.Add($arg)}
$process=[Diagnostics.Process]::Start($info)
if(!$process.WaitForExit(90000)){$process.Kill($true);throw 'RVC host check timed out'}
Get-Content -LiteralPath $report
if($process.ExitCode -ne 0){throw "RVC host check returned $($process.ExitCode)"}
