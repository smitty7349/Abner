# Fronts multiplayer

From Home, press **M**. Fronts is a ten-minute match on a strategic map. The host runs the clock and assigns orders to seats. Each PC runs the same Frontier simulation. Each base starts with an HQ. You share vision of all armies and score for holding outposts. A full sweep doubles the scoring rate.

## Set up

Use the same Abner build on every PC. Fronts runs on a trusted private network. It listens only when you choose **Host**, binds one IPv4 address on TCP port 37431, and stops accepting connections at kickoff. Your regular offline game keeps its own saves, progress and controls.

1. **Host** · Press **F** for format, **M** for the next map, **P** for access and **N** for the PC's local address. Press **H** to open the room. Share the displayed address and invite number with your group. The loopback address `127.0.0.1` works only on the same PC.
2. **Join** · Press **M** at Home. Type the host's address, press **Tab**, enter the eight-digit invite, then press **J** to join or **S** to spectate. **Delete** clears the field. Leave the invite blank for Open LAN.
3. **Start** · The host checks the seat list, waits until the group is ready and presses **Enter**. Spectators join before this step. **Esc** leaves the room. During play, press **Esc** twice to confirm leaving.

**Invite only** requires the room number. **Open LAN** accepts anyone who can reach the private address. **Competitive** requires an invite and a full roster in Duel, 2 vs 2 or Free for all. Match traffic is unencrypted. Use people and networks you trust. There is no central service, automatic port forwarding or public matchmaking.

- **Duel** gives one army to each commander.
- **Co-op** lets up to four commanders share one army against the AI.
- **2 vs 2** shares each army across two commanders. Players one and three share cyan, two and four share red.
- **Free for all** gives each commander a base and fills empty casual seats with AI players.

## Orders

For a quick start, press **V**. Your crew queues two engineers, an extractor, a reactor, a factory, another extractor where available and two raiders. Press **V** again to stop adding orders. Accepted work stays queued. A teammate shares the same queues and opening.

The panel shows metal costs. Placement is automatic near home, ore seams or the harbor. Orders draw from your normal metal and power economy. A commander can direct up to 64 units including queued recruits and 48 building sites per army. The live map shows all armies.

| Keys | Orders |
| --- | --- |
| **1** – **5** | Engineer, extractor, reactor, land factory, naval yard |
| **6** – **0** | Airfield, tech core, depot, turret, base shield |
| **Q W R** | Raider, tank, flak truck |
| **T Y** | Gunship, fighter |
| **U I O P** | Gunboat, cruiser, submarine, battleship |
| **Tab** | Cycle all combat units, idle combat units, ground, fleet, aircraft, idle engineers and half the available force |
| **A** – **J** | Send the chosen division to an outpost. Clicking its marker does the same thing. |
| **Space** | Recall the division to its home area |

Aircraft provide support. Only surface units inside the capture ring can hold a post. Units skip orders they cannot reach. To divide an army between two outposts, send every unit to the first post, choose **Half force** and send that half to the second.

## Results and replay

At Home, press **U** to compare saved armies. The last ten completed Fronts matches you played are stored locally in `fronts-N.armies` beside the leaderboard. Your own army is always counted first, even if you joined as a guest. Co-op counts the shared army once. Spectating and watching replays add no entries. This history contains unit counts, with no addresses or invites.

Press **L** in setup for the leaderboard across the three profiles on this PC. It ranks completed Competitive matches by wins, then best score. Spectators earn no results. If a player disconnects, a teammate keeps control or an AI takes over. A match with a missing commander earns no competitive record. The host leaving ends the room. There is no mid-match reconnect.

**R** opens your last finished match from the results or setup screen. **Space** pauses, **F** cycles 1×, 4×, 12× and 32× playback, and **R** rewinds. A replay runs the original orders through the same build and checks the final simulation result. It never changes your ranking. Each completed match replaces that profile’s previous replay. The recording and standings live in `%LOCALAPPDATA%\Abner\fronts-N.replay` and `fronts-N.record`.

For a local diagnostic, run `build.cmd link-test`. The test uses loopback and temporary profile directories. It checks invitation rejection, team assignments, spectators, shared orders, AI takeover, two separate game processes completing a full duel, and replay checksums on both sides.
