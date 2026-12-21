"""Run complete 40-minute simulation matches, preserving each result as it finishes."""
from concurrent.futures import ThreadPoolExecutor, as_completed
import argparse
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("--jobs", type=int, default=2)
parser.add_argument("--exe", type=Path, default=Path("build/endurance.exe"))
parser.add_argument("--csv", type=Path, default=Path("build/endurance.csv"))
parser.add_argument("--count", type=int, choices=range(1, 109), default=108)
args = parser.parse_args()
if not 1 <= args.jobs <= 24:
    parser.error("Choose 1 to 24 workers")


def play(n):
    result = subprocess.run([str(args.exe.resolve()), str(n)], text=True, capture_output=True, timeout=3600)
    if result.returncode or not result.stdout.startswith(f"{n},"):
        raise RuntimeError(f"Trial {n} failed ({result.returncode}) {result.stderr}")
    return result.stdout.strip()


labels = "trial,map,seed,fixed,convoys,sides,ticks,peak_units,peak_tick,first_kill,lead_changes,final_lead,clinched,landings,peak_experiments,winner,score_ticks,escorts,p99_ms,max_ms,over_50ms"
with args.csv.open("w", newline="", encoding="utf8") as data, ThreadPoolExecutor(args.jobs) as pool:
    print(labels, file=data)
    tasks = [pool.submit(play, n) for n in range(args.count)]
    for count, task in enumerate(as_completed(tasks), 1):
        row = task.result()
        print(row, file=data, flush=True)
        print(count, row, flush=True)
print(f"Verified {len(tasks)} full matches.")
