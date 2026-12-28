# Unreal Engine Project Bootstrap

## Create the host project
This repository intentionally stores source and documentation, not generated Unreal project files or binary assets.

1. Install Unreal Engine 5 through Epic Games Launcher.
2. Create a **Games → Blank → C++** project.
3. Project name: `WorkshopTycoon`.
4. Target: Desktop; quality preset can be Scalable for weaker hardware.
5. Starter content: optional; skip it if disk space is limited.
6. Close the editor and copy `Source/WorkshopTycoon` from this repository into the generated project.
7. Regenerate project files, then build the Development Editor target.
8. Open the project and create a Blueprint child of `AWorkshopWorkbench`.

## First interaction test
- Place the workbench Blueprint in the level.
- Assign a static mesh to its WorkbenchMesh component.
- Ensure the mesh blocks the Visibility trace channel.
- Add a `UWorkshopInteractionComponent` to the player character.
- Create an Enhanced Input Action (Digital / Boolean) for Interact.
- In the player character's input setup, bind the action's Started event to the interaction component's `Interact()` function.
- Look at the workbench and press the Interact key. A log message and temporary on-screen confirmation should appear.

## Current source scope
- `UWorkshopInteractable`: Blueprint-capable interaction interface.
- `AWorkshopWorkbench`: first interactable actor.
- `UWorkshopInteractionComponent`: camera/eyes viewpoint trace and interaction dispatch.

## Known limitations
- No player character class or input mapping is included yet.
- No job manager, currency subsystem, HUD, save system, or packaged build exists yet.
- Prompt polling is intended to be called by a future HUD/controller; avoid ticking it every frame until needed.
- This code has not been compiled against a specific UE5 minor version in this environment. Build it in the generated host project and resolve any version-specific compiler feedback before proceeding.
