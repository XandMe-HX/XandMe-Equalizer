$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
New-Item -ItemType Directory -Path dist -Force | Out-Null
function Invoke-BuildStep {
    param([string]$Program, [string[]]$Options)
    & $Program @Options
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
Invoke-BuildStep cmake @('-S','.','-B','build','-A','x64')
Invoke-BuildStep cmake @('--build','build','--config','Release','--target','core_tests','--parallel','3')
Invoke-BuildStep ctest @('--test-dir','build','-C','Release','-V','--output-log','dist/core.log')

Copy-Item -LiteralPath build/Release/core_tests.exe -Destination dist/
Invoke-BuildStep 'build/Release/core_tests.exe' @('--soak')
