# Abner Empires

Version 1.0.0 is a separate, offline Windows x64 game. Start Empires.exe from its extracted folder. Keep Theater.exe beside it. The [player guide](../../empires/PLAY.txt) covers the opening, controls, economic rules, victory paths and cooperative play.

## Playing the world

Choose two to four kingdoms or two permanent pairs. Change the seed for new geography. Choose temperate, arid or polar conditions. The 247 hexes include water, connected land, mountain regions, farmland, iron, rare earths and relics. Each capital has six land neighbors and access to the coast, grain and iron. Ocean is impassable. Navigation enables transfers between friendly ports. The trade line on the atlas links partner capitals.

Click a nation to choose the first player. In hotseat games, players take consecutive seats. Two players with Tideborn first in the paired format face a team of two computers. Two players with Verdant first face one another with a computer ally each. Every allied nation controls its own orders, army and treasury. Teams share sight and victories. Press Enter to reveal the next player's turn.

Each round ends after every surviving nation has acted. Research and production selections use no orders. Most actions cost one order. End turn collects income, ages local effects, advances research and projects and checks victory. Cities can specialize labor or use a governor to start idle projects without spending credits. Thirty-six rounds into a campaign, a crisis can permanently change an unprotected grassland city. A mineral deposit lasts 42 productive turns.

## Rivals

The computer uses the same check and action functions for legal orders. It plans around a preferred win condition, local threats and observed territory. Easy limits its orders. Hard can sabotage and impose sanctions. An unprovoked rival waits through the early rounds before launching military attacks. Spying reveals a rival's current forces and strategic preference. Public scores and objectives are available to all players.

The victory tracker shows six goals. First to any goal wins. After 120 rounds legacy decides, combining scores in team play. Equal legacy scores favor the first tied nation in the displayed nation list.

## Battle and recovery

Right-click an adjacent enemy from a stack of at least three. Auto-resolve uses relative strengths. A general costs 12 credits and adds up to twelve percentage points. Take command opens a separate four-minute battle against the computer. The [field controls](../../empires/battle/README.md) cover reinforcement waves, objective scoring and withdrawal. City and army changes persist on the campaign map.

The game writes `campaign.sav` and `archive.sav` under `%LOCALAPPDATA%\Abner Empires`. Press F5 to replace the archive and F9 to load it. If a save is corrupt, try the other slot. Back up both with the game closed. Removing the portable game folder leaves saves intact.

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

[Architecture](../decisions/0022-empires.md) | [Test record](../validation/empires.md)
