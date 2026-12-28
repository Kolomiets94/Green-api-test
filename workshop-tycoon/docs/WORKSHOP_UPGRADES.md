# Workshop upgrades prototype

The player can now buy two upgrade tracks from an interactable upgrade station. Upgrades persist for the current play session and affect job payouts.

## Upgrade tracks

| Upgrade | Default station price | Effect per level | Maximum |
|---|---:|---|---:|
| Precision Tool Kit | $150 | +15% to completed job reward | 3 |
| Workshop Expansion | $150 | +$10 to each completed job | 3 |

Both station types can be configured independently in the Unreal Editor. Place two `WorkshopUpgradeStation` actors in the level, select their Upgrade Type, set their display name and price, and assign meshes whose collision blocks the Visibility trace channel.

## Setup

1. Compile the C++ host project.
2. Ensure the player Blueprint has a `WorkshopEconomyComponent`.
3. Place two upgrade stations near the workbench.
4. Configure one as **Precision Tool Kit** and the other as **Workshop Expansion**.
5. Aim at a station and press E to purchase. The component checks affordability and caps each track at level 3.
6. Complete jobs at the workbench to see the improved payout.

The starting balance remains $100 and the starter job reward remains $40. At default prices, the player must complete jobs before buying the first upgrade.

## Current limitations

- Upgrade levels and cash reset when the game restarts.
- Stations currently charge a fixed price per level; prices do not scale automatically.
- The expansion is represented as a flat job payout bonus, not a physical room expansion yet.
- There is no upgrade menu, confirmation dialog, HUD, save system, or asset animation.
- These source changes are committed but have not been compiled or play-tested in Unreal Engine here.
