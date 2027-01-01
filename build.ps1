# Builds Crazy Runner. Usage: .\build.ps1 [win|3ds|release|test|models|hd|liveries|ui|radio|voice|all]
param([string]$What = "all")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$w64 = if ($env:W64DEVKIT) { $env:W64DEVKIT } else { "$env:USERPROFILE\CrazyRunnerTools\w64devkit" }
$env:PATH = "$w64\bin;$env:PATH"
New-Item -ItemType Directory -Force build | Out-Null
function Start-Test($exe, $arguments) { # runs beside the others; Wait-Tests prints and checks them
    $log = "$PSScriptRoot\build\$exe.log"
    $s = @{ FilePath = "$PSScriptRoot\build\$exe.exe"; WorkingDirectory = "$PSScriptRoot"; NoNewWindow = $true; PassThru = $true; RedirectStandardOutput = $log }
    if ($arguments) { $s.ArgumentList = $arguments }
    $p = Start-Process @s
    $null = $p.Handle # keeps the exit code readable
    @{ name = $exe; process = $p; log = $log }
}
function Wait-Tests($tests) {
    $failed = @()
    foreach ($t in $tests) { $t.process.WaitForExit(); Get-Content $t.log; if ($t.process.ExitCode -ne 0) { $failed += "$($t.name) ($($t.process.ExitCode))" } }
    if ($failed) { throw "failed: $($failed -join ', ')" }
}
function Test-Exit($name) { if ($LASTEXITCODE -ne 0) { throw "$name failed ($LASTEXITCODE)" } }
$core = "src/core/game.c", "src/core/road.c", "src/core/exits.c", "src/core/bot.c", "src/core/cars.c", "src/core/garage.c", "src/core/menu.c", "src/core/outfits.c", "src/core/places.c", "src/core/travel.c", "src/core/daily.c", "src/core/career.c"
if ($What -eq "models") {
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    & $bl --background --factory-startup --python-exit-code 1 --python tools/build_models.py; Test-Exit "models"
}
if ($What -eq "liveries") { # tools\liveries -> src\gen\livery_*.png, drawn by an installed Chrome or Edge
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    $py = Get-ChildItem "$(Split-Path $bl)\*\python\bin\python.exe" | Select-Object -First 1
    & $py.FullName tools/liveries/livery.py; Test-Exit "liveries"
}
if ($What -eq "ui") { # letters, icons and round corners of the 2D screens -> src\gen\ui.png, ui_uv.h, drawn by an installed Chrome or Edge
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    $py = Get-ChildItem "$(Split-Path $bl)\*\python\bin\python.exe" | Select-Object -First 1
    $env:UI_FONT = (Get-ChildItem "$(Split-Path $bl)\*\datafiles\fonts\Inter.woff2" | Select-Object -First 1).FullName
    & $py.FullName tools/paint_ui.py; Test-Exit "ui"
}
if ($What -eq "hd") { # the same pictures three times finer, for Windows -> src\hd (after models, liveries and ui; a few minutes)
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    $py = Get-ChildItem "$(Split-Path $bl)\*\python\bin\python.exe" | Select-Object -First 1
    $env:UI_FONT = (Get-ChildItem "$(Split-Path $bl)\*\datafiles\fonts\Inter.woff2" | Select-Object -First 1).FullName
    & $py.FullName tools/paint_ui.py hd; Test-Exit "ui"
    $env:CR_HD = "3"
    & $py.FullName tools/liveries/hd.py src/hd build/hd_traffic; Test-Exit "liveries"
    foreach ($group in ("MAIN", "COUNTRY", "FUJI", "TOWN", "HOKKAIDO"), ("OSAKA", "SEA", "ITO", "KYOTO")) {
        $jobs = foreach ($name in $group) {
            $p = Start-Process $bl -ArgumentList "--background --factory-startup --python-exit-code 1 --python tools/paint_hd.py -- src/hd $name" -NoNewWindow -PassThru -RedirectStandardOutput "build\hd_$name.log"
            $null = $p.Handle; @{ name = $name; process = $p }
        }
        foreach ($j in $jobs) { $j.process.WaitForExit(); if ($j.process.ExitCode -ne 0) { throw "hd $($j.name) failed, see build\hd_$($j.name).log" } }
    }
    Remove-Item Env:\CR_HD
}
if ($What -in "radio", "voice") { # songs in music\ and lines in tools\radio\hosts.txt -> assets\romfs\radio; Hinata: tools\voice\lines.txt -> assets\romfs\voice
    $bl = if ($env:BLENDER) { $env:BLENDER } else { "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" }
    $py = Get-ChildItem "$(Split-Path $bl)\*\python\bin\python.exe" | Select-Object -First 1
    $env:PYTHONIOENCODING = "utf-8"
    $vv = if ($env:VOICEVOX) { $env:VOICEVOX } else { "$env:USERPROFILE\CrazyRunnerTools\voicevox" }
    if (Test-Path $vv) { & $py.FullName tools/radio/voices.py $What; Test-Exit "voices" }
    & $bl --background --factory-startup --python-exit-code 1 --python tools/radio/build_radio.py -- $What; Test-Exit "radio"
}
if ($What -in "test", "all") {
    # the real 3DS freezes when a shader output is written in part or more than once; the emulator does not
    foreach ($file in Get-ChildItem src\platform\n3ds\*.v.pica) {
        $sh = Get-Content $file.FullName | ForEach-Object { ($_ -split ";")[0].Trim() }
        foreach ($o in ($sh | Where-Object { $_ -match "^\.out\s+(\w+)" } | ForEach-Object { ($_ -split "\s+")[1] })) {
            $w = @($sh | Where-Object { $_ -match "^(?!\.)\w+\s+$o\b" })
            if ($w.Count -ne 1 -or $w[0] -match "^\w+\s+$o\.") { throw "$($file.Name): shader output $o must be written whole, exactly once" }
        }
    }
    "shader outputs OK"
    $tests = @()
    # C3D_TexBind reads the texture before using it: NULL stops the real console, the emulator does not mind
    if (Select-String -Path src\platform\n3ds\*.c -Pattern "^[^*]*C3D_TexBind\(.*NULL") { throw "C3D_TexBind must never get NULL" }
    gcc -std=c11 -O2 -Wall -Wextra tests/test_core.c $core -o build/test_core.exe -lm; Test-Exit "test build"
    # the test includes game.c itself
    gcc -std=c11 -O2 -Wall -Wextra tests/test_works.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/garage.c src/core/menu.c src/core/outfits.c src/core/places.c src/core/travel.c src/core/daily.c src/core/career.c -o build/test_works.exe -lm; Test-Exit "works test build"
    $tests += Start-Test "test_works" @()
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_shows.c $core -o build/test_shows.exe -lm; Test-Exit "meetings test build"
    .\build\test_shows.exe; Test-Exit "meetings test" # before test_core: both write build/garage.txt
    gcc -std=c11 -O2 -Wall -Wextra tests/test_street.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/garage.c src/core/menu.c src/core/outfits.c src/core/places.c src/core/travel.c src/core/daily.c src/core/career.c -o build/test_street.exe -lm; Test-Exit "street test build"
    $tests += Start-Test "test_street" @()
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_ways.c src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/places.c src/core/travel.c -o build/test_ways.exe -lm; Test-Exit "ways test build"
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_streak.c src/core/game.c src/core/road.c src/core/exits.c src/core/bot.c src/core/cars.c src/core/places.c src/core/travel.c -o build/test_streak.exe -lm; Test-Exit "streak test build"
    & build/test_streak.exe; Test-Exit "streak test"
    foreach ($k in 0..3) { Copy-Item build/test_ways.exe "build/test_ways$k.exe"; $tests += Start-Test "test_ways$k" @("$k", "4") }
    gcc -std=c11 -O2 -Wall -Wextra tests/test_daily.c $core -o build/test_daily.exe -lm; Test-Exit "daily test build"
    & build/test_daily.exe; Test-Exit "daily test"
    gcc -std=c11 -O2 -Wall -Wextra tests/test_career.c $core -o build/test_career.exe -lm; Test-Exit "career test build"
    & build/test_career.exe; Test-Exit "career test"
    gcc -std=c11 -O2 -Wall -Wextra tests/test_sky.c src/core/places.c src/core/road.c -o build/test_sky.exe -lm; Test-Exit "sky test build"
    & build/test_sky.exe; Test-Exit "sky test"
    gcc -std=c11 -O2 -Wall -Wextra tests/test_travel.c $core -o build/test_travel.exe -lm; Test-Exit "travel test build"
    & build/test_travel.exe; Test-Exit "travel test"
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_passages.c src/gen/meshes.c $core -o build/test_passages.exe -lm; Test-Exit "passages test build"
    & build/test_passages.exe; Test-Exit "passages test"
    $tests += Start-Test "test_core" @()
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_rest.c $core -o build/test_rest.exe -lm; Test-Exit "rest area test build"
    $tests += Start-Test "test_rest" @()
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_room.c src/core/view.c src/gen/meshes.c $core -o build/test_room.exe -lm; Test-Exit "room test build"
    $tests += Start-Test "test_room" @()
    gcc -std=gnu11 -O2 -Wall -c src/core/decoders.c -o build/decoders.o; Test-Exit "decoder build"
    $dec = "src/core/song.c", "src/core/voice.c", "build/decoders.o"
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_audio.c src/core/audio.c src/core/engine.c $dec $core -o build/test_audio.exe -lm; Test-Exit "audio test build"
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_songs.c build/decoders.o -o build/test_songs.exe -lm; Test-Exit "song test build"
    $tests += Start-Test "test_audio" @("assets/romfs/radio", "build/audio_test.wav")
    $tests += Start-Test "test_songs" @("assets/romfs/radio")
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_voice.c src/core/audio.c src/core/engine.c $dec $core -o build/test_voice.exe -lm; Test-Exit "voice test build"
    $tests += Start-Test "test_voice" @("assets/romfs/radio", "assets/romfs/voice", "build/voice_test.wav")
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_react.c src/core/audio.c src/core/engine.c $dec $core -o build/test_react.exe -lm; Test-Exit "reaction test build"
    $tests += Start-Test "test_react" @("assets/romfs/radio", "assets/romfs/voice")
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_talk.c src/core/audio.c src/core/engine.c $dec $core -o build/test_talk.exe -lm; Test-Exit "small talk test build"
    $tests += Start-Test "test_talk" @("assets/romfs/radio", "assets/romfs/voice")
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_engine.c src/core/engine.c src/core/cars.c -o build/test_engine.exe -lm; Test-Exit "engine test build"
    $tests += Start-Test "test_engine" @("build/engines.wav")
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_music.c src/core/engine.c $dec $core -o build/test_music.exe -lm; Test-Exit "my music test build"
    $tests += Start-Test "test_music" @("tests/music", "assets/romfs/radio")
    gcc -std=gnu11 -O2 -Wall -Wextra -DCR_PC tests/test_pad.c src/platform/win32/pad.c -o build/test_pad.exe -lhid -lsetupapi -lm; Test-Exit "pad test build"
    $tests += Start-Test "test_pad" @()
    gcc -std=gnu11 -O2 -Wall -Wextra tests/test_keys.c src/platform/win32/keys.c -o build/test_keys.exe; Test-Exit "key test build"
    $tests += Start-Test "test_keys" @()
    Wait-Tests $tests
}
if ($What -in "win", "all") {
    # songs and voice in one file, which goes inside the program: count, { name[56], offset, size } each, then the files
    $files = @(Get-ChildItem assets\romfs\radio, assets\romfs\voice -File)
    $out = New-Object IO.MemoryStream; $bw = New-Object IO.BinaryWriter $out
    $at = 4 + 64 * $files.Count
    $bw.Write([uint32]$files.Count)
    foreach ($f in $files) {
        $name = [Text.Encoding]::UTF8.GetBytes("$($f.Directory.Name)/$($f.Name)")
        if ($name.Length -gt 55) { throw "name too long: $($f.Name)" }
        $bw.Write($name); $bw.Write((New-Object byte[] (56 - $name.Length))); $bw.Write([uint32]$at); $bw.Write([uint32]$f.Length)
        $at += $f.Length
    }
    foreach ($f in $files) { $bw.Write([IO.File]::ReadAllBytes($f.FullName)) }
    [IO.File]::WriteAllBytes("$PSScriptRoot\build\sounds.pack", $out.ToArray())
    windres src/platform/win32/app.rc -o build/app.o; Test-Exit "resources"
    gcc -std=gnu11 -O2 -Wall -c src/core/decoders.c -o build/decoders.o; Test-Exit "decoder build"
    $w = "src/platform/win32"
    gcc -std=gnu11 -O2 -Wall -Wextra -DCR_PC -mwindows $w/main.c $w/sound.c $w/pad.c $w/keys.c build/app.o src/core/view.c src/core/audio.c src/core/engine.c src/core/song.c src/core/voice.c build/decoders.o src/gen/meshes.c $core -o build/CrazyRunner.exe -static -lopengl32 -lgdi32 -luser32 -lgdiplus -lshlwapi -lwinmm -lhid -lsetupapi -lshell32 -lole32 -lm; Test-Exit "Windows build"
    "OK build\CrazyRunner.exe"
}
if ($What -in "3ds", "release", "all") {
    $dkp = if ($env:DEVKITPRO -and (Test-Path $env:DEVKITPRO)) { $env:DEVKITPRO } else { "C:\devkitPro" }
    $dir = "$PSScriptRoot\src\platform\n3ds" -replace '\\', '/'
    Remove-Item "$dir/CrazyRunner.3dsx" -ErrorAction SilentlyContinue # make does not notice new songs
    & "$dkp\msys2\usr\bin\bash.exe" -lc "export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; cd '$dir' && make -j8"; Test-Exit "3DS build"
    Copy-Item src\platform\n3ds\CrazyRunner.3dsx build\ -Force
    "OK build\CrazyRunner.3dsx"
    # installable version: same program, with an icon and a banner on the HOME menu
    $tools = "$env:USERPROFILE\CrazyRunnerTools"
    $makerom = if ($env:MAKEROM) { $env:MAKEROM } else { "$tools\makerom\makerom.exe" }
    $bannertool = if ($env:BANNERTOOL) { $env:BANNERTOOL } else { "$tools\bannertool\bannertool-1.2.3-windows\bannertool.exe" }
    $n = "src\platform\n3ds"
    # never the 3D banner (-ci cia\banner.cgfx): it crashed the HOME menu of a real console on 26 December 2026
    & $bannertool makebanner -i $n\cia\banner.png -a $n\cia\banner.wav -o build\banner.bnr | Out-Null; Test-Exit "banner"
    & $bannertool makesmdh -s "Crazy Runner" -l "Endless highway runner" -p "A GAME BY ANKI" -i $n\icon.png -f visible,allow3d,recordusage -o build\icon.icn | Out-Null; Test-Exit "icon"
    $version = [int](& "C:\Program Files\Git\cmd\git.exe" -C $PSScriptRoot rev-list --count HEAD) # grows with each commit: the same number twice may leave the old icon in the HOME menu
    if ($version -lt 1 -or $version -gt 1023) { throw "no version number for the .cia" } # makerom keeps 6 bits of -major and 4 of -micro, and drops -ver above 15
    & $makerom -f cia -o build\CrazyRunner.cia -major ($version -shr 4) -micro ($version -band 15) -elf $n\CrazyRunner.elf -rsf $n\cia\app.rsf -icon build\icon.icn -banner build\banner.bnr -target t -exefslogo; Test-Exit "cia"
    "OK build\CrazyRunner.cia"
}
if ($What -eq "release") {
    New-Item -ItemType Directory -Force 3ds | Out-Null
    Copy-Item build\CrazyRunner.3dsx, build\CrazyRunner.cia 3ds\ -Force # the files behind docs\qr-*.png once pushed
    "OK 3ds\CrazyRunner.3dsx and .cia"
}
