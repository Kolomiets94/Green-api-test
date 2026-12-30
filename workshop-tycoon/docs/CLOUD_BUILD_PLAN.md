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

Official setup: https://docs.unrealcloud.io/\n\nOfficial Fab listing confirming UE 5.4 support: https://www.fab.com/listings/a08f100f-3be4-4240-9f96-b086fe8f7339\n\nOfficial editor plugin docs: https://docs.unrealcloud.io/editor-plugin

Official pricing currently lists:
- Standard: USD $20 per seat/month.
- Includes 120 build minutes, 5 GB storage and one concurrent build.
- Additional compute: USD $0.08 per build minute; additional storage: USD $0.17/GB/month.
- Prices exclude tax and may change.

**Compatibility is confirmed:** Unreal Cloud's official Fab listing explicitly includes UE 5.4, and its editor plugin documentation says UE 5.4+ is supported. Windows 64-bit is an available packaged-build target. This confirms the service is a viable technical match for this project's engine version.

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

**Recommended:** the technical compatibility check is complete: UE 5.4 and Win64 are supported. The remaining gate is the owner's explicit approval of the USD $20/month Standard subscription and GitHub repository connection. No account has been created, no repository has been connected, and no paid build has been started. If the owner wants zero spend, use the existing Windows machine after completing the MSVC installation instead.


## Zero-upfront-cost experiment: Microsoft Azure free account

The more promising temporary cloud option is the official Azure Free Account: Microsoft currently offers USD $200 credit for up to 30 days, and says the account is not charged unless the owner manually moves it to pay-as-you-go. The credit can be used to try services outside the monthly free list. This is a one-time promotional trial, not a permanent free build machine.

Official offer and billing safeguards: https://azure.microsoft.com/en-us/pricing/purchase-options/azure-account

Safe experiment:
1. Owner checks eligibility for a new Azure free account and completes Microsoft's own phone/payment-method verification. Do not send identity or payment details in ChatGPT.
2. Before creating a VM, estimate a Windows Server VM with enough memory (target at least 8 vCPU / 32 GB RAM), a large disk for UE 5.4 and build outputs, and any Windows licensing costs. Confirm the full estimate fits within the USD $200 credit and the trial's quotas/region capacity.
3. Create the VM only if the estimate is covered by the trial credit. Keep the account in Free Account status; do not click upgrade to pay-as-you-go. Set cost alerts as an extra warning, not as a guaranteed spending cap.
4. Install UE 5.4, Visual Studio 2022 C++ build tools and Windows SDK; clone this repository; run `Scripts/build_windows.ps1`.
5. Download the packaged build, then stop and delete the VM and disks. Confirm the Azure portal shows no pay-as-you-go conversion.

This route is conditional: eligibility, quotas, Windows image availability, regional capacity, and actual VM/disk costs must be checked before launch. If the required VM cannot be provisioned under the trial account or the estimate exceeds $200, stop rather than upgrade or incur charges.

**Important correction:** Google Cloud's current Free Trial account explicitly blocks creation of Windows Server VMs until billing is upgraded, so it is not a suitable no-charge route for this Windows build. See https://docs.cloud.google.com/free/docs/free-cloud-features.

## Truly no-new-account fallback

Use an existing Windows PC that already has UE 5.4 installed, or a trusted volunteer's Windows build machine. The project already contains a PowerShell build script. This avoids cloud charges, but requires the machine to have UE 5.4, MSVC v143 x64/x86 tools, and a Windows SDK. GitHub-hosted Windows runners are not a practical substitute for this UE build: the engine install/source build and packaging storage requirements exceed what should be assumed from a small default runner.
