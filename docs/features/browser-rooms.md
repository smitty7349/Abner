# Browser multiplayer 0.1.0

## Set up one host

Extract the Abner Web Windows x64 archive on a PC with Node.js 22 or later. Open **Play.cmd**. The console lists available addresses and opens the lobby on the host. Leave the program running. Every other player needs a modern browser and a route to this PC on a trusted private IPv4 network. Keep port 8787 private. If Windows prompts for access, allow private networks only.

1. Select **Host game** under Abner or Empires. Enter your name and choose two, three or four seats. Choose your battlefield or world settings.
2. Use **Copy invite link**. Select the Wi-Fi or Ethernet address reachable by your friends if you have several adapters. The link includes only the room code.
3. Guests open the invite or open the same host's address and choose **Join with code**. Each guest chooses a different name and presses **Ready**. The owner can remove a waiting guest to free a seat.
4. Select **Start game**. **Start with AI** fills any unclaimed seats. Seats are fixed once play starts. Separate rooms can play different games concurrently.

The computer running the host can also play from its browser. For testing multiple players on one PC, use separate browser profiles. Anyone with access to a browser profile may use its saved seat. The host has no public service, cloud accounts, ranked queue, encryption or internet relay. Anyone on the trusted network who reaches the address can create a room. Share a room code only with intended players.

## Abner

In a ten-minute Frontier match, earn points by controlling ten outposts on one of twelve maps. Open the HQ and train engineers. Build extractors on gold deposits, reactors and factories. Shift-click training for five units. Drag the field to pan and pinch or scroll to zoom. Tap the minimap or press M to survey the battlefield. H finds the HQ and E cycles engineers.

### Escort a capture group

1. Give one mobile unit orders to reach a capture point. It can also start idle.
2. Select the escorts with Shift-drag or the selection box. Include the leader if convenient. Up to 128 units can be selected.
3. Choose **Follow** or press **F**, then tap that leader. Right-click also follows a friendly mobile unit. Use the explicit button to avoid boarding a transport.
4. Dashed mint lines identify the link. **Find leader** selects the leader for its next move. Select escorts and issue **Stop** or a separate move to release them. Use **Patrol** or **Hold** for area defense.

Follow tracks one leader, even when it changes destination. Units retain their normal speed, targeting and terrain rules. For example, aircraft can follow an engineer over water, while a tank needs transport to cross deep water. Following a unit does not grant capture abilities.

Windows Abner 3.7.1 uses **Shift+F** while hovering the leader. The desktop game selects the leader automatically. **X** stops selected followers. Windows 3D rooms use their own network protocol and cannot accept a browser client.

## Empires

Choose one of five map sizes and three climates. Select your capital, queue production, choose research, or open **Orders** to explore and direct workers. Each player sees their own map. **End turn** hands over control, advancing through computer nations as needed. The browser uses campaign combat resolution and does not launch the Windows or Android tactical battle. Empires keeps its turn-based army and sortie rules. The live Follow command belongs to Abner.

## Reconnect or finish

A disconnected player pauses active play. Reload the original tab or open the same host address with the same browser profile and choose **Resume**. Browser storage and the host address must remain the same. Clearing storage loses that seat. After a result, the owner can choose **Rematch** and guests ready up again.

**Close room** ends that match for everyone. **Stop.cmd** or Ctrl+C in the hosting window ends all matches. The server keeps matches in memory and removes unused rooms after about 30 minutes without a connection. There is no cross-session campaign save, player replacement during a match or host migration. Desktop saves and profiles remain separate.

## From source

Run `web\build.cmd` from the repository root with the Windows C++17 toolchain and Python installed. Run `node web/test.mjs` and `node web/server.mjs` for local-only use. Add `--lan` to host on the private network. Set the PORT environment variable to change the default. Use `.\web\package.ps1` for a fresh build, tests, ZIP and SHA-256 sidecar. See [validation](../validation/browser-rooms.md).
