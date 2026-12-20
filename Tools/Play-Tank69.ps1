param(
    [string] $UnrealRoot = $env:UE_ROOT,
    [ValidateRange(1,6000)][int] $FilmFrames = 100,
    [switch] $FilmPlay
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'FluidJendaLab.uproject'
if (!$UnrealRoot) {
    $UnrealRoot = @($env:USERPROFILE,$env:ProgramFiles) |
        ForEach-Object { Join-Path $_ 'Epic Games\UE_5.9' } |
        Where-Object { Test-Path (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor.exe') } |
        Select-Object -First 1
}
if (!$UnrealRoot) { throw 'Zadej instalační složku UE 5.9 pomocí -UnrealRoot.' }
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$Arguments = @( ('"' + $Project + '"'), '/Game/Tank69/Tank69', '-game', '-windowed', '-ResX=1440', '-ResY=900', '-NoLiveCoding', "-TankFilmFrames=$FilmFrames")
if ($FilmPlay) { $Arguments += '-TankFilmPlay' }
Start-Process -FilePath $Editor -ArgumentList $Arguments

