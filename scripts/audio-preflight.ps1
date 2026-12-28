# Read-only local inventory. Does not start capture, change audio settings, or register an APO.
# The report stays on the selected Windows machine; do not upload its hardware IDs publicly.
param([string]$OutputPath)
$ErrorActionPreference='Stop'
function Inventory([string]$Class) {
    try { @(Get-PnpDevice -Class $Class -PresentOnly -ErrorAction Stop | Select-Object Status,Class,FriendlyName,InstanceId) }
    catch { @() }
}
function Location([string]$Command) {
    $tool=Get-Command $Command -ErrorAction SilentlyContinue
    if($tool){$tool.Source}else{$null}
}
$paths=@(
    (Join-Path $env:ProgramFiles 'Common Files/VST3'),
    (Join-Path $env:ProgramFiles 'VSTPlugins'),
    (Join-Path $env:LOCALAPPDATA 'Programs/obs-studio'),
    (Join-Path $env:ProgramFiles 'obs-studio'),
    (Join-Path $env:LOCALAPPDATA 'Discord')
)
$existing=@($paths | Where-Object {Test-Path -LiteralPath $_})
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$admin=([Security.Principal.WindowsPrincipal]::new($identity)).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
$report=[ordered]@{
    schema=1
    scope='read-only inventory; no audio capture or endpoint registration'
    windowsBuild=[Environment]::OSVersion.Version.ToString()
    elevated=$admin
    audioEndpoints=@(Inventory 'AudioEndpoint')
    mediaDevices=@(Inventory 'MEDIA')
    apoDevices=@(Inventory 'AudioProcessingObject')
    detectedPaths=$existing
    obsCommand=(Location 'obs64.exe')
    pnputil=(Location 'pnputil.exe')
    physicalVerification='not performed'
}
$json=$report|ConvertTo-Json -Depth 5
if($OutputPath){$json|Set-Content -LiteralPath $OutputPath -Encoding utf8}else{$json}
