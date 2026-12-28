# HUD and Pause Menu

The native `UWorkshopHUDWidget` creates a basic prototype interface in C++ at runtime; no Widget Blueprint is required.

## On-screen panels

- **Status:** current cash and active order.
- **Orders:** accept the starter toolbox repair order for $40.
- **Repair tools:** select the inspection light, socket wrench or multimeter.
- **Workshop store:** buy Precision Tool Kit upgrades for $150 and Workshop Expansion upgrades for $300.
- **Save:** manually write current economy/job/upgrade state to the local save slot.
- **Pause:** press Escape to open the pause overlay; Resume returns to gameplay, and Save and resume writes progress first.

## Repair flow

The HUD intentionally has no repair-completion shortcut. Physical repair actions must be performed on the repairable item in the world:
1. Accept an order at the job board.
2. Inspect the item with the inspection light.
3. Remove all four fasteners individually with the socket wrench.
4. Test the replaced part with the multimeter.

The workbench does not advance the repair state; it points the player to the repair area. This prevents the HUD or workbench from bypassing the core repair mechanic.

## Input setup

- WASD: movement
- Mouse: look
- E: interact with world objects and targeted fasteners
- Tab: toggle mouse cursor/UI interaction mode
- Escape: pause/resume

## Current limitations

- Prototype UI, not final production UX.
- Starter order is repeatable; no generated order list or job variety yet.
- Save data covers economy, active order and upgrade levels; per-fastener animation progress is not persisted.
- Project has not been compiled or run in Unreal Engine in this environment.
