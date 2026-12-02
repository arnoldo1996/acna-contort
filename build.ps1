[CmdletBinding()]
param([switch]$Clean)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$buildDir = Join-Path $root "build"

function Find-CMake {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $candidates = @(
        "C:\Program Files\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    ) | ForEach-Object { Get-ChildItem $_ -ErrorAction SilentlyContinue } | Select-Object -First 1
    if ($candidates) { return $candidates.FullName }
    throw "CMake not found. Install CMake or the VS2022 C++ workload."
}

$cmake = Find-CMake

if ($Clean -and (Test-Path $buildDir)) {
    Remove-Item -Recurse -Force $buildDir
}

Write-Host "Configuring ACNA CONTORT..."
& $cmake -S $root -B $buildDir -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { throw "Configure failed." }

Write-Host "Building VST3 + Standalone + tests..."
& $cmake --build $buildDir --config Release --target CONTORT_VST3 CONTORT_Standalone CONTORT_TESTS CONTORT_PROCESSOR_TEST -- /m
if ($LASTEXITCODE -ne 0) { throw "Build failed." }

$dist = Join-Path $root "dist"
New-Item -ItemType Directory -Force -Path $dist | Out-Null

$vst3 = Join-Path $buildDir "CONTORT_artefacts\Release\VST3\ACNA CONTORT.vst3"
if (Test-Path $vst3) {
    Remove-Item -Recurse -Force (Join-Path $dist "ACNA CONTORT.vst3") -ErrorAction SilentlyContinue
    Copy-Item -Recurse $vst3 $dist
    Write-Host "VST3 -> dist\ACNA CONTORT.vst3"
}

$exe = Join-Path $buildDir "CONTORT_artefacts\Release\Standalone\ACNA CONTORT.exe"
if (Test-Path $exe) {
    Copy-Item $exe $dist -Force
    Write-Host "Standalone -> dist\ACNA CONTORT.exe"
}

Write-Host "Running tests..."
& (Join-Path $buildDir "Release\CONTORT_TESTS.exe")
if ($LASTEXITCODE -ne 0) { throw "DSP tests failed." }

& (Join-Path $buildDir "CONTORT_PROCESSOR_TEST_artefacts\Release\CONTORT_PROCESSOR_TEST.exe")
if ($LASTEXITCODE -ne 0) { throw "Processor tests failed." }

Write-Host "Done." -ForegroundColor Green
