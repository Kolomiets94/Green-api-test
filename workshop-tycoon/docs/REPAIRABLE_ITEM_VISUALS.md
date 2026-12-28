# Repairable Item Visual States

## Actor

`AWorkshopRepairableItem` is a placeable interaction target that runs the same three-stage repair validation as the workbench. It has optional mesh components for:

- The base item.
- The faulty component (visible before inspection).
- The replacement component (visible after the replacement stage).
- The repaired component (visible after the final test).

A text-render status label provides feedback even before meshes are assigned. The actor looks up the interacting pawn's `UWorkshopEconomyComponent`, so it uses the selected tool and active order already managed by the prototype.

## Editor setup

1. Build the C++ project and open the Unreal Editor.
2. Place `WorkshopRepairableItem` in the test level.
3. Assign the main prop mesh to `ItemMesh`.
4. Assign a visibly damaged/faulty part mesh to `FaultyPartMesh`.
5. Assign a replacement part mesh to `ReplacementPartMesh`.
6. Optionally assign a clean final part mesh to `RepairedPartMesh`.
7. Adjust relative transforms so the three part meshes occupy the same attachment location without z-fighting.
8. Set `ItemName` for the prop.

The faulty mesh remains visible through inspection; the replacement mesh appears after the replacement stage; the repaired mesh appears after the final test and payout.

## Current limitations

This is a mesh-visibility state prototype, not a physical repair simulation. It does not create damage procedurally, animate hands/tools, attach a held tool to a socket, or synchronize visuals across multiple repair targets. HUD-only repair actions do not update this actor's visual state; use the actor's interaction (E) for the visual test. Assign actual meshes in the editor to see the part changes. No Unreal build or editor validation has been run in this repository session.
