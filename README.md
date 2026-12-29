# Abner | Breakwater

Abner is a 3D strategy game for Windows x64. Play an offline campaign, choose from 25 skirmish maps and six match types, or build a career across three conquest worlds. Host a private 3D match with up to four human or AI commanders and one spectator, or share one army in co-op on a trusted LAN. Fronts adds ten-minute multiplayer games on a separate tactical board for trusted private networks.

[Windows recovery guide](docs/features/recovery.md) | [Test record](docs/validation/field-command.md) | [Release plan](docs/ROADMAP.md)

## Play either game in your browser

[Play Abner Worlds online](https://abner-worlds.vercel.app) · [Hosting, controls and limits](docs/features/worlds.md)

Sign in with a six-digit email code and choose a player name. Host **Abner** for a live ten-minute battle or **Empires** for a turn-based campaign. Share the room link with friends. Everyone can join from their own browser and the computer fills unused seats at launch. Open your name in the lobby to see recent results and your record in each game.

[Browser multiplayer 0.1.0](docs/features/browser-rooms.md) runs on a trusted private network. One Windows x64 PC hosts, and two to four players can join from browsers. Open `Play.cmd` in the extracted host package, choose a game and share the room invite. Abner runs in real time. Empires passes the turn between nations. Unoccupied seats go to the AI.

In the browser version of Abner, select escorts, press **F** or choose **Follow**, then click a mobile leader. Use **Find leader** to give it the next order.

## Abner Empires | Separate strategy game

[Empires for Android 1.19.0 preview](empires/android/README.md) includes offline campaigns, touch navigation and 3D field command. Build the Android project separately with JDK 17, the Android SDK and NDK, and Python 3.

[Empires 1.18.0](docs/features/empires.md) is an offline sister game for up to four local players. Begin on an uncharted map with a random capital. Meet rivals by exploring, then press **D** to negotiate. Lead a nation across five world sizes up to 5,856 hexes. Travel east or west around the world on Grand and Epic maps. Found defended cities, link them by road to share food and production, negotiate border access and research Banks and Factories. Mine gold, farm oases and develop dunes with trading posts or solar farms. Filter construction by availability and borrow services from connected cities. Queue five city projects and five research topics. Automate work across your districts, upgrade ten building lines and compare five [victory paths](docs/features/empires.md#victory-race). Use **C** to find besieged cities and **F6** to toggle [War mode](docs/features/empires.md#war-mode-and-city-walls). Upgrade Walls to a Citadel and train veterans through rank ten. Field 20 land, 12 naval and eight air types. Press **F4** and hover over a ship or aircraft for a detailed preview. Ferry marines across a strait, launch fighters from a carrier or protect your city with radar and flak. Send scouts to explore, fortify high ground, rally troops trained in cities, choose veteran traits and negotiate a truce or take command in a four-minute 3D battle.

Run `empires\build.cmd` from this repository root and start `build\empires\Empires.exe`. Keep Theater.exe beside it. [Player guide](empires/PLAY.txt) | [Local verification](docs/validation/empires-worlds.md).

## Windows 3.7.1 | Group Follow and private teams

Select escorts, hover one of your mobile units and press **Shift+F**. The leader keeps its orders and becomes selected. Move it again to take the group with it. Select followers and press **X** to break away. Aircraft can escort ground units, and choosing Follow avoids automatic boarding. Each unit still has its own terrain and speed limits.

For a co-op battle, choose **Home > Host 3D match > 2 vs 2 > Friends vs AI**. You each start with an HQ and share an army, income, vision and score. **Rivals + AI allies** gives each of you an AI partner on opposite teams. You can also play a duel, three or four independent armies, or four human commanders in pairs.

Choose **Create private room**. Use **Copy invite** on each person's row and send that invitation privately. Each guest opens **Join 3D LAN** and presses **Ctrl+V**, then **Enter**. Every human commander presses **Ready**. An optional spectator sees all armies and can follow units without giving orders.

Use identical builds on a trusted private network. Traffic is unencrypted. Keep the host open for reconnects. These matches are unranked.

[Match rules and controls](docs/features/private-duels.md) | [Windows shortcuts](docs/features/play-abner.md) | [3.7 test record](docs/validation/private-teams.md) | [3.6 duel checks](docs/validation/private-duels.md)

## Version 3.5.0 | Strategic Command

**Press F2 on Home** for [3D battle review, custom operations and private co-op](docs/features/strategic-command.md). After a skirmish, watch your last battle, find the next loss and take command before it happens. Practice affects neither your XP nor the original recording.

**Press Ctrl+F2 in battle** to manage [battalions](docs/features/battalions.md), [bridges and supply lines](docs/features/living.md) and [diplomacy](docs/features/diplomacy.md). To try the editor, choose a map in Skirmish, then press Ctrl+F2. Add a route and try the same mission with different [mastery branches](docs/features/mastery.md).

Strategic Command combined the 3.1 through 3.5 milestones. [Validation and limits](docs/validation/strategic-command.md).

## Field Command

[**Guard a line**](docs/features/skirmish.md#guard-a-line) with **Ctrl + right-drag** to post sentries or **P + right-drag** to patrol. [**Auto crew**](docs/features/skirmish.md#finish-an-interrupted-project) keeps building after a loss. Idle engineers can take over, or the HQ can train a replacement at the usual cost.

[**Rare Earths**](docs/features/rare-earths.md) fund three optional Tech Core upgrades. Press **M** to find violet deposits, build extractors there or salvage enemy wrecks. Press **N** to choose longer sensor range, faster satellite support or quicker experimental fire. Your opening and army costs stay the same.

[Adaptive commanders](docs/features/adaptive-ai.md) use your opening and their own recent results to plan ahead. Watch for early patrols or a recon pass ahead of an attack. Screen a force with a jammer to deny remote identification. Check **AI difficulty** in Skirmish or **F1 → Field rules** during a battle. No setup required.

This is an unsigned local Windows candidate. Offline play needs no account. The separate Fronts board also uses a private LAN.

- **R then T** at Home opens [Service tours](docs/features/career.md#continuing-past-level-50). Keep leveling without resetting. Complete three repeating tracks for ribbons, titles and XP. Unlock hull finishes through level 100.
- **S then X** opens Colossal setup. Choose 4 vs 4, turn on repair convoys with **V**, then give [allies orders](docs/features/directives.md) with **Ctrl+F**. Send your army to an island, check the [routes](docs/features/routes.md) and request lift with **Ctrl+L**.
- [Three linked operations](docs/features/operations.md) teach contested crossings, terrain, storms and escorts. Two [Academy drills](docs/features/academy.md) cover Skyfall and Bastion.
- Choose [Challenge code](docs/features/challenges.md) in Skirmish to share a setup. In History, jump to a lead change and try the seed again.
- Press **F9** at Home or while paused for three manual and three recovery slots. **F10** opens graphics, high contrast, shortcut swaps and a local diagnostic export. **F1** opens the 3.0 field guide. See [PLAY.txt](docs/PLAY.txt) and the [native performance test](docs/features/benchmark.md).

## Version 2.3.0

Press **S**, then **X** for [Colossal Frontier](docs/features/skirmish.md#colossal-frontier). Play on 12 enlarged island maps with up to eight HQs. Choose **4 vs 4**, **4 pairs** or **8 solo**. In team battles, use **Ctrl+F8** to call allied reinforcements. **M** shows the whole map and **End** clears the panels.

Each completed standard production building adds a slot for its flagship. At tier 3, [convert a land factory](docs/features/army.md#experimental-factory) to build Skyfall artillery or a Bastion shield tank.

## Version 2.2.2

Hover over an identified enemy to see its bounty. Destroy it for immediate metal, then send an engineer or salvage crawler to collect the wreck. Veteran crews and higher tiers pay more. After a solo battle, press **A** then **E** to [compare bounties, salvage and enemy losses](docs/features/army.md#battlefield-economy). Earn three new medals and up to 1,000 combat XP per match.

## Version 2.2.1

Select a naval yard or airfield and press **U** to [choose passengers](docs/features/army.md#choose-passengers). Press **Enter** to queue a landing carrier with up to eight vehicles or a dropship with up to four. Right-click dry land to unload.

## Version 2.2.0

- Train [12 new specialists](docs/features/specialists.md) in solo battles. Try a naval assault with **C → 9** for a minesweeper, **C → 7** for a Ghost sub and **C → 8** for an eight-seat landing carrier. Select the carrier, press **U** near idle vehicles and right-click an island outpost.
- Keep mixed forces together for [six formation bonuses](docs/features/specialists.md#activate-a-formation). Crews earn up to six promotions. Rescue a veteran with a Valkyrie or send a crawler to salvage a wreck.

- Select two or more mobile units to [clear the battlefield](docs/features/skirmish.md#camera-and-controls). Right-click to move, right-drag to pan or Ctrl + right-drag to spread the group along a line. **Commands** or **End** brings back the panels. **M** opens the full map.

- Look for [free supply pods](docs/features/space.md#free-supply-pods) in open terrain after 45 seconds. Press **Ctrl+O** then **9** and send a ground or naval unit into the ring. Gold bars give 150 metal and green chevrons offer reinforcements.

- Drag-select a mixed group and open **Commands**. Under **Filter selection**, click a type name to keep just those units, or **All** to get every deployed unit of that type. **Back to group** restores the selection. Press **Ctrl+U** to upgrade a single type within the selection. [Upgrade costs and effects](docs/features/command.md#upgrade-a-squad)

- Press **A** at Home for the [Commander Academy](docs/features/academy.md). Learn all 29 trainable units in 44 exercises, then fight a live Easy rival in the last one.
- Press **O** at Skirmish deployment. Choose **Edit steps** to build a repeatable opening or use a learned order. **Deploy with setup** runs it once.
- Press **W** at deployment to set lighting and weather separately. Click the forecast above the minimap during play to check current effects and the next change.
- Continue into [operations 07–10](docs/features/operations.md). The last mission puts four commanders on Crown Marsh with 20 outposts and a 30-minute clock.
- In **Career → Skills**, each of the five branches has ten ranks. See the [milestone perks](docs/features/career.md) for new deployment options and support abilities.

## Command controls

Press **F12** to navigate buttons by keyboard, or **F1 → Keys** for the [command shortcuts](docs/features/command.md). Start with **H → 1**. When the engineer arrives, **E → B → 1 → Enter** queues an extractor at a legal nearby deposit. Press **F** to save army groups, choose a formation or turn on automatic repairs, economic expansion and replacement production.

- **R → F** opens [five career factions](docs/features/legacy.md). **R → C → P** changes conquest worlds.
- **Ctrl+O** opens [orbital command](docs/features/space.md) in a live single-player battle.
- **M** at Home opens [Fronts](docs/features/link.md). Use the same build on a trusted IPv4 LAN. Traffic is unencrypted.
- **U** at Home compares trained units across this profile's saved battles. See the [roster audit](docs/features/roster.md) for separate automated results.
- Run `build.cmd test`, `build.cmd link-test` and `build.cmd roster` for simulation, loopback and composition checks. [Decision 0014](docs/decisions/0014-command-and-fronts.md) covers local data compatibility and connectivity.

![Abner home screen](docs/frames/breakwater.png)

## Play the Windows release

Extract the Windows x64 ZIP and run **Abner.exe**. Press **P** for guided practice, **Enter** for the ten-mission Breakwater campaign, **R** for [Commander career](docs/features/career.md) or **S** for a custom skirmish. The [quick start](docs/PLAY.txt) and [release notes](docs/RELEASE.txt) travel with the game. The portable build runs offline and is unsigned.

In [Breakwater](docs/features/breakwater.md), win each mission to unlock the next one. Earn up to 30 stars by completing extra objectives and securing Tide Caches. **F8** finds the marked beacon. Each local profile keeps its campaign record. **F10** opens audio, motion and camera options. **F11** toggles borderless fullscreen.

**To save a match**, press **Space → Save battle**. Choose **Resume save** at Home under the same player profile. Each profile has one local checkpoint. Saving again replaces it.

## Army reports and new orders

To capture the five nearest outposts, select your hover engineers and press **J → 5 → N**. The crew splits the total and skips friendly or already assigned posts. **F1 → Orders** lists the other controls.

Press **A** after a battle to compare production, losses, direct defeats and post assists. From Home, press **R**, open **History**, select a battle and choose **Army report**. Pick a side and open **Recent trends** to compare its army mix across recorded games. [Field orders and reports](docs/features/army.md) covers loaded drops, the nearest-post filter, engineer defenses, paid relocation, submarine support and orbital deliveries.

## Commander career

- **Deploy** lets you try your usual map with new coastlines. Share its name and seed, such as **Twin Narrows 42156**, to recreate the terrain. A seed of **0** restores the original layout. Weather changes what units can see or how fast they travel.
- **World conquest** starts at Riven Sound. Secure neighboring provinces, defend against counterattacks and collect three discoveries. Hold at least 15 provinces and reach Starfall to challenge the last stronghold.
- **Skills**, **Challenges**, **Armory** and **History** let you spend skill points, follow daily and weekly goals, customize units and review the last ten battles. Finished matches can earn experience even in defeat. Choose a regular skirmish for the original HQ opening and economy.
- In a career battle, keep a pair together or group at least three units for **6% less hull damage**. Gold chevrons mark veterans. Rocks and extractors supply crystals for upgrades. Trees and scoring beacons supply biomass that automatically speeds up training.

## Build and play

Use Windows, the Visual Studio 2022 C++ desktop tools with the Windows SDK, Python 3.9 or later on PATH and a Direct3D 11 capable system. From the repository root in PowerShell, run

```powershell
.\build.cmd
.\out\Abner.exe
```

The unsigned executable contains the models, icon and shaders. It runs offline without Python or an editor. The default build uses only the source and assets in this repository. Close an older running copy before rebuilding it in place.

Check the window title, deployment screen or pause menu for the game version and eight-character build ID. A changed build advances the final number automatically, for example **v1.0.0 → v1.0.1**. Identical rebuilds keep the same label. A new gameplay milestone advances the middle number. See [versioning](docs/features/versioning.md) for the release rules and [version.json](version.json) for the current version.

## Pick a match

- **Learn to play** walks through a real opening, construction, production, orders and capture. Start a fresh match when ready. Press **F1** for the field manual.
- At deployment press **M** or click **[Browse all 25](docs/frames/battlefields.png)**. Hover or use the arrow keys to preview a battlefield. Click or press **Enter** to select. **Esc** keeps your current choice.
- **13 duel maps** support one AI opponent. Choose Classic, Blitz, Capture the Flag, King of the Hill or HQ Siege. Try [Copper Wells](docs/frames/new-duel.png) for short crossings between three pools.
- **12 Frontier maps** support solo and shared-command battles against the AI. Try [Starfall](docs/frames/new-frontier.png) for eight icy channels and a central island. Under [Match settings → Outposts](docs/frames/outposts-menu.png), choose **5**, **10** or **20** capture sites. Standard Frontier defaults to five outposts, 20 minutes and 65% build pace. Colossal defaults to 20 outposts, 40 minutes and 100% pace.

Choose a mode and use [Match settings](docs/frames/settings.png) under **Player profile**. Click **−** or **+**, or click a value, type a number and press **Enter**. Try [Capture the Flag](docs/frames/settings-flags.png) with a 20-minute limit and 3 returns. The first side to return three flags wins. If time runs out first, the side with more returns wins. Each player saves separate [settings for each mode](docs/features/skirmish.md#match-settings). **Defaults** restores just the selected mode.

## First orders

1. The Command Mech builds immediately. At a fixed Command Center, train a hover engineer and select it with **E**. Press **B**, choose Extractor and click the nearest gold diamond. Use an engineer for offshore deposits.
2. Build a power reactor and a land factory. Press **Z** to select the finished factory. Pick a batch of 1, 5 or 10, then click a unit. **Select all** splits a batch between factories. Existing units stay active during a power shortage. Production resumes when enough power is available.
3. Hold the **right mouse button** and drag to pan. A short right-click gives an order. To spread a group out, hold **Ctrl** first, right-drag the [yellow line](docs/frames/formation.png) across the terrain and release the mouse. Hold **P** during a right-drag to patrol instead. Scroll to zoom. **M** shows the whole map. Click a friendly unit there to move in close. **F2** toggles optional edge panning.
4. Select units and right-click a beacon letter to secure it. **Q** toggles order queuing. **I** cycles idle units. **F3**, **F4** and **F5** choose Balanced, Defense and Attack.
5. Hover over your own unit or a visible rival to see a [counter and its advantage](docs/frames/counters.png). Select a group and hover over a rival for a [battle estimate](docs/frames/forecast.png). **G** adds a suggested idle unit. Right-click to issue the order.

## Advanced units

Complete one **Tech Core** to unlock [Behemoth and Tempest](docs/frames/flagships.png) alongside the Leviathan. Press **Z** for the land factory, **C** for the naval yard or **V** for the airfield. Each completed standard land factory, naval yard or airfield supports one active or queued flagship of its type. All three can engage a land unit, a surface ship and an aircraft at once. Select one to check its Land, Sea and Flak timers.

The land factory also trains [Siege artillery](docs/frames/bombard.png) for 195 metal and 3 power. Select it to see the gold range ring. Inspect [radar, sonar and jammer coverage](docs/frames/coverage.png) on the battlefield and minimap before and after construction.

## Satellite support

Upgrade your HQ to tier 2, then upgrade a Tech Core to tier 2. Press **F6** for [Recon](docs/frames/orbital-recon.png) or **F7** for [Repair](docs/frames/orbital-repair.png). Click the battlefield, full map or minimap to start a pass. **Esc** or a short right-click cancels the [preview](docs/frames/orbital-preview.png) for free. Your group stays selected.

Recon reveals an area for **20 seconds**. Repair restores **18 HP per second** to friendly mobile units in its circle for **15 seconds**. You can run both together. See [costs and cooldowns](docs/features/skirmish.md#satellite-support).

## Battlefield effects and tactical nuke

Hits throw sparks. Destroyed units and buildings leave [fire, fragments and smoke](docs/frames/explosion.png). The SFX switch controls the sound.

Upgrade the HQ and a Tech Core to tier 3. Press **N** to find the Core and choose **Build tactical nuke**. One costs **5,000 metal**, reserves **24 power** during construction and takes **2 minutes** at normal pace. When ready, choose a target and [preview the area](docs/frames/nuke-preview.png). **Esc** keeps the finished project. **Confirm launch** starts a 12-second warning. Friendly units and buildings in the area can take damage.

After impact, an [orange ring](docs/frames/fallout.png) marks **45 seconds of fallout**. Mobile units from any side, including aircraft, take 10 base damage per second while inside. Click **Fallout** to find the area and check the countdown.

[Field manual](docs/features/skirmish.md#tactical-nuke) · [Map warning](docs/frames/nuke-map.png) · [Impact](docs/frames/nuke-blast.png) · [Overlapping effects](docs/frames/fallout-map.png)

## Reuse your plans

- Short on metal? Place the building anyway. The [gold footprint](docs/frames/pending-build.png) shows how much more you need. Switch to another unit while your builder waits. Use **Shift** to add another job to that builder or **X** to clear its orders.
- Select one or more hover engineers and press **J** for **Tasks**. Send them to capture reachable posts or choose a quantity of nearby extractors or reactors. Keep **3–4** engineers within 12 map units of one another for **10%** faster construction and repair. **5 or more** yield **20%**.
- To repair a damaged base, select one or more hover engineers and **right-click the building**. Each restores a base **9 HP per second** for free. Or select the building and click [Repair](docs/frames/structure-repair.png) to call the nearest idle engineer.
- To upgrade a whole building type, select one building and choose [Upgrade all](docs/frames/upgrade-all.png). Check the eligible count and total cost. Each advances one tier and returns to full HP when paid. [Cancel all](docs/frames/upgrade-wait.png) clears only the remaining unpaid upgrades of that type.
- Press **O** at deployment for [Player profiles](docs/frames/profiles.png). By default **Deploy with Auto** trains three engineers, builds four extractors and four reactors, then places your saved layout. Adjust the counts or choose another layout.
- For an opening that adapts to your play, choose [Quick setup](docs/frames/quick-setup.png) before deploying. Auto starts each match and learns your own choices in the first five minutes. It can train two hover-raiders and a tank until you [teach it a unit mix](docs/features/skirmish.md#teach-your-own-opening). Press **O** to see progress or stop.
- Press **E**, choose [Auto build](docs/frames/auto-build.png), select a building and type **1–100**. Click **Near HQ** or a map location. Idle engineers share work as metal arrives. Choose **Solo builder** to keep an order with the selected engineer.
- **B**, **1**, **Shift+Enter** queues every open extractor on land and at sea. **Ctrl+B** then **Extractor** shows the map-wide count and **Build all**. For a crew use **J**, then **Ctrl+E**. A sweep may enter hostile territory.
- Select a paused building and click [Resume build](docs/frames/resume.png) to send the nearest idle engineer. You can also select an engineer and right-click the site. You keep your progress and pay nothing more.
- **Share on** lets newly finished or idle factories, naval yards and airfields take waiting orders from matching buildings when resources allow. [Ten orders split across two factories](docs/frames/sharing.png). **Repeat** keeps a queue local.
- Press **E** for an engineer, then **T** for templates. **Four reactors** queues [four spaced sites](docs/frames/stamps.png) with one map click. For a larger standard, choose **New layout**, pick **Power reactor**, type **50**, click **Add 50**, then **Save layout**. Choose the [saved grid](docs/frames/rollout.png) and click a green preview. Each reactor costs 140 metal when the builder arrives.
- Select a factory and press **T**. Set the counts and **Save mix**. Choose **Queue batch** for ordinary production or **Send when ready** and click a destination to [send the group together](docs/frames/group.png). The production panel shows the next unit and total queue time.
- Hover over a letter for [capture routes](docs/frames/island-access.png). Left-click a top letter to visit it or right-click to send a selection. Right-click an island with land units selected for automatic pickup. For a specific dropship, select it and press **U** to [load up to four](docs/frames/pickup.png), then right-click a landing spot. Aircraft cannot claim or contest a base.
- Upgrade your HQ to unlock higher building tiers. Tier 3 also needs a Tech Core. Tier 2 producers train at 1.5× speed and tier 3 at 2×. The strongest upgraded Tech Core boosts production and construction across the base.
- Shift-click two mobile allies and press **L**. Give either partner a move order. Press **L** again to release them. [Paired units](docs/frames/pairs.png)
- Select aircraft and right-click your Leviathan. Up to four can ride aboard and repair. Select the ship and press **J** to launch all or click a type on the [flight deck](docs/frames/deck.png).

In Frontier, each scoring outpost earns one point per second. A [full sweep](docs/frames/sweep.png) doubles your rate to **10, 20 or 40** points per second. Reach the optional [point target](docs/frames/settings-target.png) first or lead on **cumulative** points when time runs out. Hover over the lead below the score for a pace check. The [sample result](docs/frames/outposts-score.png) breaks down all 20 outposts for four players.

[Field manual](docs/features/skirmish.md) · [Match rules](docs/frames/modes.png) · [Deployment](docs/frames/menu.png) · [Guided practice](docs/frames/learn.png) · [Power limits](docs/frames/power.png)

## 3D assets

The [Sculta workflow](docs/features/sculta.md) includes editable source, GLB exports and previews for the ore seam and mobile shield carrier. The default build packs those assets over [the base mesh library](art/roster.bin). The other 38 models retain their exported geometry. The renderer builds [two additional flagship meshes](src/flagship_mesh.h) and [the experimental factory and its units](src/experimental_mesh.h) in C++. The original Blender projects and uploaded concept images stay local. The geometry recipes in [tools](tools/) and rendered studies remain available.

[Mobile units](art/Field-guide.png) · [Buildings](art/Structures.png) · [Relative scale](art/Scale.png) · [Art direction](docs/art-direction.md)

## Verification

```powershell
python tools/sculta/test_pack.py -v
python tools/test_version.py -v
.\build.cmd test
.\build.cmd audio
.\build.cmd matches
.\build.cmd matches expanded
.\build.cmd frontier
.\build.cmd frontier expanded
Start-Process -FilePath "$PWD/out/Abner.exe" -ArgumentList '--verify' -Wait -WindowStyle Hidden
Get-Content build/client.txt
```

The suites cover asset packing, gameplay scenarios, automated openings on all 25 maps with both HQ types, 140 duels and 40 full Frontier games. The expanded runs cover the 20 newest maps. Client verification uses the native renderer, scripts player input and writes captures under `build/`. Use `.\build.cmd quick` to reuse the last model bundle after a C++ or shader change.

To prepare a portable release, update the version heading in `docs/RELEASE.txt` for the tested executable and run `python tools/package.py`, then `python tools/package.py --check`. The archive and SHA-256 sidecar appear in `out/`. The check verifies the x64 game version and all three archived files. Keep personal files and original art references out of the package.

Campaign stars, career progress and checkpoints stay in `%LOCALAPPDATA%\Abner`. Close the game and back up that folder to preserve all three profiles. This release has no online multiplayer, cloud sync or installer. Large groups can bunch up on narrow paths. Three-player Frontier starts and the win estimate still need human playtesting.

[Product](docs/PRODUCT.md) · [Blueprint](docs/BLUEPRINT.md) · [Printable edition](docs/blueprint/v16.pdf) · [Design decisions](docs/decisions/) · [Development notes](docs/tasks/)
