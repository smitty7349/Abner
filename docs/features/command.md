# Command guide

## Upgrade a squad

Drag a box around a mixed force and click **Commands** or press **End**. Click **Main battle tank** on the left to keep just the tanks in that box. The number beside the name counts tanks in your selection. **All** includes tanks elsewhere on the map. **Back to group** returns to the original deployed survivors. A double-click on a unit also selects that type across the battlefield.

- **Ctrl+U** upgrades the selected building or the selected members of a single unit type. **Ctrl+Shift+U** upgrades that type across the map. Each press advances eligible targets one tier. Unpaid upgrades wait for resources. Cancel pending orders to stop them.
- Tier 2 requires HQ tier 2. Tier 3 needs HQ tier 3 and an active Tech Core. For the HQ's own upgrades, only the Tech Core requirement applies. A **Turret** becomes a **Medium turret**, then a **Heavy turret** with 150% base damage.
- Mobile upgrades cost 40% then 80% of the unit price, rounded up to five metal. Career also charges 2 then 4 crystals, or 5 then 10 for a flagship. Every step adds 10% of base HP, restores full HP and preserves shield charge.
- Each step adds 8% of base damage for armed units. Engineers gain 12% work and repair speed, dropships gain 12% flight speed and shield carriers gain 20% capacity and one radius unit. Pending upgrades wait while a unit is aboard. New units always start at tier 1.

These upgrades last for the current battle. [Commander skills](career.md) persist between battles.

## Build an airstrip and a vehicle reserve

1. Press **H**, then **1** to train a hover engineer. Press **Esc** to leave the production shortcuts.
2. Once the engineer arrives, press **E → B → 5** for an **Airfield**. Click the location you want, or press **Enter** to pick a nearby legal site. Repeat **Enter** for more. Press **Esc** when finished.
3. Press **E → B → 9** and place a **Forward depot** on land. This is also your vehicle barracks. A floating depot provides repairs only.
4. Bring idle, unpaired tanks, flak trucks or artillery into the depot's service ring. Select the depot and press **J** to shelter them. They repair inside and still use power. **U** deploys the entire reserve. A destroyed depot releases its occupants. Empty the depot before moving it.
5. Each land depot holds **4**, **6** or **8** vehicles at tiers 1, 2 and 3. Use **Ctrl+U** to upgrade the selected structure or **Ctrl+Shift+U** for eligible structures of that type. A land factory trains new vehicles. A depot holds existing ones.

## Construction and production

While the engineer build menu is open, the number row follows the same order as the buttons.

| Key | Structure | Key | Structure |
| --- | --- | --- | --- |
| 1 | Extractor | 7 | Radar and sonar |
| 2 | Power reactor | 8 | Jammer |
| 3 | Land factory | 9 | Forward depot |
| 4 | Naval yard | 0 | Turret |
| 5 | Airfield | − | Flak battery |
| 6 | Tech Core | = | Base shield |

**Ctrl+B** opens Auto build for an engineer. **H**, **Z**, **C** and **V** find the HQ, land factory, naval yard and airfield. Pick a numbered recipe. Hold **Shift** while picking a regular unit for five copies. **Backspace** cancels a job. Press **Esc** before using the numbers to recall armies.

### Extractor shortcuts

| Selection | Keys | Result |
| --- | --- | --- |
| Hover engineer | **B**, **1**, **Enter** | Order one extractor nearest the engineer. |
| Hover engineer | **B**, **1**, **Shift+Enter** | Append a sweep of every available deposit. |
| Hover engineer | **Ctrl+B**, choose **Extractor** | Review the [map-wide count](../frames/3-extractor-sweep.png). Click Build all or press Enter for a sweep. Type a number and click a location for a smaller order. |
| Several engineers | **J**, **Ctrl+E** | Split all open deposits across the [selected crew](../frames/3-tasks.png). |

The order includes distant offshore deposits. Enemy guns can reach workers crossing the map. For a safe opening, order a few sites near your base. To recover from a lost worker, use Build all again for unpaid sites. Use Resume for abandoned paid construction.

### Defense Works

At a finished land factory, press **K** for Defense Works. Use **1** for three Pulse kits, **2** for three Stasis kits or **3** for a flak truck. The eight-batch kit line runs alongside vehicle production. It waits for enough metal and stock space, charging 90 or 105 metal per batch when finished. **Backspace** withdraws the last kit batch. Flak trucks use the vehicle queue.

An engineer's **K** starts Pulse placement on land or Echo on water. The first available Pulse kit pays for a site, otherwise the cost is 40 metal. **Shift+K** selects Stasis, which waits for a kit and slows movement for eight seconds. Pick **1–9** before clicking for a batch. Blocked spots are skipped. Each army has 48 slots shared by deployed and queued sites. Ctrl-click a friendly site in placement mode to retire it.

## Save and dispatch an army

- Select or recall a mobile group to [clear the panels](skirmish.md#camera-and-controls). Click **Commands** or press **End** to bring back the filters, minimap and stance buttons. Press **End** again for a clear view.
- Drag a selection or use **Tab** for the fighting force. **Ctrl+Z**, **Ctrl+C** and **Ctrl+V** select ground, sea and air forces. **Ctrl+E** selects engineers. **Ctrl+G** matches the first selected unit's type across the map.
- Click a type name under **Filter selection** to keep only those members of your group. **All** selects every deployed ally of that type across the map. Use **Back to group** to restore the original selection. Neither choice changes a saved group.
- **Ctrl+1** saves the selection as group one. **Ctrl+Shift+1** adds members. Repeat with digits 2 through 9. **1** recalls and centers the group. **Shift+2** adds group two to the selection. Aboard units stay in their group and rejoin selection after deployment.
- Press the **semicolon key**, then the waypoint letter to send the selection. Hold **Shift** for the letter to append a stop. Normal travel limits still apply.
- Press **F** to pause orders and manage all nine groups. Left and right switch the movement formation between block, line, wedge, column and ring. Clear frees a group number and leaves the units in play.

### Optional officers

**Auto refill** records the group's current regular combat mix. It skips engineers, transports, flagships and members already covered by another group. Idle producers replace losses when power and funds allow. Replacements join the group and try to reach a deployed leader with a direct route. Editing the roster turns refill off. Existing jobs stay in the production queue.

Press **R** in the army panel for nearby repairs or **E** for economic expansion. The latter adds power below three free power or expands up to eight extractors. Officers wait for the opening to finish. They use idle engineers with assistance enabled, check for 200 metal left over before ordering new purchases and leave paired engineers alone. Toggle them off at any time.

## Find other controls

Press **F1 → Keys** for the in-game reference. **F12** highlights a button. Move with Tab, Shift+Tab or arrows. Enter or Space activates the button and leaves keyboard navigation. Esc cancels. Use the mouse for precise map placement and freehand paths.

From Home, **U** shows combined [unit history](army.md), **R** opens [Career and Conquest](legacy.md) and **M** opens [Fronts](link.md). During a single-player battle, **Ctrl+O** opens [orbital command](space.md).
