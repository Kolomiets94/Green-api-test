# HUD and Pause Menu

The native `UWorkshopHUDWidget` creates a basic playable interface in C++ at runtime; no Widget Blueprint is required for the prototype.

## On-screen panels

- **Status:** current cash and active order.
- **Orders:** accept the starter toolbox repair order for $40, or complete the active order.
- **Workshop store:** buy Precision Tool Kit upgrades for $150 and Workshop Expansion upgrades for $300.
- **Save:** manually write the current economy/job/upgrade state to the local save slot.
- **Pause:** press Escape to open the pause overlay; Resume returns to gameplay, and Save and resume writes progress before returning.

## Prototype order flow

1. Click **Accept starter order**. Only one order can be active at a time.
2. Click **Complete active order** to receive the configured reward and upgrade bonuses.
3. Buy upgrades when the balance is sufficient. Each upgrade type is capped at level 3.
4. Use **Save progress** or the pause menu's **Save and resume** action.

The HUD buttons are convenience controls for early testing. The in-world job board and upgrade stations remain available as diegetic interaction points.

## Input setup

Configure the legacy input mappings documented in `TECHNICAL_SETUP.md`:
- WASD: movement
- Mouse: look
- E: interact with world objects
- Tab: toggle mouse cursor/UI interaction mode (use the cursor to click HUD buttons; press Tab again for mouse-look)
- Escape: pause/resume

## Current limitations

- This is a functional prototype UI, not final art direction or production UX.
- The starter order can be repeated; there is no generated order list or order variety yet.
- Completing an order from the HUD is a prototype shortcut and does not simulate repair steps.
- Save data covers economy, active order and upgrade levels only; it does not save actor transforms or placed equipment.
- The project has not yet been compiled or run in Unreal Engine in this environment.
