param(
    [string] $UnrealRoot = $env:UE_ROOT,
    [switch] $Play,
    [switch] $Package
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'FluidJendaLab.uproject'
if (-not $UnrealRoot) {
    $Installs = @(Get-ChildItem -Path (Join-Path $env:ProgramFiles 'Epic Games') -Directory -Filter 'UE_5.*' -ErrorAction SilentlyContinue)
    if ($Installs.Count -ne 1) { throw 'Set -UnrealRoot to your UE 5 installation directory.' }
    $UnrealRoot = $Installs[0].FullName
}
$Engine = Join-Path $UnrealRoot 'Engine'
$Build = Join-Path $Engine 'Build\BatchFiles\Build.bat'
$Editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor.exe'
$Command = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Version = Join-Path $Engine 'Build\Build.version'
foreach ($Path in @($Build,$Editor,$Command,$Version,$Project)) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing $Path" }
}
$Info = Get-Content -Raw -LiteralPath $Version | ConvertFrom-Json
if ($Info.MajorVersion -ne 5) { throw 'Unreal Engine 5 is required.' }
Write-Host "Unreal Engine $($Info.MajorVersion).$($Info.MinorVersion).$($Info.PatchVersion) on $([Environment]::OSVersion)"
& $Build FluidJendaLabEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "Editor build failed ($LASTEXITCODE)." }
$LogDir = Join-Path $Root 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log = Join-Path $LogDir ("Smoke-" + [guid]::NewGuid().ToString('N') + '.log')
$Arguments = @("`"$Project`"",'-game','-FluidJendaSmoke','-NullRHI','-NoSound','-Unattended','-NoSplash',"-AbsLog=`"$Log`"")
$Process = Start-Process -FilePath $Command -ArgumentList $Arguments -PassThru
if (-not $Process.WaitForExit(600000)) {
    $Process.Kill()
    throw "Headless smoke test timed out. See $Log"
}
if ($Process.ExitCode -ne 0 -or -not (Select-String -LiteralPath $Log -SimpleMatch 'FluidJendaSmoke PASS' -Quiet)) {
    throw "Smoke test failed. See $Log"
}
Write-Host "Smoke test passed. See $Log"
if ($Package) {
    $Uat = Join-Path $Engine 'Build\BatchFiles\RunUAT.bat'
    $Archive = Join-Path $Root 'build\Win64'
    & $Uat BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$Archive" -unattended
    if ($LASTEXITCODE -ne 0) { throw "Packaging failed ($LASTEXITCODE)." }
}
if ($Play) {
    Start-Process -FilePath $Editor -ArgumentList @("`"$Project`"",'-game','-windowed','-ResX=1280','-ResY=800')
}
