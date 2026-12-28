# Repair Loop Prototype

## Core loop

An accepted order must be completed on the repairable item in the workshop:

1. **Inspect** the damaged item with the inspection light.
2. **Remove four fasteners** individually with the socket wrench.
3. **Replace the faulty component**; the damaged part moves out and the replacement slides into place.
4. **Test** the repaired item with the multimeter.
5. Receive the job payout.

The job board accepts an order. The workbench is an in-world navigation/interaction point and does not advance repair progress. The HUD is limited to order acceptance, tool selection, upgrades and save/pause controls; it cannot bypass physical repair actions.

## Tool gating

- Stage 1 (inspection): Inspection Light.
- Stage 2 (fastener removal): Socket Wrench. Each of the four fastener mesh components must be hit directly by the interaction trace.
- Stage 3 (test): Multimeter.

Incorrect tools are rejected by the economy/repairable-item logic. All four fasteners must be removed before the repair stage advances and the replacement animation starts.

## Completion and payment

- The economy component does not pay until the third repair stage completes.
- Tool-quality and workshop-expansion bonuses are applied by the economy component.
- The active stage and four-fastener removal mask are saved with the active order.
- Removed bolts are restored when the repair target is next interacted with after loading. If the fourth-bolt save was written just before a forced shutdown, the next interaction safely advances to the replacement stage.

## Controls

- Accept an order at the job board or through the HUD.
- Select the inspection light and interact with the repairable item.
- Select the socket wrench and aim directly at each of the four fasteners; press **E** once per fastener.
- Select the multimeter and interact with the repairable item to test.
- Use the HUD to select tools, buy upgrades, save and pause.

## Prototype limitations

This is still a greybox gameplay prototype. Meshes, materials, component positions, collision, first-person arms, sockets and animation montages must be configured and tested in Unreal Editor. The default generated level uses primitive engine meshes. No final art/audio or packaged build is included.
