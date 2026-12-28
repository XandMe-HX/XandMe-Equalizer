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
function Invoke-SetupTest([string]$file,[string]$arg,[int]$expected=0) {
    $p=Start-Process -FilePath $file -ArgumentList $arg -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(70000) -or $p.ExitCode -ne $expected){throw "Setup error $file $($p.ExitCode)"}
}
$before=Get-OwnedState
$before|ConvertTo-Json|Set-Content dist/before.json
if($before.files.Count -or $before.arp -or $before.startup -or $before.tasks.Count -or $before.running.Count){throw 'Unclean baseline'}
$outside=Join-Path $env:RUNNER_TEMP 'XandMe-user-fixtures'
New-Item -ItemType Directory -Path $outside | Out-Null
foreach($n in 'User.vst3','Personal.xmeq'){Set-Content -LiteralPath (Join-Path $outside $n) -Value 'keep'}
$setup=(Resolve-Path 'dist/XandMe-Equalizer-Setup-x64.exe').Path
Invoke-SetupTest $setup '/S'
$exe=Join-Path $program 'XandMe Equalizer.exe'
# Exercise the normal native close handler in an isolated user profile.
$timer=[Diagnostics.Stopwatch]::StartNew()
$main=Start-Process -FilePath $exe -WindowStyle Hidden -PassThru
do {
    Start-Sleep -Milliseconds 25
    $main.Refresh()
} while(!$main.HasExited -and !$main.MainWindowHandle -and $timer.ElapsedMilliseconds -lt 12000)
if($main.HasExited -or !$main.MainWindowHandle){throw 'No visible main window'}
$first=$timer.ElapsedMilliseconds
Start-Sleep -Milliseconds 500
$timer.Restart()
if(!$main.CloseMainWindow() -or !$main.WaitForExit(10000) -or $main.ExitCode -ne 0){throw 'X did not end the process'}
$elapsed=$timer.ElapsedMilliseconds
Write-Output "WINDOW PASS visible_ms=$first close_ms=$elapsed"
[ordered]@{visible_ms=$first;close_ms=$elapsed;exit_code=$main.ExitCode}|ConvertTo-Json|Set-Content dist/window.json
$p=Start-Process -FilePath $exe -ArgumentList '--tray' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 4
if($p.HasExited){throw "Startup failed $($p.ExitCode)"}
if(!(Test-Path $run)){New-Item -Path $run|Out-Null}
New-ItemProperty -LiteralPath $run -Name 'XandMe Equalizer' -Value ('"'+$exe+'" --tray') -PropertyType String -Force|Out-Null
$active=Get-OwnedState
$active|ConvertTo-Json|Set-Content dist/installed.json
if(!$active.arp -or !$active.startup -or !$active.running.Count -or !(Test-Path $link) -or !(Test-Path $desktop)){throw 'Installation incomplete'}
# A reinstall must preserve settings and user files. Refuse unknown program files.
$unknown=Join-Path $program 'User-export.xmeq'
Set-Content -LiteralPath $unknown 'do not change'
Invoke-SetupTest $setup '/S' 15
if((Get-Content -LiteralPath $unknown) -ne 'do not change'){throw 'Unowned export altered'}
Remove-Item -LiteralPath $unknown
$hash=(Get-FileHash -LiteralPath $exe).Hash
# Force the promotion failure using a separately compiled test-only installer.
$rollback=(Resolve-Path 'build/XandMe-Equalizer-Rollback-Test.exe').Path
Invoke-SetupTest $rollback '/S' 17
if(!(Test-Path -LiteralPath $exe) -or (Get-FileHash -LiteralPath $exe).Hash -ne $hash){throw 'Rollback did not restore old executable'}
if((Test-Path "$program.stage") -or (Test-Path "$program.previous")){throw 'Rollback residue'}
# Launch the old app again, then exercise normal upgrade while it is running.
$p2=Start-Process -FilePath $exe -ArgumentList '--tray' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 2
if($p2.HasExited){throw 'Old application did not survive rollback'}
Invoke-SetupTest $setup '/S'
if(!$p2.WaitForExit(10000)){throw 'Upgrade did not close old process'}
if((Get-FileHash -LiteralPath $exe).Hash -ne $hash -or (Test-Path "$program.stage") -or (Test-Path "$program.previous")){throw 'Upgrade failed or staging residue'}
if(!(Test-Path $arp) -or !(Test-Path $link) -or !(Test-Path $desktop)){throw 'Upgrade registration incomplete'}
foreach($n in 'User.vst3','Personal.xmeq'){if((Get-Content -LiteralPath (Join-Path $outside $n)) -ne 'keep'){throw 'User file changed during upgrade'}}
Write-Output 'UPGRADE PASS - unknown file refusal, injected promotion rollback, running application closure, side-by-side staging, external preset and plugin preservation'
$p=Start-Process -FilePath $exe -ArgumentList '--tray' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 2
if($p.HasExited){throw 'Upgraded application did not start'}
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
