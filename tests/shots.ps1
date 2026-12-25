# Screenshots of the Windows build with the bot driving. Usage: tests\shots.ps1 "steps,seed" ...
param([string[]]$Shots = @("-240,1", "300,3", "900,5", "2400,8"))
Set-Location (Split-Path $PSScriptRoot -Parent)
Add-Type -AssemblyName System.Drawing
Remove-Item build\shot.log -ErrorAction SilentlyContinue
foreach ($s in $Shots) {
    $s += if (($s -split ",").Count -eq 2) { ",0,0" }
    $n, $seed, $ev, $more = $s -split ","
    $name = "build/shot_" + ($s -replace ",", "_")
    $p = Start-Process "$PWD\build\CrazyRunner.exe" -ArgumentList "--shot", $n, $seed, "$name.bmp", $ev, $more -PassThru -WorkingDirectory $PWD
    if (-not $p.WaitForExit(20000)) { $p.Kill(); "timeout $name" }
    $b = [Drawing.Bitmap]::FromFile("$PWD/$name.bmp")
    $b.Save("$PWD/$name.png", [Drawing.Imaging.ImageFormat]::Png)
    $b.Dispose()
    Remove-Item "$name.bmp"
}
Get-Content build\shot.log
