# Jobs and economy prototype

The first gameplay loop is now represented in C++:

1. The player starts with **$100**.
2. Interact with an `AWorkshopJobBoard` to accept its configured job.
3. Interact with an `AWorkshopWorkbench` to complete the active job.
4. The configured reward is added to the player's balance.
5. The player can accept another job.

## Editor setup

1. Compile the host project as described in [TECHNICAL_SETUP.md](TECHNICAL_SETUP.md).
2. Open the `BP_WorkshopPlayer` Blueprint derived from `WorkshopPlayerCharacter`.
3. Add a `WorkshopEconomyComponent` component.
4. Place a `WorkshopJobBoard` actor and an `WorkshopWorkbench` actor in the level.
5. Assign visible meshes and collision to both actors. Their mesh collision must block the Visibility trace channel.
6. Ensure the player can aim at each actor and press E.

The job board defaults to **Repair a customer toolbox** for **$40**. Change the title and reward in the actor's Details panel. The player begins with $100; the workbench's old placeholder reward is no longer used.

## Current prototype boundaries

- One active job at a time; the same board job can be accepted repeatedly after completion.
- Cash and job state exist only in memory and reset when the game restarts.
- No task steps, quality scoring, materials, expenses, shop upgrades, save/load, or HUD yet.
- This code has been committed but not compiled or play-tested in Unreal Engine here.
