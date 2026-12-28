# Repair Loop Prototype

## Core loop

An accepted order must pass through three repair stages at the workbench:

1. **Inspect** the damaged item.
2. **Replace** the faulty component.
3. **Test** the repaired item.

Each successful interaction with the workbench advances exactly one stage. The HUD's **Perform next repair step** button is a convenience action for testing the same progression without walking to the workbench.

## Completion and payment

- An order cannot be completed directly before all three stages are finished.
- The third stage completes the order and pays its configured reward.
- Tool-quality and workshop-expansion bonuses are applied by the economy component.
- The active stage is saved alongside the active order, so a player can resume partway through a repair after restarting.

## Controls

- Accept an order from the job board or the HUD.
- Aim at the workbench and press **E** three times, following the prompt; or use the HUD's repair-step button.
- The HUD shows the current order and the next required stage.
- Cash and upgrade levels update after successful completion.

## Prototype scope

This is a first repair-loop implementation. The stages are currently task progression, not yet physical simulation: there are no individual damaged mesh parts, tool animations, tool selection, timed skill checks, part inventory, or repair-quality scoring. Those are planned follow-up features. The workbench still needs a visible mesh and collision in the level, and the player needs to be configured as the active pawn.

## Save data

The save object now includes the current repair stage (0–3) in addition to cash, active order, reward and upgrade levels. The stage resets when an order is accepted or completed.
