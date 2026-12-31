# Workshop Tycoon

A first-person workshop repair and management simulator prototype for Windows, built with Unreal Engine 5.

## Project status
**Uncompiled prototype / project bootstrap milestone.** The repository now includes a UE 5.4 project descriptor, game/editor targets, a default first-person GameMode, legacy input mappings, C++ gameplay scaffolding, and an Unreal Editor Python script that generates a greybox starter workshop. No Unreal build or runtime test has been completed. The greybox is temporary geometry, not finished art.

## Core loop
1. Accept a repair/work order.
2. Inspect the damaged item.
3. Remove fasteners with the correct tool.
4. Remove the faulty component, install a replacement and test it.
5. Earn in-game money and invest in tools/workshop upgrades.

## Repository layout
- `WorkshopTycoon.uproject` — Unreal project descriptor (EngineAssociation 5.4).
- `Config/` — default GameMode and first-person keyboard/mouse mappings.
- `Source/WorkshopTycoon/` — C++ gameplay module, game/editor targets and default GameMode.
- `Content/Python/generate_starter_workshop.py` — editor script for a primitive greybox level.
- `Scripts/build_windows.ps1` — Windows Development Editor build and Shipping package helper.
- `Scripts/validate_source_contracts.py` — lightweight static checks for repair-stage and save/persistence invariants.
- `.github/workflows/validate-workshop-tycoon.yml` — GitHub Actions static validation (not an Unreal compile).
- `docs/STEAM_RELEASE_PLAN.md` — gated Steam release checklist.
- `docs/STEAM_STORE_PAGE_DRAFT.md` — store copy draft; verify all claims against the final build.
- `docs/PUBLIC_LAUNCH_KIT.md` — truthful listing copy and release gates for free indie platforms.
- `docs/QA_CHECKLIST.md` — manual editor, repair, save/load and packaging test plan.
- `.mcp.json` — Firecrawl research MCP (OAuth/keyless) and Buildpixel cloud-build MCP for GitHub Copilot in VS Code.
- `docs/FIRECRAWL_MCP.md` — setup instructions, account sign-in, limits and safety/build gates for both MCP servers.
- Other `docs/` files — design, economy, repair, HUD, save and asset-pipeline notes.

## Bootstrap
1. Install Unreal Engine 5.4 and the matching C++ toolchain.
2. Clone this repository and open `WorkshopTycoon.uproject`.
3. Generate project files if prompted, then build the Development Editor target.
4. In Unreal Editor, enable the Python Editor Script Plugin if needed.
5. Run `Content/Python/generate_starter_workshop.py` from the editor Python console.
6. Open `/Game/Maps/Workshop`, inspect the generated greybox and test Play-in-Editor.

The script uses engine basic-shape meshes as placeholders. It does not create final models, materials, audio or animation assets.

## Important
The project has not been compiled, launched or packaged in this environment. The PowerShell build script is provided but has not been executed. Static source checks can catch selected regressions but do not validate C++ compilation or gameplay. A project descriptor and source code are not proof of a working game. See `docs/TECHNICAL_SETUP.md` and `docs/STEAM_RELEASE_PLAN.md` before treating any milestone as complete.

## Asset and budget policy
Use free tools and select SimReady assets individually. Check current license terms, attribution and redistribution rights for every shipped asset. Do not download the entire dataset up front.
