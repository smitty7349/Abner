# Allied orders

In an offline team battle, press **Ctrl+F** or click **Orders** to pause the battle and review each ally's strategy, combat strength and current assignment. **Tab** cycles wings. **Enter** centers the camera on the job or home position. **Esc** or right-click closes the panel.

## Assign a wing

Choose a job, then click a point in the field or minimap, click an outpost or press its letter. **Tab** toggles the tactical map while aiming. An accepted job replaces that wing's previous assignment. If an ally declines, the panel explains why and the previous assignment stays in effect.

| Key | Job | What the ally does |
| --- | --- | --- |
| 1 | Hold | Sends defenders to stay until relieved. Holding an outpost needs at least one unit able to capture it. A secured post falling ends the assignment. |
| 2 | Escort | Follows the friendly mobile unit you click. Press Enter to follow the first selected unit instead. |
| 3 | Raid | Sends up to three of the quickest available responders. They resume independent orders after 15 seconds on station. |
| 4 | Reinforce | Sends up to six units to cover a point for 30 seconds. At an outpost they stay until the team secures it. |
| 5 | Joint attack | Replaces every wing's assignment together. Faster units wait so the wings approach the same point together. They fight there for 45 seconds. If any wing declines, everyone keeps their orders. |
| 6 or 7 | Skyfall or Bastion | Develops tier 3, permanently converts a factory if needed and trains one experimental artillery unit or tank. Normal construction, grid and production costs apply. |
| 8 | Convoy | On a live route, follows the public column to protect our convoy or intercept the other team's. |
| 0 | Release | Returns the selected wing to independent orders. Paid construction and training continue. |

Travel estimates use distance and nominal speed. Obstacles, weather and combat can delay arrival. The panel shows movement, arrival, funding, training and outcome. Watch for field reports when objectives fall, troops run out or factories become unavailable. An unreachable post may need a transport before ground forces can hold it.

## Control and spending

**F8** cycles allied headquarters. **Ctrl+F8** calls up to six nearby unassigned troops. Directly ordering an allied mobile unit, including stopping it or ordering a boarding action, transfers it to you. Headquarters and structures retain their wing. **Shift+F8** or **R** in the panel pauses or resumes independent decisions for all allies. Existing unit orders and paid work still run once the panel closes.

**M** and **P** in the panel cycle the metal and free-power reserves for new allied spending. Auto scales with the economy. Cycle past the highest preset to return to Auto. A pending tactical strike takes priority over a lower reserve. These limits do not cancel paid work or restrict your own purchases.

Team checkpoints retain assignments, targets, arrival times, control transfers and reserves. Earlier saves start with independent jobs and automatic reserves. The panel itself stays closed on load. LAN Fronts uses separate orders and saves.

## Opponents and verification

Wings use the map seed or career rival to choose priorities for expansion, naval landings or fortified defense. When behind the leader by over a minute of outpost control after five minutes, Colossal commanders favor taking contested scoring ground. They dispatch escorts or raiders toward a live convoy. On Medium and Hard, identified experimental artillery and tanks draw counterattacks. A radar contact alone does not reveal the target type.

The [simulation scenarios](../../tests/directives.h) cover assignment replacement, joint timing, transfers, reserve limits, experimental production, siege identification and checkpoint continuation. The [native client checks](../../tests/directive_client.h) exercise the paused panel, mouse and keyboard targeting, refusals and direct control at 1024 by 620.

## Check late-game research

An independent Medium or Hard Colossal commander considers experimental research after ten minutes with more than two minutes left, at least 36 units, a Tech Core, steady power, 1,800 metal and income of 48 per second at normal pace. The main HQ keeps two ordinary land factories after conversion. The AI pays for tier 3 HQ, Core, reactor and factory, then keeps a reserve of 1,200 metal and eight power when ordering the project. A player's explicit project can convert a wing's only factory and uses the player's reserves.

In the [endurance harness](../../tests/endurance.cpp), each match has eight headquarters. The CSV field `sides` counts independent treasuries. The field `peak_experiments` counts operational mobile experimentals visible to the simulation at each one-second sample, excluding factories and queued projects. A peak of one means at least one experimental deployed. It does not count how many were built over the whole battle.

| Trial numbers | Sides | Lineup | Observed with fixed HQs and seed 4123 |
| --- | --- | --- | --- |
| 0 through 11 | 2 | 4v4 | All 12 maps reached a peak of one in 40 minutes. |
| 12 through 23 | 4 | Four teams of two | All 12 maps had a peak of zero. |
| 24 through 35 | 8 | Free-for-all | All 12 maps had a peak of zero. |

Recheck trials 0, 12 and 24 on Rust Badlands with the same build to compare shared and individual economies. Repeat the full map set when changing recruitment, research thresholds or costs. If a 4v4 run stops deploying experimentals, inspect the main HQ's factories, tier progress, spare grid capacity and available metal at the ten-minute mark. Use [prototype checks](../../tests/prototypes.h) to verify each tier gate and the paid queue after a power or technology loss. Smaller teams may spend the match replacing conventional losses and never fund a project.
