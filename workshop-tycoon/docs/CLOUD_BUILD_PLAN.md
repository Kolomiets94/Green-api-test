# Workshop Tycoon — Cloud Build Plan

**Goal:** obtain the first real Unreal Engine 5.4 Windows build without relying on the developer's local PC.

## Current verified state

- Project target: Unreal Engine 5.4, Win64.
- The repository contains `Scripts/build_windows.ps1`, which preflights the engine, editor, generated workshop map and build tools, then compiles the Editor target and packages Win64 with UAT.
- The starter map generator is an Unreal Editor Python script. It has not yet been executed in an actual UE 5.4 editor.
- GitHub Actions currently validates source contracts and Python syntax only. It does not compile Unreal C++ or cook/package the game.
- The latest static validation run passed, but that is not a game build.

## Recommended route: hosted Unreal build service

Unreal Cloud documents a hosted workflow for Windows builds: connect a GitHub repository, select a supported engine version and Windows 64-bit platform, create a build preset, and download the resulting artifact. It can also report build checks back to GitHub.

Official setup: https://docs.unrealcloud.io/

Official pricing currently lists:
- Standard: USD $20 per seat/month.
- Includes 120 build minutes, 5 GB storage and one concurrent build.
- Additional compute: USD $0.08 per build minute; additional storage: USD $0.17/GB/month.
- Prices exclude tax and may change.

Before paying or connecting the repository, verify in the service's supported-engine-version selector that **Unreal Engine 5.4** is available. The public pricing page says a range of versions is supported but does not enumerate every version.

### Setup sequence

1. Create an Unreal Cloud account and organization using the owner's own account.
2. Create a project for Workshop Tycoon.
3. Connect only the intended GitHub repository and grant the narrowest available repository access.
4. Create a manual Windows 64-bit preset; select UE 5.4 only if it appears in the supported list.
5. Trigger one build manually first. Do not enable build-on-every-push until the first result is understood.
6. Inspect logs. Fix compile, UHT, cook or packaging errors in the repository.
7. Download the artifact and verify it contains a runnable Windows package.
8. Keep the release checklist incomplete until the packaged build is launched and gameplay QA is performed on Windows.

**Important:** this service is not free at its currently published Standard price. Do not subscribe or incur usage charges without the owner's explicit approval.

## Alternative: GitHub Actions self-hosted Windows runner

GitHub supports self-hosted runners, including cloud VMs. The runner machine must have Windows, the exact Unreal Engine version, Visual Studio C++ toolchain and Windows SDK installed.

This repository is public. GitHub warns that self-hosted runners are risky for public repositories because pull requests from forks can execute untrusted workflow code. Do not attach a powerful or credential-bearing self-hosted runner to a workflow that runs arbitrary pull-request code. If this route is chosen, use a locked-down private repository or a carefully restricted manual-only workflow and a disposable runner with no valuable secrets.

A self-hosted runner is free as GitHub software, but the Windows VM, engine installation, storage and maintenance are not free.

Official references:
- https://docs.github.com/en/actions/reference/runners/self-hosted-runners
- https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners

## No-new-spend fallback

Use an existing Windows machine that already has UE 5.4 installed, or finish installing the missing MSVC v143 x64/x86 C++ tools on the developer's current machine. Then run:

```powershell
.\Scripts\build_windows.ps1 -UnrealEngineRoot "C:\Program Files\Epic Games\UE_5.4" -Configuration Development
```

This fallback avoids a cloud subscription, but it does require access to that Windows machine and a working UE 5.4 installation.

## Release gate

A successful cloud job is only build evidence. It does not prove that the generated map is valid, the game is playable, saves work, or the package is safe to publish. The Windows package must be launched and the gameplay QA checklist completed before any public demo download is enabled.

## Decision

**Recommended:** first check UE 5.4 availability in Unreal Cloud's engine selector and review its USD $20/month entry plan. Proceed only after the owner explicitly approves the cost and repository connection. If the owner wants zero spend, use the existing Windows machine after completing the MSVC installation instead.
