# 0008 | Match settings by player and mode

Keep the match lengths and scoring rules in [0004](0004-skirmish-control.md) and [0005](0005-frontier-and-sculta.md) as defaults. A player may choose shorter or longer games and early victories. Deployment shows the rules that apply to the chosen map and mode. Starting metal and pace apply to everyone. Take a copy of the settings when the match starts. Practice keeps its own rules.

Classic and Blitz start with a pool of points. A timed game compares remaining points, then scoring beacons. Classic can remain untimed. In Flag, Hill and Frontier, a positive target allows an early win. Otherwise the clock decides when to compare totals. Siege compares HQ health if neither HQ has fallen. Only Classic and Siege allow permanent HQ loss. Siege reserves at least one minute after recovery.

Extend the three [local profiles](0007-opening-profiles.md) with six independent rule sets. Read version 1 with the original match defaults and write version 2 on the next save. Keep the file order stable across menu changes. Validate the complete record before replacing any player data. Layouts stay in their existing file.
