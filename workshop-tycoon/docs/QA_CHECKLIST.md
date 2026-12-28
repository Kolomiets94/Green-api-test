# Manual QA Checklist

This checklist is for the first Unreal Engine 5.4 editor integration pass. It is not evidence that a test has passed. Record the engine version, machine, result, and any log output when executing it.

## Environment and startup

- [ ] Generate Visual Studio project files and compile `WorkshopTycoonEditor` for Win64 Development.
- [ ] Run `Content/Python/generate_starter_workshop.py` from the Unreal Editor Python console.
- [ ] Confirm `/Game/Maps/Workshop` exists, saves, and reopens without missing-class warnings.
- [ ] Confirm PlayerStart is above the floor and the player does not spawn inside geometry.
- [ ] Confirm WASD, mouse look, E, Tab, and Escape work as documented.
- [ ] Confirm missing optional arm meshes, tool meshes, sockets, and montages do not crash the game.

## Repair sequence and anti-bypass

- [ ] Accept one order; confirm a second order cannot be accepted while it is active.
- [ ] Attempt inspection with the socket wrench and multimeter; confirm both are rejected.
- [ ] Select the inspection light and interact with the repair target; confirm the stage advances once.
- [ ] Attempt replacement before removing fasteners; confirm the stage does not advance.
- [ ] Select the socket wrench and remove each of the four bolts individually.
- [ ] Try clicking the same bolt twice; confirm the count does not increase twice.
- [ ] Try interacting with the main item mesh instead of a bolt while fasteners remain; confirm it cannot bypass bolt removal.
- [ ] Remove all four bolts; confirm the replacement animation starts exactly once.
- [ ] Select the multimeter and test the item; confirm the order completes and pays exactly once.
- [ ] Try interacting again after completion; confirm no second payout is granted.

## Save/load and interrupted repair

- [ ] Save and reload with an active order before inspection.
- [ ] Save and reload after inspection but before removing any bolts.
- [ ] Remove one bolt, restart the game, and confirm that bolt remains removed.
- [ ] Remove three bolts, restart the game, and confirm only the remaining bolt can be removed.
- [ ] Simulate a shutdown after the fourth bolt has been saved but before the stage transition; on reload, confirm the next interaction advances to replacement.
- [ ] Complete the job, restart, and confirm cash and upgrade levels persist.
- [ ] Confirm a completed order cannot be paid a second time after reload.

## Economy and UI

- [ ] Confirm the starter order reward and starting cash are correct.
- [ ] Confirm tool upgrade costs $150, expansion costs $300, and insufficient funds are rejected.
- [ ] Confirm both upgrade types stop at level 3.
- [ ] Confirm Escape pauses/resumes and Tab toggles HUD interaction without leaving the cursor stuck.
- [ ] Confirm save failures are visible in the Output Log and do not falsely report success.

## Packaging and release gate

- [ ] Build and cook a Win64 Shipping package with `Scripts/build_windows.ps1`.
- [ ] Launch the packaged game on a clean Windows machine without Unreal Editor installed.
- [ ] Test window/fullscreen, resolution, input, save/load, repair loop, and exit/relaunch.
- [ ] Capture a clean test run and resolve all blocking errors before preparing a Steam build.

## Known test boundary

GitHub Actions currently performs repository-level static checks only. It does not compile Unreal C++, run the Editor Python generator, perform Play-in-Editor tests, or package the game. Do not mark any checklist item complete without running it in Unreal Engine on Windows.
