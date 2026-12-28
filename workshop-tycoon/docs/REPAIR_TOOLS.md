# Repair Tools and Interaction

## Prototype behavior

The repair sequence requires the player to choose the correct tool for each stage:

| Stage | Action | Required tool |
|---|---|---|
| 1/3 | Inspect the damaged item | Inspection Light |
| 2/3 | Replace the faulty component | Socket Wrench |
| 3/3 | Test the repaired item | Multimeter |

The native HUD exposes three tool-selection controls and displays both the selected tool and the tool required by the current stage. Attempting a repair action with the wrong tool does not advance progress or award money. The workbench interaction and HUD repair action share the same validation.

A new order resets the selection to the Inspection Light. The selected tool is intentionally not saved; after loading, the player starts with the inspection tool selected and must choose tools as needed.

## First-person tool display

AWorkshopPlayerCharacter owns a HeldToolMesh static-mesh component attached to the first-person camera. When a player selects a tool through the HUD, the component swaps to the matching mesh property: InspectionLightMesh, SocketWrenchMesh, or MultimeterMesh.

Assign suitable static meshes in the character Blueprint defaults or a child Blueprint. The component has collision disabled and is hidden when the selected tool has no mesh assigned. Its camera-relative transform is only a starting point; adjust location, rotation, and scale for each asset's pivot and proportions.

## Repair animation hook

The player exposes an optional RepairMontage animation montage. Successful workbench and repairable-item interactions call PlayRepairAnimation(). Assign a montage compatible with the character's skeletal mesh/animation skeleton. The source does not include an arms rig, animation sequence, or montage, so no visible hand motion occurs until a compatible asset is assigned. HUD-only repair actions do not currently trigger the montage.

## Current limitations

This milestone provides mesh swapping and an animation hook, not a finished hand-held tool system. There is no dedicated first-person arms mesh, per-tool hand pose, animation blending, sound, physical tool collision, or per-part repair physics. The tool mesh is attached directly to the camera and may appear to float until a suitable arms rig and animations are added.
