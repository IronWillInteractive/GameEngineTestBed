param(
    [string]$Exe = "$PSScriptRoot\..\.env\build\apps\viewer\Release\engine_viewer.exe"
)

$ErrorActionPreference = "Stop"
$exePath = Resolve-Path $Exe
$workDir = Split-Path $exePath

Get-Process engine_viewer -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Process -FilePath $exePath -WorkingDirectory $workDir | Out-Null
& "$PSScriptRoot\Capture-EngineViewer.ps1" -WaitMs 2500