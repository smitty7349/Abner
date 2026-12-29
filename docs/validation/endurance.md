# Colossal endurance run · 20 December 2026

**All 108 matches completed.** Each ran for 48,000 simulation ticks at 20 ticks per game second. Together they covered 72 simulated hours. The two clearest balance concerns were the absence of experimental units in the four-pair and eight-solo samples and the absence of any solo win by sides 4 through 7.

This development snapshot ran from 21:09:54 to 21:55:33 Pacific time with up to 16 concurrent simulation jobs while development continued. The log records no source or executable hash. These results describe that snapshot only. Later AI changes and the packaged Windows build need separate verification.

## Coverage and integrity

The [headless harness](../../tests/endurance.cpp) used eight Medium AI commanders, 20 outposts and the normal 40-minute rules on all 12 Colossal maps. Each range below contains the same 12 maps in order.

| Seed | Headquarters | Convoys | 4v4 trials | Four pairs | Eight solo |
| --- | --- | --- | --- | --- | --- |
| 4123 | Fixed | Off | 0–11 | 12–23 | 24–35 |
| 76325 | Mobile | Off | 36–47 | 48–59 | 60–71 |
| 901433 | Fixed | On | 72–83 | 84–95 | 96–107 |

The harness checked army and economy bounds, reconciled each side's outpost and bonus ticks against its score and checked the winner. All 108 rows matched the completion log before sorting the [recorded CSV](endurance.csv) by trial number. To verify coverage, settings and value ranges from the project root, run

```powershell
python -B tools/check_endurance.py docs/validation/endurance.csv
```

## What happened

Every game had a credited kill, a change of leader and a single winner. Wins below follow zero-based side order. Each lineup has 36 matches.

| Lineup | Wins by side | Games with an experimental | Peak army, median / max | Passenger landings | Side 0 escorts |
| --- | --- | ---: | ---: | ---: | ---: |
| 4v4 | 21, 15 | 35 | 607.5 / 632 | 22,421 | 14 |
| Four pairs | 7, 9, 9, 11 | 0 | 498.5 / 525 | 9,020 | 4 |
| Eight solo | 8, 7, 7, 14, 0, 0, 0, 0 | 0 | 418.5 / 437 | 4,350 | 0 |

Army size includes embarked units across all sides. Landings count passengers unloaded, including repeat trips. Only 12 games per lineup enabled convoys. The escort counter records successful deliveries for side 0 alone, in 9, 3 and 0 games respectively. The CSV omits assignments and other sides' successes, so it cannot give an escort success rate.

| Median per match | First kill (s) | Lead changes | Last change of leader (min) | Time left after clinch (s) |
| --- | ---: | ---: | ---: | ---: |
| 4v4 | 154.05 | 4 | 12.49 | 219.70 |
| Four pairs | 68.65 | 11.5 | 33.46 | 8.28 |
| Eight solo | 68.90 | 13.5 | 36.63 | 2.98 |

Tied intervals do not change the recorded leader. The clinch is the first tick when the lead exceeds even a rival scoring double on all 20 posts for every remaining tick. First kills can lag initial contact. Lead changes alone reveal neither the size of a deficit nor how often a major comeback occurred.

## Balance follow-up

- **Experimental units.** All 35 positive games peaked at one. The sole 4v4 exception was Whale Sound trial 44, with mobile HQs and seed 76325. Trials 8 and 80 on that map both reached one. All 72 games with smaller teams recorded zero across all maps and settings. The harness samples completed, living, unembarked mobile experimentals once per second. It cannot distinguish Skyfall from Bastion, count builds or reveal production attempts, brief deployments or participation in combat. Compare Rust Badlands trials 0, 12 and 24 on a pinned build. Log each side's income, spending, metal reserves, grid capacity, research eligibility, factory conversion, queue and first shot to test whether smaller treasuries can fund a project.
- **Solo starts.** Sides 0–3 won all 36 games, with side 3 taking 14. Rotate commanders across starts and record first captures and income by seat to separate position from AI behavior. The run used one difficulty without seat swaps. Seed changed with HQ and convoy settings, so rerun each seed with those settings varied independently before assigning a cause.

## Simulation timing under CPU contention

| Lineup | Median match p99 (ms) | Worst match p99 (ms) | Matches at or above 25 ms p99 | Ticks over 50 ms |
| --- | ---: | ---: | ---: | ---: |
| 4v4 | 28.895 | 43.10 | 22 / 36 | 1,467 |
| Four pairs | 44.315 | 58.25 | 34 / 36 | 10,682 |
| Eight solo | 48.370 | 77.05 | 35 / 36 | 19,110 |

Under this load, **91 of 108 matches missed the [under-25 ms p99 target](../ROADMAP.md)**. Of 5,184,000 ticks, 31,259 exceeded 50 ms. Starfall trial 35 had the highest p99 and 2,720 ticks over 50 ms. Compass Lake trial 26 had the slowest single tick at 163.21 ms. Both were eight-solo runs with seed 4123.

Each p99 uses one match's wall-clock times for `Game::step()`, including scheduling delays. The harness ran as fast as possible without rendering, input or networking. It cannot establish normal-speed backlog, frame rate or camera response. Repeat the slow trials one at a time on identified hardware and measure the [rendered client](../features/benchmark.md) separately.
