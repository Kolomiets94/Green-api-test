# Workshop Tycoon — First Public Demo Milestone

Status: **PLANNING / NOT BUILD-VERIFIED**. This document defines the smallest honest public demo. It is not evidence that the game currently launches or is ready for distribution.

## Commercial objective

Get a real, testable Windows demo in front of players as soon as the core loop is stable. Do not spend more time expanding the order catalogue until the first playable build has passed the release gates below.

## Demo scope (keep it small)

The demo should contain:
- One workshop level with a clear player start and readable work areas.
- One complete repair loop: accept an order, inspect the fault, remove all four fasteners, replace the part, test, receive payment.
- At least three distinct repair targets with matching job-board offers.
- Cash, one meaningful upgrade, save/load, pause/resume and basic onboarding.
- A short in-game explanation of controls and the correct tool for each repair stage.

The six-target catalogue and repeatable order rounds may remain in the demo only if they work reliably in the packaged build. They are not reasons to delay the first integration test.

## Release gates — execute in order

### Gate A — first real editor build
- [ ] Open the project using Unreal Engine 5.4 on Windows.
- [ ] Generate IDE project files and compile `WorkshopTycoonEditor` (Win64 Development).
- [ ] Fix every compiler and Unreal Header Tool error.
- [ ] Run the Python workshop generator in the editor and save `/Game/Maps/Workshop`.
- [ ] Reopen the generated map and run Play-in-Editor.
- [ ] Confirm startup, movement, camera, interaction, HUD, pause and exit.
- [ ] Record the engine version, machine, build result and relevant logs.

**Pass evidence:** successful editor build plus a saved map that opens and enters PIE. Static GitHub checks do not satisfy this gate.

### Gate B — complete playable loop
- [ ] Complete one order from job acceptance through payout without developer intervention.
- [ ] Verify correct-tool gating and all four individually targetable fasteners.
- [ ] Verify replacement animation, test step and exactly-once payout.
- [ ] Verify cash and upgrade feedback, then save/reload.
- [ ] Verify no softlock when the player uses the wrong tool or interacts out of order.
- [ ] Test all demo targets and ensure each has a matching valid order.
- [ ] Fix all crashes, progression blockers and data-loss bugs.

**Pass evidence:** recorded playthrough and completed manual QA checklist on the actual editor build.

### Gate C — packaged Windows demo
- [ ] Run `Scripts/build_windows.ps1` on a Windows machine with UE 5.4 installed.
- [ ] Produce a Win64 Development package first; use logs to fix cook/package issues.
- [ ] Produce a Win64 Shipping package only after Development succeeds.
- [ ] Install and launch the package on a clean Windows PC without Unreal Editor.
- [ ] Test save/load, input, display mode, audio, exit and relaunch.
- [ ] Record tested PC specs and measured performance before publishing system requirements.

**Pass evidence:** installable package tested on a clean machine. A successful script syntax check is not a package build.

### Gate D — public demo and Steam presence
- [ ] Capture screenshots and trailer footage from the tested build only.
- [ ] Finalize store text to match the actual demo; remove any unimplemented feature claims.
- [ ] Confirm asset, font, sound and music licenses and redistribution rights.
- [ ] Complete Steamworks identity, tax and payout setup and the applicable Steam Direct process.
- [ ] Upload and test the actual depot/build, submit store assets for review, and publish only after approval.
- [ ] Set a price and release date only after reviewing scope, costs and playtest feedback.

## Not in the first demo

Defer multiplayer, controller support, achievements, cloud saves, extensive localization, a large item catalogue, advanced workshop expansion and production-grade animation unless required to fix a core blocker. Do not advertise them as available.

## Current known blockers

- The project has not yet been compiled against Unreal Engine 5.4.
- The editor-only Python generator has not yet been run in Unreal Editor; the generated `.umap` is not verified in the repository.
- The Windows build/package script has not been executed.
- There is no clean-machine packaged-build test or recorded gameplay playthrough.
- The current GitHub Actions workflow performs static source and Python syntax validation only; it does not compile Unreal C++ or package the game.
- Production-quality meshes, materials, animation, audio and final UI still need to be created or licensed and integrated.

## Working rule

Prioritize the earliest unmet gate. Do not add new gameplay systems while Gate A remains unverified, unless the change fixes a known build or startup blocker. Never describe the demo as ready until Gate C has passed.
