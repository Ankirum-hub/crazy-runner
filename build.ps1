# Builds Crazy Runner. Usage: .\build.ps1 [win|3ds|release|test|models|all]
param([string]$What = "all")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$w64 = if ($env:W64DEVKIT) { $env:W64DEVKIT } else { "$env:USERPROFILE\CrazyRunnerTools\w64devkit" }
$env:PATH = "$w64\bin;$env:PATH"
New-Item -ItemType Directory -Force build | Out-Null
function Test-Exit($name) { if ($LASTEXITCODE -ne 0) { throw "$name failed ($LASTEXITCODE)" } }
$core = "src/core/game.c", "src/core/road.c", "src/core/bot.c"
if ($What -eq "models") {
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    & $bl --background --factory-startup --python-exit-code 1 --python tools/build_models.py; Test-Exit "models"
}
if ($What -in "test", "all") {
    gcc -std=c11 -O2 -Wall -Wextra tests/test_core.c $core -o build/test_core.exe -lm; Test-Exit "test build"
    & "$PSScriptRoot\build\test_core.exe"; Test-Exit "tests"
}
if ($What -in "win", "all") {
    gcc -std=gnu11 -O2 -Wall -Wextra -mwindows src/platform/win32/main.c src/core/view.c src/gen/meshes.c $core -o build/CrazyRunner.exe -static -lopengl32 -lgdi32 -luser32 -lm; Test-Exit "Windows build"
    "OK build\CrazyRunner.exe"
}
if ($What -in "3ds", "release", "all") {
    $dkp = if ($env:DEVKITPRO -and (Test-Path $env:DEVKITPRO)) { $env:DEVKITPRO } else { "C:\devkitPro" }
    $dir = "$PSScriptRoot\src\platform\n3ds" -replace '\\', '/'
    & "$dkp\msys2\usr\bin\bash.exe" -lc "export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; cd '$dir' && make"; Test-Exit "3DS build"
    Copy-Item src\platform\n3ds\CrazyRunner.3dsx build\ -Force
    "OK build\CrazyRunner.3dsx"
}
if ($What -eq "release") {
    New-Item -ItemType Directory -Force 3ds | Out-Null
    Copy-Item build\CrazyRunner.3dsx 3ds\ -Force # the file behind docs\qr-3ds.png once pushed
    "OK 3ds\CrazyRunner.3dsx"
}
