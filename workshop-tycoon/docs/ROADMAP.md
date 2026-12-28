# Development Roadmap

A staged solo-development plan. Time estimates are targets, not promises; build quality and hardware constraints take priority.

## Phase 1 — project bootstrap
- [x] Commit a UE 5.4 project descriptor and Game/Editor targets.
- [x] Add a default first-person GameMode and keyboard/mouse input mappings.
- [x] Add an Unreal Editor Python script for a primitive workshop blockout.
- [ ] Compile Development Editor against UE 5.4.
- [ ] Run the blockout generator and verify Play-in-Editor.
- [ ] Resolve all compiler, UHT and runtime errors.

**Exit check:** clean checkout opens in UE 5.4, compiles, and starts the generated blockout map.

## Phase 2 — first playable
- [ ] Verify first-person movement, camera, input and interaction prompts.
- [ ] Verify workbench, job board, repairable item and upgrade station interactions.
- [ ] Complete one full repair job in-world, including fasteners and correct tool selection.
- [ ] Verify payout, HUD, pause menu, upgrade and save/load.
- [ ] Add a short onboarding/tutorial and basic settings.

**Exit check:** a new player can start and complete one order without developer guidance.

## Phase 3 — content and progression
- [ ] Create a coherent workshop layout and replace all blockout geometry.
- [ ] Add 3–5 job variations and several repairable objects.
- [ ] Add workshop expansion visuals and meaningful progression.
- [ ] Add sound effects, music, UI feedback and accessibility options.
- [ ] Profile performance and optimize assets.

**Exit check:** a short session has variety, clear goals and repeatable progression.

## Phase 4 — validation
- [ ] Test on target Windows hardware and a clean machine.
- [ ] Fix critical bugs, save issues, softlocks and performance bottlenecks.
- [ ] Run external playtests and incorporate feedback.
- [ ] Capture genuine gameplay footage and screenshots.
- [ ] Produce a signed-off Windows Shipping build.

**Exit check:** stable packaged demo with documented system requirements and known issues.

## Phase 5 — release
- [ ] Complete Steamworks identity, tax and banking onboarding.
- [ ] Fund the Steam Direct fee.
- [ ] Upload and validate the build through SteamPipe.
- [ ] Submit store assets, content survey and build for Valve review.
- [ ] Publish Coming Soon page and meet applicable waiting periods.
- [ ] Approve final price, release date and publish action.

## Zero-budget constraint
With €0 starting capital, the Steam Direct fee and any required business costs are a release gate. Continue development and free playtesting first; do not assume future sales will fund the initial submission.

## Definition of done
A feature is done only when it compiles, works in a clean test, handles invalid/missing input safely, has setup notes and is committed. A source-code commit alone is not proof of a working feature.
