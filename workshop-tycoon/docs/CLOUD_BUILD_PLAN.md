# Workshop Tycoon — Cloud Build Plan

**Goal:** obtain the first real Unreal Engine 5.4 Windows build without relying on the developer's local PC.

## Current verified state

- Project target: Unreal Engine 5.4, Win64.
- The repository contains `Scripts/check_windows_build_environment.ps1`, which checks UE 5.4, MSVC x64, Windows SDK, the generated map and available disk space; it writes a JSON preflight report and can optionally start the build.
- `Scripts/build_windows.ps1` then compiles the Editor target and packages Win64 with UAT.
- The starter map generator is an Unreal Editor Python script. It has not yet been executed in an actual UE 5.4 editor.
- GitHub Actions currently validates source contracts and Python syntax only. It does not compile Unreal C++ or cook/package the game.
- The latest static validation run passed, but that is not a game build.

## Verified GitHub-hosted Windows runner experiment

A diagnostic workflow was run on GitHub's `windows-2022` hosted runner. The completed run reported:

| Check | Observed result |
|---|---|
| Operating system | Windows Server 2022 |
| Free C: disk space | 79.5 GB |
| Visual Studio | Visual Studio 2022 Enterprise present |
| Unreal Engine 5.4 | Not installed in the checked standard locations |
| MSVC compiler on PATH | Not available |
| Preflight | Not suitable for UE build without additional provisioning |

Run: https://github.com/Kolomiets94/Green-api-test/actions/runs/52925198893

The diagnostic itself completed successfully; this means the environment inspection script ran, **not** that Unreal was built. The runner has enough reported free disk space for some tasks, but it does not have the engine or a usable MSVC compiler in its current environment. No engine download or installation was attempted. Therefore the standard free hosted runner is not presently a build solution.

## Unreal Engine container route evaluated

Epic's official container documentation confirms that prebuilt development images include the Unreal Editor and build tools, but the official development images currently provided are Linux images (`dev` and `dev-slim`). Epic's documented known limitations explicitly state that Windows development images are not included because of technical and legal limitations.

Official references:
- https://dev.epicgames.com/documentation/unreal-engine/overview-of-containers-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/known-limitations-of-containers-in-unreal-engine

**Decision for this project:** the Linux development image is not a drop-in route to the required Win64 package. It could be explored later for a Linux build or some cross-platform source checks, but it does not supply the Windows editor/toolchain required by the existing Win64 packaging script. I will not quietly change the release target to Linux or claim a Linux container can produce the Windows build.

## Recommended route: hosted Unreal build service

Unreal Cloud documents a hosted workflow for Windows builds: connect a GitHub repository, select a supported engine version and Windows 64-bit platform, create a build preset, and download the resulting artifact. It can also report build checks back to GitHub.

Official setup: https://docs.unrealcloud.io/

Official Fab listing confirming UE 5.4 support: https://www.fab.com/listings/a08f100f-3be4-4240-9f96-b086fe8f7339

Official editor plugin docs: https://docs.unrealcloud.io/editor-plugin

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
.\Scripts\check_windows_build_environment.ps1 -UnrealEngineRoot "C:\Program Files\Epic Games\UE_5.4"
# If every check passes, run the actual compile/package step:
.\Scripts\check_windows_build_environment.ps1 -UnrealEngineRoot "C:\Program Files\Epic Games\UE_5.4" -RunBuild
```

This fallback avoids a cloud subscription, but it does require access to that Windows machine and a working UE 5.4 installation.

## Release gate

A successful cloud job is only build evidence. It does not prove that the generated map is valid, the game is playable, saves work, or the package is safe to publish. The Windows package must be launched and the gameplay QA checklist completed before any public demo download is enabled.

## Decision

**Recommended:** the technical compatibility check is complete: UE 5.4 and Win64 are supported. The remaining gate is the owner's explicit approval of the USD $20/month Standard subscription and GitHub repository connection. No account has been created, no repository has been connected, and no paid build has been started. If the owner wants zero spend, use the existing Windows machine after completing the MSVC installation instead.

## Zero-upfront-cost experiment: Microsoft Azure free account

The official Azure Free Account currently provides USD $200 credit for 30 days to eligible new customers. Microsoft states that it does not charge the payment card unless the owner manually upgrades to pay-as-you-go; when the credit expires or the 30 days end, the account and services are disabled if the owner does not upgrade. A temporary USD $1 authorization may appear during verification and should be released. The credit can be used for Azure services but not third-party Marketplace purchases.

Official offer and safeguards: https://azure.microsoft.com/en-us/pricing/purchase-options/azure-account

Official free-account resource details: https://learn.microsoft.com/en-us/azure/cost-management-billing/manage/create-free-services

The monthly free Windows VM allowance is only the small B1S class (750 hours/month), which is not suitable for Unreal Engine. The $200 trial credit may be used for a larger Azure VM, but capacity, regional quota, image availability, Windows licensing, disks, and outbound transfer all need to be priced and confirmed in the portal before deployment. Do not assume a VM with adequate Unreal build resources will fit the credit without checking the actual estimate.

Safe procedure:
1. Owner checks eligibility for a new Azure free account and completes Microsoft's own phone/payment-method verification. Do not send identity or payment details in ChatGPT.
2. In Azure Pricing Calculator / portal, estimate a Windows VM with enough memory and CPU for UE 5.4, a large disk, Windows licensing, and the expected runtime. Confirm the full amount is below the available credit and the VM image is actually offered in the selected region.
3. Keep the account as **Free Account**. Do not upgrade to pay-as-you-go. If the required VM cannot be created under the trial subscription, stop; do not upgrade or create a paid alternative.
4. Only after confirming the estimate, create the VM. Install UE 5.4 and Visual Studio 2022 C++ tools/Windows SDK; clone this repository; run `Scripts/build_windows.ps1`.
5. Download the package and delete the VM, disks, public IP, and any other created resources. Verify in Cost Management that no pay-as-you-go conversion occurred.

This is a conditional, one-off trial, not a permanent free build server. The $200 credit expires after 30 days, and all trial services are disabled if the owner does not upgrade. A budget alert is only a notification, not a hard spending cap; the stronger protection is to stay on the Free Account and never manually upgrade.

**Important:** Google Cloud's free trial is not a suitable alternative here: its free trial terms restrict Windows Server VM creation until billing is upgraded. See https://docs.cloud.google.com/free/docs/free-cloud-features.

## Truly no-new-account fallback

Use an existing Windows PC that already has UE 5.4 installed, or a trusted volunteer's Windows build machine. The project already contains a PowerShell build script. This avoids cloud charges, but requires the machine to have UE 5.4, MSVC v143 x64/x86 tools, and a Windows SDK. GitHub-hosted Windows runners are not a practical substitute for this UE build: the diagnostic above confirms that the current standard image does not include Unreal Engine 5.4 or an MSVC compiler available on PATH.
