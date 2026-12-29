# Strategic commanders and diplomacy

Press **Ctrl+D** or open **Strategic command** with **Ctrl+F2** and choose **Diplomacy**. The panel pauses battle while you inspect the other commanders. Choose a side by color and number, or press **Tab**. **Esc** or a right-click closes the panel. Opening the panel makes no agreement. You can play a whole match without using diplomacy.

## Negotiate with a rival

| Key | Action | Terms |
| --- | --- | --- |
| 1 | Ceasefire | Your side and the chosen side stop attacking one another for 90 seconds of simulation time. Only one agreement can run at a time. Talks reopen three minutes after it ends. |
| 2 | Send 100 metal | Transfer 100 metal from your side's shared balance to your current partner. Each press pays immediately. You can send more than one shipment. |
| 3 | Reinforce home | Ask the partner to send up to four available combat units to your starting position. Moving the HQ leaves this destination unchanged. |
| 4 | Joint attack | First select combat units from your own wing. In Diplomacy, use **Left** or **Right** to choose a post owned by a third side. Both groups receive movement orders toward that post. |

Reinforcement and joint attack require at least three scoring sides in Frontier. Each ceasefire allows one successful request. A request can fail if the partner has no eligible troops with a direct or support route and enough estimated travel time left. Terrain, casualties and combat can delay the group. The partner keeps command of those units. A joint attack replaces the current order of eligible selected units. Paired units, transports, units awaiting pickup and multi-step queues keep their assignments.

If you deployed with permanent teammates, press **F** in Diplomacy or **Ctrl+F** in battle to use **Allied orders**. Their joint attack and reinforcement orders use your shared forces, even in a two-team match.

## What the ceasefire covers

Both sides keep their original victory conditions, resources and sight. They can still compete for posts, flags and other objectives. Orders to attack one another are canceled. Direct fire, delayed damage, mines, fallout, convoy raids, hijacking and offensive electronic effects from one partner cannot harm the other during the agreement. Third parties can still attack either partner. Scout reports and radar coverage stay separate. A jammer can still conceal contacts.

The battlefield shows a countdown. A warning appears with ten seconds left. When the agreement ends, combat resumes immediately, including for nearby reinforcements. Withdraw exposed units before the timer runs out. The agreement, assignment and cooldown travel with the battle checkpoint. Practice, Academy and the separate LAN Fronts board have no diplomacy panel.

## How commanders choose a strategy

The map, seed and starting seat set each wing's initial preference. Named career leads keep their specialties. Vale favors air power, Ibis naval power and Orin defense. A standard opposing lead can adopt another strategy when a pair of units earns strong results in the [last ten eligible local reports](adaptive-ai.md). The game uses production, victories, captures and losses as evidence. A strategy label is an estimate from unit results. It does not establish why someone won.

| Commander | Investment and response |
| --- | --- |
| Industrialist | Secures a third extractor, builds tanks and protects nearby expansion posts. |
| Aggressor | Positions a depot toward the front, recruits raiders and pushes enemy holdings early. |
| Admiral | Prioritizes a naval yard and cruisers. Covers island approaches. |
| Air Marshal | Invests in an airfield and gunships. Reinforces contested posts from the air. |
| Fortress | Adds base shielding and mobile shield carriers. Protects threatened holdings. |
| Saboteur | Screens the base with a jammer and sends Moles after identified reactors, radar, jammers and Tech Cores. |
| Opportunist | Builds radar and fast raiders to take lightly defended posts. |
| Strategist | Advances the Tech Core and artillery. Concentrates units where a close contest can swing. |

Power recovery, immediate threats, learned openings, prior investment and mission objectives can take precedence. All commanders pay normal costs. Public post influence can affect movement. Radar blips alone cannot reveal a unit type or supply a target lock. After identification is lost, a pursuer can search the last known location.

The [scenario checks](../../tests/diplomacy.h) exercise all eight priorities, strategy changes from recorded results, current identification, mutual protection, third-party combat, payment, requests, expiry and agreement validation.
