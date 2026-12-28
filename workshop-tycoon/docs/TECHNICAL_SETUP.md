# Unreal Engine Project Bootstrap

## Current repository status

This repository contains Unreal Engine C++ source scaffolding and documentation. It is not yet a complete Unreal project:
- No `.uproject` descriptor is committed.
- No generated Visual Studio project files or packaged Windows build are committed.
- No production workshop level, final mesh library, sound bank, or animation library is included.
- The C++ source has not been compiled or runtime-tested in this environment.

## Required host environment

1. Install a supported Unreal Engine 5 version through Epic Games Launcher.
2. Install the matching C++ toolchain for that UE version (Visual Studio with the game development workload on Windows).
3. Create a **Games → Blank → C++** project named `WorkshopTycoon`.
4. Target Desktop. Use Scalable quality for initial development.
5. Close the editor and copy this repository's `Source/WorkshopTycoon` directory into the generated project's `Source/` directory.
6. Ensure the generated project's module name is `WorkshopTycoon` and its target files include the module.
7. Regenerate project files, compile the Development Editor target, and open the project.
8. Fix all compile errors against the selected UE5 minor version before adding content.

## Source systems currently represented

- First-person player character, camera, interaction component and interactable interface.
- Workbench and repairable-item actors.
- Job/economy component with job progression and upgrades.
- Save-game class for local progression.
- Native C++ HUD and pause menu.
- Repair stages, tool selection and first-person tool/arms animation hooks.
- Configurable repairable-part and fastener visual components.

The exact behavior and editor setup for each system is documented in the relevant files under `docs/`.

## First integration pass

- [ ] Build the module in Development Editor.
- [ ] Create a test map and GameMode using the player character.
- [ ] Configure input mappings for movement, look, interaction, pause and tool selection.
- [ ] Place a workbench, job board, upgrade station and repairable item.
- [ ] Assign placeholder meshes to all visible components; verify missing optional meshes do not crash.
- [ ] Configure the required tool meshes, first-person arms skeletal mesh, hand sockets and animation montages.
- [ ] Run one full job using in-world interactions (not only HUD buttons).
- [ ] Save, restart the game and verify restored job/economy state.
- [ ] Record any version-specific compiler/runtime issues and fix them before content production.

## Packaging baseline

Do not create a Steam depot until a packaged build is verified:
1. Set a Shipping configuration for Windows 64-bit.
2. Configure project name, version, icon, splash screen, input, maps and packaging settings.
3. Package a Development build first for debugging, then Shipping.
4. Test the packaged build on a clean Windows machine without the editor.
5. Verify launch, exit, save/load, graphics settings, input focus and all advertised gameplay.
6. Keep build artifacts and large binary assets out of Git unless there is a deliberate LFS/release-artifact policy.

## Known integration risks

- UE5 APIs can differ between minor versions; this code must be compiled against one pinned version.
- Native HUD controls are prototype UI and need accessibility, resolution and input testing.
- Meshes, materials, collision, sockets and montages must be assigned in editor content.
- Save compatibility/version migration is not yet a release-grade guarantee.
- Steamworks integration, achievements, cloud saves, controller support, localization and crash reporting are not confirmed implemented.

See `STEAM_RELEASE_PLAN.md` for the release gates. Never describe a source-only milestone as a finished or Steam-ready game.
