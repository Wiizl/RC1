# Runs a packaged build for a while with "stat unit" on and saves a screenshot of its window.
# powershell -File measure_fps.ps1 <exe> <out.png>
param([string]$Exe, [string]$Out)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W { [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
public struct RECT { public int L, T, R, B; } }
"@
$p = Start-Process $Exe -ArgumentList '-windowed -ResX=1280 -ResY=720 -ExecCmds="stat unit"' -PassThru
Start-Sleep 30
$proc = Get-Process | Where-Object { $_.ProcessName -like "RC1*" -and $_.MainWindowHandle -ne 0 } | Select-Object -First 1
$r = New-Object W+RECT
[W]::GetWindowRect($proc.MainWindowHandle, [ref]$r) | Out-Null
$bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($r.L, $r.T, 0, 0, $bmp.Size)
$bmp.Save($Out)
Get-Process | Where-Object { $_.ProcessName -like "RC1*" } | Stop-Process -Force
