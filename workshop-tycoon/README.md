# Workshop Tycoon

A zero-budget, solo-developed first-person workshop management simulator built with Unreal Engine 5.

## Project status
**Phase 1 — project foundation.** This repository contains the design brief, technical plan, asset pipeline notes, and the first Unreal C++ gameplay scaffolding. The game has not yet been compiled or tested in Unreal Engine.

## Core loop
1. Accept a repair/work order.
2. Inspect and interact with workshop objects.
3. Complete the task.
4. Earn in-game money.
5. Buy equipment and improve the workshop.
6. Unlock larger jobs and expand the business.

## MVP scope
- Windows PC target.
- First-person movement.
- Look-at interaction with usable objects.
- A simple workbench interaction.
- One starter workshop.
- One repeatable job and a basic reward loop.
- Save/load and settings are planned after the core loop works.

## Repository layout
- `docs/GAME_DESIGN.md` — game concept and MVP.
- `docs/ROADMAP.md` — development milestones.
- `docs/ASSET_PIPELINE.md` — SimReady asset handling and licensing checklist.
- `Source/WorkshopTycoon/` — initial Unreal C++ source scaffolding.

## Important
The Unreal project shell and source code are starting materials, not a verified packaged game. Create a matching UE5 C++ project named **WorkshopTycoon**, then copy the source folder into it. Build and test in the Unreal Editor before treating any feature as complete.

## Zero-cost constraints
Use free tools and the NVIDIA SimReady dataset selectively. Do not download the full dataset (about 506 GB) at the start. Check the dataset's current license, attribution requirements, and each asset's provenance before shipping.

## Suggested first local setup
1. Install a compatible Unreal Engine 5 release through Epic Games Launcher.
2. Create a Games → Blank → C++ project named `WorkshopTycoon`.
3. Copy this repository's `Source/WorkshopTycoon` into the generated project.
4. Regenerate project files and compile in the editor/IDE.
5. Follow the first-playable checklist in `docs/ROADMAP.md`.
