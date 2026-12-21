# PowerShell 7. Local statistics only. No microphone audio is saved or played.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Application,
    [Parameter(Mandatory)][ValidateSet('realtek','synthetic')][string]$Source,
    [Parameter(Mandatory)][string]$OutputFolder,
    [ValidateRange(10,1800)][int]$Seconds=1800
)
$ErrorActionPreference='Stop'
$exe=Get-Item -LiteralPath $Application
if($exe.Name -ne 'XandMe Equalizer.exe'){throw 'Pilih executable XandMe Equalizer.'}
if(Test-Path -LiteralPath $OutputFolder){throw 'Gunakan folder hasil yang baru.'}
$root=(New-Item -Path $OutputFolder -ItemType Directory).FullName
$report=Join-Path $root 'measurement.txt'
$series=Join-Path $root 'samples.csv'
$keys=@('elapsed_s','cpu_pct','peak_working_set_MB','blocks','late','callback_frames','stream_rate','xruns','input_latency_samples','periods_over_30ms','device_error')
$keys -join ',' | Set-Content -LiteralPath $series -Encoding ascii
$script:previous=$null
function Save-MeasurementSample {
    if(!(Test-Path -LiteralPath $report)){return}
    try{$line=[IO.File]::ReadAllText($report)}catch [IO.IOException]{return}
    $current=@{}
    foreach($key in $keys){
        if($line -notmatch "(?:^|\s)$key=(-?\d+(?:\.\d+)?)(?:\s|$)"){return}
        $current[$key]=[double]::Parse($Matches[1],[Globalization.CultureInfo]::InvariantCulture)
    }
    if($script:previous -and $current.elapsed_s -le $script:previous.elapsed_s){return}
    $values=foreach($key in $keys){$current[$key].ToString([Globalization.CultureInfo]::InvariantCulture)}
    $values -join ',' | Add-Content -LiteralPath $series -Encoding ascii
    $script:previous=$current
}
$proc=Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -PassThru -WindowStyle Hidden -ArgumentList ('--measure-'+$Source+' "'+$root+'" '+$Seconds)
$watch=[Diagnostics.Stopwatch]::StartNew()
Write-Output "Test PID $($proc.Id) | $Source | $Seconds s"
while(!$proc.WaitForExit(1000)){
    Save-MeasurementSample
    if($watch.Elapsed.TotalSeconds -gt $Seconds+45){
        $proc.Refresh()
        [void]$proc.CloseMainWindow()
        throw 'Pengukuran melewati batas waktu.'
    }
}
Save-MeasurementSample
if(!$previous){throw 'Pengukuran tidak menghasilkan sampel lengkap.'}
$rows=Import-Csv -LiteralPath $series
$noInput=@($rows | Where-Object {[int]$_.input_latency_samples -le 0 -or [int]$_.xruns -lt 0})
$complete=$proc.ExitCode -eq 0 -and $previous.elapsed_s -ge $Seconds -and $previous.blocks -ge ($Seconds*98) -and $previous.device_error -eq 0
if($Source -eq 'realtek' -and $noInput.Count){$complete=$false}
$result=[ordered]@{
    source=$Source
    exe_sha256=(Get-FileHash -LiteralPath $exe.FullName -Algorithm SHA256).Hash
    requested_seconds=$Seconds
    observed_seconds=$previous.elapsed_s
    process_exit=$proc.ExitCode
    complete=$complete
    samples=$rows.Count
    first_xruns=[int]$rows[0].xruns
    last=$previous
    meets_process_budget=($complete -and $previous.cpu_pct -lt 5 -and $previous.peak_working_set_MB -lt 200)
    clean_input_counters=($complete -and $Source -eq 'realtek' -and $previous.xruns -eq 0 -and $previous.late -eq 0 -and $previous.periods_over_30ms -eq 0)
    cable_tested=$false
}
$json=$result|ConvertTo-Json -Depth 4
$json|Set-Content -LiteralPath (Join-Path $root 'summary.json') -Encoding utf8
Write-Output $json
if(!$complete){throw 'Pengukuran terputus atau data tidak lengkap.'}
