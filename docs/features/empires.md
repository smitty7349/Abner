# Abner Empires

Version 1.1.0 is a separate, offline Windows x64 game. Start Empires.exe from its extracted folder. Keep Theater.exe beside it. The [player guide](../../empires/PLAY.txt) covers the opening, controls, economic rules, victory paths and cooperative play.

## Playing the world

Choose two to four kingdoms or two permanent pairs. Change the seed for new geography. Choose temperate, arid or polar conditions. Classic has 247 hexes, Large has 651 and Vast has 1,457. Large is the default. Maps include water, connected land, mountain regions, farmland, iron, rare earths and relics. Each capital has six land neighbors and access to the coast, grain and iron. Ocean is impassable. Navigation enables transfers between friendly ports. The trade line on the atlas links partner capitals.

Click a nation to choose the first player. In hotseat games, players take consecutive seats. Two players with Tideborn first in the paired format face a team of two computers. Two players with Verdant first face one another with a computer ally each. Every allied nation controls its own orders, army and treasury. Teams share sight and victories. Press Enter to reveal the next player's turn.

Each round ends after every surviving nation has acted. Research and production selections use no orders. Most actions cost one order. End turn collects income, ages local effects, advances research and projects and checks victory. Cities can specialize labor or use a governor to start idle projects without spending credits. Thirty-six rounds into a campaign, a crisis can permanently change an unprotected grassland city. A mineral deposit lasts 42 productive turns.

## Troops and workers

A new capital starts with six infantry, two mounted scouts, two rangers and a worker. Each neighboring tile starts with a guard. From a city, **T** opens training and **B** opens construction. Each city has one project. A worker takes 15 work. Infantry cost 20 per batch of four to eight. Scouts cost 16 per three, rangers 20 per three, tanks 34 per pair and artillery 30 per pair. Steel unlocks guns, Engines unlocks tanks. The city can hold 99 troops and six workers. A finished class waits if the city is full.

**U** lists the forces in the empire. **W** finds workers, **N** locates cities with a recent deployment and **Tab** cycles movable groups. Click a figure, its number or the matching sidebar card to command that type. **0** selects all military reserves. Right-click a friendly tile to move, or advance onto adjacent unclaimed land for 12 credits. Shift with right-click sends a single guard to claim it. One soldier always stays. Friendly land moves reach four steps or seven after Engines. Scouts have three more steps and see three hexes. A road at the origin adds another two steps.

Workers move one at a time. Spend an order and eight credits to improve one friendly frontier tile. Farms and sawmills require an adjacent friendly city. Mines and roads work farther afield. Improvements persist when workers move. Settling removes the improvement. Captured territory includes the workers present. The city jobs panel still allocates residents independently of field workers.

Drag to pan and scroll to zoom around the cursor. **M** fits the map. Click charted territory to jump there. Double-click or use **Z** to inspect the selected tile. Hover for details. The strategic artwork uses shaded Direct2D figures with animated poses, raised edges and separate terrain details. A strategic symbol stands for the largest military group when zoomed out. At close range each type shows up to twelve figures as space allows, with the exact number on a badge.

## Rivals

The computer uses the same check and action functions for legal orders. It plans around a preferred win condition, local threats and observed territory. Easy limits its orders. Hard can sabotage and impose sanctions. An unprovoked rival waits through the early rounds before launching military attacks. Rivals scout toward the center on expanded maps, improve their economy with workers, choose counters based on visible contacts and bring reserves to the front. Spying reveals a rival's current forces and strategic preference. Public scores and objectives are available to all players.

The victory tracker shows six goals. First to any goal wins. Large scales the Classic credits, culture, favor, final science and final colony ship targets by 1.4. Vast uses 1.8. After 120 rounds legacy decides, combining scores in team play. Equal legacy scores favor the first tied nation in the displayed nation list.

## Battle and recovery

Right-click an adjacent enemy from a stack of at least three. At least two troops must take part. Auto-resolve weighs each class, terrain, technology, command policy, veterans and defenses. Scouts counter rangers and artillery. Rangers perform well against infantry and in rough terrain. Armor hits hardest on open ground. Artillery is strongest attacking cities and tanks. Losses are proportional across the participants. Each six supply costs a credit per turn. A tank uses three supply, a gun uses two, other soldiers use one and workers use none. A general costs 12 credits and adds up to twelve percentage points. Take command opens a separate four-minute battle against the computer. The [field controls](../../empires/battle/README.md) cover reinforcement waves, objective scoring and withdrawal. Strategic strength sets the tactical advantage. Theater retains its own vehicle rosters. City and army changes persist on the campaign map.

The game writes `campaign-v2.sav` and `archive-v2.sav` under `%LOCALAPPDATA%\Abner Empires`. If a new slot is absent, the client can read the corresponding 1.0 slot. Classic terrain, ownership and projects carry over. Old garrisons become infantry and surviving capitals receive one worker each. New writes use separate files and leave the originals intact. Press F5 to replace the archive and F9 to load it. If a save is corrupt, try the other slot. Back up both with the game closed. Removing the portable game folder leaves saves intact.

## Build and verification

From the repository root, use Windows x64 with MSVC Build Tools, the Windows SDK and Python 3. No extra downloads or online services are required when these tools and the tracked art are present.

```powershell
.\empires\build.cmd test
.\empires\build.cmd
.\empires\package.ps1
.\empires\package.ps1 -Check
.\empires\battle\verify.ps1 -Executable .\build\empires\Theater.exe
```

The build stages both programs in `build/empires`. The optional quick build rebuilds the campaign alone. Run Empires.exe with `--verify` from an isolated writable directory to exercise the campaign and linked battle. Verification writes screenshots and a report under `empire-qa` relative to that directory. The packaging script refuses to replace a version already present. Use -Check to verify existing outputs. Do not overwrite Abner's version record.

[Architecture](../decisions/0022-empires.md) | [Test record](../validation/field-armies.md)
