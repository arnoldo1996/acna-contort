[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot

foreach ($dir in @("build", "dist")) {
    $path = Join-Path $root $dir
    if (Test-Path $path) {
        Remove-Item -Recurse -Force $path
        Write-Host "Removed $dir"
    }
}

Write-Host "Clean." -ForegroundColor Green
