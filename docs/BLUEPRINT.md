# Abner | Breakwater

Blueprint v50 | Windows x64, Android and browsers | 2026-12-28 | Abner v3.7.1, Empires v1.18.0, Android v1.19.0 preview, LAN v0.1.0 and Worlds v0.3.0 candidate

## 1. Overview

[Abner Worlds](features/worlds.md) adds public internet rooms on Vercel and Convex. Players verify their email, invite friends and keep a private match record across both games. [ADR 0025](decisions/0025-worlds.md) covers the WebAssembly engines, accounts, production boundary and capacity.

The [browser host](features/browser-rooms.md) lets independent commanders enter real-time Frontier games or turn-based campaigns from separate devices on one private LAN. [ADR 0024](decisions/0024-browser-rooms.md) defines the browser and native process boundary. The desktop and browser editions of Abner share persistent group Follow orders for mobile units.

[Empires on Android](../empires/android/README.md) uses the same C++ campaign and field simulation, an Android touch interface and OpenGL ES for live battles. The [mobile build decision](decisions/0023-empires-android.md) keeps Android packaging and local saves separate from the Windows programs.

A single player commands a 3D force across a coastline. From one HQ, decide which deposits to claim, where to build and how many units the grid can sustain. Follow an engineer on the shore or zoom out and direct several groups across the map.

Breakwater offers ten linked operations and 25 skirmish maps. All 12 Frontier maps offer Colossal variants with up to eight HQs. Commander Academy teaches the standard roster in live exercises. Career adds persistent ranks and three worlds to conquer. After a match, compare your army with each rival's and choose one change to try next time. [Strategic Command](features/strategic-command.md) adds optional private co-op in the 3D battle. Fronts remains a separate private LAN game.

The [3.6 duel](features/private-duels.md) gives each of two people an independent fixed HQ. The host runs the same simulation at normal speed with private per-seat orders. [ADR 0020](decisions/0020-private-duels.md) covers private views, link loss and profile isolation.

The 3.5.0 build includes battalion plans, supply chains, destructible bridges, fires and diplomacy. Review a finished battle in 3D or branch into practice. Custom scenarios support a chain of objectives and mastery detachments. [ADR 0019](decisions/0019-strategic.md) defines ownership, progress and file boundaries.

**Field Command** | [Decision 0018](decisions/0018-field-command.md) covers the new career records, checkpoint compatibility and offline scope. [Test evidence](validation/field-command.md) lists outstanding release work.

## 2. Goals

**M0** | Build one Windows executable with 40 packed models. Keep development tools, original Blender files and concept images out of the player download.

**M1** | Support both HQ types on 25 standard battlefields, from 192 x 120 to 576 x 360. Offer 13 duel maps and 12 Frontier maps with one to three computer rivals.

**M1** | Teach the first capture in ten practice steps. Let players chain orders, stamp up to 100 sites, send completed groups and take over an automatic opening.

**M2** | Make all 30 campaign stars attainable. Keep the highest difficulty cleared and every earned star across retries. Preserve skirmish settings.

**M3** | Keep three careers independent. Offer 50 combat progression levels, continuing service ranks, 25 connected provinces, six checkpoints per profile and ten recent battle records. Preserve the regular skirmish opening.

**M3** | Let players compare armies after a match, send a ready squad by air, move a misplaced building and assign engineers to a short route.

**M4** | Let players command allied armies and issue orders at the edges of 1,152 x 1,152 maps. Support long-range siege with warning time for defenders.

**M5** | Move a mixed army to an island, call for transport and assign an allied escort. Resume that battle and review a sampled turning point. Share a versioned challenge without sharing profile data.

**M7** | Let a friend join a separate 3D army on the same private network and reconnect to an interrupted match.

**M8** | Run [private 3D matches](features/private-duels.md) with two to four command seats, allied pairs, AI and an optional spectator. [ADR 0021](decisions/0021-private-teams.md) defines the seat, team and visibility boundaries.

**Empires 1.18** | [Abner Empires](features/empires.md) runs a turn-based campaign with local multiplayer and optional 3D tactical missions. Grand and Epic wrap east and west for navigation, sight, trade and combat. The largest map has 5,856 tiles. New campaigns generate hidden capital positions on launch. [First contact](validation/empires-contact.md) unlocks diplomacy and comparisons for each encountered nation. Version 14 saves track origins, contacts and outcomes, import previous campaigns and preserve ranks through ten, siege damage, paused civilian queues and wartime training. [War mode](features/empires.md#war-mode-and-city-walls) shifts city labor toward land recruitment. Each wall tier buys one reinforcement turn. City production shows available choices and explains locked projects. Road, port and capital trade connections supply services and let smaller cities develop sooner. Players can review orders or end a turn directly. Taking unguarded civilians starts a war. Units move independently of civic orders. Troops can explore automatically or fortify a position. Terrain affects combat, sight and local income. Cities recruit soldiers and existing troops reinforce field positions. Workers automate local or national projects and work fisheries from shore. [Desert development](features/empires.md#desert-development) adds gold, oases, trading posts and solar farms. The campaign fields 20 land, 12 naval and eight air types. Detailed ship and aircraft miniatures share the land unit renderer. City upgrades unlock trained recruits, troop transports, carrier operations, airlift and layered defenses. [Campaign checks](validation/armed-forces.md) cover saved formations, production and rival deployments. Settlers found cities with workers and a garrison. Banking and Engines unlock city buildings. Domestic roads distribute food and spare work. Rivals can negotiate reciprocal passage alongside trade. National research and city production each have five slots. City alerts surface stalled training. Standings for known nations compare research and [five outcomes](validation/empires-outcomes.md). Control all original capitals, sustain thriving cities and income, retain cultural gains, maintain diplomatic agreements or establish an off-world colony. Unfinished campaigns end in a draw at round 120. Each nation can win by any path. Military academies, veteran choices, solo defense decisions and timed peace talks shape wars. [ADR 0022](decisions/0022-empires.md) covers isolation, persistence and the field command process.

## 3. Strategy and architecture review

**Match flow** | Win32 input and AI feed a shared C++ simulation. It checks orders, movement, resources and scoring 20 times per second. Missions add timed rewards to existing beacons. Pausing freezes match, cache and support timers.

**Presentation** | Direct3D 11 draws terrain, models, shadows, surf and particles. Direct2D draws controls and the live map. The renderer simplifies distant terrain and drops fine motion at strategic zoom. A separate audio thread reads settings and cue flags without touching the match.

**State** | A mission or province supplies its own rules. Leaving restores the skirmish setup. The game validates a checkpoint before changing the active match. Recording the last completed save ID prevents duplicate rewards.

**Tradeoff** | Sample positions and scores for playback. Count events directly for army reports. A separate manual save holds the full simulation for resuming play.

## 4. Data concepts

### Local profiles and operations

**Local files** | Close the game before backing up %LOCALAPPDATA%\Abner. Each profile slot links one player's opening and rules to their local logbook.

**profiles.txt** | Each of three profiles holds the six regular rule sets, its Colossal settings and up to five examples of 100 opening steps each. Format 6 adds Colossal rules. Versions 1 through 5 remain readable.

**templates.txt** | Three saved base layouts store offsets for up to 100 buildings each. A unit mix per production line records what to train. Builders pay per site as metal arrives. Format 4 stores separate quick and batch passenger lists for naval yards and airfields. Earlier loaded flights keep the two-tank, two-flak preset.

**breakwater.txt** | ABNER_LOG 2 stores sound, camera, display and opening preferences. Each slot has a match count, wins and ten pairs of star flags and best difficulty. Version 1 imports the original six pairs.

**career-N.txt** | ABNER_CAREER version 11 separates player production from combined team results for adaptive commanders. Version 8 supports results for eight sides. It stores lifetime combat honors, per-battle economy, rank, five ten-rank skills, objectives, medals, unit records, appearance, conquest, Academy progress and ten recent results. Earlier careers remain readable.

**checkpoint-N.bin** | Format 17 carries battalion orders, living terrain and diplomacy when present. Format 16 preserves waiting construction orders and the single relief engineer hire. Paid sites retain their IDs and unpaid plans retain exact coordinates. Format 15 adds optional Rare Earths balances, progress, research and pickup labels. Rebuild deposit positions from the public layout and count active extractors after restoring entities. Format 14 stores per-side preferences learned from previous results. Format 13 adds the frozen playstyle, personal production and short-term scouting memory. Format 12 stores command directives and convoy state. Format 11 adds large maps, team seats and control, experimental production and pending impacts. SESSION2 saves the pre-battle lineup. Format 10 saves combat totals, partial reporting and the source of active fallout. Format 9 stores exact passengers for custom transport orders. Format 8 saves specialist abilities, crew ranks, recovery orders, wrecks and the wider army ledger. Format 7 adds public supply pod locations, cargo and collection state. Formats 3 through 6 remain readable with drops disabled. Check the checksum, profile and conquest turn before loading.

**Campaign** | Each win earns a star. Two more are available for the extra goal and cache target. Winning replays add missing stars. Draws, losses and abandoned games award none.

| Operation | Battlefield | Win condition | Extra goal | Caches |
| --- | --- | --- | --- | --- |
| First Light | Riven Sound | Drain 450 points or lead at 12:00 | Run three extractors together | 1 |
| The Courier | Serpent Reach | Return three flags or lead at 12:00 | Finish an airfield | 1 |
| Copper Crown | Copper Wells | Hold C for 240 seconds or lead at 14:00 | Score on three beacons at once | 2 |
| Lockkeeper | Foundry Locks | Lead on points at 16:00 | Reach HQ tier 3 | 2 |
| White Silence | Icebreaker | Break their HQ after 08:00 or lead on HP at 15:00 | Run all three factory types together | 2 |
| Breakwater | Starfall | Lead on points at 20:00 | Score on six outposts at once | 3 |
| Crater Crossing | Luna Crater | Hold C longest at 22:00 | Four landings and tank control of C | 3 |
| Glass Curtain | Glass Harbors | Break HQ after 16:00 or lead on HP at 24:00 | Shield HQ and flak together | 3 |
| Sky Bridge | White Narrows | Lead on points at 26:00 | Two orbital deliveries and four posts | 4 |
| Crown of Tides | Crown Marsh | Lead on points at 30:00 | Seven posts and active land, sea and air forces | 5 |

**Tide Cache** | Every 100 seconds, the marked beacon pays the side scoring there. The reward starts at 180 metal. Each missed delivery adds 60, up to 300. A payout resets the reward to 180. Two missed deliveries make the third worth 300 metal.

### Commander progression

**Experience** | Completed player matches give 150 XP plus 10 per full minute, up to 150 more. Captures give 20 each and completed buildings give 5 each, together capped at 200. Winning adds 350 on Easy, 450 on Medium or 550 on Hard. Matches under a minute earn a fraction of this XP. Practice and abandonment give none.

**Levels** | Each 1,000 XP adds a level. Career deployments and conquest apply earned starting bonuses. Regular skirmishes and normal operations keep their original starts.

| Level | Rank | Unlock |
| --- | --- | --- |
| 1 | Cadet | Career deployment and world conquest |
| 3 | Lieutenant | 120 extra metal |
| 5 | Captain | One extra hover engineer |
| 8 | Major | Three additional HQ power |
| 10 | Commander | Tier 2 HQ |
| 15 | Colonel | Extractor and reactor |
| 20 | General | Choose a land factory, airfield, depot, radar or reactor |
| 25 | Fleet Admiral | Obsidian flagship finish |
| 30 | Grand Admiral | Elite campaign |
| 50 | Supreme Commander | Service tours and Orchid paint |

**Skills** | Earn up to 50 refundable points. Industry, Fortress, Aerospace, Naval and Logistics each have ten ranks and new abilities at ranks 5 and 10. See [Career](features/career.md).

**Challenges** | Three daily goals rotate among captures, extractors, HQ survival and naval production. Weekly goals reward three Hard victories and wins on five distinct maps. The PC clock sets the UTC day and Monday starts the week. Missing a day costs no earned XP.

**Armory** | Training 10, 50 and 200 of a unit type earns 100 XP per milestone. Nine medals grant 500 XP each and unlock titles. They track metal, building, island captures, a narrow HQ escape, a Frontier comeback, victories on all 25 maps, one flagship kill, 25 veteran kills and 5,000 metal from wrecks.

**Elite** | Replay unlocked operations on Hard against rivals with tier 2 headquarters and 320 extra metal each. An Elite win adds 600 XP. At level 50, permanent service tours open. Skills and battlefield bonuses cap here. Past Prestige resets earn 49,000 XP each on migration.

### Provinces and orbital deliveries

**[Supply pods](features/space.md#free-supply-pods)** | Solo battles place mirrored rewards away from objectives at 45 seconds and every four minutes afterward. A single side with capture strength in the ring claims the cargo. Reserve production power before granting units. Pause and resume use the match clock.

**First landing** | Win Riven Sound in the southwest. Home stays safe. Capture a province adjacent to your territory to open its routes. Each holding beyond home adds 12 starting metal to future world battles.

**Discoveries** | Hold Rust Badlands for 120 additional metal, Glass Harbors for one engineer and Compass Lake for a reactor. Losing a relic suspends its benefit until recapture. Discovery rewards combine with career bonuses.

**Rival turns** | Each completed battle advances one turn. Rivals expand onto neighboring independent maps. Every fourth turn, a rival can threaten an exposed province once you hold four. Win there next or forfeit it. The game protects home and avoids cutting off entire branches.

**Starfall** | Reach the northeast border with 15 provinces and all three relics. A four-player Frontier match decides the stronghold across 20 outposts in 20 minutes. Victory unlocks a fresh conquest without clearing the career. Winning on all 25 maps is a separate medal.

**Orbit** | In Career deployments and World conquest, an orbital delivery visits one marked post at 01:30 and every two minutes thereafter. Each visit lasts 45 seconds. The display previews the next stop between visits. Regular skirmishes, practice and Breakwater operations keep their existing objectives.

**Claim a delivery** | Keep the post scoring for your side with capture weight inside its ring for 12 consecutive seconds. Losing the score or leaving the ring resets progress. Only one side can claim each delivery. An empty post or aircraft alone cannot earn it.

**Choose cargo** | Click Orbit to center the map on the post. Click the reward beside it before the claim completes to switch between 180 metal and a bundle of 4 crystals and 4 biomass. Each resource in the bundle caps at 99.

### Engineer crews and mobile support

**Capture route** | Select unpaired hover engineers and press J. Choose All or toggle individual letters. The crew divides reachable neutral and enemy posts, skips sites secured by allies and moves on after 20 seconds of stalemate.

**Capture nearest** | Set the number of posts, initially five. The letter filter still applies. Each post ranks by distance to its closest available engineer when you issue the order. The crew splits that shortlist, so a chain of short moves cannot add distant stops.

**Construction** | Choose 1 to 50 extractors or reactors for the entire crew. Each worker reserves legal sites within 60 map units. Unpaid sites wait for metal. Appending preserves movement too. Existing construction, repairs and transport commitments take priority.

**Efficiency** | In every mode, nearby active allied engineers count toward each worker's bonus within 12 map units, including the worker. Three or four engineers build and repair 10% faster. Five or more gain 20%.

**Mines** | Press K with an engineer. A land tile gets a Pulse mine. A water tile gets an Echo mine that also affects submarines. Each visible marker delivers one pulse of 90 base damage to opposing units on matching terrain within 3.5 map units. Aircraft, HQs and buildings are exempt.

**Mine orders** | Shift-click to queue several markers. Each requires three base seconds of work and 40 metal paid at completion. Orders wait for metal. Each side has 12 slots shared by orders and active markers. In Mines mode, Ctrl-click your own marker to retire it without a refund.

**Loaded transports** | Press U at a naval yard or airfield to [pick land vehicles](features/army.md#choose-passengers) for a landing carrier (8 seats) or assault dropship (4). The transport and passengers share one queue slot and add their full costs, ongoing power and training time. Each order retains its mix through sharing, repeat, saved batches and checkpoints.

**Landing** | Set a dry rally point or select the ready flight and right-click land or an accessible outpost. Each passenger becomes a separate unit on arrival. Empty flights still handle automatic pickup. With a dropship selected, U loads nearby passengers.

**Tidal surge** | Select a submarine and press F9. For eight seconds, friendly naval units within 12 map units of it gain 40% speed and recover 6 HP per second. The moving effect includes submarines. Overlapping surges apply once. The ability recharges 40 seconds after activation.

**Relocate** | Select one completed unit or building and press Y. Choose a legal destination within 16 map units. Pay 25% of the original metal cost, rounded up, with a 20-metal minimum. Esc cancels the preview for free. Mobile units need a reachable position and drop their old route.

**Restrictions** | HQs stay in place. Finish active transport, engineer, group or flag tasks first and unlink paired units. Buildings keep their tier and production queue. An extractor needs a free deposit.

### Economy and control

**Control** | More capture strength takes a site faster. Ties stall. Empty bases keep their owner. Aircraft have zero weight. Each scoring Frontier outpost earns one point per second. A sweep doubles the rate to 10, 20 or 40 points per second.

**Skirmish** | Standard starts give each HQ 520 metal and 6 power. Classic and Blitz start at 500 points. Classic is untimed. Blitz, Flag and Hill allow 10 minutes. Classic and Siege allow 10 minutes of HQ recovery. Siege compares HQ health at 15 minutes. Standard Frontier defaults to 20 minutes at 65% pace. Colossal Frontier defaults to 40 minutes at full pace with 20 outposts, 1,200 metal and 6 power per HQ.

**Industry** | Reactors supply 12, 18 or 24 power at tiers 1, 2 and 3. Producers train at 1x, 1.5x or 2x speed. The best Tech Core boosts training and construction. Units draw power continuously. Shortages pause production while existing units stay active.

**Heavy production** | Each completed land factory, naval yard and airfield supports one queued or active flagship of its kind. With a tier 3 HQ, Tech Core and reactor, convert an idle tier 3 land factory for 1,800 metal and 8 extra power. The new line replaces its Behemoth slot with one slot for [Skyfall or Bastion](features/army.md#experimental-factory).

**Work queues** | Engineers and walking HQs hold 256 orders. A reserved site waits for a builder and enough metal. Upgrades and the Tech Core project can also wait for metal. Tier and power limits still apply. Cancel unpaid orders for free. Satellite passes require immediate payment.

**Upgrades** | Upgrade one building or a selection of deployed units of one type. Upgrade all raises that type across the map. Skip unfinished, locked, fully upgraded and already queued targets. Completion fully repairs the hull. Shield charge and production progress stay unchanged.

**Crystals** | In career and conquest, each side starts with 5 crystals. Rock and tree counts accumulate across all units on that side. Every 10 rocks yield 1 crystal. Each active extractor adds 1 per minute and the HQ adds 1 every two minutes. In addition to metal, tier 2 costs 5 crystals and tier 3 costs 10. Orders can wait for either resource.

**Biomass** | Start at zero. Every 10 trees yield 1 biomass. Each scoring post adds 1 per minute. Training automatically spends 4 biomass for 30 seconds of 25% faster training across all producers. The timer pauses when all queues stall or go idle. Both stocks cap at 99.

**Recon** | Spend 250 metal and use 6 power for 20 seconds. The pass reveals rivals within 32 map units to your side only. Submarines require normal spotting. Recon recharges 60 seconds after activation.

**Repair** | Spend 400 metal and use 8 power for 15 seconds. Friendly mobile units within 18 map units regain 18 HP per second. Repair recharges 75 seconds after activation. Losing the Core never ends an active pass.

**Tactical nuke** | A tier 3 Tech Core can build one per side at a time for 5,000 metal. The project reserves 24 power for 120 seconds at normal pace. Low power pauses it. Players see a 12-second warning and an orange ring around the impact zone.

**Fallout** | For 45 seconds after impact, mobile units from any side within 15 map units take 10 damage per second before modifiers. Overlaps count once. Fallout and satellite repairs include aircraft and skip buildings and passengers.

**Terrain** | Riven Sound has 12 deposits, Twin Narrows 18 and Frost Divide 24. Other duels have 20 and standard Frontier maps have 40. Colossal variants have 112 deposits or 160 with eight HQs. Salt raises speed but limits sight. Reeds reduce speed, sight and damage taken. Trees and rocks yield metal once when cleared.

**Field Command records** | Profile format 9 restores legacy XP and adds retired battle IDs, tour progress and titles. Format 10 records shareable skirmish starts. SESSION3 records a stable run ID and independent save time. Checkpoint 12 includes allied jobs, convoy progress, team missions and service finishes. Derived spatial indexes and graphics caches stay out of saves.

## 5. Roles and permissions

**Player** | You choose the local profile and command the first side. The default color is cyan. Career play adds paint and flagship finishes. You choose when to spend skill points, save a match or reset a completed conquest.

**Rivals** | Computer opponents use the same prices, power, sight, capture and cache rules. The clock and score are public. Practice stops AI orders and removes the victory deadline.

**Auto** | Direct orders take priority. When learning is on, only your own choices in the first five minutes teach your profile. Practice and Auto's own actions never count. You can clear the history locally.

## 6. Routes

**Home** | Enter opens Campaign, S opens Skirmish, R opens Career and P starts guided practice. O opens profiles. F1 opens the manual. F10 opens sound, motion and camera options. F11 toggles fullscreen.

**Career** | Tab cycles through Deploy, Skills, Challenges, Armory and History. M previews the maps. Choose a seed, weather, difficulty and rival. Enter starts a deployment. In World conquest use the arrows or select a map, then Enter to play. Esc returns to Career.

**Resume** | Pause an unfinished match to save it. Resume on the same profile. The game restores the simulation, camera and orders. Checkpoint saves replace the previous save for that slot. Practice has no checkpoint.

**History** | Choose a recent battle. Space toggles playback and the arrows step through sampled positions and scores. Sampling starts at ten seconds and slows to keep a maximum of 120 frames. Each frame holds the objectives and detected or friendly units, up to 256 markers.

**Campaign** | Up and Down preview operations. Left and Right set difficulty. Opening assistance uses the profile when Auto is enabled and a starter plan otherwise. Enter deploys. F8 finds the next cache. Space pauses and shows the goals. Results offer retry or mission selection.

**Skirmish** | Press M to preview all 25 maps. Press X at deployment to switch to Colossal Frontier. Choose up to eight independent HQs, two teams of four or four pairs. Team members share spending, units, sight and scoring. F8 visits an ally. Ctrl+F8 calls reinforcements. Shift+F8 pauses new allied orders. Pick a battlefield, HQ, difficulty and rules. Duels keep five beacons. Frontier supports 5, 10 or 20 outposts. Time and outpost count limit the point target. Each side uses the same starting metal and pace.

**Field** | Right-drag pans. Ctrl + right-drag orders sentry posts. P + right-drag divides a patrol into sections. Both use ordinary visibility and firing rules. Right-click orders a move. M shows the full map. Click a friendly marker to zoom in. F2 toggles edge pan. Ctrl suspends it. Q queues orders, I finds idle units and F3 through F5 select a stance.

**Group view** | Selecting two or more mobile units clears all four edges in battle. Movement, selection, zoom and formations work across the exposed ground. M toggles a whole-map overview. End hides or restores the panels with a group or a single unit. Right-clicks pass through panels except for the visible minimap and outpost shortcuts. Practice and Academy retain their teaching controls.

**Base** | H selects HQ. A fixed HQ trains engineers and can queue one local reactor. A Command Mech builds directly. E selects an engineer and B plans sites. Shift adds jobs. Right-click a site to resume it or a damaged building to repair 9 HP per second for free.

**Production** | Z, C and V select a factory, yard or airfield. T opens templates. Save a layout or dispatch a mix when complete. L pairs allies. U picks passengers at a yard or airfield, or loads nearby vehicles on a fielded transport. J opens engineer tasks or launches aircraft from the selected Leviathan.

**Support** | A tier 2 Tech Core unlocks F6 for Recon and F7 for Repair. Pick a point on the field, map or minimap. Esc or right-click cancels a preview for free. N selects the Tech Core for the tier 3 project. Review the area before confirming.

## 7. Platforms

**Windows x64** | Players need Direct3D 11. Developers use MSVC 2022, Windows SDK and Python 3.9 or later. The title bar and pause menu show the version and eight-character build ID.

**Release** | Use build.cmd minor for the move from v1.1.0 to v1.2.0. Changed builds normally advance the patch. Identical rebuilds and documentation edits keep the same version.

**Art** | Sculta supplies GLBs for ore and the shield carrier. Code builds Behemoth and Tempest. Like Leviathan, each can engage targets on land, at sea and in the air at once.

**Soundings** | An original 64-bar score shifts from the menu theme to a denser rhythm as activity rises. WinMM streams 48 kHz stereo. A device failure triggers retries without blocking play.

## 8. Integrations and AI

**[Auto crew](features/skirmish.md#finish-an-interrupted-project)** | Player construction defaults to sharing work and recovering orders on death. The nearest eligible idle engineer can take over anywhere on the map. The home HQ can queue one relief engineer under normal payment and power rules. An explicit stop releases unpaid plans. A Solo order remains with the designated builder.

**[Rare Earths](features/rare-earths.md)** | In solo battles each side pools mining progress at marked expansion deposits and receives credits for reclaiming enemy wreckage. The Tech Core checks its active tier and charges each choice once per side. Sensors affect detection, Orbital affects subsequent satellite cooldowns and Weapons affects experimental reloads. The player controls the shared research budget on a human team.

**[Adaptive commanders](features/adaptive-ai.md)** | The local profile provides a starting opening, preferred army and upgrade order. Each wing pays for its own choices and checks allied coverage before countering identified opponents. Past results influence early investment and recruitment. Scouts can check anonymous returns over a wider area for 15, 30 and 45 seconds on Easy, Medium and Hard respectively. Jammers block remote radar, sonar and recon. A lost contact leaves a waypoint. Medium and Hard can scout ahead of an advancing group using orbital charge.

**Rivals** | Easy gives players time to expand. Medium adjusts production after seeing a group of aircraft or armor. Hard can respond to the first sighting. A radar contact alone reveals no unit type. Rivals repair structures, restore power and send spare units to caches.

**Frontier** | In games with three or four sides, Medium and Hard rivals can challenge a clear leader at least 45 points ahead of them. They count allies already on the way to an outpost.

**Personalities** | Vale favors airfields and fast hover patrols. Ibis prioritizes sea and island routes. Orin builds shields and can use spare metal for up to four mines on Medium and Hard. The remaining commanders rotate through multi-rival games. Standard keeps a balanced mix.

**Variations** | Seed 0 loads the authored terrain. Reuse a map and seed from 1 to 999999 to reproduce reshaped shores and resource locations. Optional weather cycles through 75 clear seconds and a 45-second front. Fog cuts vision 20%, rain slows aircraft 12% and snow slows land units 15%.

**Specialists** | Twelve [specialists](features/specialists.md) use normal training, shared production, templates and the army report. Academy includes 44 exercises. The additional ground, naval and air roles share existing structures. Eclipse can also enter the airfield queue from the orbital chart. Six named bonuses check deployed forces near each unit.

**Combat rewards** | [Solo economy](decisions/0016-combat-rewards.md) pays the side that deals the final blow. Crew rank and tier raise the base 10% bounty. Difficulty increases the player payout and enemy salvage. Combat XP caps at 1,000 per battle. Keep direct unit defeats separate from attributed kills.

**Recovery** | Wrecks keep their original IDs for 90 seconds. Engineers or crawlers can recover metal. A tier 3 crawler can rebuild an allied vehicle once. Tier 2 engineers can claim derelict structures or take over eligible damaged vehicles.

**Veterans** | Crews earn a rank every three merit up to Legendary at 18. Deployment time, combat, support, captures and victories contribute. Dominion records up to two eligible veterans with their call signs in D3 expedition saves.

**Formation** | In career and conquest a nearby partner or two other allies within eight map units reduce hull damage by 6%. Air and surface groups count separately. The bonus applies once. With defense stance, a hit of 100 deals 84.6 hull damage before other modifiers.

**Opening** | The default plan trains three engineers and builds four extractors, four reactors and a saved layout. Quick setup can add two hover-raiders and a tank. Learned order chooses the example with the lowest total edit distance to the others. The newest wins a tie.

**Orders** | Auto accounts for queued and unfinished jobs, adds missing production or power and chooses reachable sites for each map. It can reuse extra builds, unit mix, upgrades, stance and rally preferences. Factory rallies take priority. Stop Auto leaves assigned jobs in place.

## 9. Notifications and email

### Army reports and recent trends

**Army report** | Press A at the results screen or open Career with R at Home, select a battle in History and press A. The report compares all sides across 29 unit types. Rival totals appear only after the match. Switch sides to inspect each army's mix. Press E for combat earnings, wreck salvage, base value destroyed and combat XP. Earlier history has no economy panel.

| Metric | What the report counts |
| --- | --- |
| Trained | Completed units, including each passenger of a loaded transport. |
| Lost | Destroyed units, including starting units and passengers lost in transit. |
| Defeats | Direct wins over enemy units. Structures and indirect losses are excluded. |
| Post assists | One per contributing unit present when its side takes a post. |

**Composition** | Compare land and support, surface ships, aircraft and submarines as shares of all units trained. The Leviathan belongs to the surface fleet. The report also shows passengers landed and orbital deliveries claimed.

**Recent trends** | Each square represents one measured game from the profile's last ten results, oldest first. A filled square means the side trained that unit type. Named rivals keep their records when they switch seats. Standard AI follows its player slot.

**Read the ratios** | "Used in" shows how often that side trained the unit. "Won with" counts wins out of those games. "Without" counts wins out of games where the side skipped that type. A dash means there were no games in that group.

**Try next match** | Check the recommendation against a similar map, opponent and difficulty. If you trained dropships and landed no passengers, try a loaded drop. Compare landings and post assists afterward. A few wins with one mix cannot establish what caused them.

### Match feedback

**Local feedback** | Capture, cache, victory and defeat each have distinct cues. Visible alerts report blocked layouts, idle units, power shortages and local save failures. No email leaves the game.

**Results** | Frontier reports points by outpost, sweep bonuses, the final lead change and when the lead became unreachable. Campaign results show stars. Career reports show XP and promotions. A conquest warning names the threatened province and the cost of ignoring it.

**Movement** | Wakes, exhaust and swaying trees show movement. Reduced motion steadies the home camera and dampens flashes while keeping orders visible.

## 10. Milestones

**M0** | T-001. Check the mesh packer and build the x64 executable independently from the public file list.

**M1** | T-002 through T-017. Check power, routes, capture, production, repairs, upgrades, support timers, profile imports and rematches with both HQs across the 25 maps.

**M2** | T-018. Test campaign goals, cache timing, adaptive rivals, audio and display settings in play. Run python tools/package.py and repeat with --check. Verify the SHA-256 file. The ZIP must contain only Abner.exe, PLAY.txt and RELEASE.txt. Launch the extracted game offline.

**M3** | T-019, Commander Career and World Conquest. Decision 0012 adds local careers and checkpoints. Verify slot isolation, older profile imports, reward accounting, completion and defeat, seeded terrain, group bonuses and engineer queues. Repeat the portable package and display checks.

**M3** | T-020, Army reports, transport, recovery and orbital salvage. Check the totals for each side, the ten-result window and old checkpoints. Test shared production, loaded drops, selected routes, land and water markers, paid relocation, surge timing and interrupted orbital claims. Verify the packaged build.

**M4** | T-024. Verify supply pickups across all maps, AI competition, saved claims, right-click orders, chart focus and power reservations.

**M4** | T-029. Verify Colossal terrain, eight HQs, ally commands, route sharing, flagship limits, experimental production, salvo warnings, camera reach, map orders and old saves.

**M4** | T-028. Check combat attribution, loaded transports, hidden casualties, earned metal, difficulty scaling, salvage limits, career honors and save compatibility. Verify native two- and four-player reports.

**M4** | T-026 and T-027. Verify custom loads, transfer, disembarkation and saved orders on both transports. Verify all 29 units in automated play, the 12 new drills, production shortcuts, rescues, mixed formations, recovery, saves and native rendering.

**M4** | T-025. Test clicks, zoom, camera drags and formations at all four edges in group view. Reopen the command panels and check unit filters, production, keyboard focus and minimap orders.

**M5** | T-030. [Allied orders](features/directives.md), [routes](features/routes.md), [challenge history](features/challenges.md), [team operations](features/operations.md), [service tours](features/career.md), [recovery](features/recovery.md) and [benchmark](features/benchmark.md).

## 11. Open decisions

**Playtesting** | 2026-12-15. Compare assisted and manual starts on Switchback, Foundry Locks and Starfall. Watch whether stacked career and conquest rewards leave the final defense challenging.

**Balance** | 2026-12-15. Compare landed passengers and post assists across similar matches. Check whether a squad is worth its training time and whether the orbital cargo choice remains useful late in longer matches.

**Project owner** | 2026-12-15. Choose a signing and distribution plan before publishing. The local package is unsigned. Online play and cloud sync remain outside the local design.
