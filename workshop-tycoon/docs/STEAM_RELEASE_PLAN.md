# Steam Release Readiness Plan

Status: **NOT READY FOR SUBMISSION**. This document is a gated plan, not a claim that the game is complete.

## Verified repository state
- The repository contains Unreal Engine C++ source scaffolding and development notes.
- It does not currently contain a complete Unreal project descriptor (`.uproject`), a verified editor project, a packaged Windows build, or a tested set of production game assets.
- No build or gameplay test has been run in this environment.
- Do not submit a store page or build that describes unimplemented features as present.

## Release gates

### Gate 0 — project can be built
- [ ] Create/commit the host Unreal Engine 5 C++ project and `.uproject`.
- [ ] Choose and pin an exact UE5 minor version.
- [ ] Regenerate project files and compile Development Editor.
- [ ] Resolve all compiler errors and warnings that affect shipping.
- [ ] Add a reproducible Windows build script/configuration.
- [ ] Verify a clean checkout can be opened and built.

### Gate 1 — playable vertical slice
- [ ] First-person movement, camera, input, interaction prompt.
- [ ] One complete workshop level with collision, lighting, navigation-free play space.
- [ ] One complete repair job from acceptance through payout.
- [ ] Repair stages, tool gating, fastener interaction, part removal/replacement, test feedback work in-world.
- [ ] Job board, upgrades, cash, HUD, pause/exit, save/load work together.
- [ ] Missing mesh/animation references fail safely and do not crash.
- [ ] New-player onboarding and settings (audio, graphics, key bindings) are usable.

### Gate 2 — content and rights
- [ ] Select a coherent set of workshop assets; optimize meshes, textures, materials and collision.
- [ ] Record asset name, source URL, license/version, attribution and modifications in an asset register.
- [ ] Verify each NVIDIA SimReady asset's applicable license and redistribution rights before shipping.
- [ ] Create original or properly licensed sound effects, music, fonts, icons and UI art.
- [ ] No placeholder, unlicensed or misleading marketing imagery remains.

### Gate 3 — quality
- [ ] Define minimum/recommended PC requirements from actual profiling.
- [ ] Test on a clean Windows machine with no Unreal Editor installed.
- [ ] Test fresh install, launch, quit, save/load, resolution changes, input focus and controller behavior if advertised.
- [ ] Test corrupted/missing save, low disk space, missing assets and repeated job completion.
- [ ] Run a performance pass and fix crashes, blockers and progression softlocks.
- [ ] Run external playtests; document and fix critical feedback.
- [ ] Capture genuine gameplay screenshots and trailer footage from the tested build.

### Gate 4 — Steamworks onboarding and store
- [ ] Product owner completes Steamworks legal agreements, identity verification, tax and bank details.
- [ ] Product owner pays the Steam Direct fee (currently USD 100 or regional equivalent per app; not refundable, recoupable only after the stated revenue threshold).
- [ ] Create app, configure depots/packages/launch options and upload a real build through SteamPipe.
- [ ] Complete accurate store description, supported features/languages, system requirements, content survey, support contact and graphics.
- [ ] Submit store presence and build for Valve review; resolve review feedback.
- [ ] Publish Coming Soon page and satisfy the first-release waiting requirements.
- [ ] Product owner explicitly approves pricing and release date, then presses the final release controls.

## Steam-specific timing and cost notes
Valve currently documents a USD 100 Steam Direct fee (or regional equivalent) per product. It is not refundable; it can be recouped in a later payment after the product reaches at least USD 1,000 adjusted gross revenue under Valve's rules. Valve also documents a 21-day wait after paying the fee for first releases and a public Coming Soon page for at least two weeks. Identity/tax/bank onboarding and Valve's store/build review are separate steps. These requirements can change; re-check the official documentation before payment or submission.

## Non-negotiable release rule
Only claim features, languages, platforms, screenshots and system requirements that exist and work in the submitted build. Do not market concept art or planned features as gameplay.

## Current blocker summary
The next engineering priority is to establish a buildable Unreal project, then compile and test the existing source. Store copy is a draft only until the playable build validates the claims.
