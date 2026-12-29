# Abner Empires military expansion

**Design proposal • 26 December 2026 • Turn-based campaign • Baseline 1.7.0**

**Implementation update.** All 32 additions are in the single local 1.12.0 campaign build. The milestones below preserve the original proposal. Use the [player guide](../empires/PLAY.txt) for the controls and final rules, including the separate slots for specialist aircraft. See [verification](validation/armed-forces.md) for the campaign results.

Grow from **8 to 40 military types** in five playable updates. Keep the opening small. A player who builds a Barracks should face a decision about the next battle before learning an entire army list. Each new unit needs a distinct order, a situation where it earns its cost and a response the opponent can already use.

Start with **Spearmen and Cavalry**. If three units on a border can force both players to reconsider where and when they attack, the first milestone is working. Add Shield guard, Battering ram and Galley to complete that release. Hold the other 27 additions until that first set works for humans and the AI.

This is a plan for the [Empires campaign](features/empires.md). All future versions, costs, stats and timings below are proposals. Workers and settlers stay civilian. A general remains a formation bonus at twelve soldiers. Promotions, training, refits and cosmetic variants do not increase the count.

## Delivery order

The totals are cumulative. Each row after 1.7 is a proposed minor version, with patch releases available for balance and save fixes. Ship by playtest results.

| Version | Focus | Added | Land / Sea / Air | Total | Playable test |
| --- | --- | ---: | --- | ---: | --- |
| 1.7 | Current roster | — | 5 / 1 / 2 | **8** | Reproduce existing campaigns, orders and saves before adding any unit. |
| 1.8 | Early combined arms | +5 | 9 / 2 / 2 | **13** | Play both sides of a three-unit border fight. A galley can scout an actual coast. |
| 1.9 | Amphibious warfare | +6 | 11 / 6 / 2 | **19** | Land three trained soldiers without a port and prove either side can stop the crossing. |
| 1.10 | Mobile warfare | +7 | 16 / 6 / 4 | **26** | Raid a road, resupply a column and protect it from a spotted air attack. |
| 1.11 | Fleet warfare | +6 | 16 / 10 / 6 | **32** | Use escorts, sonar and aircraft to defend a crossing against submarines. |
| 1.12 | Deep operations | +8 | 20 / 12 / 8 | **40** | Play a carrier strike, an airborne landing and a highland siege with viable defenses. |

### Why start here?

In the [1.7 validation](validation/worker-auto.md), patrol boats appeared in 315 of 864 automated games and aircraft in 781. Those counts tell us whether a force was deployed. A ship that never reaches a fight still counts. The first naval experiment should put a cheap ship at the Port, give it somewhere useful to sail and measure what it accomplishes.

Conquest also varied with distance. Dominion won 70 of 288 Classic matches and 16 of 288 Vast matches. A cavalry rush could make Classic worse. Sea landings, road support and airlift could make distant objectives reachable on Vast. Test those hypotheses separately before changing victory targets or army strength.

## How a battle should feel

**First campaign.** You spot two archers behind an infantry guard on the road to a capital. You have three slots. Two cavalry and a scout could cut around the road, but the enemy has just finished a Barracks. Your scout sees spears on the open flank. You can detour toward a different city now or wait for archers to soften the spears. The attack preview shows the effect of a brace before you commit.

**First balance test.** Before Steel, a city can spend 20 work on two infantry, 18 on one spearman or 26 on one cavalry unit. With two soldiers already holding a pass, the infantry batch needs a second vacancy. A single spear fits now. On grassland, one cavalry unit attacking an exposed archer starts at 5 + 2 attack against 3 defense. Against a braced spear it starts at 5 against 4 + 3. These are base matchup values before national and formation bonuses. Test a second attacker after the brace is spent, then swap sides and terrain.

**First naval landing.** At a Harbor, select a transport and load two marines and an archer already at the coast. The manifest shows who leaves shore and whether the city will lose its last guard. Next turn, move behind a frigate. The opponent sees the convoy and has a turn to block the beach. If the beach stays open, unload on the following turn. The marines cover the group while the archer waits for the next turn. Taking the city still requires a land attack.

**Late campaign.** On a Vast map, a player pursuing Discovery can keep research going by using a destroyer and mobile flak to protect one route. A rival pursuing Dominion can risk a carrier group or spend the same production on a land push. The peaceful player can break the assault by targeting transport and supply.

| Formation capacity | Example force | Use it for | What breaks it |
| ---: | --- | --- | --- |
| 3 | Spearmen, Archer, Infantry | Defend the road through a pass | A second route or repeated volleys |
| 6 | 2 Infantry, 2 Archers, Shield guard, Battering ram | Attack an early fortified city | Cavalry catching the ram on open ground |
| 9 | 3 Marines, 2 Riflemen, 2 Archers, Artillery, Combat engineers | Build a beachhead in three transport loads | Defenders occupying the landing hexes |
| 12 | 3 Tanks, 3 Riflemen, 2 Artillery, Mobile flak, Mobile radar, Supply column, Combat engineers | Sustain a push under air cover | A severed road, deep bombardment or a second air raid |

These are suggested army compositions. Train in cities, then march, gather or transport the troops into position. Never create a soldier by clicking an empty formation slot.

## Roster and starting balance

**Work** is city production for one unit unless marked as a batch. **Rating** gives attack/defense per land soldier, maximum sailing steps per ship or base mission radius in hexes for aircraft. Higher building tiers satisfy lower requirements. Unlocks joined by + are all required in the producing city or its nation's research. The design codes use L for land, N for naval and A for air.

### 1.7 · Current roster

These eight types are available in 1.7. Archers and rangers refer to the same unit in older text.

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| L01 **Infantry** | Any city | 20 / batch | 3/4 | Entrench to protect a crossing or keep a city occupied. Train two per batch, three with Steel. | Volleys and attacks from rough cover. |
| L02 **Scout** | Any city | 16 | 3/2 | March three extra steps or reveal five hexes. Hunt isolated archers and guns. | An infantry screen can stop a lone scout. |
| L03 **Archer** | Any city | 20 | 4/3 | Volley from two hexes, three with Steel. Fight well in forests and highlands. | Scouts close the distance. Avoid fighting them alone. |
| L04 **Tank** | Engines | 34 | 8/6 | Screen nearby troops and break through on open ground. | Artillery, forests and highlands. |
| L05 **Artillery** | Steel | 30 | 4/2 | Bombard armies and ships from three hexes, four with Engines and five with Computing. | Scouts can catch guns without an escort. |
| N01 **Patrol boat** | Engines + Naval station | 38 | Move 5 | Fire at ships within two hexes or adjacent troops ashore. | Keep artillery inland and cover the approach. |
| A01 **Fighter** | Engines + Airbase | 48 | Radius 5 | Strafe a stack or save the sortie to intercept a bomber near the base. | Draw out the interception or strike outside cover. |
| A02 **Bomber** | Engines + Airbase | 58 | Radius 7 | Hit a visible target and hostile forces in its six neighboring hexes. | Spread out and keep a fighter ready. |

### 1.8 · Early combined arms

**How do I break the border defense?**

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| L06 **Spearmen** | Barracks | 18 | 3/4 | Brace to cancel one mounted charge and gain +3 defense against it until moved or used. | Shoot from outside melee range or go around the position. |
| L07 **Cavalry** | Metallurgy + Barracks | 26 | 5/3 | March two extra steps. Charge on grassland or dunes for +2 attack against exposed bows or guns. | Brace spears or hold forest and highlands. |
| L08 **Shield guard** | Writing + Barracks | 22 | 2/5 | Form a shield wall to prevent one casualty from an archer volley before your next turn. | Fire a second volley or engage in melee. |
| L09 **Battering ram** | Metallurgy + Garrison | 28 | 1/1 | Breach with an escort during a city assault. Ignore up to four points of wall defense for that assault. | Attack the exposed escort in the field. A ram cannot occupy a city alone. |
| N02 **Galley** | Navigation + Port | 24 | Move 4 | Scout coastal waters, reveal three hexes and ram an adjacent vessel. Stay within one hex of land. | Block a strait with another galley or cover it with artillery. |

### 1.9 · Amphibious warfare

**Where can I open a second front?**

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| L10 **Marines** | Steel + Harbor + Barracks | 28 | 4/4 | Secure a beach. Gain +2 defense until your next turn after disembarking on unguarded land. | Defend the beach itself or bombard the landing party. |
| L11 **Combat engineers** | Steel + Garrison | 24 | 2/3 | Clear a raid on an adjacent friendly road or fishery, or cut a temporary trail through one rough hex for the turn. | Deny access to the crossing. Engineers cannot build civilian improvements. |
| N03 **Troop transport** | Steel + Harbor | 32 | Move 4 | Carry up to three real soldiers to a coast without a port. Unload once per turn. | Intercept with a galley or frigate. It has no weapon. |
| N04 **Frigate** | Steel + Harbor | 42 | Move 3 | Fire a broadside at a visible ship two or three hexes away, including across a narrow bay. | Close to one hex with a galley or attack from the shore. |
| N05 **Privateer** | Steel + Harbor | 34 | Move 6 | Raid one adjacent enemy fishery or coastal road, suspending it for the next owner turn. | Block the approach with escorts or clear the raid with engineers. |
| N06 **Fleet tender** | Steel + Harbor | 36 | Move 3 | Spend an action to restore one hull point to an adjacent ship. Cannot repair itself or another tender. | Focus fire on the unarmed tender or finish a damaged ship. |

### 1.10 · Mobile warfare

**How do I keep an army moving under fire?**

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| L12 **Riflemen** | Steel + Garrison | 26 | 5/4 | Set overwatch for +3 defense against the first melee attack before the next turn. | Bombard first or draw out overwatch before the main assault. |
| L13 **Anti-tank gun** | Engines + Garrison | 30 | 3/3 | Dig in to cancel the armor matchup bonus and gain +4 defense against one armored assault. | Flank with infantry or bombard the position. |
| L14 **Mobile flak** | Engines + Garrison | 32 | 2/3 | Cover the formation and adjacent hexes. Reduce one hostile air strike by one casualty. | Attack the gun by land or send a second sortie. |
| L15 **Armored car** | Engines + Foundry | 28 | 4/3 | See three hexes on roads. Cut the enemy road under the car for one owner turn. | Guard junctions or repair with combat engineers. Anti-tank guns threaten cars. |
| L16 **Supply column** | Engines + Factory | 30 | 1/2 | Resupply an adjacent ready formation from a connected friendly road for two extra march steps this turn. | Sever the road. Supply cannot refresh a spent action. |
| A03 **Observation plane** | Engines + Airstrip | 32 | Radius 6 | Survey a two-hex radius until turn end to spot for artillery. Cannot reveal submerged vessels. | Station fighters or flak to turn it back. Keep reserves beyond the survey. |
| A04 **Air transport** | Engines + Airbase | 46 | Radius 8 | Airlift up to three ready foot troops between friendly operational airfields. Arrivals are spent. | Intercept the route or disable the receiving city. |

### 1.11 · Fleet warfare

**Can I keep a sea lane open?**

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| N07 **Destroyer** | Engines + Naval station | 44 | Move 6 | Sweep for submarines within two hexes and depth-charge one adjacent detected boat. | Keep the submarine outside the sweep or use surface guns. |
| N08 **Submarine** | Computing + Naval station | 56 | Move 4 | Dive to hide, then torpedo a ship within two hexes. Firing reveals the boat through the enemy response. | Send a destroyer ahead. Adjacent vessels detect it. |
| N09 **AA cruiser** | Electricity + Naval station | 52 | Move 4 | Cover friendly ships within two hexes against one air raid. Retain a short surface gun. | Use submarines, shore guns or a second wave. |
| N10 **Battleship** | Rocketry + Naval station | 84 | Move 3 | Fire heavy shells at visible ships or shore formations up to four hexes away if stationary. | Submarines and torpedo bombers threaten an isolated ship. |
| A05 **Torpedo bomber** | Engines + Airbase + Harbor | 54 | Radius 6 | Strike a single ship or detected submarine for up to two hull points. | Escort with a cruiser or keep fighters in range. |
| A06 **Gunship** | Computing + Airbase | 60 | Radius 4 | Pick off exposed armor in a visible formation instead of spreading casualties. | Escort tanks with flak or maintain fighter cover. |

### 1.12 · Deep operations

**Which expensive capability is worth delaying a victory project?**

| Unit | Requires | Work | Rating | Battlefield job | Counterplay |
| --- | --- | ---: | --- | --- | --- |
| L17 **Airborne infantry** | Computing + Airbase + Military academy | 36 | 4/3 | Use an air transport to drop on visible, vacant legal land within four hexes. Arrivals are spent. | Guard landing sites, patrol the route and counterattack before they regroup. |
| L18 **Rocket battery** | Rocketry + Factory | 54 | 3/2 | Salvo at range four to six. Hit the target and two marked adjacent hexes, then reload for one turn. | Spread out or rush inside its minimum range. |
| L19 **Mobile radar** | Computing + Factory | 38 | 1/3 | Link to one ready friendly flak gun or fighter to extend its protection by two hexes this turn. | Raid the radar or exhaust its partner’s single reaction. |
| L20 **Siege walker** | Fusion + Military academy + Power grid | 92 | 9/6 | Lead an escorted siege over highlands without the tank penalty. Ignore up to six wall defense. | Use anti-tank guns and artillery. Slow, expensive and cannot breach alone. |
| N11 **Fleet carrier** | Computing + Naval station + Air command | 100 | Move 3 | Embark two existing fighters or torpedo bombers. Launch from the deck if stationary. | Hunt with submarines or strike the ship after the fighters commit. |
| N12 **Minelayer** | Electricity + Naval station | 40 | Move 4 | Lay a visible defensive mine in owned water. First enemy ship to enter loses one hull point. Limit two per ship. | Send a destroyer to clear the mine or sail around it. |
| A07 **Electronic warfare plane** | Computing + Air command | 52 | Radius 6 | Suppress one visible flak gun or cruiser reaction for the turn if the sortie gets through. | Intercept with an independent fighter or overlap defensive coverage. |
| A08 **Interceptor** | Rocketry + Air command | 56 | Radius 6 | Reserve a long-range patrol to turn back one hostile sortie, including electronic warfare. No ground strike. | Draw out the patrol with reconnaissance or attack its airfield by land. |

## Rules that make the roster playable

### Research, production and training

- Give Verdant, Tideborn, Dominion and Meridian access to every role. Let food, credits, work, science and geography influence the timing. Show the earliest available response to an enemy on its inspection card.
- Reuse the current research tree and five-slot research queue. Barracks lead to Garrison with Metallurgy, then Military academy with Writing. Navigation opens the Port, Steel the Harbor and Engines the Naval station. Airstrip starts with Steel, Airbase with Engines and Air command with Computing. Retain Foundry, Factory and Power grid as the industrial line. Check the actual prerequisites for each branch. Researching Computing alone does not grant Engines.
- Keep one active city project and five total slots shared by all production. Show work, estimated turns, upkeep, prerequisites, free berths and eligible launch hexes before queuing. A blocked deployment keeps its work. Explain the fix and offer another legal launch tile or rebase destination. No automatic deletion or free completion.
- Preserve the existing opening and founding crews. Only settlers found cities. Fill vacancies up to two workers and three soldiers from the current five land types using the existing terrain and technology rules. Keep existing escorts. City Muster still grants infantry only. Barracks, academies and fortified troops never spawn units in the field.
- Keep the three-soldier limit until the first Military academy trains officers. With officers, allow six, nine with Steel and twelve with Engines. Only land soldiers trained or mustered at a local Military academy gain the existing +1 attack and +1 defense. Keep three veteran ranks, chosen traits and the full-formation general. A newly built academy does not retrain an existing army.
- Keep land upkeep at one credit for every complete six supply across the nation. Start new foot troops at one supply, cavalry, cars, towed guns, rams, mobile flak, radar and supply columns at two, rockets and tanks at three and walkers at five. Count embarked soldiers once. First test ships and aircraft under the existing production and capacity rules without adding upkeep. Revisit that choice if long games accumulate unused fleets.
- Offer optional refits starting in 1.10. Try Infantry → Riflemen, Scout → Armored car and Galley → Frigate. Require a qualifying friendly city, or an adjacent Harbor for a ship. Charge the positive difference in work per unit rounded up, minimum eight work, through the normal queue. Reserve the original unit and continue charging its upkeep until completion. Preserve rank, traits, academy status and damage. Cancel safely on capture, departure or disbanding. Preview lost abilities and allow the player to keep the old role.

### Combat and counterplay

- Use **Q** for the selected type's signature action. Mark valid hexes and give a short reason for invalid targets. Show base values, terrain, training, counters, ready reactions, predicted losses and whether a defender can be removed. Only show facts the acting player can know.
- Ordinary and reaction orders share the readiness budget. A prepared response lasts until used, moved or the owner's next turn. Each defender may spend at most one protective reaction per incoming order. Select the best eligible effect, then break ties by stable position and unit ID. A second attack can draw on another ready defender. No reaction chains. Keep existing 1.7 actions working as documented.
- Pair matchup bonuses one for one. One braced spear answers one charging cavalry unit. Shield protection and siege reductions apply once per formation. A ram or walker needs another occupying troop in the assault. Use the largest eligible breach against actual Fort, Bastion and Citadel defense. Never subtract population, training or terrain as wall defense.
- Forest and highlands keep their defense and archer advantages. Cavalry cannot charge through occupied hexes or apply a charge in rough terrain. Tanks keep their rough-ground penalty. A combat engineer's trail changes movement for friendly troops until turn end and never changes defense, ownership or worker improvements.
- Use normal visibility, border, alliance and war rules for all damage, raids, flights and landings. Ranged fire leaves at least one land defender on each affected hex. Apply that rule separately to every splash target. Only an eligible land assault can take an occupied city. Air and sea attacks cannot transfer ownership. Road and fishery raids interrupt service temporarily. Repeated raids refresh a single timer.

### Ships, passengers and aircraft

- **Sea lanes.** Keep one ship per water hex. Require a free adjacent launch hex and check connected water before recommending a fleet. Start galleys, privateers, submarines and support vessels at two hull, ordinary warships at three and battleships and carriers at five. Default to one hull damage, two for torpedoes and heavy shells. Show range and durability. Respect borders at each step. A hidden ship cannot leak its location through the path preview. On contact, stop at the last legal hex and reveal the encounter.
- **Convoys.** Preserve friendly port transfers. A transport loads or unloads up to three real, ready land soldiers from or to one adjacent legal hex instead of sailing. Permit an unguarded enemy beach only during war. Require capacity, visibility and an uninterrupted path. Transferred units cannot attack or claim land on arrival. If the beach is blocked, keep the manifest aboard. A sinking loses the cargo with an explicit warning before loading. Use one owner and one location per soldier, including during save, defeat and surrender.
- **Airfields.** Propose one utility berth at an Airstrip for a spotter or incoming airlift, two flexible berths at an Airbase and four at Air command. Preserve existing fighter and bomber allocations on import. Keep one sortie per aircraft and the existing +2 radius at Air command. The aircraft returns to its origin after an airlift. Check destination troop space before takeoff. If intercepted, spend the sortie and leave passengers safely at origin. No free second move.
- **Carrier operations.** Transfer two existing compatible aircraft at a friendly base. A transfer spends their sorties. A deck that launched cannot sail that turn. A sunk carrier loses the aircraft still aboard. Interceptors remain land-based. Preview the entire risk.
- **Information.** Detection is evaluated separately for each nation and its allowed allies. Submarines reveal themselves on firing or contact. A destroyer can choose to sweep a visible mine instead of attacking. Mines trigger only against enemies at war and expire on owner elimination or loss of their parent minelayer. A radar link adds range once, never an extra shot.
- **Map design.** Keep old seeds and the connected land route between capitals. Add optional new-campaign strait and island scenarios with contested fisheries, more than one landing beach and a sea crossing that shortens the journey. Verify a useful route exists before the AI invests in transports. An isolated lake should never force a naval investment.

## What the player sees

Keep the map available for issuing orders. **T** opens city training. **F4** still goes directly to fleet and air orders, **F3** cycles ready ships, **U** opens the roster and **N** finds recent deployments. Preserve 0 for the full formation and the existing 1–7 type shortcuts, including 6 for workers and 7 for settlers. Do not renumber old shortcuts as research changes.

Show **Can train** first with Land, Sea and Air filters, then a role filter for front line, ranged, recon, transport and support. Offer **All units** to inspect missing buildings and research. Select a type by portrait or keyboard focus. Keep the last filter per city. Every entry gets a distinctive silhouette, domain marker, cost, finish turn, ability, best target and weakness. Disable invalid orders with a reason. The compact selected-hex list shows only types present, their counts, readiness and promotions. Keep right-click movement, Shift splitting, gathering, fortification, auto-explore, turn reminders and hotseat privacy.

Teach one situation per update in a short playable drill with an AI opponent. Award success for the actual objective, such as getting three soldiers ashore alive. Include the opposing viewpoint so players learn how to counter the new threat.

## How the AI should use the roster

1. Pick a mission from geography, victory plan and visible threats. Examples include guarding a pass, opening a beachhead and protecting a research city. Prepare a low-cost escort before enemy contact on a contested coast.
2. Score legal builds by arrival time, role missing from the force, terrain, upkeep and observed opponents. Compare against an economic project and against doing nothing. Decay old sightings. Never inspect hidden formations, submarines, private queues or research unless diplomacy or espionage actually revealed them.
3. Plan a complete operation before starting a specialist. A transport needs available soldiers, a staging tile and a reachable beach. A ram needs an escort and a city objective. An electronic warfare plane needs a visible defense and a follow-up attacker.
4. Issue orders through the same checks as the human player. Replan if a port is blocked or an ally occupies the destination. Record why the AI chose or rejected a unit in local test runs. No new remote analytics.

## Implementation order

| Work package | Change | Required evidence |
| --- | --- | --- |
| 1. Preserve the baseline | In [world.h](../empires/world.h) and [world.cpp](../empires/world.cpp), give units permanent IDs, explicit domains and capability flags. Separate troop projects from building flags and roster position. Replace the four specialist counters, derived infantry and loops ending at Worker. Audit every bit shift, training lookup, readiness, casualty and victory calculation. | A campaign restricted to the original eight types produces the same deterministic outcomes and the same costs. No ship, aircraft or civilian accidentally occupies a land slot. |
| 2. Migrate saves | In [storage.cpp](../empires/storage.cpp), read bounded numeric format versions, including multi-digit versions. Migrate formats 1–8 through their existing rules into a version 9 model with bounded entries for present types. Use new campaign and archive slots, leaving originals intact. Version further changes to cargo, mines and flight state. | Import every supported format, including oversized legacy reserves. Round-trip a densely occupied Vast world. Measure against the current 384 KiB limit before setting a tested bound. Reject invalid IDs, duplicates, impossible capacities, bad checksums and truncated saves safely. |
| 3. Play one border fight | Add L06 and L07 across training, movement, combat previews, resolution, saves and [rival behavior](../empires/rival.cpp). Give both real artwork and test their shortcuts in [field panels](../empires/field_panels.inl). | A human and the AI can each win the same scenario by using terrain or timing. Replaying from a saved brace reproduces the result. |
| 4. Finish 1.8 | Add L08, L09 and N02. Generalize [unit art](../empires/minis.cpp), [command controls](../empires/command_panel.inl) and [ship orders](../empires/naval.inl). Replace fixed-size button rows and use only the visible artwork pages at each zoom level. | All 13 types are selectable. Run actual city queues, human drills, AI campaigns, campaign reloads and a native UI pass before starting the next update. |
| 5. Add one operation per release | Build 1.9 cargo and shore rules, 1.10 road effects and [air missions](../empires/sorties.inl), 1.11 hidden fleets and 1.12 carriers and combined operations. Give each its own implementation task, art, AI, tutorial, regression tests and measured results. | Every new effect survives save and reload exactly once. A saved convoy can finish its trip. A spent reaction stays spent. A concealed unit stays concealed. |

**Tactical battles are a separate decision.** The [3D Theater](../empires/battle/README.md) currently receives aggregate battle values. Keep the campaign's terrain and matchup effects in that calculation. Explain the distinction on the command screen. A possible 2.0 project would pass versioned composition, map it to tactical squads and reconcile casualties by type. Require cancellation without campaign changes and test old mission compatibility before promising that every new campaign model will appear in Theater.

## How to decide whether a wave is ready

- **Rules.** Test every new ability against a favorable target, a counter, an illegal target, a second use and a save between turns. Verify 3/6/9/12 limits, repeated five-slot projects, graduation, veteran splits, refits, captured cities, embarkation, interception, alliances and peace. No negative counts, duplicated soldiers, leaked fog information or stalled turns.
- **Balance.** Compare equal production budgets and arrival times, including building costs and batches. Run paired battles with sides exchanged in the open, forest, highlands, fortified cities and coastal bottlenecks. Require a reproducible win for the intended role and a reproducible response available no later than the threat. Treat a role that wins everywhere as a redesign candidate.
- **Usefulness.** Record eligible campaigns, queued and completed units, first useful action, losses, construction work and mission results per map size. Count interceptions, safe deliveries, defended turns, raids, repairs, revealed targets and enabled captures as well as kills. Flag a unit for review after 30 eligible campaigns if it was never selected, or after 20 deployments if fewer than a quarter contributed. Check human play separately. Merge or drop roles that stay redundant.
- **Victory and pacing.** Repeat both 432-game samples and the 72 nation, map-size and victory checks from 1.7. Require all six paths to remain achievable on each size. Investigate any missing path in the pooled sample, any shift over five percentage points by map size, or a median length change over 15%. Check Classic rushes and Vast travel times separately. Check whether late projects actually finish before victory. Move an unlock earlier if it rarely sees play.
- **Human play.** Play a hotseat match and solo drills at close and strategic zoom. Have another player select a single type from a mixed formation, explain a predicted counter and train a response without help. Check small-window layouts and keyboard-only roster navigation. Compare turn time and memory with the same Vast seed before and after.
- **Build checks for each implementation.** From the project root run `empires\build.cmd test`, `build\empires\rivals.exe --alternate` and `empires\build.cmd`. Run the built `Empires.exe --verify` in an isolated writable directory and `empires\battle\verify.ps1` using test data. Record outcomes before packaging. These are future tests.

**First decision point.** Keep the 1.8 scope small enough to play both sides of the border fight before investing in transports or aircraft. Approve the next wave only if the AI deliberately braces, flanks and finds a useful sea route, and a player can see why each action worked.
