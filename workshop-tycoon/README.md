# Workshop Tycoon

A zero-budget, solo-developed first-person workshop management simulator built with Unreal Engine 5.

## Project status
**Prototype source milestone.** The repository includes first-person player scaffolding, interaction targets, a starter job/economy loop, upgrades, local save/load, a native HUD/pause menu, a three-stage repair progression, repairable-item visual states with individually targeted fastener removal with the required tool, faulty-part extraction, and replacement installation, first-person tool-mesh switching, a configurable first-person arms component, hand-socket tool attachment with camera fallback, and per-tool repair-montage hooks. The game has not yet been compiled or tested in Unreal Engine; arms, tool meshes, and animation assets still need to be assigned in the editor.

## Core loop
1. Accept a repair/work order.
2. Inspect the damaged item at the workbench.
3. Complete the three repair stages: inspect, replace the faulty component, and test.
4. Earn in-game money.
5. Buy equipment and improve the workshop.
6. Unlock larger jobs and expand the business.

## MVP scope
- Windows PC target.
- First-person movement.
- Look-at interaction with usable objects.
- A workbench interaction with a three-stage repair loop.
- One starter workshop and one repeatable job.
- Cash, upgrades, save/load, HUD, and pause menu.

## Repository layout
- docs/GAME_DESIGN.md — game concept and MVP.
- docs/ROADMAP.md — development milestones.
- docs/ASSET_PIPELINE.md — SimReady asset handling and licensing checklist.
- docs/HUD_UI.md — HUD, order controls, and pause menu.
- docs/SAVE_SYSTEM.md — local progression persistence.
- docs/REPAIR_LOOP.md — three-stage repair progression.
- docs/REPAIR_TOOLS.md — tool selection, visible tool meshes, and animation setup.
- docs/REPAIRABLE_ITEM_VISUALS.md — repairable prop mesh states, animated part replacement, and editor setup.
- docs/FIRST_PERSON_TOOL_VISUALS.md — arms, hand sockets, tool meshes, and per-tool montage setup.
- Source/WorkshopTycoon/ — initial Unreal C++ source scaffolding.

## Important
The Unreal project shell and source code are starting materials, not a verified packaged game. Create a matching UE5 C++ project named WorkshopTycoon, then copy the source folder into it. Build and test in the Unreal Editor before treating any feature as complete.

## Zero-cost constraints
Use free tools and the NVIDIA SimReady dataset selectively. Do not download the full dataset (about 506 GB) at the start. Check the dataset's current license, attribution requirements, and each asset's provenance before shipping.

## Suggested first local setup
1. Install a compatible Unreal Engine 5 release through Epic Games Launcher.
2. Create a Games → Blank → C++ project named WorkshopTycoon.
3. Copy this repository's Source/WorkshopTycoon into the generated project.
4. Regenerate project files and compile in the editor/IDE.
5. Follow the first-playable checklist in docs/ROADMAP.md.
