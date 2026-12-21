# Abner | Field manual

Press **P** at Home for guided practice, **S** for Skirmish or **Enter** for the [Breakwater campaign](breakwater.md). In practice the AI waits and there’s no time limit. Ten guided steps take you from your first engineer to a captured beacon.

Use the **Find** button to jump to the current lesson’s unit or location. Move through lessons with **Back**, **Next** or **Skip**. **End practice** returns to the screen you started from. **Start match** clears your practice base and starts a fresh match with your chosen settings.

**F1** pauses play and opens the field manual. Use **Tab** or the left and right arrows to switch between **Controls**, **Unit roles**, **Field rules** and **Modes**.

[Deployment](../frames/menu.png) · [Guided practice](../frames/learn.png) · [Match rules](../frames/modes.png)

## First orders

Standard maps start each commander with one HQ, 520 metal and 6 power. Your cyan HQ is selected in the southwest. Red starts in the northeast. Additional Frontier opponents start in the northwest (violet) and southeast (lime).

1. **Choose a builder.** The walking Command Mech can build immediately. At a fixed Command Center, click **Hover engineer**, wait for training to finish, then press **E**. An engineer costs 90 metal and uses 1 power. Training takes six seconds in Classic.
2. **Collect metal.** Press **B**, choose **Extractor** and click the gold diamond west of your HQ. In Classic the HQ earns 2 metal per second. Each land extractor adds 4 and each offshore rig adds 6. Use an engineer for deep water.
3. **Expand the grid.** Place a **Power reactor** on open land to add 12 power. At capacity, new production waits and your existing units stay active.
4. **Train a unit.** Build a **Land factory** on dry ground. Press **Z** to select the completed factory and click **Main battle tank**. Right-click the ground to give new units a rally point.

Driving through trees and rocks also awards **1 metal per tree** and **2 per rock**, once each. Only moving ground and hover units collect this bonus. Hover over Metal to check the total.

[Mech opening](../frames/play.png) · [Fixed HQ opening](../frames/anchor.png) · [Harvesting](../frames/harvest.png) · [Factory at work](../frames/assembly.png)

## Player profiles

Press **O** or click **Profiles** at deployment. Choose one of three local players and **Rename** it. You can switch players between matches. The game starts manually until you choose Auto.

For a hands-off start, choose **[Quick setup](../frames/quick-setup.png) → Deploy with Auto**. This turns on automatic starts, learning and **Use learned extras** for that player. Until you teach it a different mix, Auto uses an existing land factory or builds one, trains two hover-raiders and a tank, and sends them toward reachable outposts. Click **Starter force on** to drop the default group while keeping Auto and learning.

1. **My targets** starts with three engineers, four extractors and four reactors. Change the numbers with **+** and **−**. The [build order](../frames/profiles.png) shows the purchases before the base goes down.
2. **Then build** cycles through the first available saved layout, layouts 1–3 and **None**. To make one, select a builder during play and use **T → New layout → Save layout**. You can also [copy an existing base](#reuse-a-building-layout). A layout adds every building in it, including any extra reactors.
3. **Deploy with Auto** runs once. Turn on **Run automatically on deployment** for subsequent matches. In a manual match, press **O → Run Auto** to start from your current economy. Practice always stays manual.
4. Press **O** to pause and see [progress](../frames/profile-auto.png). **Stop Auto** prevents new assignments. Existing jobs keep going. Close the panel with **O** or **Esc**.

The starter opening trains the engineers at the HQ, sends them to the nearest two free ore deposits, builds a reactor, then alternates more extractors and power until it reaches the targets. It costs **1,190 metal** before the layout. You pay as the work proceeds. Auto respects existing training and construction, waits for metal and uses idle, unpaired engineers with **Auto crew**. It can resume a paid site if the first builder is lost. If no more nearby ore is available, claim a deposit manually or stop Auto and lower the target.

Once the economy is ready, engineers queue the saved layout as a group near the HQ, or near the harbor for a naval yard. The whole layout must fit. If placement fails, use **T** to choose a site yourself. If the slot was empty, save a layout, then use **O → Run Auto** again. The game checks completed work and automatically queues a base only once per match.

### Teach your own opening

Play a manual opening, then press **O → Learn this opening**. The [learned order](../frames/profile-learned.png) remembers trained engineers and buildings you started in the first five minutes, up to 100 actions. The game finds fresh sites for the current map. A saved layout replaces the learned order from its first building other than an extractor or reactor. Choose **None** to replay the whole sequence. If the Command Mech built first, Auto moves the first engineer forward or trains one if the example had none.

Turn on **Learn my choices for 5 minutes** to save once at five game minutes or when you leave a match earlier. In a manual opening, at least three building starts or trained engineers create a full example. **Learned order** compares the last five examples and picks the one most similar to the rest. Ties favor the newer example. **My targets** switches back to the counts you set.

You can teach Auto while it works. For example, queue two interceptors, upgrade your airfield, then order a group to the center island. Press **O → Save my choices** to save early, or wait for automatic learning. Only your actions count. Auto, opponents and practice never supply examples.

- **Build order** shows the starting economy and layout. Buildings you add during Auto can raise the totals it aims for. An extra factory you order alongside one existing factory teaches a goal of two. The layout counts toward the total. Your first extractor can teach a preference for land or offshore ore.
- **[Units & upgrades](../frames/assisted.png)** shows the latest production mix, paid upgrades, stance and outpost preference. Each category keeps its previous choice until you teach a new one. Auto can add missing production buildings, a Tech Core or more power. New recruits can head for a reachable outpost near home or near the center. Your factory rally points take priority. You still command the battle.
- Turn off **Use learned extras** to set these choices aside, or turn off learning to stop updating them. **Clear history** asks for a second click and removes this player's manual examples and additional choices. Your target counts and saved layouts stay intact.

Player preferences and examples stay in `%LOCALAPPDATA%\Abner\profiles.txt`. All profiles on the same Windows account share the existing layout library. Each remembers its own slot choice.

## Choose a battlefield

At deployment press **M** or click **[Browse all 25](../frames/battlefields.png)**. Hover or use the arrow keys to preview a map. Click a row or press **Enter** to select it. **Esc** cancels. During play **M** opens the strategic map instead.

**Easy** gives you more setup time and smaller waves. **Medium** expands steadily. **Hard** reacts faster and coordinates extra builders. All sides pay the same prices.

### Duel · 13 maps

Choose Classic, Blitz, Capture the Flag, King of the Hill or HQ Siege against one computer opponent.

| Map | Dimensions | Deposits | Terrain |
| --- | --- | --- | --- |
| [Riven Sound](../frames/map.png) | 192 × 120 | 12 | Short routes and one shallow crossing through the bay |
| [Twin Narrows](../frames/narrows.png) | 288 × 180 | 18 | Narrow channels, high ridges and three reef crossings |
| [Frost Divide](../frames/divide.png) | 384 × 240 | 24 | Snowy ridges, winding fjords and long supply routes |
| Serpent Reach | 336 × 210 | 20 | A winding river doubles back through the lowlands |
| Icebreaker | 384 × 240 | 20 | Slanted fjords cut across a long glacial valley |
| [Copper Wells](../frames/new-duel.png) | 288 × 180 | 20 | Three deep pools linked by narrow salt channels |
| Heron Keys | 384 × 240 | 20 | Long wetland spurs shelter the inner lagoon |
| Split Quarry | 336 × 210 | 20 | Stepped stone banks enclose a flooded quarry |
| Luna Crater | 432 × 270 | 20 | Two diagonal inlets open onto a vast crater lake |
| Switchback | 288 × 180 | 20 | A zigzag canal with sharp turns and short crossings |
| Glass Harbors | 432 × 270 | 20 | Forked ice channels lead into two secluded harbors |
| Malachite Bay | 384 × 240 | 20 | Curving headlands wrap around two sheltered bays |
| Thorn Strait | 336 × 210 | 20 | Jagged ridges alternate along a deep sea lane |

### Frontier · 12 maps

Play a free-for-all against one, two or three computer opponents, or join an AI ally in **2 vs 2**. Standard maps default to 20 minutes. The table shows the standard dimensions. Press **X** to switch to [Colossal](#colossal-frontier).

| Map | Dimensions | Deposits | Terrain |
| --- | --- | --- | --- |
| [Rust Badlands](../frames/badlands-map.png) | 480 × 300 | 40 | Copper canyons, salt flats and raised roads around a lake |
| [Verdant Delta](../frames/delta-map.png) | 576 × 360 | 40 | Branching inlets, reed beds and wooded banks |
| Compass Lake | 528 × 330 | 40 | Four long arms divide the coast into quadrants |
| Ember Rifts | 576 × 360 | 40 | Diagonal rifts cut the salt plateau into wedges |
| Orchid Basin | 480 × 300 | 40 | Lobed coves fan out around an island of reeds |
| White Narrows | 576 × 360 | 40 | Ice shelves pinch the mouths of a broad inner lake |
| Mirror Salt | 528 × 330 | 40 | Twin salt lakes face a deep central basin |
| Crown Marsh | 576 × 360 | 40 | Tidal creeks split the lowland roads into fingers |
| Whale Sound | 480 × 300 | 40 | A narrow waist opens into broad coastal waters |
| Crescent Shelf | 528 × 330 | 40 | Curved channels skirt the twin mountain shelves |
| Foundry Locks | 576 × 360 | 40 | Rectangular docks flank the central shipping canal |
| [Starfall](../frames/new-frontier.png) | 576 × 360 | 40 | Eight glacial arms radiate from the island |

### Match settings

Choose a player, battlefield and match type at deployment. [Match settings](../frames/settings.png) appears below **Player profile**. Use **−** and **+** or click the number and type a replacement. Press **Enter** to save or **Esc** to cancel. Hover over a setting to see what it does. Selecting a number shows its allowed range.

Each player has a separate set of rules for each match type. **Defaults** resets just the selected mode for that player. Changes apply equally to every side on deployment. **Play again** keeps those rules. Return to deployment to change them. Guided practice uses its own untimed rules.

- **Time limit** sets 1–120 minutes of game time. Classic also accepts 0 for no deadline.
- **Starting metal** gives each side 0–10,000 metal. **Build pace** sets income, construction, training and capture to 50–200% of normal. The match clock keeps its usual speed.
- **Classic and Blitz** let you give each side 1–9,999 starting points. Drive the other side to zero to win. At a deadline, more remaining points wins. More scoring beacons break a tie.
- **Classic and HQ Siege** let you set the HQ recovery period in minutes. Zero lets an HQ fall immediately. Siege always leaves at least one minute after recovery ends. [Siege timers](../frames/settings-siege.png)
- **Capture the Flag**, **King of the Hill** and **Frontier** offer an early win for reaching a target. Set 1–99 [flag returns](../frames/settings-flags.png), a total number of seconds holding C, or a [Frontier point target](../frames/settings-frontier.png). Zero switches off the early win. If time runs out first, the highest score wins. Equal top scores give a draw.

**Frontier outposts.** Pick any Frontier map. Under [Match settings → Outposts](../frames/outposts-menu.png), select **5**, **10** or **20** before deploying. Your profile remembers this choice across all Frontier maps. The default is five. Practice and duel maps always use five.

| Outposts | Letters | Points per second with full control |
| --- | --- | --- |
| 5 | A–E | 10 |
| [10 on Verdant Delta](../frames/outposts-delta.png) | A–J | 20 |
| [20 on Rust Badlands](../frames/outposts-map.png) | A–J above K–T | 40 |

Shortening the clock also shortens any recovery period or target that exceeds the new limit. In Frontier the largest allowed target is the full-control rate multiplied by the match length in seconds. Choosing fewer outposts lowers a target above that limit. For a long game, leave **Point target** off. For example, [a 30-minute Frontier match with a 500-point target](../frames/settings-target.png) ends as soon as someone reaches 500 points, even if most of the time remains.

### How to win

| Match type | Default victory condition |
| --- | --- |
| Classic | Drain the rival's 500 Dominance Points or destroy their HQ after 10:00. Play continues until one side wins. |
| Blitz | Lead on Dominance Points at 10:00. More scoring beacons break a tie. |
| HQ Siege | Destroy the rival HQ after 10:00. If both survive to 15:00, the HQ with more HP wins. |
| Capture the Flag | Return the most flags by 10:00. |
| King of the Hill | Accumulate the most time holding island beacon **C** by 10:00. |
| Frontier | Score 1 point per base per second. Full control doubles that rate. Highest total at 20:00 wins by default. |

**Reading Frontier scores.** Your cyan total includes every second you scored on every base throughout the match. Taking a base keeps the opponent's earlier points on the scoreboard. The live line compares your rate and total with the highest-scoring AI. Hover over it to see how long catching up would take at those rates. Hover over any letter to see which side is currently earning a point there.

For example, three scoring bases against two close a 481.25-point gap by one point per second. With only five minutes left, that recovers 300 points. Taking a fourth base from the rival changes the rate to 4–1, enough to close the gap in about 161 seconds. With **all five scoring**, the same comeback takes just over 48 seconds.

The [full sweep bonus](../frames/sweep.png) adds one extra point per second for every base while all of them score for the same side. It ends as soon as one base stops scoring for that side. Metal income stays the same. The results table lists the bonus separately. All sides can earn it in Frontier.

The [five-outpost result](../frames/frontier-points.png) and [20-outpost result](../frames/outposts-score.png) use simulated capture times. The chart tracks cumulative points. Each row breaks the total down by base, with the final scoring rate shown separately. The first time under the chart marks when the winner took the lead for good. The second marks when even sweeping every base for the rest of the match would fall short.

In **Classic** and **Blitz**, each side starts with 500 points by default. Every extra scoring beacon you hold over your opponent drains 0.15 of their points per second. In Classic this increases to 1 point per second per extra beacon when HQ recovery ends. Unresolved ties are draws.

During HQ recovery, a fallen HQ returns home and recovers for up to 20 seconds. The default recovery period is ten minutes in Classic and HQ Siege. All other modes keep it active for the whole match.

Build pace defaults to **200%** in Blitz, **65%** in Frontier and **100%** elsewhere. The speed button advances the entire game clock at 1×, 2× or 4×.

**Capture the Flag.** Select a trained land or hover unit and right-click the red pennant. A direct pickup sends the runner home automatically. If you queued a route, include the cyan circle as your last stop. Your own flag must be home to score. Touch your dropped flag with a runner or wait 20 seconds for its return. Click either score to find that flag.

### Capture a beacon

Hover over an outpost at the top, on the field or on the minimap. [Base access](../frames/island-access.png) shows strength in the ring, routes from home and how many of your selected units can arrive directly, need a lift, can only fly over or have no route. The terrain panel checks the exact tile under your pointer. A ship may be able to enter the ring even when the center is on land.

Right-click a **beacon letter** to send your selection. Eligible units wait in the ring until your side owns the beacon and it is scoring, then continue their orders. Units with no route keep their current orders. Left-click a top diamond or capture alert to visit the site.

**Aircraft contribute zero** at every beacon. Flying over an enemy base cannot contest it. Your own empty base keeps scoring. Passengers start counting after they unload inside the ring. Hover-raiders, engineers, shield carriers and the Leviathan can reach every island. Ships can reach the water inside C on Riven Sound and the E and F shore rings on expanded Frontier maps. With five Frontier outposts, E sits too far inland for ships.

| Capture weight | Eligible units inside the ring |
| --- | --- |
| 4 | Leviathan and Behemoth |
| 3 | Dreadnought, walking Command Mech |
| 2 | Main battle tank, AA cruiser |
| 1 | Hover-raider, flak truck, siege artillery, patrol gunboat, submarine, hover engineer, shield carrier |
| 0 | Aircraft, passengers, buildings, fixed HQ, recovering HQ, unfinished units |

Compare the two strongest sides in the ring. A tank ties two enemy raiders and stalls capture. A third raider gives the enemy a lead of 1. In Classic that takes five seconds to claim a neutral beacon. Each extra point of advantage adds 50% of base speed, up to 3× at a lead of 5. Taking an enemy beacon first requires erasing their claim.

An owned beacon earns 1 metal per second at Classic speed. An enemy tie or lead suspends income and scoring. Empty rings keep their owner and keep earning. In Frontier, **A–D** mark the original mainland bases. With 10 or 20 outposts, **E** and **F** share the island and **G–J** guard the outer passes. With 20, **K–N** cover the headlands, **O–R** the back roads, and **S** and **T** the south and north crossings. Leave the ruins clear when building.

[Contested beacon](../frames/capture.png) · [Capture alert](../frames/secured.png)

### Terrain

Hover over the battlefield to see local effects. Open ground has no modifiers. Aircraft ignore terrain.

| Terrain | Effect |
| --- | --- |
| Hardpack | 30% faster movement, 10% more damage taken |
| High ground | 25% more ground vision, 15% slower movement |
| Marsh | 30% slower movement, 20% less damage taken |
| Salt flats | 15% faster movement, 20% less ground vision |
| Reed beds | 15% less speed, damage taken and vision |
| Shoals | Ships move 25% slower. Hover-raiders can cross. |
| Deep water | Ships move 10% faster. Hover-raiders cannot cross. |

## Give a unit several jobs

Select a mobile unit or group. **Q** turns on Queue and appends orders until you turn it off, even if you change selections. Engineers and walking HQs hold **128 steps** each. Other units hold **24**. With Queue off, right-click replaces the route and **Shift + right-click** adds one step. **X** turns Queue off and clears the selection's orders and rallies. Production continues.

Try a five-step route with a tank. Press **Q**, then right-click a patch of open ground, a reachable beacon letter, a stretch of road, a friendly Forward depot and a final meeting point. Press **Q** again. The tank waits to secure the beacon and stops at the depot until fully repaired.

- **Escort.** Right-click a friendly mobile unit. A final escort continues until you replace it. With another job queued, the escort ends on arrival or once an engineer finishes repairs.
- **Patrol.** Hold **P** and right-click to loop between the starting point and the destination. Append a regular order to leave the loop.
- **Finish.** Click **Orders done** within five seconds to select the units that finished. Open **Idle** to see available units and click a row to find one. **I** cycles through them, including an available walking HQ. Units on patrol, escorting, fighting, transporting or working through queues stay busy.

[Queued orders](../frames/orders.png) · [Idle panel](../frames/idle.png)

### Pair two units

Select a mobile ally, Shift-click a second and press **L** or click **Pair**. The unit with orders keeps its route and leads. If both have orders, stop one first. When both are free, the first unit leads unless only the second can build.

Give either partner a move order or press **X** to stop both. They stay paired after stopping or finishing a route. Select either unit and press **L** to release the pair. The leader keeps its orders. Losing a partner breaks the link automatically. [Paired units](../frames/pairs.png)

Pair a hover engineer with a tank to keep it nearby while the engineer builds. A free engineer repairs its damaged partner in range. Escorts keep to terrain they can cross. A land-only unit cannot pair with a sea-only unit. Paired dropships pause automatic ferry service.

### Stances

Choose one stance per mobile unit. Switching leaves the unit's route intact. **F3 Balanced** restores normal values. **F4 Defense** reduces damage reaching the hull by 10% after shields. **F5 Attack** adds 10% to damage dealt. Unarmed support units keep their current stance when a group switches to Attack.

### Preview a battle

Select a unit or drag over a group, then hover over a fully visible rival. **Win est.** compares the time your eligible units need to defeat that target with how long they might last. The card counts compatible units, current health, visible shields, stance, terrain and visible defenders on the target’s side within 14 map units. A radar dot gives no preview. The estimate assumes your group can reach the fight together. Hidden units, travel, repairs and changing conditions can change the outcome. The game does not roll for victory.

The second percentage shows the estimate with one extra unit. Press **G** to add the suggested idle ally within 45 map units of the target. This only changes your selection. Right-click the target to issue the order. If no available ally improves the odds, the card can suggest a full-health unit and its production building. Training still needs the building, metal and power.

[Idle reinforcement](../frames/forecast.png) · [Training suggestion](../frames/forecast-land.png)

## Camera and controls

[See the group view with six hover-raiders selected](../frames/group-field.png)

**Move a group.** Select two or more mobile units or recall a saved group. The menus and minimap step aside. Right-click anywhere on the ground to send the group there, including the corners previously covered by the panels. The small bar hides while you drag. Point at an enemy for a short combat estimate or a beacon for a route summary.

**Bring back the panels.** Click **Commands** or press **End** for the minimap, unit filters, upgrades and detailed forecasts. Click **Hide HUD** or press **End** again to clear the field. Your selection, view and orders stay in place. Choosing a single unit, selecting buildings or starting construction restores the normal controls. Practice and Commander Academy keep the lesson panels visible.

Hold the **right mouse button** over the battlefield and drag. The ground follows your hand. Drag left to see more ground to the right. Release to stop. You can pan with a group selected, while placing buildings or while choosing a group destination. Your selection, orders and previews stay active.

### Guard a line

**Hold position.** Select a mobile unit or group. Hold **Ctrl** before pressing the right mouse button and drag across open ground. Release to station the group at the dots on the [yellow line](../frames/formation.png). A single unit guards the release point. Sentries return to their posts if displaced.

**Patrol a line.** Hold **P** instead and right-drag from one end of the route to the other. A lone unit goes back and forth along the whole line. A group divides it into sections. Pick terrain the units can cross on their own. A unit that needs a ferry to patrol keeps its previous orders.

In either mode, units fire as soon as their weapons are ready and an identified enemy is in range. Units stay on task without chasing targets. Hold **Shift** when releasing to queue the line, or press **X** to stop. A plain right-drag still pans the view.

The camera starts with **Edge pan off**. If you prefer moving the pointer toward a side or corner to pan, press **F2** or click [Edge pan](../frames/mouse-pan.png) above the minimap. Hold **Ctrl** to steady the view while picking a unit. Press **F2** again to turn edge panning off.

Press **M** for the whole map or to return to your last local view. In the overview, click a friendly unit to select it and zoom in, or double-click empty ground for a closer view. With edge panning enabled, move to the outer rim and hold there briefly to zoom toward that side.

| Input | Action |
| --- | --- |
| Wheel, +/−, Page Up/Down | Zoom at the cursor |
| Right drag, WASD, middle drag, Alt + left drag | Pan the view |
| Arrow keys, Home | Orbit and tilt, or reset the angles |
| Minimap | Click or drag to visit a location. Right-click to send orders. |
| Left click or drag | Select one unit or box-select mobile units |
| Shift + left click | Toggle a member of the group |
| Double-click a friendly unit | Select your available units of the same type across the map |
| Right click | Move, follow an ally or focus a visible opponent |
| Ctrl + right drag | Hold fixed positions on a line |
| P + right drag | Patrol the line in sections |
| Tab, H, E | Select the army, HQ or next engineer |
| Z, C, V | Cycle land factories, naval yards or airfields |
| F6, F7 | Preview Recon or Repair. Press again during an active pass to center the camera on it. |
| T | Open or close Templates |
| O | Open player profiles, review progress, run or stop Auto |
| L | Pair two mobile allies or release a pair |
| J | Launch all aircraft aboard the selected Leviathan |
| U | Load nearby idle ground units into the selected dropship |
| Ctrl + 1–9, then 1–9 | Store a group and recall it |
| Space, Esc | Deploy or pause with Space. Esc backs out of placement, Idle or Queue before pausing. |
| SFX | Toggle game sounds |

## Unit roles and recovery

Hover over a friendly unit or a fully visible enemy for a [counter hint](../frames/counters.png). The hint names a matchup and explains its advantage. A single counter may still lose against a flagship or a group. Select your force and hover over a rival to see a forecast for that particular fight.

**F1 → Unit roles** shows targets and capture weight. Hover over an opponent to see how many selected units can engage it. Units that cannot engage keep their current orders. Amphibious targets change between land and sea as they cross the shore. Submarines are a separate class. [Open the targeting chart](../frames/guide-roles.png)

| Can engage | Units |
| --- | --- |
| Air | Flak truck, interceptor, flak battery |
| Land | Tank, heavy bomber, land turret |
| Sea surface | Stealth submarine, torpedo buoy |
| Sea surface and submerged | Patrol gunboat |
| Land and sea surface | Hover-raider, siege artillery, Dreadnought, both HQs |
| Land, sea surface and air | AA cruiser, Leviathan, Behemoth, Tempest |
| Land, sea surface and submerged | Strike gunship |
| Support only | Dropship, engineer, shield carrier |

**Siege artillery** unlocks at your land factory when a Tech Core is complete. Press **Z**, then **Siege artillery**. One costs 195 metal, uses 3 power and takes 12 seconds at base Classic speed. Hover over or select it for the [gold range ring](../frames/bombard.png) at 27 map units. Right-click a visible enemy unit or building to focus bombardment. Buildings take 55% extra damage. It cannot engage aircraft or submerged units.

Units need repairs to regain lost HP. A **Forward depot** on land or water repairs friendly mobile units within 9 map units at 19 HP per second. Airfields and the Leviathan provide the same service to aircraft. Select an engineer and right-click a friendly mobile unit to follow and repair it at 9 HP per second. [Repair ring](../frames/repair.png)

For **base repairs**, select one or more hover engineers and right-click a damaged friendly building on land or water. Each engineer in range restores **9 HP per second** for free. Hold **Shift** and right-click other damaged buildings to visit them in order. Once a building reaches full HP, the engineer continues to the next job or goes idle.

You can also select the damaged building and click [Repair](../frames/structure-repair.png) to send the nearest idle, unpaired engineer, even in **Solo builder** mode. Right-clicking an unfinished structure resumes construction.

| Shield | Metal | Power | Radius | Charge | Recharge per second |
| --- | --- | --- | --- | --- | --- |
| Base shield | 240 | 4 | 14 | 600 | 40 |
| Shield carrier from a land factory | 160 | 3 | 8 | 240 | 20 |

The shield with the most charge absorbs each hit. Remaining damage reaches the unit or building. Recharge begins after six seconds without absorption. [Shield coverage](../frames/shield.png)

## Build and supply

The Command Mech and engineers build structures. The preview shows the footprint and switches models near water. Hold **Shift** while placing to queue several sites of the same type. With Queue on, reopen **B** to mix buildings into a route. Power takes effect when construction finishes.

If you can afford a manual placement, you pay immediately. Otherwise a [gold footprint](../frames/pending-build.png) reserves the site for your side and shows the missing metal. You can select another unit. Your builder starts work automatically when in range and able to pay. If a rival takes the spot first, the builder skips it without spending metal. Use **Shift** or **Q** to keep the builder's orders when adding a move. **X** clears its orders and releases unpaid sites.

Both HQs train engineers. If your fixed Command Center has no engineer or spare power, press **H** and click **HQ reactor**. The HQ can build one reactor at a time on land within 14 map units for 140 metal. Training continues while the reactor waits for metal. [Cancel reactor](../frames/pending-hq.png) releases the unpaid site. Once an engineer is ready, **B** opens the full building menu.

| Building | Cells | Visual cue and use |
| --- | --- | --- |
| Command Center | 4 × 4 | Octagonal perimeter and tall central mast. Starting HQ alternative |
| Resource extractor | 2 × 2 | Tripod. Snaps to ore and uses an elevated deck offshore |
| Power reactor | 2 × 2 | Four fins and a bright core. Adds 12 power. Destruction can damage nearby structures |
| Land factory | 4 × 4 | U-shaped bay and exit ramp. Builds ground forces |
| Naval yard | 4 × 5 | Twin piers and two overhead cranes. Builds ships and the Leviathan |
| Airfield | 4 × 3 | Lit strip, tower and hangar. Builds and services aircraft |
| Tech Core | 3 × 3 | Hexagonal base and suspended crystal. Unlocks advanced production |
| Radar and sonar | 2 × 2 | Rotating sail. A ringed platform appears on the coast and offshore |
| Sensor jammer | 2 × 2 | Faceted dark obelisk. Shares the marine platform offshore |
| Forward depot | 2 × 2 | Low hexagon and three arms. The floating version services nearby ships |
| Light turret | 1 × 1 | Compact roof. Water placement changes to a Torpedo Buoy |
| Flak battery | 2 × 2 | Square base. Offshore version uses a barge |
| Base shield | 2 × 2 | Ring projector. Protects nearby buildings and units on either shore |

One build cell is two map units wide. Preview or select a utility building to see its radius on both the main map and the minimap. [Radar is cyan and sonar is violet](../frames/radar-preview.png). The [jammer has a gold ring](../frames/coverage.png). The table below lists the radius at each tier in map units.

### Let engineers choose the sites

1. Press **E** for a hover engineer. If paired, press **L** to unpair. Choose [Auto build](../frames/auto-build.png) on the engineer panel or in **B**.
2. Pick the structure and a count. For four power reactors, click **Power reactor**, **4**, then **Near HQ**. You can also type any count from **1 to 100**. **Wide gaps** leaves eight extra map units between new structures. Extractors use actual ore deposits on land or offshore.
3. Click the numbered preview to build near a map marker. For buildings other than extractors the entire batch must fit within 60 map units. Shift-click to place another batch.

[**Extractors**](../frames/3-extractor-sweep.png) search the entire map, including offshore. A number takes up to that many open deposits nearest your click or HQ. **Build all** or **Enter** queues every available deposit in one pass, starting near the engineer's last job and then choosing the nearest next stop. **B**, **1**, **Shift+Enter** does this directly from construction. Plain **Enter** in construction keeps placing just one nearby extractor. This can send the engineer into enemy territory. Unseen enemy buildings stay hidden. The engineer skips occupied sites on arrival. If the queue fills, select another engineer and press **Build all** again.

**Auto crew** is the default for new, unpaired engineers. The selected engineer keeps its current construction job. Idle helpers within 60 map units can each pick up another site. This also works with ordinary **B** placements, batches and templates. To reserve new work for one engineer, open **B** and press **B** again for **Solo builder**, or click **Auto crew** in the batch or layout panel. Existing orders keep their original setting.

The batch is a one-time order. Each site costs metal once, when its engineer reaches it and you have enough. Unpaid plans reserve space only for your side. If another player builds there first, your engineer skips that site without spending metal.

### Finish an interrupted project

**If an Auto crew engineer dies in a solo battle**, an available crew member can take over anywhere on the map. If nobody is free, the HQ uses an engineer already in training or queues one replacement for **90 metal and 1 power**. Production waits for resources. If another engineer takes the work first, the HQ withdraws its automatic hire and refunds any payment. If the replacement dies, the crew tries again. This recovers construction orders, including unpaid plans. It does not replace combat units or reconstruct destroyed buildings.

- Select an engineer and **right-click a waiting unpaid footprint** to take that job personally. It joins the end of that engineer's queue as a Solo order.
- While orders are waiting, press **H** and choose **Stop retries** to release unclaimed plans and cancel the automatic hire. Foundations already paid for remain available to finish.
- A **Solo builder** order never calls for a replacement. If its engineer dies, a surviving paid foundation can still be resumed.

A paid building without a builder shows **Paused** and the percentage completed. Your idle engineers with **Auto crew** look for these projects before taking new Auto build work. They leave projects alone when another builder has a current or queued order for that site.

- Select the structure and click [Resume build](../frames/resume.png) to call the nearest idle, unpaired engineer. This explicit request can reach past the automatic search radius and can use an engineer in **Solo builder** mode.
- To choose the builder yourself, select it and **right-click the unfinished building**. In an engineer’s **B** menu you can also choose the matching structure and [click the existing footprint](../frames/resume-menu.png). The green outline and **Already paid** confirm the project.
- **X** stops the selected engineer, clears its remaining orders and switches that engineer to **Solo builder** during construction. Other helpers can take over paid projects. Progress and the original payment stay with the site. **Cancel project** removes the structure and returns the unbuilt portion of the price.

### Reuse a building layout

Select an engineer or walking HQ and press **T** or click **Templates**. **Buildings** opens first. Pick **Four reactors** (12 map units apart), **Starter base** or **Outpost**. Click a green preview to queue the whole layout. Shift-click to keep placing copies. Right-click or press **Esc** to exit.

**Make a reusable grid** in any of three custom slots. A layout holds up to **100 buildings**.

1. Press **E**, then **T** and choose **New layout**. **Power reactor** is selected initially.
2. Pick **4**, **20** or **50**, use **+** and **−**, or type a quantity. **Compact** packs neighbors edge to edge. Click it for **Wide gaps**, which leaves eight extra map units between neighbors. This helps isolate reactors.
3. Click **Add 50** to add all 50 in one grid, or click the map to position the grid yourself. [Quantity controls](../frames/rollout.png)
4. For a mixed base, pick another building and quantity. **Add** puts that group below the previous one. **Undo** removes the last group. Sketching costs nothing.
5. Click **Save layout**, then select its [saved card](../frames/rollout-saved.png). Aim at clear terrain. **Fit nearby** can move obstructed sites up to six grid cells along either axis while keeping clear sites fixed. Check the [adjusted preview](../frames/rollout-fit.png) before clicking. The saved plan stays unchanged.

Every site must fit before the game adds any orders. A builder has **256 slots** including current jobs. **Auto crew** lets nearby idle engineers work in parallel. Click it to switch to **Solo builder** and keep the layout in order with one engineer. Fifty reactors cost **7,000 metal** in total. You can start with zero. **X** clears the selected builder’s orders and releases its unpaid sites. Jobs already taken by other engineers stay with them.

To reuse an existing base, choose **Copy area** and drag around your buildings, including construction sites and unpaid plans. HQs and extractors stay out of the copy. **Replace** opens a fresh sketch. The previous layout remains available until you save over it.

### Upgrade a building

Select one finished building and click **Upgrade** at the upper left. Start with your HQ. Tier 2 costs 320 metal for the HQ and unlocks tier 2 at other buildings. An active Tech Core lets you spend 640 metal on HQ tier 3. Each other tier 3 purchase requires both HQ tier 3 and an active Tech Core.

When metal runs short, choose **Queue**. An upgrade applies when the prerequisites are met and you can pay. The building or Command Mech returns to **full HP** at that moment. Its shield charge and paid production progress stay unchanged. **Cancel pending** removes the unpaid order.

[Upgrade all](../frames/upgrade-all.png) shows the count and total cost for one tier at every eligible building of the selected type, including its water variant. The selected building gets first use of available metal. Remaining orders wait for funds. Unfinished, locked, fully upgraded and already queued buildings are skipped. [Cancel all](../frames/upgrade-wait.png) clears only unpaid upgrades of that type. Completed upgrades stay in effect.

| Site | Tier 1 | Tier 2 | Tier 3 |
| --- | --- | --- | --- |
| HQ or Command Mech | 6 power | 9 power | 12 power |
| HQ, factory, yard and airfield training | 1× | 1.5× | 2× |
| Reactor capacity | 12 | 18 | 24 |
| Extractor income on land / sea at Classic speed | 4 / 6 | 6 / 9 | 8 / 12 |
| Tech Core across your base | Advanced units | +10% training, +25% construction, satellite support | +20% training, +50% construction, satellite support and tactical nuke at this Core |
| Depot and airfield repairs | 19 HP/s in 9 units | 26 HP/s in 11 units | 33 HP/s in 13 units |
| Shield capacity / radius / recharge per second | 600 / 14 / 40 | 900 / 17 / 50 | 1,200 / 20 / 60 |
| Radar / sonar coverage | 48 / 33 | 60 / 41.25 | 72 / 49.5 |
| Jammer radius | 20 | 25 | 30 |
| Turret and buoy | Light | Medium, +25% damage | Heavy, +50% damage |
| Flak battery | Base damage | +25% damage | +50% damage |

Upgrades apply to that site. The highest active Tech Core also boosts all your production lines. A tier 3 factory and tier 3 Tech Core together train at **2.4×** the normal rate for your mode. Multiple producers still work in parallel. Upgrades leave unit power requirements unchanged.

### Research at a Tech Core

Open the map with **M**. Violet diamonds mark [Rare Earth deposits](rare-earths.md). Select a hover engineer, press **B**, then **1** and click a deposit. Each working extractor there yields metal plus **1 RE every 45 seconds**. An engineer or salvage crawler can also reclaim enemy wrecks for **1 RE**, or **2 RE** for heavy units.

Select a Tech Core with **N**. Buy **Sensors** at tier 1 for 4 RE (**F3**, +20% radar and sonar range), **Orbital** at tier 2 for 6 RE (**F4**, 20% shorter cooldown on future passes) or **Weapons** at tier 3 for 8 RE (**F5**, 20% shorter experimental reloads). Each purchase covers the whole side until the match ends. The tables show base values before research.

## Satellite support

Upgrade your HQ to tier 2 for **320 metal**, then upgrade a completed Tech Core to tier 2 for **400 metal**. You can now call either pass with any group selected. Use the buttons at the top right or press a shortcut.

| Pass | Metal | Active power | Radius | Duration | Ready again after activation |
| --- | ---: | ---: | ---: | ---: | ---: |
| [F6 Recon](../frames/orbital-recon.png) | 250 | 6 | 32 | 20 seconds | 60 seconds |
| [F7 Repair](../frames/orbital-repair.png) | 400 | 8 | 18 | 15 seconds | 75 seconds |

1. Move the pointer to [preview the circle](../frames/orbital-preview.png). Right-drag to pan or press **M** for the full map. To cancel for free, press **Esc** or briefly right-click.
2. Left-click the battlefield, full map or minimap to commit. The circle stays where you placed it. The game checks metal and available power again at that moment.
3. Click **View** or use the same shortcut while the pass is active to return to its location. When the pass ends, its power returns to the grid. The [countdown](../frames/orbital-cooldown.png) shows when you can call it again.

**Recon** reveals enemy units and buildings to your side inside the blue circle. Jammers and convoy blackouts block the pass. Submarines still require normal spotting. Send a scout close enough for visual contact if an area looks suspiciously empty.

**Repair** restores **18 HP per second** to each of your mobile units in the green circle, up to full health. Aircraft qualify. Buildings and passengers aboard transports receive no healing from the pass. Units can enter and leave at any time.

You can use both passes together. Extra Cores share the same two cooldowns. Losing the Core or running short of power leaves an active pass running. An Eclipse can intercept it early. All timers use the match clock and stop on pause. Medium and Hard commanders can use orbital charge to scout a waypoint before their forces arrive.

## Tactical nuke

1. Finish a Tech Core. Upgrade your HQ to tier 3, then select the Core and upgrade it to tier 3 as well. **N** finds the most advanced completed Tech Core or the one with your active project.
2. Select **Build tactical nuke** with **24 free power**. If you have less than **5,000 metal**, the [pending project](../frames/pending-core.png) waits without spending metal or reserving power. **Cancel pending** removes it for free. When both resources are available, construction starts and [the countdown](../frames/nuke-build.png) appears at the top right. The base time is **2 minutes** on the game clock. Match pace changes this time. Factory and Tech Core speed bonuses apply to other production.
3. A power shortage pauses construction. Restoring capacity resumes it automatically. **Cancel project** refunds the unused part of the metal cost. When the project finishes, the grid gets all 24 power back. Losing that Core before launch loses the project, even if you have a backup Core.
4. When the ready alert appears, press **N** and select **Choose target**. Click the battlefield or full map to [mark the area](../frames/nuke-preview.png). Check the friendly-fire count. Right-drag to pan or click another spot to change the mark. **Esc** or a short right-click exits the preview and keeps the nuke ready.
5. **Confirm launch** commits the project. You have **12 game seconds** to move units out of the [red circle](../frames/nuke-warning.png). Watch the [full map](../frames/nuke-map.png), click the warning or press **N** to return to the marked area. A confirmed launch cannot be recalled.

The [blast](../frames/nuke-blast.png) affects units in the air, on land and at sea, plus buildings. Damage falls from 1,200 at the center to zero at 15 map units. Friendly fire, shields, terrain modifiers and the match's usual HQ recovery rules apply. Each side is limited to one project at a time through impact. The AI does not buy one automatically.

**Fallout lasts 45 game seconds.** The [orange ring and countdown](../frames/fallout.png) stay visible after the smoke clears. Click **Fallout** at the top right to center the camera on the latest zone. The [full map](../frames/fallout-map.png) and minimap also show the affected area.

Mobile units on any side take **10 base damage per second** within 15 map units of the impact, including aircraft. Shields, stance and terrain can change the damage. Buildings and embarked passengers are exempt from fallout. Leaving the circle stops the damage immediately. Re-entering before expiry resumes it. Overlapping zones count once.

Ordinary [explosions](../frames/explosion.png) vary with unit size and location. **Space** pauses the animation with the game. **SFX** toggles the sounds.

## What the power meter means

**M** is metal. **P** is power. The meter shows power in use plus reservations, divided by supply. Hover over it to see each amount. The unit count includes engineers and passengers. It excludes your HQ and units still under construction.

Your starting HQ supplies 6 power. Each new reactor adds 12. A land factory or naval yard uses 2, an airfield 3 and a Tech Core 4. Radar, jammers and depots use 2 each. Each defensive emplacement uses 1. Extractors use none.

| Ongoing power per unit | Trained units |
| --- | --- |
| 1 | Hover engineer, hover-raider, flak truck, patrol gunboat, interceptor |
| 2 | Main battle tank, AA cruiser, stealth submarine, assault dropship, strike gunship |
| 3 | Siege artillery, heavy bomber, shield carrier |
| 4 | Dreadnought |
| 8 | Leviathan, Behemoth, Tempest |

On the starting grid a factory uses 2 power and two tanks use 4. A third tank waits at 6/6 until a reactor comes online. With an engineer already in service, the second tank would have to wait.

[View the paused order and power meter](../frames/power.png)

- Each producer holds up to 30 orders. Only its front order can reserve power. Eligible orders get priority in the order they reached the front. Each repeat takes a new place in line.
- Metal is charged once when work starts. A job waiting to start costs nothing.
- Gold bars indicate progress. A red bar means a job is waiting. Select the building to see the reason. If supply drops, partially built units keep their progress. A completed unit keeps its power allocation even while riding in a dropship.
- Existing units remain active during a shortage. Construction can continue. Add a reactor or free enough power and the queue restarts on its own. There is no general population limit. Each side may have one of each flagship.

## Production and reinforcements

Choose **1**, **5** or **10**, then click a unit. Shift-click requests five. **Select all** shares that total across matching producers, shortest queue first. Five orders at two empty factories split 3 and 2. Each works on one job at a time. **R** toggles repeat. **Remove** cancels the last order from the longest selected queue and refunds any metal paid for it. [Parallel production](../frames/parallel.png)

**Share on** is the default for land factories, naval yards and airfields. A new or idle building can take waiting orders from an active one of the same kind when it can start work with available metal, power and technology. [Ten orders split five and five](../frames/sharing.png) when a second factory opens. The first unit stays at its original building with its progress intact. Shared orders keep the original rally route and group assignment. Land and sea routes must connect.

Select a building for its local count and the total across matching buildings. Click **Select all** to see combined timing. Toggle **Share off** to keep future work local. A repeating queue stays local, as do HQ and Leviathan queues.

**Mix unit types.** Select matching producers and open **Templates** with **T**. Factories, yards, airfields and the Leviathan open **Unit batch** automatically. At an HQ, choose **Unit batch** to train engineers. Use **+** and **−** to set up to **30 units total**. **Save mix** keeps one [batch per producer type](../frames/mix.png). Airfields and the Leviathan share a saved mix. Only airfields and naval yards can [choose passengers](army.md#choose-passengers) for loaded transports.

**Queue batch** cycles through the unit types and distributes orders across the shortest selected queues. The whole batch must fit and meet tech and flagship requirements. Jobs wait for metal and power. Layouts and mixes carry over between matches in `%LOCALAPPDATA%\Abner\templates.txt`.

**Send when ready** lets you give a group its destination in advance. Choose the mix, click **Send when ready**, then click land, water or a beacon letter. Early units gather near the first selected producer. [Group progress](../frames/group.png) shows the count and estimated departure time. Once the last unit finishes, the game sends the surviving group and announces departure. Units you redirect or stop leave the group. Cancelled slots and lost producers release their unfinished assignments. Repeat runs subsequent jobs normally.

**Next** shows time to the next completion. **Queue** estimates the time for all selected queues to finish in parallel. **Current cycle** covers the jobs currently on repeat. All times use the match clock and current upgrades. A pause shows the remaining work. Waiting for resources or a replacement Tech Core can delay completion.

| Producer | Phase 1 | Phase 2 |
| --- | --- | --- |
| Land factory | Hover-raider, main battle tank, flak truck, shield carrier | Siege artillery |
| Naval yard | Patrol gunboat, AA cruiser | Stealth submarine, Dreadnought |
| Airfield or Leviathan | Interceptor, assault dropship, strike gunship | Heavy bomber |

One completed **Tech Core** unlocks Phase 2 and all three flagships. There is no fixed limit on Cores. Each costs 400 metal and draws 4 power. A second Core preserves access if the first falls. Only the highest active tier sets the speed bonus. Losing the last Core locks new advanced orders and pauses advanced jobs without losing progress. A replacement lets paid jobs resume when power is available.

### Flagships

| Unit | Train at | Metal | Power | Classic time | Capture |
| --- | --- | --- | --- | --- | --- |
| Behemoth | Land factory (Z) | 1,350 | 8 | 50 s | 4 |
| Leviathan | Naval yard (C) | 1,450 | 8 | 52 s | 4 |
| Tempest | Airfield (V) | 1,500 | 8 | 54 s | 0 |

Each completed regular land factory, naval yard or airfield adds one team slot for the corresponding flagship. Queued and deployed flagships use slots. Repeat and batch quantity do not duplicate them. Losing a factory leaves active ships and units intact. You can replace a lost flagship. The [Behemoth and Tempest](../frames/flagships.png) are too large to board a dropship or land on the flight deck. The Behemoth needs a continuous land route. The Tempest can fly over any beacon and cannot capture it. Only an airfield can train a Tempest.

Select a flagship to check **Land**, **Sea** and **Flak**. Each timer runs independently. The flagship can engage one visible opponent in each class at the same time. Focusing one enemy leaves the other two attacks free. None of the three can hit submerged units.

The Behemoth deals full damage on land, the Leviathan against surface ships and the Tempest against aircraft. Secondary attacks deal 40% of base damage. The Leviathan also gets full land damage when no eligible surface ship is in range.

### Load a dropship

Tanks, flak trucks and siege artillery travel in **Assault Dropships**. Ships cannot embark land units. The Leviathan has four aircraft spaces and can take an empty dropship.

- **Automatic crossing.** Train an assault dropship at an airfield or the Leviathan. Select tanks, flak trucks or siege artillery and right-click island **C** or Frontier **E**. A free unpaired dropship collects up to four nearby passengers per trip. Larger groups wait for more trips. The same service works on the return journey.
- **Quick pickup.** Select an assault dropship and press **U** or click **Load nearby**. It collects up to four of the nearest idle, unpaired land vehicles within 30 map units. Right-click a dry landing spot or a beacon. You can set the destination while pickup is still underway.
- **Pick passengers.** Select the vehicles and right-click your dropship. The ship becomes selected. You can also select the dropship and right-click an individual vehicle. Gold seats are reserved and green seats are aboard. [Pickup in progress](../frames/pickup.png)
- **Change plans.** Right-click a different spot to change the destination. **X** on the ship cancels outstanding pickups and holds passengers already aboard until you choose another landing. Unpair with **L** before a manual pickup. A loaded ship must unload before landing on the Leviathan.

### Leviathan flight deck

The Leviathan costs 1,450 metal and takes 52 seconds to train in Classic before speed upgrades. It can cross the shore, build aircraft and service them.

1. Select aircraft and right-click your Leviathan. Each inbound plane reserves one of four spots. A new movement order cancels the approach. Release paired aircraft and finish dropship pickups or deliveries before landing.
2. Move the Leviathan. Aircraft aboard travel with it, repair at 19 HP per second and keep their power allocation. If the ship is lost, they launch automatically.
3. Select the ship. Click a type on its [flight deck](../frames/deck.png) to launch just that type or press **J** for all. Right-click a destination for the newly selected aircraft.

Right-click a location or ally with a fixed producer selected to set a rally. Use **Shift + right-click** to chain up to 16 rally steps for new units.

## Colossal Frontier

Press **S** at Home, then **X**. Starting from a duel selects Verdant Delta. Use **M** to browse all 12 Frontier battlefields at the new size. Set a time or point target. Defaults are 40 minutes, 20 outposts, full pace and 1,200 metal per HQ. Each profile remembers these settings independently of standard Frontier.

| Lineup | Your force | Opposition |
| --- | --- | --- |
| 1 vs 1, 3 players or 4 players | One HQ | One to three independent AIs |
| 2 vs 2 | You and one ally | Two allied AIs |
| 4 vs 4 | You and three allies | Four allied AIs |
| 4 pairs | You and one ally | Three rival pairs |
| 8 solo | One HQ | Seven independent AIs |

Every Colossal map spans 1,152 by 1,152, with 112 deposits or 160 when eight HQs are present. Teams share metal, power, vision, control and outpost scores. In **4 vs 4** your four bases start along the southern coast. The northern team has the same resources. Points accumulate for the entire match.

- **F8** cycles through friendly AI headquarters. Select any friendly unit. A direct move or attack order to an allied combat unit takes it out of automation.
- **Ctrl+F8** calls up to six eligible allied combat units to defend a position. They resume autonomous play when the assignment ends. **Shift+F8** pauses or resumes new allied orders.
- **M** toggles the full map. Roll the wheel toward a point to inspect the terrain. **End** opens or hides command panels. Right-drag pans from the edge. The visible minimap and score letters accept destination orders.
- At wide zoom, ground units use filled squares, buildings hollow squares, aircraft diamonds and ships rings. Select a flagship to see its exact role and use a scout to spot targets for [experimental artillery](army.md#experimental-factory).

These lineups are for local play with AI. The private LAN Fronts mode has separate maps and rules.
