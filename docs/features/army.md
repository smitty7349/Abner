# Army reports and field orders

## Learn from a battle

Press **A** at the results screen. To return later, open **R → History** from Home, select a battle and choose **Army report**. The report compares all sides after play ends. Opponents' unseen units stay hidden during the match.

Choose a metric on the left. Each row compares the same unit across all sides. The longest bar in a row marks that row's highest count. Click a side on the right to see its production mix, passengers landed and orbital deliveries.

| Metric | What counts |
| --- | --- |
| Trained | Units that finished production. A loaded order counts the transport and each passenger. Canceled orders, opening gifts and [free supply pod reinforcements](space.md#free-supply-pods) do not count. |
| Lost | Units lost during play, including passengers and gifted units. A side can lose a unit it never trained. |
| Defeats | Opposing units defeated directly by that type. Building damage, indirect losses, hazards and passengers lost with a transport do not earn direct credit. |
| Post assists | Each contributing unit in the ring earns one assist when its side takes the post. Three tanks present together can earn three assists on one capture. |
| Passengers landed | Each passenger counts once per completed delivery. The same unit can take more than one trip. |

### Look for a pattern

Choose **Recent trends** or press **Tab**. Use the arrow keys or side buttons to switch armies. The game uses up to ten recent results from this profile. Named rivals follow their commander across starting positions. Standard AI is compared by player slot. Games without that opponent or without a report are skipped.

A filled square means that type finished training at least once in that match. Read from oldest to newest. **Used in** measures how often it appeared. **Won with** and **Without** show wins divided by battles in each group. A dash means there were no matching battles. The colored bars show each category's share of production, and the number beside a bar is the total unit count. Land includes engineers, shield carriers and raiders. The amphibious Leviathan counts with the surface fleet. Submarines have their own category.

Try changing one thing at a time. For example, if you train dropships but rarely land passengers, try a loaded flight with a rally point on the same map. Look at landings, tank post assists and losses afterward. A handful of wins can reflect terrain, difficulty or opponents. The report describes these battles and never changes your orders.

Records stay in the current local profile. Finished human games count, including losses and draws. Practice, abandoned matches and automated simulations do not enter the player history. Old results keep their timelines. A battle resumed from a v1.1 save has no complete ledger, so it skips the comparison.

## Battlefield economy

Press **A** at the results screen, then **E** for **Economy**. The gold part of each bar shows metal earned from combat. Green shows wreck salvage. **Value (M)** totals the original metal cost of enemy units destroyed. A tier 3 tank still adds its base cost of 105 metal to that column. Its bounty depends on its tier, crew and the battle difficulty.

In a solo battle, hover over an identified enemy for its bounty and combat XP. A transport preview covers the hull. Passengers lost with it pay separately and the floating amount combines them. Hover over **METAL** for running totals.

- **Destroy a unit.** The side dealing the final blow earns 10% of the unit's base price immediately. Add 10% of that bounty per crew promotion and 20% per completed tier above 1. These bonuses add together. At Legendary and tier 3 the bounty doubles. Friendly losses, buildings, captures and uncredited damage pay nothing.
- **Recover the wreck.** Select one engineer or salvage crawler and right-click within 90 seconds. The first collector earns 25% or 50% of the base price respectively, even if another side scored the kill. A tier 3 crawler can [rebuild a friendly vehicle](specialists.md#recover-a-wreck-or-take-a-vehicle) instead. Rebuilt units and passengers lost with a transport leave no wreck.
- **Earn combat XP.** Start with one XP per 50 metal of base cost, rounding up. Add three per crew promotion, five per completed tier above 1 and ten for a flagship. Finish the battle to bank up to 1,000 combat XP. Medal rewards count separately.
- **Choose difficulty.** Against AI opponents the player's bounty, combat XP and enemy wreck salvage use a multiplier of 1 on Easy, 1.10 on Medium or 1.25 on Hard. Round each final amount down. AI sides earn ordinary bounties. Your own wrecks always pay the base rate.

For example, on Hard a Legendary tier 3 tank pays 26 metal and 38 combat XP before the XP cap. Send a crawler for another 65 metal. Together the kill and recovery put **91 metal** in your stockpile.

A single kill can count as a veteran, upgraded unit and flagship. Veterans start at Corporal. The economy includes kills from defenses, mines, chain explosions, strikes and fallout. The **Defeats** tab counts only direct victories by unit type. Older results have no Economy tab. When an older checkpoint has an army report, new earnings start at resume and the panel marks them as partial. Academy and LAN Fronts keep their separate rules.

## Give field orders

Open **F1 → New orders** during a match for the shortcuts.

### Nearest posts

Select one or more unpaired hover engineers and press **J**. Leave **All** selected, set the number beside **Capture nearest** and click it. The starting count is five. The game ranks reachable posts by distance to the closest selected engineer at the time of the order. It skips friendly posts and stops already assigned to other engineers. Select letters first to limit the search to part of the map.

The count applies to the whole crew. They split the stops and choose a short route for each worker. If an opposing force stalls progress for 20 seconds in a ring, the engineer moves on. **Append to orders** preserves existing travel. You can still send the crew to every reachable post with one click.

### Choose passengers

Select a **naval yard** and click **Carrier** for up to eight vehicles, or select an **airfield** and click **Dropship** for up to four. **Passengers** or **U** opens the same picker. The battle pauses while you choose.

- Click a vehicle or press **1** through **7** to add it. Use **Fill** or **Shift + number** to fill the remaining seats. You can mix tanks, flak trucks, siege artillery, Vanguard mechs, Moles, salvage crawlers and mobile fortresses. Siege artillery and mobile fortresses require a Tech Core.
- Click an occupied seat to remove it, press **Backspace** to undo the last seat or **C** to clear. **R** fills half the seats with tanks and half with flak trucks. **Esc** discards edits.
- Press **Enter** to queue the mix. Each transport takes one queue slot. The listed cost, power and build time include every new passenger. No land factory is required. Normal production delays, cancellation, sharing and repeat rules apply. **E** queues an empty transport.
- **C then 0** and **V then 6** repeat your last loaded carrier and dropship respectively. Both start with the tank and flak mix. **C then 8** and **V then 2** always build empty.

Set a dry rally destination before completion for automatic delivery. Otherwise, select the finished transport through **Idle** or its completion notice and right-click dry land or a post with a landing spot. **X** cancels the landing order and keeps passengers aboard. Press **U** on a deployed transport to pick up nearby units for spare seats.

In **T** > **Unit batch**, choose **Passengers**, press **Enter** to apply that mix to every loaded transport in the batch, then **Save mix**. These settings are separate from the quick orders. Previously queued transports keep their own passengers. Learned openings skip combined orders.

### Recovery

Try an ordinary right-click move first. To recover a stuck unit or rearrange a base, select one friendly unit or finished building and press **Y**. The outlined area extends 16 map units. A green preview shows a legal destination. Click to pay 25% of the original metal cost, rounded up with a minimum of 20. Escape or right-click cancels. An invalid click costs nothing.

A move preserves health, tier and production. Mobile units stop following their old travel routes. Terrain and footprint rules still apply. An extractor needs a free deposit. A ground unit still needs transport to cross to an island. HQ stays put. Unpair escorts, return flags and finish transport, builder and group jobs before recovery.

### Engineer defenses

Press **K** with a hover engineer selected. The map chooses **Pulse** on land and **Echo** on water, including submarine encounters. Each normal tile consumes a prepared kit or costs 40 metal on completion. Aircraft, structures, HQs and friendlies are exempt. Press a number for a batch of up to nine sites. Shift-click to queue more. The limit of 48 per side includes pending work. Ctrl-click a friendly marker in placement mode to retire it without a refund. See [Defense works and barracks](command.md) for the other options.

### Tidal surge

Select a submarine and press **F9**. For eight seconds it gives itself and nearby naval units 40% more speed and 6 HP per second within 12 map units. The ring travels with the submarine. Multiple rings do not stack. Recharge takes 40 seconds from activation.

## Race for an orbital delivery

In **Career** and **World conquest**, click **Orbit** to focus the next marked post. The first pass begins at **1:30**. Each pass lasts 45 seconds and starts two minutes after the previous one. You can stage a group during the countdown.

Keep a unit with capture weight in the ring while the post scores for your side for **12 continuous seconds**. Empty control or a tie breaks the link. The first side to finish earns that pass. Click the reward next to Orbit before winning to switch between **180 metal** and **4 crystals plus 4 biomass**. Stockpiles still cap at 99. The next post appears when the pass ends. Orbital cargo provides supplies and leaves the match victory rule unchanged.

## Experimental factory

Upgrade the HQ, Tech Core, a reactor and a land factory to **tier 3**. Finish or cancel all jobs at that factory, including defense kits. Turn off Repeat. Select **Convert to experimental** in the tier panel. It costs **1,800 metal and 8 additional power**. This permanently replaces its regular production and Behemoth slot with a single experimental slot. Keep all three supporting buildings online at tier 3. Losing them pauses production, and troops in the field keep fighting.

| Prototype | Metal | Power | Best use |
| --- | ---: | ---: | --- |
| Skyfall | 3,600 | 36 | Send a scout to locate a stationary target. Right-click it to fire as far as 160 units away. |
| Bastion | 2,800 | 28 | Drive through a choke point with flak and repair units inside its 10-unit, 620-point shield. |

A Skyfall salvo hits a fixed area after three seconds. Damage falls from 320 at the center to 80 at the edge of its 12-unit radius. Enemy ground and surface vessels are at risk. Aircraft and friendly units are safe. Move out of the warning ring, knock out the spotter, or attack during the 16-second reload. The projectile still lands if the gun is destroyed in flight.

Experimental production counts with artillery and tanks in the army breakdown. Medium and Hard AI can pursue experimental production in developed Colossal battles.
