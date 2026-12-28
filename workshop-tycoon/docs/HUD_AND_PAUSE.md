# Native HUD and Pause Menu

The prototype creates its interface in C++ at runtime; no Widget Blueprint assets are required.

## HUD

- Top-left: current cash and active job (or a reminder to use the job board).
- Workshop Store: buy Precision Tool Kit for $150 or Workshop Expansion for $300.
- Upgrade levels are displayed and refresh while the game runs.

## Pause

Press `Escape` to pause or resume. The pause panel offers:
- Resume;
- Save and resume.

The game pauses through Unreal's global pause state. The mouse cursor is shown while the pause panel is open and hidden again on resume.

## Player setup

`AWorkshopPlayerCharacter` now owns both `UWorkshopInteractionComponent` and `UWorkshopEconomyComponent`. This is important because job boards, workbenches, upgrade stations, and the HUD look for the economy component on the interacting player.

The HUD is created automatically in the player's `BeginPlay`. The legacy input mapping still needs to be configured in Project Settings > Input as described in `PLAYER_CONTROLLER.md`; Escape is bound directly in C++.

## Prototype limits

The store buttons call the existing economy upgrade API with fixed prototype prices. There is not yet a full job selection list, confirmation dialog, settings screen, main menu, gamepad navigation, localization pass, or visual art pass. The interface is functional scaffolding and should be tested in the target Unreal Engine version before release.
