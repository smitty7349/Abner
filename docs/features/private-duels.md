# Private 3D duels | Abner 3.6.0

Each player starts with a fixed HQ, a separate power grid and the same metal budget. You control your own army. The host runs the simulation. On both screens, the host is blue and the guest is orange. Look for **YOU** above your score.

## Get into a match

1. Run the same build on both Windows PCs. Use a trusted private IPv4 network. Traffic is unencrypted. Share the invitation with one trusted opponent and keep TCP 37432 off the public internet.
2. On Home, select **Host a 3D duel**. Choose a map with the arrows. Set the mode or size, 10 to 40 minutes, weather and light. **Change network** cycles the available addresses. The loopback address 127.0.0.1 only connects on the same PC.
3. Select **Create private room**, then **Copy invite**. Send the invitation privately. The guest selects **Join 3D LAN** on Home and presses **Ctrl+V** and **Enter**. Manual entry works too. Type the address, Tab, then the eight digits and Enter.
4. Both players check the map and objective. Each presses **Ready** or **Enter**. The clock starts when the second player is ready.

## Pick a fight

| Rule | How to win |
| --- | --- |
| Blitz | Hold more scoring posts to drain the other side's pool. Empty it or have more points left at the time limit. A tied pool goes to the side with more scoring posts, then a draw. |
| King of the hill | Hold C for more time. A rival with equal or greater capture weight on the point stops your clock. |
| Frontier | Accumulate one point per scoring outpost every second. Controlling all of them doubles the rate. The final total decides the winner. |

Choose Blitz or King of the hill on the 13 regular maps. The 12 Frontier maps use 10 posts at standard size or 20 on Colossal. Start with 700 metal each, or 1,200 on Colossal. Blitz uses double build pace. Hover the clock to review the objective during play.

## First orders

- **H, 1** selects the HQ and trains an engineer. Press **1** again to queue another. **E** cycles available engineers.
- Press **E, 1** and click a gold deposit. Press **2** and place a reactor. Press **3** for a land factory. Hold **Shift** to place several sites in a row. **Esc** cancels placement.
- Select a factory. Hover to check roles, **Tab** to change pages and **1-6** to train. The queue shows progress or what it needs. **Backspace** cancels the last job. **U** requests an upgrade or cancels a pending one. Raise the HQ first.
- Drag a selection box over up to 128 mobile units. Right-click a destination, post or identified enemy. Hold **P** for patrol or **Ctrl** to guard a point. **X** stops orders.
- Train a loaded dropship or landing carrier, then right-click reachable land to unload. To board manually, select eligible vehicles and right-click their transport.
- **Right-drag** or **WASD** pans. Wheel zooms. **M** toggles map view. **Space** hides or restores the order bar.

## An interrupted match

Keep the host open. Once it detects a disconnect, the host stops the simulation and retains both armies. The guest can rejoin with the same invite. Both players press Ready again. Asking to leave while connected keeps the clock running until you confirm. Closing the host ends the match. No host migration, mid-duel saves, separate spectator seats or public matchmaking.

Duels are unranked. They use the same limited orders for each seat. Career bonuses, XP, learned openings, automatic engineer replacement and random supply pods are off. For shared control instead, see [3D co-op](strategic-command.md#play-one-3d-army-together). **M on Home** opens the separate [Fronts board](link.md).
