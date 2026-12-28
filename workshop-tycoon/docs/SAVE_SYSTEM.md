# Save System

## What is persisted

The first save-game implementation stores the player's:
- cash balance;
- active job title and reward (if a job is in progress);
- repair stage and a four-bit mask tracking which fasteners have been removed;
- Precision Tool Kit level;
- Workshop Expansion level.

The save slot is `WorkshopTycoon_Save01`, using Unreal's local SaveGame slot for user index `0`.

## Automatic saving

Progress is saved:
- after accepting a job;
- after each individual fastener is removed;
- after completing a job;
- after purchasing an upgrade;
- when the economy component ends play.

On startup, the economy component loads the slot. If no compatible save exists, it initializes the configured starting balance and creates an initial save.

## Blueprint / level setup

No additional save actor is required. Keep one `UWorkshopEconomyComponent` on the player character (or another persistent owner) and use its existing job and upgrade calls. The component exposes `SaveProgress` and `LoadProgress` as Blueprint-callable functions for manual save/load buttons if desired.

## Current limitations

- Saves are local to the machine and this slot; there is no cloud synchronization.
- The save stores progression data, not actor transforms, placed equipment, workshop layout, or world state. The four fasteners on the current repair target are restored from the saved mask.
- There is no save-slot menu, migration/versioning, or corruption-recovery UI yet.
- A forced process termination can occur before the end-play backup save; important gameplay actions are saved immediately.
