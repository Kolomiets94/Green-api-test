# First-person controller setup

The C++ player class now provides basic first-person movement, mouse look, and the E-key interaction trace.

## 1. Compile the host project

Follow [TECHNICAL_SETUP.md](TECHNICAL_SETUP.md) to create the Unreal Engine 5 C++ host project and copy the `Source/WorkshopTycoon` module into it. Regenerate project files and compile from the Unreal Editor or IDE.

## 2. Configure legacy input mappings

This prototype deliberately uses Unreal's built-in input bindings so it can be tested without creating Input Action and Input Mapping Context assets.

Open **Edit → Project Settings → Engine → Input** and add:

| Mapping | Key | Scale |
|---|---|---:|
| Axis: MoveForward | W | 1 |
| Axis: MoveForward | S | -1 |
| Axis: MoveRight | D | 1 |
| Axis: MoveRight | A | -1 |
| Axis: Turn | Mouse X | 1 |
| Axis: LookUp | Mouse Y | -1 |
| Action: Interact | E | — |

The negative Mouse Y scale makes moving the mouse upward look upward on the default setup. Adjust to taste.

## 3. Create a Blueprint player

1. In the Content Browser, create a Blueprint Class based on `WorkshopPlayerCharacter`.
2. Name it `BP_WorkshopPlayer`.
3. Add a visible first-person body/arms later; the current camera is intentionally minimal.
4. Place a `WorkshopWorkbench` actor in the level.

## 4. Set the game mode

Create a GameMode Blueprint, set its Default Pawn Class to `BP_WorkshopPlayer`, then assign it in **World Settings → GameMode Override** or Project Settings → Maps & Modes.

Set the level's Player Start facing the workbench. Press Play:
- WASD moves the character.
- Mouse controls the view.
- Aim at the workbench and press E to invoke its interaction interface.

## Current limitations

- The interaction prompt is exposed as `GetCurrentPrompt()`, but no HUD widget displays it yet.
- The workbench's reward is currently a debug placeholder, not a persistent economy.
- There is no sprint, crouch, footstep audio, collision polish, save system, or production-ready input rebinding.
- This is source scaffolding; it has not been compiled or play-tested against a local Unreal Engine installation in this environment.
