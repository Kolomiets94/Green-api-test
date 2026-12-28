# Repairable Item Visual States

## Actor

`AWorkshopRepairableItem` is a placeable interaction target that runs the same three-stage repair validation as the workbench. It has optional mesh components for:

- The base item.
- The faulty component.
- The replacement component.
- The repaired component.
- Four fasteners (bolts/screws).
- A text-render status label.

The actor looks up the interacting pawn's `UWorkshopEconomyComponent`, so it uses the selected tool and active order already managed by the prototype.

## Editor setup

1. Build the C++ project and open the Unreal Editor.
2. Place `WorkshopRepairableItem` in the test level.
3. Assign the main prop mesh to `ItemMesh`.
4. Assign a visibly damaged/faulty part mesh to `FaultyPartMesh`.
5. Assign a replacement part mesh to `ReplacementPartMesh`.
6. Optionally assign a clean final part mesh to `RepairedPartMesh`.
7. Assign small bolt/screw meshes to `FastenerOne` through `FastenerFour`.
8. Move the four fastener components to the corners/positions where the cover is secured. Their transforms at BeginPlay are treated as the installed positions.
9. Adjust relative transforms so the part meshes occupy the same attachment location without z-fighting.
10. Set `ItemName` for the prop.

## Animated repair sequence

When the player completes the replacement stage using the in-world actor interaction (E), the sequence runs in three phases:

1. Four fasteners rotate and move outward from their installed positions.
2. The faulty component slides out of the housing.
3. The replacement component appears from its configured start offset and slides into place.

Tune these actor properties in the Details panel:

- `FastenerRemovalOffset`: local-space movement of the bolts as they are loosened.
- `FastenerUnscrewRotation`: local-space rotation applied to each bolt during removal.
- `FaultyPartRemovalOffset`: local-space movement of the old part as it is removed.
- `ReplacementPartStartOffset`: local-space starting offset for the new part.
- `PartReplacementDuration`: total duration in seconds for the full sequence.

The animation uses smooth interpolation and does not require animation assets. If a mesh is not assigned, the gameplay stage still advances, but that element has no visible geometry. On the final test and payout, the replacement mesh is hidden and the optional repaired mesh is shown. Starting a new order restores the fasteners and damaged part to their saved component transforms.

## Tool asset setup

The player character exposes separate editable static meshes for the inspection light, socket wrench, and multimeter. Assign all three in the character Blueprint defaults. The selected mesh is attached to the configured first-person hand socket when a compatible arms mesh/socket exists, or falls back to a camera-relative position.

## Current limitations

This is a lightweight visual prototype, not a physical repair simulation. Fasteners do not use physics, can be moved without individual click targets, and are animated together as one operation. There is no procedural damage, tool-to-bolt collision, hand IK, sound, or synchronization between separate repair targets. HUD-only repair actions do not trigger this actor's part animation; use the actor's interaction (E) to test it. Assign actual meshes and transforms in the editor. No Unreal build or editor validation has been run in this repository session.
