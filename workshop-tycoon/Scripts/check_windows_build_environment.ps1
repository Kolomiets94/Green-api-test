[CmdletBinding()]
param(
    [string]$UnrealEngineRoot = "C:\Program Files\Epic Games\UE_5.4",
    [switch]$RunBuild,
    [string]$ReportPath = ""
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot "WorkshopTycoon.uproject"
$BuildScript = Join-Path $PSScriptRoot "build_windows.ps1"
$ProgramFilesX86 = [Environment]::GetEnvironmentVariable("ProgramFiles(x86)")
$VsWhere = Join-Path $ProgramFilesX86 "Microsoft Visual Studio\Installer\vswhere.exe"

function Add-Check {
    param([string]$Name, [bool]$Passed, [string]$Detail)
    $script:Checks += [pscustomobject]@{
        Check = $Name
        Passed = $Passed
        Detail = $Detail
    }
}

$script:Checks = @()
Add-Check "Project descriptor" (Test-Path $ProjectFile) $ProjectFile
$projectDescriptor = $null
$projectDescriptorValid = $false
$projectDescriptorDetail = "Project descriptor was not found"
if (Test-Path -LiteralPath $ProjectFile -PathType Leaf) {
    try {
        $projectDescriptor = Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json
        $projectDescriptorValid = ($projectDescriptor.EngineAssociation -eq "5.4")
        $projectDescriptorDetail = "EngineAssociation: $($projectDescriptor.EngineAssociation)"
    } catch {
        $projectDescriptorDetail = "Could not parse WorkshopTycoon.uproject: $($_.Exception.Message)"
    }
}
Add-Check "Project descriptor is valid JSON and targets UE 5.4" $projectDescriptorValid $projectDescriptorDetail
Add-Check "UE 5.4 editor" (Test-Path (Join-Path $UnrealEngineRoot "Engine\Binaries\Win64\UnrealEditor.exe")) $UnrealEngineRoot
$buildVersionPath = Join-Path $UnrealEngineRoot "Engine\Build\Build.version"
$engineVersionValid = $false
$engineVersionDetail = "Engine\Build\Build.version was not found"
if (Test-Path $buildVersionPath) {
    try {
        $engineVersion = Get-Content -Path $buildVersionPath -Raw | ConvertFrom-Json
        $engineVersionValid = ($engineVersion.MajorVersion -eq 5 -and $engineVersion.MinorVersion -eq 4)
        $engineVersionDetail = "Detected Unreal Engine $($engineVersion.MajorVersion).$($engineVersion.MinorVersion).$($engineVersion.PatchVersion)"
    } catch {
        $engineVersionDetail = "Could not parse Engine\Build\Build.version: $($_.Exception.Message)"
    }
}
Add-Check "Unreal Engine version is exactly 5.4" $engineVersionValid $engineVersionDetail
Add-Check "Unreal Build.bat" (Test-Path (Join-Path $UnrealEngineRoot "Engine\Build\BatchFiles\Build.bat")) "Engine build tool"
Add-Check "Unreal RunUAT.bat" (Test-Path (Join-Path $UnrealEngineRoot "Engine\Build\BatchFiles\RunUAT.bat")) "Packaging tool"
$workshopMap = Join-Path $ProjectRoot "Content\Maps\Workshop.umap"
$mapGenerator = Join-Path $PSScriptRoot "generate_workshop_map.ps1"
$mapPython = Join-Path $ProjectRoot "Content\Python\generate_starter_workshop.py"
$mapExists = Test-Path -LiteralPath $workshopMap -PathType Leaf
$mapScriptsExist = (Test-Path -LiteralPath $mapGenerator -PathType Leaf) -and (Test-Path -LiteralPath $mapPython -PathType Leaf)
$enabledPlugins = @()
if ($projectDescriptor) {
    $enabledPlugins = @($projectDescriptor.Plugins | Where-Object { $_.Enabled } | ForEach-Object { $_.Name })
}
$requiredMapPlugins = @("PythonScriptPlugin", "EditorScriptingUtilities")
$missingMapPlugins = @($requiredMapPlugins | Where-Object { $_ -notin $enabledPlugins })
$mapPluginsReady = $mapExists -or ($missingMapPlugins.Count -eq 0)
$mapPipelineReady = $mapExists -or ($mapScriptsExist -and $mapPluginsReady)
$mapPipelineDetail = if ($mapExists) {
    "Generated Workshop.umap is present"
} elseif (-not $mapScriptsExist) {
    "Workshop.umap is absent and one or more map-generation scripts are missing"
} elseif ($missingMapPlugins.Count -gt 0) {
    "Workshop.umap is absent; enable required Unreal Editor plugins: $($missingMapPlugins -join ', ')"
} else {
    "Map is absent; build_windows.ps1 will compile the editor module, then generate it before packaging"
}
Add-Check "Workshop map or generation pipeline with required editor plugins" $mapPipelineReady $mapPipelineDetail

$compilerPaths = @()
if (Test-Path $VsWhere) {
    $vsInstallations = & $VsWhere -all -products * -property installationPath 2>$null
    foreach ($installation in $vsInstallations) {
        $msvcRoot = Join-Path $installation "VC\Tools\MSVC"
        if (Test-Path $msvcRoot) {
            $compilerPaths += Get-ChildItem -Path $msvcRoot -Filter cl.exe -Recurse -ErrorAction SilentlyContinue |
                Where-Object { $_.FullName -match "\\bin\\Hostx64\\x64\\cl\.exe$" } |
                Select-Object -ExpandProperty FullName
        }
    }
}
$compilerPaths = @($compilerPaths | Select-Object -Unique)
Add-Check "MSVC x64 compiler" ($compilerPaths.Count -gt 0) $(if ($compilerPaths.Count) { $compilerPaths -join "; " } else { "Install Visual Studio 2022 Build Tools component: MSVC v143 - VS 2022 C++ x64/x86 build tools" })

$sdkRoots = @(
    (Join-Path $ProgramFilesX86 "Windows Kits\10\Include"),
    (Join-Path $env:ProgramFiles "Windows Kits\10\Include")
)
$sdkVersions = @()
foreach ($sdkRoot in $sdkRoots) {
    if (Test-Path $sdkRoot) {
        $sdkVersions += Get-ChildItem $sdkRoot -Directory -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name
    }
}
$sdkVersions = @($sdkVersions | Select-Object -Unique)
Add-Check "Windows 10/11 SDK" ($sdkVersions.Count -gt 0) $(if ($sdkVersions.Count) { $sdkVersions -join ", " } else { "Install a Windows 10 or Windows 11 SDK in Visual Studio Installer" })

$drive = [System.IO.Path]::GetPathRoot($ProjectRoot)
$disk = Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='$($drive.TrimEnd('\'))'" -ErrorAction SilentlyContinue
$freeGb = if ($disk) { [math]::Round($disk.FreeSpace / 1GB, 1) } else { 0 }
Add-Check "Project drive free space (recommended >= 50 GB)" ($freeGb -ge 50) "$freeGb GB free on $drive"

$failed = @($Checks | Where-Object { -not $_.Passed })
$Checks | Format-Table -AutoSize

if ([string]::IsNullOrWhiteSpace($ReportPath)) {
    $ReportPath = Join-Path $ProjectRoot "Build\windows-build-preflight.json"
}
$reportDirectory = Split-Path -Parent $ReportPath
if (!(Test-Path $reportDirectory)) {
    New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
}
[pscustomobject]@{
    CheckedAtUtc = [DateTime]::UtcNow.ToString("o")
    ComputerName = $env:COMPUTERNAME
    EngineRoot = $UnrealEngineRoot
    Ready = ($failed.Count -eq 0)
    Checks = $Checks
} | ConvertTo-Json -Depth 5 | Set-Content -Path $ReportPath -Encoding UTF8
Write-Host "Preflight report: $ReportPath"

if ($failed.Count -gt 0) {
    Write-Warning "Build environment is not ready. Resolve the failed checks above; no build was started."
    exit 2
}

if ($RunBuild) {
    if (!(Test-Path $BuildScript)) {
        throw "Build script not found: $BuildScript"
    }
    & $BuildScript -UnrealEngineRoot $UnrealEngineRoot -Configuration Development
    if ($LASTEXITCODE -ne 0) {
        throw "Workshop Tycoon build script failed with exit code $LASTEXITCODE"
    }
} else {
    Write-Host "Environment checks passed. Re-run with -RunBuild to compile and package."
}
