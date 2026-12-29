# 0015 | Academy, openings and field progression

Use the existing single-player simulation and 3D renderer for training. Exercises have stable save IDs independent of chapter order. Staged missions validate outcomes each simulation step. Graduation runs the normal Easy AI. First completions award XP once per profile, with no effect on battle history, prestige resets or automatic openings.

The shared plan remains the default. A per-mode copy isolates its examples and starting preferences. Explicit build steps use the same placement, payment and production paths as the existing automatic opening. Learned preferences and profile rules remain local.

Light and weather are independent choices on solo deployment. The simulation computes effects and the next transition from match ticks and the map seed. A pause stops both clocks. The renderer adds lighting and precipitation separately so strategic zoom and reduced motion remain usable. Nearby cover uses salvage cells. Visual previews use only known clearings.

Commander ranks persist. Paid unit tiers live on a particular deployed unit and are independent of veteran status. Upgrade previews use live costs. The normal selection action affects only one type in the current selection. Map-wide commands are explicit. The group filter leaves saved regiments and orders intact.

Keep old save readers and validate before replacing live state. Profiles through v5, career through v5, campaign logs through v2 and battle checkpoints through v6 support the new data. Earlier clients may reject upgraded saves. No new network mode or server data was added.
