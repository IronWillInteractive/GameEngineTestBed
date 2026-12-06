# setup-all.ps1 — dependency check + project-local install + optional viewer build.
# Run from Engine\project-root (or use SD\setup-engine.bat at repo root).
#
#   .\setup-all.ps1 -Doctor          # report only; exit 1 if something required is missing
#   .\setup-all.ps1                  # install/configure (no compile)
#   .\setup-all.ps1 -Viewer          # configure + build engine_viewer (Release)
#   .\setup-all.ps1 -Build           # full cmake build (all targets)
#   .\setup-all.ps1 -Reconfigure     # wipe CMake cache and configure fresh

param(
    [string]$Config = "Release",
    [switch]$Build,
    [switch]$Viewer,
    [switch]$Doctor,
    [switch]$Reconfigure
)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$EnvDir    = Join-Path $PSScriptRoot ".env"
$VcpkgDir  = Join-Path $EnvDir "vcpkg"
$BuildDir  = Join-Path $EnvDir "build"
$Toolchain = Join-Path $VcpkgDir "scripts\buildsystems\vcpkg.cmake"
$ViewerExe = Join-Path $BuildDir "apps\viewer\$Config\engine_viewer.exe"

function Write-Step($msg) { Write-Host "`n== $msg ==" -ForegroundColor Cyan }
function Write-Ok($msg)   { Write-Host "[ok] $msg" -ForegroundColor Green }
function Write-Skip($msg) { Write-Host "[skip] $msg" -ForegroundColor DarkGray }
function Write-Warn($msg) { Write-Host "[warn] $msg" -ForegroundColor Yellow }
function Write-Fail($msg) { Write-Host "[fail] $msg" -ForegroundColor Red }

function Refresh-Path {
    $env:PATH = [Environment]::GetEnvironmentVariable("PATH", "Machine") + ";" +
                [Environment]::GetEnvironmentVariable("PATH", "User")
}

function Test-Command($name) {
    return [bool](Get-Command $name -ErrorAction SilentlyContinue)
}

function Test-CppBuildTools {
    $vsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vsWhere)) { return $false }
    $path = & $vsWhere -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath 2>$null
    return [bool]$path
}

function Get-DoctorReport {
    $report = [ordered]@{
        Git = Test-Command "git"
        CMake = Test-Command "cmake"
        MSVC = Test-CppBuildTools
        Vcpkg = Test-Path (Join-Path $VcpkgDir "vcpkg.exe")
        CMakeConfigured = Test-Path (Join-Path $BuildDir "CMakeCache.txt")
        ViewerBuilt = Test-Path $ViewerExe
    }
    return $report
}

function Show-DoctorReport($report) {
    Write-Step "Dependency check (Doctor)"
    foreach ($key in $report.Keys) {
        $ok = $report[$key]
        if ($ok) { Write-Ok $key } else { Write-Fail $key }
    }
    Write-Host ""
    Write-Host "Rebuild ignored artifacts: run without -Doctor (add -Viewer to compile the showcase exe)."
    Write-Host "  .env\     -> vcpkg + CMake output (gitignored)"
    Write-Host "  Viewer:   $ViewerExe"
}

$report = Get-DoctorReport
if ($Doctor) {
    Show-DoctorReport $report
    $required = @("Git", "CMake", "MSVC", "Vcpkg", "CMakeConfigured")
    $missing = $required | Where-Object { -not $report[$_] }
    if ($missing.Count -gt 0) { exit 1 }
    exit 0
}

function Install-WingetPackage($id, $command, $label) {
    if (Test-Command $command) { Write-Skip "$label already installed"; return }
    if (-not (Test-Command "winget")) {
        throw "winget not found. Install 'App Installer' from the Microsoft Store, then rerun setup-all.ps1"
    }
    Write-Host "Installing $label ($id) ..."
    winget install --id $id -e --accept-source-agreements --accept-package-agreements
    Refresh-Path
    if (-not (Test-Command $command)) {
        throw "$label still not found after install. Open a new terminal and rerun setup-all.ps1"
    }
    Write-Ok "$label installed"
}

Write-Step "Iron Will Engine — setup ($PSScriptRoot)"
Show-DoctorReport $report

Write-Step "System binaries (Git, CMake, MSVC)"
Install-WingetPackage "Git.Git"       "git"   "Git"
Install-WingetPackage "Kitware.CMake" "cmake" "CMake"

if (Test-CppBuildTools) {
    Write-Skip "C++ build tools (MSVC, Windows SDK)"
} else {
    if (-not (Test-Command "winget")) { throw "winget required to install MSVC Build Tools." }
    Write-Host "Installing Visual Studio Build Tools + C++ workload (large download) ..."
    winget install --id Microsoft.VisualStudio.2022.BuildTools -e `
        --accept-source-agreements --accept-package-agreements `
        --override "--wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    Refresh-Path
    if (-not (Test-CppBuildTools)) {
        throw "C++ build tools not detected. Reboot if the installer asked, then rerun."
    }
    Write-Ok "C++ build tools installed"
}

Write-Step "vcpkg (project-local)"
if (-not (Test-Path $EnvDir)) { New-Item -ItemType Directory -Path $EnvDir -Force | Out-Null }
if (-not (Test-Path (Join-Path $VcpkgDir "vcpkg.exe"))) {
    if (-not (Test-Path (Join-Path $VcpkgDir ".git"))) {
        git clone https://github.com/microsoft/vcpkg.git $VcpkgDir
        if ($LASTEXITCODE -ne 0) { throw "vcpkg clone failed" }
        Write-Ok "vcpkg cloned"
    }
    & (Join-Path $VcpkgDir "bootstrap-vcpkg.bat") -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw "vcpkg bootstrap failed" }
    Write-Ok "vcpkg bootstrapped"
} else {
    Write-Skip "vcpkg.exe present"
}
$env:VCPKG_ROOT = $VcpkgDir
$env:PATH = "$VcpkgDir;$env:PATH"

Write-Step "CMake configure (vcpkg manifest installs bgfx, glfw, glm, …)"
if ($Reconfigure -and (Test-Path $BuildDir)) {
    Remove-Item -LiteralPath $BuildDir -Recurse -Force
    Write-Ok "removed $BuildDir (reconfigure)"
}
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }

cmake -S . -B $BuildDir `
    -DCMAKE_TOOLCHAIN_FILE="$Toolchain" `
    -DVCPKG_INSTALLED_DIR="$BuildDir\vcpkg_installed"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
Write-Ok "configured $BuildDir"

if ($Build -or $Viewer) {
    Write-Step "Build ($Config)"
    if ($Viewer -and -not $Build) {
        cmake --build $BuildDir --config $Config --target engine_viewer
    } else {
        cmake --build $BuildDir --config $Config
    }
    if ($LASTEXITCODE -ne 0) { throw "Build failed" }
    Write-Ok "build finished"
}

Show-DoctorReport (Get-DoctorReport)

Write-Host "`nSetup complete." -ForegroundColor Green
if (Test-Path $ViewerExe) {
    Write-Host "Run viewer:  $ViewerExe"
    Write-Host "Or:          .\scripts\Launch-EngineViewer.ps1"
} else {
    Write-Host "Next:        .\setup-all.ps1 -Viewer"
}