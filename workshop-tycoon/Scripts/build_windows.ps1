[CmdletBinding()]
param(
    [string]$UnrealEngineRoot = "C:\Program Files\Epic Games\UE_5.4",
    [ValidateSet("Development", "Shipping", "Test")]
    [string]$Configuration = "Development",
    [string]$ArchiveDirectory = ""
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot "WorkshopTycoon.uproject"
$BuildBat = Join-Path $UnrealEngineRoot "Engine\Build\BatchFiles\Build.bat"
$RunUAT = Join-Path $UnrealEngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
$UnrealEditor = Join-Path $UnrealEngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
$WorkshopMap = Join-Path $ProjectRoot "Content\Maps\Workshop.umap"

if (!(Test-Path $ProjectFile)) { throw "Project descriptor not found: $ProjectFile" }
if (!(Test-Path $BuildBat)) { throw "Build.bat not found. Check -UnrealEngineRoot: $BuildBat" }
if (!(Test-Path $RunUAT)) { throw "RunUAT.bat not found: $RunUAT" }
if (!(Test-Path $UnrealEditor)) { throw "UnrealEditor.exe not found. Check -UnrealEngineRoot: $UnrealEditor" }
if (!(Test-Path $WorkshopMap)) {
    throw "Workshop map is missing. Open the project in Unreal Editor, run Content/Python/generate_starter_workshop.py, save /Game/Maps/Workshop, then retry."
}

Write-Host "Unreal Engine 5.4 installation preflight passed."
Write-Host "Building WorkshopTycoonEditor (Win64 Development)..."
& $BuildBat "WorkshopTycoonEditor" "Win64" "Development" "-Project=$ProjectFile" "-WaitMutex" "-FromMsBuild"
if ($LASTEXITCODE -ne 0) { throw "Editor target build failed with exit code $LASTEXITCODE" }

if ([string]::IsNullOrWhiteSpace($ArchiveDirectory)) {
    $ArchiveDirectory = Join-Path $ProjectRoot "Build\Windows"
}

Write-Host "Packaging WorkshopTycoon (Win64 $Configuration)..."
& $RunUAT "BuildCookRun" "-project=$ProjectFile" "-noP4" "-platform=Win64" "-clientconfig=$Configuration" "-build" "-cook" "-stage" "-pak" "-archive" "-archivedirectory=$ArchiveDirectory" "-utf8output"
if ($LASTEXITCODE -ne 0) { throw "Packaging failed with exit code $LASTEXITCODE" }

Write-Host "Build archive created at: $ArchiveDirectory"
