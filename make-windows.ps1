# Builds "Big Clock.exe" in this folder. Run it on 64-bit Intel or AMD Windows 10 or 11.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$Version = "0.0.24"
$Blood = "$env:LOCALAPPDATA\Programs\Blood\bin\blood.exe"
$Found = if (Test-Path $Blood) { (& $Blood --version) -join " " } else { "" }
if ($Found -notmatch "\b$([regex]::Escape($Version))\b") {
    Write-Host "Blood $Version isn't installed. Install it with:"
    Write-Host "  curl.exe -fsSLO https://github.com/anomalyco/blood/raw/v$Version/tools/install/install.ps1"
    Write-Host "  powershell -ExecutionPolicy Bypass -File install.ps1 -Version $Version"
    exit 1
}

& $Blood pkg fetch
if ($LASTEXITCODE) { exit $LASTEXITCODE }
# "generic" also runs on processors from before about 2013.
$env:BLOOD_CPU = "generic"
& $Blood build big_clock.main -o big-clock.exe
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Move-Item -Force big-clock.exe "Big Clock.exe"
Write-Host "Built $PSScriptRoot\Big Clock.exe"
