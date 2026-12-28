# Repairable Item Visual States

## Actor

`AWorkshopRepairableItem` is a placeable interaction target that runs the same three-stage repair validation as the workbench. It has optional mesh components for:

- The base item.
- The faulty component.
- The replacement component.
- The repaired component.
- A text-render status label.

The actor looks up the interacting pawn's `UWorkshopEconomyComponent`, so it uses the selected tool and active order already managed by the prototype.

## Editor setup

1. Build the C++ project and open the Unreal Editor.
2. Place `WorkshopRepairableItem` in the test level.
3. Assign the main prop mesh to `ItemMesh`.
4. Assign a visibly damaged/faulty part mesh to `FaultyPartMesh`.
5. Assign a replacement part mesh to `ReplacementPartMesh`.
6. Optionally assign a clean final part mesh to `RepairedPartMesh`.
7. Adjust relative transforms so the three part meshes occupy the same attachment location without z-fighting.
8. Set `ItemName` for the prop.

## Animated replacement

When the player completes the replacement stage using the in-world actor interaction (E), the faulty mesh moves outward during the first half of the animation. The replacement mesh then appears from its configured start offset and slides into its installed position during the second half.

Tune these actor properties in the Details panel:

- `FaultyPartRemovalOffset`: local-space movement of the old part as it is removed.
- `ReplacementPartStartOffset`: local-space starting offset for the new part.
- `PartReplacementDuration`: total duration in seconds for both animation phases.

The animation uses simple smooth interpolation and does not require an animation asset. If a part mesh is not assigned, the gameplay stage still advances, but that part has no visible geometry. On the final test and payout, the replacement mesh is hidden and the optional repaired mesh is shown.

## Current limitations

This is a lightweight visual prototype, not a physical repair simulation. It does not procedurally damage meshes, simulate physics, animate fingers/tools, or synchronize separate repair targets. HUD-only repair actions do not trigger this actor's part animation; use the actor's interaction (E) to test it. Assign actual meshes in the editor. No Unreal build or editor validation has been run in this repository session.
