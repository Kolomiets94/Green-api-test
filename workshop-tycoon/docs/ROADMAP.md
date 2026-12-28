# Development Roadmap

A realistic solo schedule at 3–5 hours/day. Dates are estimates; quality and hardware constraints take priority.

## Phase 1 — foundation (Days 1–3)
- [ ] Confirm OS, CPU, GPU, RAM, and free disk space.
- [ ] Install a compatible Unreal Engine 5 version.
- [ ] Create a Blank C++ project named WorkshopTycoon.
- [ ] Add this repository's source scaffolding.
- [ ] Confirm a clean compile.

**Exit check:** project opens and compiles with no errors.

## Phase 2 — first playable (Days 4–14)
- [ ] First-person movement and camera.
- [ ] Interact trace and prompt.
- [ ] Workbench actor responds to interaction.
- [ ] Basic HUD shows interaction hint and money.
- [ ] One job can be started and completed.

**Exit check:** a player can walk to a workbench, interact, complete one job, and receive a reward.

## Phase 3 — core loop (Days 15–30)
- [ ] Job manager and objective states.
- [ ] 3 simple jobs.
- [ ] Currency and purchase interaction.
- [ ] One workshop upgrade.
- [ ] Basic save/load.

**Exit check:** a short repeatable play session has a clear goal and progression.

## Phase 4 — content (Days 31–60)
- [ ] Select and optimize 30–50 suitable assets.
- [ ] Build a compact workshop level.
- [ ] Add 10–20 interactive objects.
- [ ] Add 3–5 job variations.
- [ ] Add sound and onboarding.

**Exit check:** a new player can understand and complete the demo without developer guidance.

## Phase 5 — polish and validation (Days 61–90)
- [ ] Performance pass on target hardware.
- [ ] Fix critical bugs and save issues.
- [ ] Capture gameplay footage.
- [ ] Publish a free test build through an appropriate no-cost channel.
- [ ] Gather feedback and measure interest.

**Exit check:** stable demo, documented known issues, and evidence from external playtests.

## Release funding gate
Steam's standard app onboarding includes a recoupable Steam Direct fee per product. With a €0 starting budget, do not commit to a Steam release until the fee is funded. Validate the game with free channels and community feedback first.

## Weekly routine
- 60% implementation.
- 20% testing and bug fixing.
- 10% learning only what the current task requires.
- 10% notes, commits, and backups.

## Definition of done for every feature
- It compiles.
- It works in a clean test.
- It handles invalid/missing input safely.
- It has a short note explaining how to use it.
- It is committed to version control.
