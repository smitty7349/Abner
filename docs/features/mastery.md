# Scenario mastery

In the scenario editor, cycle **Mastery** to choose a starting detachment before pressing **Play**. **Standard start** keeps the placement as drawn. For the other choices the first unit deploys even at rank 0, the second joins at rank 5, and the third joins at rank 10. Mastery effects begin at rank 1.

Each five units of the listed focus type recorded in the local commander's training totals earn one rank, up to rank 10 at fifty. In the table, **R** is the current rank. Times use the match clock. A pause stops the clock.

| Branch and focus | Starting troops in order | Battle effect |
| --- | --- | --- |
| Logistics · Salvage crawler | Crawler, flak truck, shield carrier | A deployed crawler delivers 5 + 2R metal every 15 seconds. Additional crawlers provide backup without multiplying the delivery. |
| Engineering · Hover engineer | Engineer, engineer, crawler | Every 5 seconds, engineers repair 6 + 2R HP on each completed structure within 12 map units. Overlapping crews repair each structure once. |
| Naval · Patrol gunboat | Gunboat, gunboat, AA cruiser | Every 3 seconds, moving ships repair 2 + R hull HP. Leviathans and landing carriers qualify while afloat. |
| Aerospace · Interceptor | Interceptor, interceptor, gunship | Each second, aircraft in flight shave 0.02R seconds off active weapon cooldowns. Returning aircraft keep their usual rearm cycle. |
| Intelligence · Hover-raider | Raider, raider, Phantom | Every 15 seconds the farthest deployed raider from your start attempts a prepaid recon pass centered on its current position. A successful pass lasts 20 + R seconds. |
| Experimental · Siege artillery | Artillery, flak truck, artillery | Each second, stationary artillery removes 0.03R seconds from its reload. Skyfall benefits too. Shots in flight retain their impact time. |
| Command · Main battle tank | Tank, flak truck, engineer | Every 12 seconds, capture units inside any post ring get 30% damage reduction for 1 + R/2 seconds. A longer guard effect remains in force. |

Intelligence requires a working tier 2 or higher Tech Core, six free power and a ready recon pass. It costs no metal. Recon uses the regular satellite cooldown. Jammers, blackouts and submarine concealment still apply. Keep a raider near the position you want to scout.

Only the player's own deployed, operational units trigger or receive these perks. Stocks and power remain shared on team maps. The effects last for the current unranked custom operation. Playing a custom battle awards no career XP or mastery progress.

[Simulation checks](../../tests/mastery.h) cover all seven branches, rank thresholds, inactive units, isolation, non-stacking effects and reconnaissance.
