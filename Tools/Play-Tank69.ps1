param([string] $UnrealRoot = $env:UE_ROOT)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'FluidJendaLab.uproject'
if (!$UnrealRoot) {
    $UnrealRoot = @($env:USERPROFILE,$env:ProgramFiles) |
        ForEach-Object { Join-Path $_ 'Epic Games\UE_5.9' } |
        Where-Object { Test-Path (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor.exe') } |
        Select-Object -First 1
}
if (!$UnrealRoot) { throw 'Specify -UnrealRoot with your UE 5.9 installation directory.' }
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
Start-Process -FilePath $Editor -ArgumentList @( ('"' + $Project + '"'), '/Game/Tank69/Tank69', '-game', '-windowed', '-ResX=1440', '-ResY=900', '-NoLiveCoding')

