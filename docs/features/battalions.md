# Battalions

A battalion keeps one of the nine [army groups](command.md#save-and-dispatch-an-army) supplied. Its name, preferred mix and standing orders can follow your local profile into another battle.

## Try North guard

1. In a solo battle, press **Ctrl+Shift+G** or open **F → Battalions**. Time stops while you plan.
2. Choose a group number. An empty slot works. To start with existing troops, select them and press **Ctrl + number** in battle first. **Use group** copies their eligible counts.
3. Click **North guard** for 15 main battle tanks, 5 flak trucks and 3 hover engineers. They patrol north, withdraw below 30% health and protect 1,000 metal for other spending. With a standard opening, build a land factory, enough reactors and a reachable forward depot. Your HQ trains the engineers.
4. Click **Save plan** to keep the setup in this profile. Click **Deploy** or press **Enter** to activate the orders in this battle. Exit with **Esc**. Use the number key to recall the group once its troops arrive.
5. Reopen the panel to inspect survivors, training jobs, approaching reinforcements and damaged units. Select the group's name under **F** to edit it. Apply changes with **Deploy**. Save again to update the copy for next time.

**Rename** accepts up to 20 letters, digits, spaces and dashes. Use the three tabs or arrow keys to see all 24 unit types. Each target ranges from 0 to 99. Shift-click a count button to change five at once. Switching slots or closing the panel discards unsaved draft changes.

## Standing orders

| Rule | What the group does |
| --- | --- |
| Defensive | Defend the current post. Close up to four map units beyond weapon range. |
| Aggressive | Attack identified targets up to 14 units beyond weapon range of the post. |
| Hold | Fire in range without chasing. Remain at the post or continue the patrol. |
| Pursue | Follow identified targets up to 32 units beyond weapon range, measured from the unit. |
| Retreat | Fall back to a service point and stay back until the rule changes. |

North, east, south and west set a two-way patrol line in that sector of the current map. Direct travel limits still apply. Orders you issue in battle take priority over a sector patrol. A drawn patrol resumes after a temporary detour. Engineers can repair nearby members. Pairing, transport commitments and work orders retain control of affected units.

**Withdraw below** affects individual members. Set it from 10% to 80%, or turn it off. A wounded member seeks an active, reachable depot. Aircraft can also use an airfield or Leviathan. Without service, the unit tries to reach friendly headquarters. The HQ provides no free repairs. After recovering to 95% HP, the unit resumes its orders or returns to the group. The explicit **Retreat** rule keeps healthy members back too.

## Training and spending

- Battalions recruit after the automatic opening. High priority gets first choice of idle lines, then Normal and Low. Lower group numbers break ties. An existing job keeps its place. Every job uses normal prices, grid demand, Tech Core checks and production time.
- **Protect metal** runs from 0 to 10,000 in steps of 250. The highest active reserve applies to all battalion hires. The regular refill and economy officers also check at least 200 before new orders. Manual spending, previously assigned jobs, automatic openings, construction recovery and allied spending use their usual rules.
- Only the player's eligible units and ordinary producers participate. A soldier belongs to at most one active refill plan. Transports, flagships, experimental units, structures and allied AI wings stay outside the battalion quota. Existing passengers and repair patients count while absent. Lowering a target keeps all survivors.
- Replacements leave their producer for the moving group or its last rally position. They travel on their own terrain. Move a stranded member to the correct shore with normal [transport orders](routes.md). A different terrain or a missing producer can keep a target short.
- **Stand down** stops standing orders and future purchases. Paid jobs finish as ordinary units. Replacing, adding to or clearing a numbered roster also stops its officer. The saved plan remains available.

## Local saves

Each profile can save one plan per group in `%LOCALAPPDATA%\Abner\battalion-<profile>-<group>.txt`. On a fresh battlefield, choosing that slot loads the saved plan for review. Deployment always requires your choice. Names and targets carry over. Units, tier upgrades and purchases belong to the battle that earned them.

Battle checkpoints and recordings include active orders, rally positions, repair detours and recruitment jobs. Earlier checkpoints start with battalions disabled. The separate Fronts board, guided practice and Academy do not use these controls.
