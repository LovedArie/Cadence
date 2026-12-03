#!/usr/bin/env python3
"""Writes a made-up Cadence log to try the app on long or unusual histories.

The file uses the app's own format (docs/arc42.md §8.2), so it opens with
Settings -> "Open a saved copy". Nothing here is real data.

Examples (from the repository root):
    python tools/synth_log.py --years 10 --sd 4 -o ten-years.json
    python tools/synth_log.py --years 2 --skip 0.1 --temps -o gaps.json
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import random
import sys


def build(years: float, mean: float, sd: float, skip: float, temps: bool,
          seed: int, today: dt.date) -> dict:
    """A log ending near `today`: periods every N(mean, sd) days."""
    rng = random.Random(seed)
    days: dict[str, dict] = {}

    def put(day: dt.date, **fields) -> None:
        if day <= today:
            days.setdefault(day.isoformat(), {}).update(fields)

    start = today - dt.timedelta(days=round(years * 365.25))
    index = 0
    while start <= today:
        length = max(21, round(rng.gauss(mean, sd)))
        luteal = max(9, min(16, round(rng.gauss(12.4, 1.5))))
        ovulation = length - luteal  # cycle day
        # She sometimes forgets to log a whole period (never the first ones).
        if not (index > 2 and rng.random() < skip):
            flows = ["med", "heavy", "med", "light", "light", "light"]
            for offset in range(rng.randint(3, 6)):
                put(start + dt.timedelta(days=offset), flow=flows[offset])
            if rng.random() < 0.7:
                put(start, pain=["cramps"])
            if rng.random() < 0.5:
                put(start + dt.timedelta(days=length - 2), pain=["headache"])
        if temps:
            for cycle_day in range(3, length + 1):
                if rng.random() < 0.15:
                    continue  # a morning she skipped
                high = cycle_day > ovulation
                value = (36.70 if high else 36.30) + rng.uniform(-0.07, 0.07)
                put(start + dt.timedelta(days=cycle_day - 1), temp=round(value, 2))
        start += dt.timedelta(days=length)
        index += 1

    return {
        "schema": 1,
        "setup": {"done": True, "name": "", "lastStart": None, "periodLen": 5,
                  "cycleLen": None, "mode": "track"},
        "days": dict(sorted(days.items())),
        "excluded": [],
        "answers": {},
        "hidden": {},
        "settings": {"fert": True, "predict": True, "headsups": True},
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--years", type=float, default=2.0, help="how far back the log goes")
    parser.add_argument("--mean", type=float, default=29.3, help="mean cycle length in days")
    parser.add_argument("--sd", type=float, default=2.5, help="cycle-to-cycle spread in days")
    parser.add_argument("--skip", type=float, default=0.0,
                        help="chance (0-1) that a period goes unlogged")
    parser.add_argument("--temps", action="store_true", help="add waking temperatures")
    parser.add_argument("--seed", type=int, default=1, help="same seed, same log")
    parser.add_argument("--today", type=dt.date.fromisoformat, default=dt.date.today(),
                        help="last day of the log (YYYY-MM-DD)")
    parser.add_argument("-o", "--output", default="-", help="file to write (default: stdout)")
    args = parser.parse_args(argv)

    if not 0 <= args.skip <= 1:
        parser.error("--skip must be between 0 and 1")
    log = build(args.years, args.mean, args.sd, args.skip, args.temps, args.seed, args.today)
    text = json.dumps(log, indent=1) + "\n"
    if args.output == "-":
        sys.stdout.write(text)
    else:
        with open(args.output, "w", encoding="utf-8") as handle:
            handle.write(text)
        print(f"Wrote {len(log['days'])} days to {args.output}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
