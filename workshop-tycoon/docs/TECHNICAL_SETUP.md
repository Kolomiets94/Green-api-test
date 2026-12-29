# Unreal Engine Project Bootstrap

## Project shell now in the repository

- `WorkshopTycoon.uproject` targets Unreal Engine **5.4**.
- `Source/WorkshopTycoon.Target.cs` and `WorkshopTycoonEditor.Target.cs` define Game and Editor targets.
- `AWorkshopGameMode` selects `AWorkshopPlayerCharacter` as the default pawn.
- `Config/DefaultInput.ini` maps WASD, mouse look and E interaction; Escape and Tab are bound in the character code.
- `Content/Python/generate_starter_workshop.py` generates a primitive test level in the Unreal Editor.

This is a bootstrap shell, not a verified build. The source has not yet been compiled against an installed engine. A repository-level GitHub Actions workflow checks project JSON, Python syntax and required source-file presence; it does not compile Unreal C++.

## Build the editor target

1. Install Unreal Engine 5.4 through Epic Games Launcher.
2. On Windows, install Visual Studio with the C++ game-development workload and the Windows SDK required by UE 5.4.
3. Clone the repository and open `WorkshopTycoon.uproject`.
4. Allow Unreal to generate IDE project files, or use the context menu's Generate Visual Studio project files command.
5. Build `WorkshopTycoonEditor` in Development Editor / Win64.
6. Open the project. Resolve all compile or UHT errors before content work.

## Generate a starter workshop blockout

1. In Unreal Editor, enable **Python Editor Script Plugin** if it is not already enabled, then restart the editor if requested.
2. Open the Output Log and switch to the Python console.
3. Run the script at `Content/Python/generate_starter_workshop.py` (use its absolute local path in the `py` command).
4. The script creates and saves `/Game/Maps/Workshop`, with floor/walls, simple work areas, PlayerStart, workbench, job board, upgrade station and a repairable test unit.
5. Open the generated map and use Play-in-Editor. Inspect the actors and collision; the script uses engine cube/cylinder meshes as temporary greybox geometry.

If the Python script reports an API/property error, fix it for the installed editor version and commit the corrected script. The script has not been executed in this environment.

## First integration test

- [ ] Editor target compiles with no errors.
- [ ] Generated map opens and Play-in-Editor starts at PlayerStart.
- [ ] WASD and mouse look work; E interacts; Escape pauses; Tab toggles UI interaction.
- [ ] Accept one order and complete the repair sequence using in-world targets.
- [ ] Verify correct-tool gating and fastener selection/removal.
- [ ] Verify reward, upgrade purchase and HUD update.
- [ ] Save, restart PIE/game and verify progression restore.
- [ ] Test missing optional meshes and missing montages without crashes.
- [ ] Record and fix any runtime warnings or softlocks.

## Build script

After the project compiles and the greybox map exists locally, run PowerShell from the project root:

```powershell
.\Scripts\build_windows.ps1 -UnrealEngineRoot "C:\Program Files\Epic Games\UE_5.4"
```

The script first checks for Build.bat, RunUAT.bat, UnrealEditor.exe and the generated Content/Maps/Workshop.umap. It builds WorkshopTycoonEditor in Development/Win64, then runs UAT BuildCookRun for the selected Win64 configuration. The default package configuration is Development so the first package is easier to debug; pass -Configuration Shipping only after Development succeeds. Optional parameters: -Configuration Development|Shipping|Test and -ArchiveDirectory <path>. The script is untested until run on a Windows machine with UE 5.4 installed.

## Packaging baseline

Do not upload a Steam depot until a packaged build is verified:
1. Set a Windows 64-bit Shipping configuration.
2. Configure project version, maps, icon, splash, input and packaging.
3. Package Development first for debugging, then Shipping.
4. Test on a clean Windows PC without Unreal Editor installed.
5. Verify launch/exit, save/load, input, display settings, performance and every advertised feature.
6. Keep large binaries out of Git unless Git LFS or a release-artifact policy is intentionally configured.

## Known limitations

- UE5 minor versions can change APIs; this project is currently pinned to 5.4 and may require migration for a different engine version.
- The greybox generator is editor-only and uses primitive placeholder geometry.
- Production meshes, materials, collision tuning, skeletal arms, hand sockets, tool meshes, montages, sound and music are not included.
- Native HUD is prototype UI and needs resolution, accessibility and input testing.
- Save migration, Steamworks, achievements, cloud saves, controller support, localization and crash reporting are not confirmed implemented.

See `STEAM_RELEASE_PLAN.md`. Never describe source-only or greybox milestones as a finished Steam-ready game.
