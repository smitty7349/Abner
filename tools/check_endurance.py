"""Check one complete Colossal matrix and print balance observations."""
import argparse
import csv
import math
from collections import Counter
from pathlib import Path
from statistics import median


def require(test, reason):
    if not test:
        raise ValueError(reason)


def check(rows):
    require(len(rows) == 108, "Expected all 108 full battles")
    require({int(row["trial"]) for row in rows} == set(range(108)), "Missing or repeated trial")
    names = {}
    for row in rows:
        n = int(row["trial"])
        expected = (4123, 76325, 901433)[n // 36], (2, 4, 8)[n // 12 % 3], int(n < 36 or n >= 72), int(n >= 72)
        actual = tuple(int(row[k]) for k in ("seed", "sides", "fixed", "convoys"))
        require(actual == expected, f"Incorrect settings in trial {n}")
        require(row["map"].strip() and names.setdefault(n % 12, row["map"]) == row["map"], f"Changed map in trial {n}")
        require(int(row["ticks"]) == 48000 and int(row["score_ticks"]) > 0, f"Missing finish in trial {n}")
        require(0 < int(row["first_kill"]) <= 48000, f"No combat in trial {n}")
        require(0 < int(row["peak_tick"]) <= 48000 and int(row["peak_units"]) > 0, f"No army in trial {n}")
        draw = int(row["winner"]) == max(4, actual[1])
        require(0 <= int(row["winner"]) < actual[1] or draw, f"Invalid outcome {n}")
        changes, last, clinch = (int(row[k]) for k in ("lead_changes", "final_lead", "clinched"))
        require(0 <= changes < last <= 48000 or (draw and changes == last == 0), f"Invalid lead history {n}")
        require(clinch == 0 if draw else last <= clinch <= 48000, f"Invalid clinch tick {n}")
        require(int(row["landings"]) >= 0, f"Invalid landings {n}")
        require(0 <= int(row["peak_experiments"]) <= int(row["peak_units"]), f"Invalid experimental count {n}")
        escorts = int(row["escorts"])
        require(escorts >= 0 and (n >= 72 or escorts == 0), f"Unexpected convoy {n}")
        p99, maximum, late = float(row["p99_ms"]), float(row["max_ms"]), int(row["over_50ms"])
        require(0 <= p99 <= maximum < math.inf and 0 <= late <= 48000, f"Invalid timing {n}")
        # Durations are rounded to two decimals, but late is counted before rounding.
        require(maximum <= 50 or late > 0, f"Missing slow tick {n}")
        require(maximum >= 50 or late == 0, f"Unexpected slow tick {n}")
    require(len(set(names.values())) == 12, "Repeated map")
    for sides in (2, 4, 8):
        games = [r for r in rows if int(r["sides"]) == sides]
        def values(key):
            return [int(r[key]) for r in games]
        print(sides, "sides", len(games), "games. Peak", max(values("peak_units")),
              "first kill median seconds", median(values("first_kill")) / 20,
              "last lead median minutes", round(median(values("final_lead")) / 1200, 2),
              "median minutes after clinch", round(median([48000 - n if n else 0 for n in values("clinched")]) / 1200, 2))
        winners = Counter(values("winner"))
        draws = winners.pop(max(4, sides), 0)
        print("Wins by team index", sorted(winners.items()), "draws", draws,
              "experimental games", sum(k > 0 for k in values("peak_experiments")),
              "games with lead changes", sum(k > 0 for k in values("lead_changes")),
              "landings", sum(values("landings")), "side 0 successful escorts", sum(values("escorts")))
        timings = [float(r["p99_ms"]) for r in games]
        print("Median of match p99s (ms)", round(median(timings), 3),
              "games at or above 25 ms p99", sum(t >= 25 for t in timings),
              "ticks over 50 ms", sum(values("over_50ms")))
    print("Verified 108 games on 12 maps with three lineups and three seeds.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path, nargs="?", default=Path("build/endurance.csv"))
    args = parser.parse_args()
    with args.source.open(newline="", encoding="utf8") as source:
        check(list(csv.DictReader(source)))
