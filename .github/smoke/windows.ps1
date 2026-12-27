# Opens the built app, presses A, and checks that Windows says it's being kept awake.
$ErrorActionPreference = "Stop"
Set-Location "$PSScriptRoot\..\.."
New-Item -ItemType Directory -Force smoke | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
function Save-Screen($Path) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    [System.Drawing.Graphics]::FromImage($bmp).CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save((Join-Path $PWD $Path))
}
$App = Start-Process ".\Big Clock.exe" -PassThru
Start-Sleep 8
$App.Refresh()
if ($App.HasExited) { throw "The app closed with code $($App.ExitCode)" }
Write-Host "Window: '$($App.MainWindowTitle)'"
Save-Screen "smoke\windows-normal.png"
$Shell = New-Object -ComObject WScript.Shell
if (-not $Shell.AppActivate($App.Id)) { throw "Couldn't switch to the app" }
Start-Sleep 1
$Shell.SendKeys("a")
Start-Sleep 3
Save-Screen "smoke\windows-awake.png"
$On = (powercfg /requests) -join "`n"
Write-Host $On
if (([regex]::Matches($On, "Big Clock is keeping this PC awake")).Count -lt 2) { throw "Windows isn't being kept awake" }
$Shell.SendKeys("a")
Start-Sleep 2
if (((powercfg /requests) -join "`n") -match "Big Clock is keeping") { throw "Still held after turning it off" }
$App.Refresh()
if ($App.HasExited) { throw "The app closed" }
$App.Kill()
Write-Host "Windows: keep awake turns on and off"
