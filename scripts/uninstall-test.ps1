# Disposable Windows runner only. Never modify an existing user installation.
$ErrorActionPreference='Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Hosted test VM required' }
$program=Join-Path $env:LOCALAPPDATA 'Programs\XandMe Equalizer'
$data=Join-Path $env:APPDATA 'XandMe Equalizer'
$cache=Join-Path $env:LOCALAPPDATA 'XandMe Equalizer'
$run='HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$arp='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\XandMeEqualizer'
$desktop=Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'XandMe Equalizer.lnk'
$link=Join-Path ([Environment]::GetFolderPath('Programs')) 'XandMe Equalizer.lnk'
function Get-OwnedState {
    $files=@(foreach($p in @($program,$data,$cache,$desktop,$link)){
        if(Test-Path -LiteralPath $p){
            $p
            if(Test-Path -LiteralPath $p -PathType Container){
                Get-ChildItem -LiteralPath $p -File -Recurse -Force | ForEach-Object FullName
            }
        }
    })
    $tasks=@(Get-ScheduledTask | Where-Object TaskName -Like 'XandMe*' | ForEach-Object TaskName)
    $paths=@(Get-Process -Name 'XandMe Equalizer' -ErrorAction SilentlyContinue | ForEach-Object Path)
    $autostart=$null
    if(Test-Path -LiteralPath $run){
        $key=Get-Item -LiteralPath $run
        try { $autostart=$key.GetValue('XandMe Equalizer',$null) } finally { $key.Close() }
    }
    [ordered]@{files=$files;arp=(Test-Path -LiteralPath $arp);startup=$autostart;tasks=$tasks;running=$paths}
}
function Invoke-SetupTest([string]$file,[string]$arg) {
    $p=Start-Process -FilePath $file -ArgumentList $arg -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(70000) -or $p.ExitCode -ne 0){throw "Setup error $file $($p.ExitCode)"}
}
$before=Get-OwnedState
$before|ConvertTo-Json|Set-Content dist/before.json
if($before.files.Count -or $before.arp -or $before.startup -or $before.tasks.Count -or $before.running.Count){throw 'Unclean baseline'}
$outside=Join-Path $env:RUNNER_TEMP 'XandMe-user-fixtures'
New-Item -ItemType Directory -Path $outside | Out-Null
foreach($n in 'User.vst3','Personal.xmeq'){Set-Content -LiteralPath (Join-Path $outside $n) -Value 'keep'}
Invoke-SetupTest (Resolve-Path 'dist/XandMe-Equalizer-Setup-x64.exe').Path '/S'
$exe=Join-Path $program 'XandMe Equalizer.exe'
$p=Start-Process -FilePath $exe -ArgumentList '--tray' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 4
if($p.HasExited){throw "Startup failed $($p.ExitCode)"}
if(!(Test-Path $run)){New-Item -Path $run|Out-Null}
New-ItemProperty -LiteralPath $run -Name 'XandMe Equalizer' -Value ('"'+$exe+'" --tray') -PropertyType String -Force|Out-Null
$active=Get-OwnedState
$active|ConvertTo-Json|Set-Content dist/installed.json
if(!$active.arp -or !$active.startup -or !$active.running.Count -or !(Test-Path $link) -or !(Test-Path $desktop)){throw 'Installation incomplete'}
Invoke-SetupTest (Join-Path $program 'Uninstall.exe') '/S'
for($i=0;$i -lt 25 -and (Test-Path $program);$i++){Start-Sleep -Seconds 1}
$after=Get-OwnedState
$after|ConvertTo-Json|Set-Content dist/after.json
if(($before|ConvertTo-Json) -ne ($after|ConvertTo-Json)){
    Write-Output ($before|ConvertTo-Json)
    Write-Output ($after|ConvertTo-Json)
    throw 'Residual files, task, registry or process'
}
foreach($n in 'User.vst3','Personal.xmeq'){if((Get-Content -LiteralPath (Join-Path $outside $n)) -ne 'keep'){throw 'User file changed'}}
Write-Output 'UNINSTALL PASS - named locations, shortcut, process, task, registry and external controls'
