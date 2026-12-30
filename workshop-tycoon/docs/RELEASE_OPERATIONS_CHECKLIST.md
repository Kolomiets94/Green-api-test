# Workshop Tycoon — Release Operations Checklist

**Status: PRE-RELEASE. No verified Windows package or public download is available yet.**

This is an operational gate for the first public demo on itch.io and Game Jolt. A checked box must mean the step was actually completed and evidence exists; source code or GitHub static CI alone is not enough.

## 1. Release identity

- [ ] Confirm product title and spelling: Workshop Tycoon.
- [ ] Assign a version number (suggested first public demo: 0.1.0).
- [ ] Set a release date only after the package passes QA.
- [ ] Prepare release notes describing only tested features.
- [ ] Choose a support/contact route.
- [ ] Confirm the public repository URL and project ownership.

## 2. Asset provenance and licensing register

Create one row for every third-party or generated asset included in the shipped build or promotional media. Keep license snapshots and evidence in a project archive. Do not commit credentials, private receipts or confidential documents to the public repository.

| Asset / file | Creator / source URL | License / terms | Attribution required? | Redistribution allowed? | Evidence saved? |
|---|---|---|---|---|---|
| Example: placeholder mesh | Unreal Engine basic shapes | Verify current Unreal Engine terms | Verify | Verify | No |

Before release:
- [ ] Audit meshes, textures, materials, fonts, icons, sound effects, music, voice, plugins and code snippets.
- [ ] Confirm the license permits use in a distributed game build.
- [ ] Confirm redistribution and modification rights for each asset.
- [ ] Add required credits and attribution to the game or listing.
- [ ] Replace assets with unclear provenance or incompatible terms.
- [ ] Confirm generated promotional art is not presented as a gameplay screenshot.
- [ ] Keep a dated record of applicable license terms.

## 3. Windows build evidence

- [ ] Unreal Engine 5.4 installed on the build machine.
- [ ] Matching Visual Studio C++ toolchain and Windows SDK installed.
- [ ] WorkshopTycoon.uproject opens without missing-module or plugin errors.
- [ ] Development Editor target compiles successfully.
- [ ] Content/Python/generate_starter_workshop.py runs in Unreal Editor.
- [ ] /Game/Maps/Workshop is generated, saved and opens after restarting the editor.
- [ ] Play-in-Editor test completes the repair loop.
- [ ] Win64 Shipping package completes without errors.
- [ ] Package launches on a Windows machine without Unreal Editor installed.
- [ ] Record build date, engine version, target configuration and package checksum.

A GitHub Actions static validation pass is not evidence that any of these build steps passed.

## 4. Minimum gameplay QA

- [ ] Player can move, look around and interact using documented controls.
- [ ] Repair orders can be accepted and completed.
- [ ] Required tools correctly gate inspection, fastener removal and testing.
- [ ] Each fastener can be targeted and removed independently.
- [ ] Repair stages advance in the intended order.
- [ ] Successful repair pays the expected reward exactly once.
- [ ] Upgrade purchase and insufficient-funds cases behave correctly.
- [ ] Save, restart and load preserve expected progress.
- [ ] Invalid or damaged save data does not crash the game or grant unintended rewards.
- [ ] Pause, resume and clean exit work.
- [ ] No blocking collision, missing asset, persistent debug text or fatal runtime error remains.
- [ ] A new player can understand the first order without developer instructions.

Record failures and retest after fixes. Do not advertise a feature that has not passed this checklist.

## 5. Package hygiene

- [ ] Remove editor-only files and unnecessary intermediate/build artifacts from the upload.
- [ ] Confirm no API keys, passwords, private URLs, local paths or personal data are bundled.
- [ ] Confirm the executable and required runtime files are present.
- [ ] Include a short README with controls, requirements and known limitations.
- [ ] Scan the final archive with current endpoint security software.
- [ ] Extract and launch the exact archive intended for upload.
- [ ] Calculate and record SHA-256 for the final archive.
- [ ] Keep an untouched backup of the exact uploaded package.

## 6. Store-page media

- [ ] Capture at least five screenshots from the tested packaged game.
- [ ] Capture workshop overview, repair target, tool interaction, order UI and progression/upgrade screen.
- [ ] Capture trailer footage from the actual game build.
- [ ] Prepare square icon and wide cover art; check readability at thumbnail size.
- [ ] Label concept art clearly if used; never imply it is in-game footage.
- [ ] Check image rights, fonts and text legibility.
- [ ] Verify every store-page feature, language and platform claim against the tested build.

## 7. Upload and post-upload verification

- [ ] Sign in to the platform using the owner's own account and complete its current onboarding.
- [ ] Create the project page and enter reviewed copy from PUBLIC_LAUNCH_KIT.md.
- [ ] Set download visibility and pricing intentionally; do not enable a download before QA passes.
- [ ] Upload the exact tested archive and verify its filename and checksum.
- [ ] Preview the page on desktop and mobile layouts.
- [ ] Test the public download from a clean browser session.
- [ ] Confirm the downloaded archive extracts and launches.
- [ ] Publish only after all release gates above are complete.
- [ ] Record the public page URL and release date after publication.

## 8. First-demo known limitations to disclose

Update this list to match the actual build:
- Prototype scope and placeholder/greybox art, if still present.
- Supported platform and minimum system requirements, once measured.
- Known bugs and incomplete mechanics.
- Supported language(s), based on tested in-game localization.
- Save compatibility expectations between demo versions.

## Release decision

**Do not publish a playable download until sections 3, 4 and 5 are complete.** Section 6 must be complete before presenting the page as a finished demo listing. If a gate cannot be verified, leave it unchecked and describe the limitation honestly.
