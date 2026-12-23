# Strategic Command | Abner 3.5.0

Press **F2 on Home** for recordings, custom operations or a LAN invitation. Press **Ctrl+F2** on the skirmish setup screen to use its selected map and rules. During a battle **Ctrl+F2** pauses the simulation and opens the command panel. Close the panel to resume.

## Try a river crossing

1. Queue engineers at HQ. Secure metal and power and build a land factory and a forward depot.
2. Press **Ctrl+Shift+G** and try **North guard** in a numbered group. Adjust the target counts and reserve to fit the economy. Save the plan and deploy it. The [battalion](battalions.md) recruits reinforcements while the factory is available. Wounded members can withdraw and return.
3. Take an engineer over a narrow channel. Press **Ctrl+J**. Look for a green line and press **1** for a 90-second pontoon. Reinforce it with **2** if it becomes a supply route. Bring a flak truck within 42 units of the land depot and keep armor within 18 units of the linked truck for 15% faster reloads. [Field logistics](living.md) also covers shelling bridges, wind, fires and craters.
4. In a Frontier match with three or more sides, press **Ctrl+D** to arrange a 90-second ceasefire and request reinforcements. [Diplomacy](diplomacy.md) explains the cooldown and joint attacks.

## Revisit a decision

After finishing a skirmish, go to **Home > F2 > Watch last battle** on the same local profile. Right-drag or use WASD to pan, wheel to zoom, M for the map and H for home. Play at 1x to 8x. Space pauses. Click the time bar to seek, or use Left and Right to move 15 seconds.

- **V** cycles through each side's unit visibility and full view. Full view reports your own numbers. **Heatmap** shows the selected army's presence over the whole recording. A brighter cell means more unit-seconds there. This includes later movements when you're looking at an earlier moment.
- **Analysis** compares the five unit types with the most production and losses so far. It shows training, losses, kills, capture contributions and a suggested adjustment. Lost metal uses the base costs of lost mobile units. **Next loss** jumps to the next recorded frame showing additional losses in your army.
- **Take over** before the end to try another plan as your original side. The branch is practice. It awards no XP and leaves the saved film and career progress alone.

The game stores the last completed recording per profile in the local Abner folder. It takes compressed frames around input and every ten seconds, then simulates between them. A resumed match records from resume. The film is a review aid, with possible differences between frames. Keep the matching build to play old files. At 20,000 frames or 256 MiB of compressed frames the game stops recording and keeps the previous completed film.

## Build an operation

Choose **Scenario editor**. Change **Your army** to **Enemy AI** to place opposition. Pick from 14 unit and structure types and left-click open terrain. **Undo** reverses a placement. The editor uses existing map terrain.

Choose **Set route** and click up to six posts in order, or use **Breakthrough** for a near, middle and distant objective. Hold each objective uncontested for 20 consecutive seconds. The AI can counterattack at the next post. Completing the route wins the operation. The map's normal victory rules and timer still apply, so leave time to travel.

Pick one of three profile slots and **Save** to replace its deployment and route. Use **Load operation** from the panel on Home to return to it with the same build. Select **Mastery** before each attempt for a starting detachment and one of [seven specialties](mastery.md). Standard start skips these bonuses. **Play** starts an unranked practice game. Custom operations never train mastery or award career XP.

## Play one 3D army together

For rivals with separate HQs in version 3.6, choose [Host a 3D duel](private-duels.md) on Home. The shared-army steps below still apply to co-op.

Use two Windows PCs with the same build on a trusted private LAN. The connection uses TCP 37432. Match traffic is unencrypted. Keep the address and eight-digit invitation private. Do not forward the port to the internet.

1. The host starts a skirmish. Press **Ctrl+F2**, select the private interface with **Network**, then **Host 3D LAN**. Give the displayed IPv4 address and code to one trusted teammate.
2. The teammate selects **Home > F2 > Join 3D LAN**. Type the address, press Tab, type the code and press Enter. The host closes the panel to resume.
3. Both players share units and resources. Each has a camera. The guest can click or box-select up to 128 mobile units, right-click to move or attack, hold P while issuing an order to patrol, or Ctrl to stand guard. Right-drag pans. Select a producer to train units or an engineer for basic construction. The host handles advanced orders, settings and local match progress.
4. The guest leaves with Esc and can rejoin while the room stays open. The host can close the room and finish alone. Ending the host session ends the connection.

The host runs the simulation, checks orders and sends the guest a limited battlefield view including identified units, weather, bridges, visible scars, fires and friendly effects. The guest has no independent HQ or career rewards. [Fronts](../../README.md) remains the separate tactical LAN mode.
