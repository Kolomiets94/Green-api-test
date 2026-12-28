# Workshop Tycoon — Game Design Brief

## High concept
A first-person workshop simulator with light tycoon progression. The player starts with a small, poorly equipped garage, completes simple jobs, earns money, and reinvests it into tools and workshop upgrades.

## Design pillars
1. **Hands-on work:** interact with objects directly rather than managing everything through menus.
2. **Readable progression:** every completed job moves the player toward a better-equipped workshop.
3. **Small, polished scope:** one satisfying workshop loop before adding more rooms or job types.
4. **Grounded presentation:** realistic-looking spaces built from optimized, legally usable assets.

## Target
- Platform: Windows PC.
- Engine: Unreal Engine 5.
- Camera: first-person.
- Input: keyboard and mouse.
- Initial audience: fans of simulation, repair, and management games.

## Core loop
Accept job → locate required station/object → interact → complete task → receive reward → buy an upgrade → unlock a more valuable job.

## MVP features (priority order)
### P0 — required for first playable
- First-person player movement and camera.
- Interaction trace from camera.
- Interface prompt for an interactable object.
- A workbench actor that can be used.
- A simple job state: available, in progress, completed.
- Reward currency displayed in a basic HUD.

### P1 — required for public demo
- 3–5 job variations.
- At least 10 interactive props.
- One upgrade purchase.
- Save/load of money and progression.
- Audio feedback and basic settings.
- Tutorial prompts.

### P2 — only after feedback
- Employees.
- Multiple rooms/workshops.
- Advanced repair minigames.
- Supply chain and stock management.
- Additional business locations.

## First job proposal
**Clean and prepare a workbench**
- Job title: "Prepare the workbench".
- Objective: interact with the marked workbench.
- Completion: award a small cash reward and unlock the equipment purchase tutorial.
- This is intentionally a placeholder job to validate the interaction and reward loop before building complex repair simulation.

## Economy principles
- Rewards should be understandable and proportional to task effort.
- Early upgrades should be affordable after a small number of jobs.
- Avoid pay-to-win systems; the intended PC business model is a one-time premium game.
- All prices and rewards remain subject to playtesting.

## Art direction
- Realistic but optimized industrial garage.
- Warm practical lighting, readable work surfaces, clear silhouettes.
- Use SimReady assets as source material only after checking mesh complexity, scale, materials, collision, and license/attribution data.

## Non-goals for MVP
- Open world.
- Multiplayer.
- Vehicles with complex driving simulation.
- Procedural factory systems.
- Paid asset packs or paid plugins.
