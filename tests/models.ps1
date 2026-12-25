# Pictures of single models. Usage: tests\models.ps1 "id,angle,height[,paint[,livery]]" ... -> build\model_*.png
param([string[]]$Views = @("0,35,1.9", "0,205,1.5"))
Set-Location (Split-Path $PSScriptRoot -Parent)
Add-Type -AssemblyName System.Drawing
foreach ($v in $Views) {
    $id, $a, $h, $c, $l = $v -split ","
    $n = "$PWD\build\model_$($v -replace ',', '_')"
    $p = Start-Process "$PWD\build\CrazyRunner.exe" -ArgumentList "--model", $id, $a, $h, "`"$n.bmp`"", "0$c", "0$l" -PassThru -WorkingDirectory $PWD
    if (-not $p.WaitForExit(15000)) { $p.Kill(); "timeout $v" }
    $b = [Drawing.Bitmap]::FromFile("$n.bmp"); $b.Save("$n.png", [Drawing.Imaging.ImageFormat]::Png); $b.Dispose()
    Remove-Item "$n.bmp"
}
