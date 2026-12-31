# Runs the 3DS self-test build in Azahar and turns the dumped screens into build\3ds_*.png. -Test 1: the bot drives, 2: the garage, 3: the wardrobe, 4: every place (build\3ds_place*.png), 5: the title, 6: the wrenches, 7: every car in the garage and on the road (build\3ds_car*.png), 8: the menus (build\3ds_options.png too), 9: buying a wrench after a crash (build\3ds_buy.png, 3ds_buytop.png too)
param([int]$Test = 1)
$root = Split-Path $PSScriptRoot -Parent
$az = if ($env:AZAHAR) { $env:AZAHAR } else { "$env:USERPROFILE\CrazyRunnerTools\azahar\azahar-windows-msvc-2127.1.1" }
$dir = "$root/src/platform/n3ds" -replace '\\', '/'
Remove-Item "$root\src\platform\n3ds\selftest.3dsx", "$root\src\platform\n3ds\selftest.elf" -ErrorAction SilentlyContinue # never test an older program
& C:\devkitPro\msys2\usr\bin\bash.exe -lc "export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; cd '$dir' && make -j8 TARGET=selftest BUILD=build_selftest$Test SELFTEST=$Test" | Select-String 'warning|error|built'
if (-not (Test-Path "$root\src\platform\n3ds\selftest.3dsx")) { "FAILED: the 3DS build"; exit 1 }
New-Item -ItemType Directory -Force "$az\user" | Out-Null
$out = "$az\user\sdmc\3ds\CrazyRunner"
Remove-Item "$out\stats.txt", "$out\car*.raw" -ErrorAction SilentlyContinue
$p = Start-Process "$az\azahar.exe" -ArgumentList "`"$root\src\platform\n3ds\selftest.3dsx`"" -PassThru -WorkingDirectory $az
for ($i = 0; $i -lt 40 -and -not (Test-Path "$out\stats.txt"); $i++) { Start-Sleep 1 }
Start-Sleep 1
if (-not $p.HasExited) { Stop-Process -Id $p.Id }
if (-not (Test-Path "$out\stats.txt")) { "no result after $i s"; exit 1 }
Get-Content "$out\stats.txt"
# the emulator forgives accesses to memory that does not exist; the real console stops
$bad = @(Select-String -Path "$az\user\log\azahar_log.txt" -Pattern "UnmappedAccess")
if ($bad.Count) { $bad | Select-Object -First 5 | ForEach-Object { $_.Line }; "FAILED: $($bad.Count) accesses to missing memory, this would crash a real console"; exit 1 }
"no access to missing memory"
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System.Drawing; using System.IO;
public static class Fb {
    public static void Save(string raw, int w, string png) {
        byte[] d = File.ReadAllBytes(raw);
        using (var b = new Bitmap(w, 240)) {
            for (int x = 0; x < w; x++) for (int y = 0; y < 240; y++) {
                int o = (x * 240 + 239 - y) * 3;
                b.SetPixel(x, y, Color.FromArgb(d[o + 2], d[o + 1], d[o]));
            }
            b.Save(png);
        }
    }
}
'@
[Fb]::Save("$out\left.raw", 400, "$root\build\3ds_left.png")
[Fb]::Save("$out\right.raw", 400, "$root\build\3ds_right.png")
[Fb]::Save("$out\bottom.raw", 320, "$root\build\3ds_bottom.png")
if ($Test -eq 8) { [Fb]::Save("$out\options.raw", 320, "$root\build\3ds_options.png"); [Fb]::Save("$out\start.raw", 400, "$root\build\3ds_start.png"); [Fb]::Save("$out\dash.raw", 320, "$root\build\3ds_dash.png") }
if ($Test -eq 4) { 0..13 | ForEach-Object { if (Test-Path "$out\place$_.raw") { [Fb]::Save("$out\place$_.raw", 400, "$root\build\3ds_place$_.png") } else { "FAILED: no picture of place $_" } } }
if ($Test -eq 9) { [Fb]::Save("$out\buy.raw", 320, "$root\build\3ds_buy.png"); [Fb]::Save("$out\buytop.raw", 400, "$root\build\3ds_buytop.png") }
if ($Test -eq 7) { 0..43 | ForEach-Object { if (Test-Path "$out\car$_.raw") { [Fb]::Save("$out\car$_.raw", 400, "$root\build\3ds_car$_.png") } else { "FAILED: no picture $_ of the cars" } } }
