param(
    [string]$Qt6Dir = $env:Qt6_DIR,
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug"
)
$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($Qt6Dir) -or !(Test-Path (Join-Path $Qt6Dir "Qt6Config.cmake"))) {
    throw "Qt 6.9.3 MSVC 2022 x64 was not found. Set Qt6_DIR."
}
cmake -S $ProjectRoot -B (Join-Path $ProjectRoot "build") -G "Visual Studio 17 2022" -A x64 "-DQt6_DIR=$Qt6Dir"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build (Join-Path $ProjectRoot "build") --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
