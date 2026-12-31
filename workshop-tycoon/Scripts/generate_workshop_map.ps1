[CmdletBinding()]
param(
    [string]$UnrealEngineRoot = "C:\Program Files\Epic Games\UE_5.4"
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$projectFile = Join-Path $projectRoot "WorkshopTycoon.uproject"
$generator = Join-Path $projectRoot "Content\Python\generate_starter_workshop.py"
$mapFile = Join-Path $projectRoot "Content\Maps\Workshop.umap"
$editorCmd = Join-Path $UnrealEngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"

foreach ($required in @($projectFile, $generator, $editorCmd)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Required file not found: $required"
    }
}

$project = Get-Content -LiteralPath $projectFile -Raw | ConvertFrom-Json
if ($project.EngineAssociation -ne "5.4") {
    throw "Expected Unreal Engine 5.4; project association is '$($project.EngineAssociation)'."
}
$enabledPlugins = @($project.Plugins | Where-Object { $_.Enabled } | ForEach-Object { $_.Name })
foreach ($plugin in @("PythonScriptPlugin", "EditorScriptingUtilities")) {
    if ($plugin -notin $enabledPlugins) {
        throw "Required Unreal Editor plugin is not enabled in the project: $plugin"
    }
}

$mapDirectory = Split-Path -Parent $mapFile
New-Item -ItemType Directory -Force -Path $mapDirectory | Out-Null

Write-Host "Generating the starter workshop level with Unreal Editor Python..."
Write-Host "Project: $projectFile"
Write-Host "Engine:  $UnrealEngineRoot"

$arguments = @(
    $projectFile,
    "-run=pythonscript",
    "-script=$generator",
    "-unattended",
    "-nop4",
    "-nosplash",
    "-NullRHI",
    "-NoSound",
    "-UTF8Output",
    "-stdout",
    "-FullStdOutLogOutput"
)
& $editorCmd @arguments
$editorExitCode = $LASTEXITCODE

if ($editorExitCode -ne 0) {
    throw "Unreal Editor map generation failed with exit code $editorExitCode. Review the Unreal log above."
}
if (-not (Test-Path -LiteralPath $mapFile -PathType Leaf)) {
    throw "Unreal Editor exited successfully but did not create the expected map: $mapFile"
}

$mapInfo = Get-Item -LiteralPath $mapFile
if ($mapInfo.Length -lt 1024) {
    throw "Generated map is unexpectedly small ($($mapInfo.Length) bytes): $mapFile"
}

Write-Host "Starter workshop map generated successfully."
Write-Host "Map: $($mapInfo.FullName)"
Write-Host "Size: $($mapInfo.Length) bytes"
