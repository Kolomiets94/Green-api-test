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
$projectDescriptor = Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json
if ($projectDescriptor.EngineAssociation -ne "5.4") {
    throw "Expected project EngineAssociation 5.4; found '$($projectDescriptor.EngineAssociation)'."
}
$buildVersionPath = Join-Path $UnrealEngineRoot "Engine\\Build\\Build.version"
if (!(Test-Path -LiteralPath $buildVersionPath -PathType Leaf)) {
    throw "Unreal Engine Build.version not found: $buildVersionPath"
}
$engineVersion = Get-Content -LiteralPath $buildVersionPath -Raw | ConvertFrom-Json
if ($engineVersion.MajorVersion -ne 5 -or $engineVersion.MinorVersion -ne 4) {
    throw "Expected Unreal Engine 5.4; detected $($engineVersion.MajorVersion).$($engineVersion.MinorVersion).$($engineVersion.PatchVersion)."
}
if (!(Test-Path $BuildBat)) { throw "Build.bat not found. Check -UnrealEngineRoot: $BuildBat" }
if (!(Test-Path $RunUAT)) { throw "RunUAT.bat not found: $RunUAT" }
if (!(Test-Path $UnrealEditor)) { throw "UnrealEditor.exe not found. Check -UnrealEngineRoot: $UnrealEditor" }
Write-Host "Unreal Engine 5.4 installation preflight passed."
Write-Host "Building WorkshopTycoonEditor (Win64 Development)..."
& $BuildBat "WorkshopTycoonEditor" "Win64" "Development" "-Project=$ProjectFile" "-WaitMutex" "-FromMsBuild"
if ($LASTEXITCODE -ne 0) { throw "Editor target build failed with exit code $LASTEXITCODE" }

# The map generator spawns native WorkshopTycoon C++ classes, so compile the
# editor module before generating the .umap asset. This avoids a map/build cycle.
if (!(Test-Path $WorkshopMap)) {
    $MapGenerator = Join-Path $PSScriptRoot "generate_workshop_map.ps1"
    if (!(Test-Path $MapGenerator)) {
        throw "Workshop map is missing and its generator wrapper was not found: $MapGenerator"
    }
    Write-Host "Workshop map is missing; generating it now with the compiled editor module..."
    & $MapGenerator -UnrealEngineRoot $UnrealEngineRoot
    if ($LASTEXITCODE -ne 0) { throw "Workshop map generation wrapper failed with exit code $LASTEXITCODE" }
}
if (!(Test-Path $WorkshopMap)) {
    throw "Workshop map generation did not produce the expected asset: $WorkshopMap"
}
$WorkshopMapInfo = Get-Item -LiteralPath $WorkshopMap
if ($WorkshopMapInfo.Length -lt 1024) {
    throw "Workshop map is unexpectedly small ($($WorkshopMapInfo.Length) bytes): $WorkshopMap"
}

if ([string]::IsNullOrWhiteSpace($ArchiveDirectory)) {
    $ArchiveDirectory = Join-Path $ProjectRoot "Build\Windows"
}

Write-Host "Packaging WorkshopTycoon (Win64 $Configuration)..."
& $RunUAT "BuildCookRun" "-project=$ProjectFile" "-noP4" "-platform=Win64" "-clientconfig=$Configuration" "-build" "-cook" "-stage" "-pak" "-archive" "-archivedirectory=$ArchiveDirectory" "-utf8output"
if ($LASTEXITCODE -ne 0) { throw "Packaging failed with exit code $LASTEXITCODE" }

Write-Host "Build archive created at: $ArchiveDirectory"
