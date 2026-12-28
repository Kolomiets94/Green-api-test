# Repair Tools and Interaction

## Prototype behavior

The repair sequence now requires the player to choose the correct tool for each stage:

| Stage | Action | Required tool |
|---|---|---|
| 1/3 | Inspect the damaged item | Inspection Light |
| 2/3 | Replace the faulty component | Socket Wrench |
| 3/3 | Test the repaired item | Multimeter |

The native HUD exposes three tool-selection controls and displays both the selected tool and the tool required by the current stage. Attempting a repair action with the wrong tool does not advance progress or award money. The workbench interaction and HUD repair action share the same validation.

A new order resets the selection to the Inspection Light. The selected tool is intentionally not saved; after loading, the player starts with the inspection tool selected and must choose tools as needed.

## Current limitations

These are gameplay-state checks, not yet physical tool simulation. There are no held tool meshes, hand/socket attachment, tool animations, damaged component meshes, material-state changes, sound effects, or per-part repair physics. The next visual milestone should add a repairable prop with explicit visual states and attachable tool actors.
