# Manual QA Checklist

This checklist is for the first Unreal Engine 5.4 editor integration pass. It is not evidence that a test has passed. Record the engine version, machine, result, and any log output when executing it.

## Environment and startup

- [ ] Generate Visual Studio project files and compile `WorkshopTycoonEditor` for Win64 Development.
- [ ] Run `Content/Python/generate_starter_workshop.py` from the Unreal Editor Python console.
- [ ] Confirm `/Game/Maps/Workshop` exists, saves, and reopens without missing-class warnings.
- [ ] Confirm PlayerStart is above the floor and the player does not spawn inside geometry.
- [ ] Confirm WASD, mouse look, E, Tab, and Escape work as documented.
- [ ] Press 1, 2, and 3 during gameplay; confirm the inspection light, socket wrench, and multimeter are selected in order, the HUD updates, and the held-tool visual changes when its mesh is configured.
- [ ] Press Tab to show the cursor; confirm WASD, mouse look, and E no longer control the player or trigger world interactions while using HUD buttons. Press Tab again and confirm gameplay input returns.
- [ ] Enter cursor mode with Tab, pause and resume with Escape, and confirm the cursor is hidden and movement, mouse look, and E interaction all work again after resuming.
- [ ] Confirm missing optional arm meshes, tool meshes, sockets, and montages do not crash the game.

## Workshop lighting

- [ ] Generate the level and confirm the ambient skylight, directional key light, and workbench point light are present in the Outliner.
- [ ] Open the generated level in the editor and confirm the workshop floor, repair targets, and workbench are readable without severe overexposure or unlit areas.
- [ ] Confirm the workbench point light illuminates the repair area and does not leave the player spawn excessively bright or dark.
- [ ] Review the Output Log for light-component configuration warnings or errors.
- [ ] Confirm a failed required light spawn aborts generation with a clear error instead of saving a level with missing required lighting.

## Greybox geometry and decorative collision

- [ ] Walk into the workshop floor, walls, workbench, shelf, and tool cabinet; confirm structural geometry blocks movement as intended.
- [ ] Inspect the workbench from all sides; confirm both legs sit beneath the tabletop, meet its underside, and rest on the floor without visible gaps or protrusion through the floor.
- [ ] Approach the workbench, job board, and upgrade station from the player start; confirm each can be targeted with E from a natural standing position without clipping through structural meshes.
- [ ] Walk around and across the toolbox handle/latches, radio knobs/display/antenna, and desk-lamp base/arm/shade; confirm decorative props never block player movement.
- [ ] Aim the interaction trace through decorative details at each repair target; confirm decorations do not intercept interaction with the repairable item or its fasteners.
- [ ] Confirm the expanded workbench has room for all six targets without overlap, and each target is reachable from the normal standing position.
- [ ] Confirm coffee maker handle/spout/carafe, controller thumbsticks/buttons, and desk-fan base/stand/guard are visible and do not block interaction traces.
- [ ] Confirm the four fasteners remain individually targetable after decorative props are present.
- [ ] Stand at the front edge of the workbench and aim at each of the four bolts; confirm all are reachable within the 300 cm visibility trace and none are hidden behind the workbench body or tabletop.
- [ ] Inspect the generated level after saving and reopening; confirm all decorative details remain visible and structural collision is unchanged.

## Repair sequence and anti-bypass

- [ ] Accept one order; confirm a second order cannot be accepted while it is active.
- [ ] Complete orders for Toolbox, Radio, DeskLamp, CoffeeMaker, GameController, and DeskFan; confirm each offer has a matching spawned target and repairs independently.
- [ ] Attempt inspection with the socket wrench and multimeter; confirm both are rejected.
- [ ] Select the inspection light and interact with the repair target; confirm the stage advances once.
- [ ] Attempt replacement before removing fasteners; confirm the stage does not advance.
- [ ] Select the socket wrench and remove each of the four bolts individually.
- [ ] In a test-only runtime scenario, inject a negative fastener mask or bits outside the four supported fasteners; confirm fastener interaction is rejected and no progression is saved.
- [ ] In a test-only runtime scenario, inject a repair stage below zero or above the final actionable stage; confirm repair progression is rejected without payout or state changes.
- [ ] In a test-only runtime scenario, inject a non-zero fastener mask while the order is at inspection or testing stage; confirm progression is rejected, the order does not advance, and no payout occurs.
- [ ] In a test-only runtime scenario, inject a negative fastener mask or bits outside the four supported fasteners at any repair stage; confirm progression is rejected without changing the order or balance.
- [ ] Try clicking the same bolt twice; confirm the count does not increase twice.
- [ ] Try interacting with the main item mesh instead of a bolt while fasteners remain; confirm it cannot bypass bolt removal.
- [ ] During bolt removal, verify the item body and part meshes do not intercept visibility traces; at inspection and testing stages, verify the item body remains interactable.
- [ ] Verify faulty/replacement/repaired overlays and status text have no collision, and visible fasteners use query-only collision without blocking player movement.
- [ ] Remove all four bolts; confirm the replacement animation starts exactly once.
- [ ] Select the multimeter and test the item; confirm the order completes and pays exactly once.
- [ ] Try interacting again after completion; confirm no second payout is granted.

## Save/load and interrupted repair

- [ ] Save and reload with an active order before inspection.
- [ ] Save and reload after inspection but before removing any bolts.
- [ ] Remove one bolt, restart the game, and confirm that bolt remains removed.
- [ ] Remove three bolts, restart the game, and confirm only the remaining bolt can be removed.
- [ ] In a test save at replacement stage, set the persisted fastener mask to -1; reload and confirm all four fasteners are restored as not removed rather than treating the mask as 0x0F.
- [ ] In a test save at replacement stage, set bits outside the supported four-fastener mask; reload and confirm the corrupt mask is discarded and the player must remove all four fasteners again.
- [ ] Simulate a shutdown after the fourth bolt has been saved but before the stage transition; on reload, confirm the next interaction advances to replacement.
- [ ] Complete the job, restart, and confirm cash and upgrade levels persist.
- [ ] Confirm a completed order cannot be paid a second time after reload.

## Corrupt and legacy save recovery

- [ ] Load a legacy save with the old single-item completion flag set; confirm the Toolbox is treated as completed and the next available order is offered.
- [ ] Load a version-0 legacy save with an active order but no repair item ID; confirm it migrates to the Toolbox target.
- [ ] In a test copy only, load a version-1 save with an active order but no repair item ID; confirm the malformed order is discarded rather than assigned to the Toolbox, and unrelated balance/completed IDs remain intact.
- [ ] Load a version-1 save with the deprecated single-item completion flag set but no completed item IDs; confirm the stale legacy flag does not mark the Toolbox complete.
- [ ] Load a version-0 save with the legacy completion flag set; confirm the Toolbox is still migrated as completed.
- [ ] Load a save with an older supported format version; confirm its progress migrates and the next save writes the current format version.
- [ ] In a test copy only, set the save version higher than the current build; confirm the game reports the incompatibility and does not overwrite that save with starter progress on startup or exit.
- [ ] In a test copy only, replace the save contents with invalid data so the save slot exists but cannot be deserialized; confirm startup logs an error and does not write starter progress over the existing file.
- [ ] In a test copy only, place a different `USaveGame` subclass in the workshop save slot; confirm the class mismatch is logged and the existing save is not overwritten on startup or exit.
- [ ] Load a save containing duplicate completed repair IDs and an empty ID; confirm each valid completed target appears only once and the empty ID is ignored.
- [ ] Load a save marked as an active job with an empty job title; confirm no active order is restored, the repair stage and fastener mask reset, and the job board remains usable.
- [ ] In a test copy only, load a version-1 save with an active order whose repair stage is -1, 3, or greater; confirm the malformed active order is discarded rather than clamped into a stage that could skip repair steps, while balance and completed target IDs remain intact.
- [ ] In a test copy only, load a version-1 save with an active order whose reward is negative; confirm the malformed active order is discarded rather than silently converted into a zero-reward order, while balance and completed target IDs remain intact. Version-0 legacy reward normalization remains compatible.
- [ ] Load a version-0 legacy save with an out-of-range repair stage; confirm legacy compatibility normalization remains bounded to supported stages.
- [ ] Load a save with negative balance, reward, or invalid upgrade levels; confirm values are normalized to their supported non-negative ranges.
- [ ] Confirm recovery does not erase valid completed target IDs or a valid active order.
- [ ] In a test copy only, inject negative balance/reward values, out-of-range upgrade levels and repair stage, invalid fastener-mask bits, plus duplicate/empty completed IDs; save again and confirm the resulting save contains only normalized values and unique non-empty IDs.
- [ ] In a test copy only, force an inconsistent active-job record (missing item ID, empty title, negative reward, an ID already marked completed, an out-of-range repair stage, a negative/extra-bit fastener mask, or a non-zero mask outside replacement stage); confirm saving is rejected, the Output Log explains the inconsistency, and the existing save file is left unchanged.

## Multiple repair targets and sequential orders

- [ ] Confirm the starter workshop contains six distinct repair targets: Toolbox, Radio, Desk Lamp, Coffee Maker, Game Controller, and Desk Fan.
- [ ] Confirm all six repair targets sit fully on the workbench tabletop without hanging over either edge or intersecting one another.
- [ ] Confirm each repair target body rests on the tabletop without a visible floating gap; verify the radio antenna meets the body, the desk-lamp base and shade connect to the table and arm, the coffee-maker handle/spout/carafe are attached, the controller buttons and thumbsticks are visible, and the desk-fan stand and guard connect to the base.
- [ ] Accept the Toolbox order; confirm only the Toolbox accepts repair interactions and the Radio and Desk Lamp remain unavailable.
- [ ] Complete orders in sequence for all six targets; confirm the job board offers each remaining target once and previously repaired targets remain visibly repaired.
- [ ] Complete the Desk Fan order; confirm the board offers starting another order round instead of ending the job loop.
- [ ] Interact with the board after all three targets are completed; confirm the next round starts with the Toolbox and all three targets return to their damaged, repairable state.
- [ ] Complete an order in the second round; confirm its payout, upgrade bonuses, and repaired visual state work exactly as in the first round.
- [ ] Save and reload during a later round; confirm the active order and current round's completed target IDs persist, and the next offer remains correct.
- [ ] In a test-only runtime scenario, force saving to fail when starting a new round; confirm the completed target IDs are restored and no target becomes available prematurely.
- [ ] Configure the board with no valid offers; confirm it reports the configuration problem and does not clear completed repair IDs.
- [ ] Save and reload after completing one target but before accepting the next; confirm completed target IDs persist and the next offer is unchanged.
- [ ] Save and reload with an active order assigned to a non-Toolbox target; confirm the active target ID, repair stage, and fastener mask restore to that target only.
- [ ] Attempt to repair a different target while an order is active; confirm it cannot advance the active order or alter its fastener progress.
- [ ] In a test level, duplicate a repair item ID deliberately; confirm the team treats duplicate IDs as a content configuration error before release.
- [ ] Configure a job offer with an empty item ID, empty title, or negative reward; confirm the board skips it and logs a warning rather than accepting it.
- [ ] Configure two offers with the same item ID; confirm only the first valid offer is eligible and the duplicate is skipped with a warning.
- [ ] Confirm a zero-reward offer remains valid if deliberately configured, while negative rewards are rejected.

## Economy and UI

- [ ] Confirm the starter order reward and starting cash are correct.
- [ ] Accept an order and confirm the HUD displays its reward; during fastener removal, confirm the bolt counter updates from 0/4 through 4/4 and resets when the order stage advances.
- [ ] Confirm tool upgrade costs $150, expansion costs $300, and insufficient funds are rejected.
- [ ] Confirm both upgrade types stop at level 3.
- [ ] Confirm the store explains the tool kit as +15% order reward per level and the expansion bonus as +$10 per completed order per level; verify the HUD displays the accumulated current bonuses at levels 0 through 3.
- [ ] Attempt each upgrade with insufficient funds; confirm the HUD reports the exact shortfall. At level 3, confirm it reports the upgrade is maxed. After a successful purchase, confirm feedback states the new level and exact resulting bonus.
- [ ] Confirm Escape pauses/resumes and Tab toggles HUD interaction without leaving the cursor stuck.
- [ ] While the pause menu is open, press Escape; confirm the game resumes, the cursor is hidden, and movement/look input returns without clicking a button.
- [ ] Confirm save failures are visible in the Output Log and do not falsely report success.

### Economy boundary cases

- [ ] In a test save, set the balance just below the maximum supported integer and complete a job whose payout would exceed the limit; confirm the order remains active, no money is added, and a clear failure message is shown.
- [ ] Complete a job whose payout brings the balance exactly to the maximum supported integer; confirm the balance is correct and no overflow occurs.
- [ ] In a test-only scenario, attempt to complete an active order with a missing item ID, empty title, negative reward, negative balance, or an ID already listed as completed; confirm completion is rejected and no payout or progression change occurs.
- [ ] In a test-only runtime scenario, call `CompleteActiveJob()` directly with an active order whose repair stage is greater than 3; confirm it is rejected and no payout or progression change occurs.
- [ ] Call `CompleteActiveJob()` with rejected order states while pre-filling the output parameters with non-empty/non-zero values; confirm every failure returns an empty completed-job title and zero earned amount.
- [ ] Confirm reward quality and workshop expansion bonuses are rounded and added correctly at each supported upgrade level.
- [ ] Attempt an upgrade with insufficient funds; confirm neither the balance nor upgrade level changes.
- [ ] Attempt an upgrade with a zero or negative configured cost; confirm the purchase is rejected without changing state.
- [ ] Attempt to purchase an upgrade already at level 3; confirm no money is deducted.
- [ ] In a test-only runtime scenario, inject a negative upgrade level; confirm the purchase is rejected and neither balance nor level changes.
- [ ] Simulate a save failure during an upgrade purchase; confirm both balance and upgrade level roll back.
- [ ] Force save-object creation to fail in a test build; confirm the operation reports failure in the Output Log and does not claim the save succeeded.
- [ ] Force the platform save write to fail in a test build; confirm the Output Log identifies the save slot, the calling economy operation rolls back its in-memory changes, and no success feedback is shown.
- [ ] Confirm an inconsistent active order is rejected before a save object is allocated or the existing save slot is touched.
- [ ] Configure an upgrade station with a zero or negative price; confirm its prompt reports unavailable and interaction changes neither balance nor level.
- [ ] Set the balance near zero and configure a very large positive upgrade price; confirm the displayed shortfall is accurate and does not wrap to a negative number.

## Item-specific fault diagnosis

- [ ] Generate the starter workshop in Unreal Editor and confirm the six repair targets spawn without a Python tuple-unpacking error.
- [ ] Accept each order and confirm the matching target prompt shows its own suspected fault: bent toolbox latch, loose radio antenna connection, failed desk-lamp socket, clogged coffee-maker outlet, left game-controller stick drift, or worn desk-fan motor bearing.
- [ ] Confirm the target status text also shows the matching fault before inspection, then advances to the normal fastener-removal and test prompts after the repair stages progress.
- [ ] Save and reload with an active order; confirm the correct target still shows its configured fault description and repair progress.

## Packaging and release gate

- [ ] Build and cook a Win64 Shipping package with `Scripts/build_windows.ps1`.
- [ ] Launch the packaged game on a clean Windows machine without Unreal Editor installed.
- [ ] Test window/fullscreen, resolution, input, save/load, repair loop, and exit/relaunch.
- [ ] Capture a clean test run and resolve all blocking errors before preparing a Steam build.

## Known test boundary

GitHub Actions currently performs repository-level static checks only. It does not compile Unreal C++, run the Editor Python generator, perform Play-in-Editor tests, or package the game. Do not mark any checklist item complete without running it in Unreal Engine on Windows.
