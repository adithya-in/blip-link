#!/usr/bin/env python3
"""Summarise a BLIP RX console log and optionally export CSV / plot.

Usage:
    python3 tools/range_plot.py range.log
    python3 tools/range_plot.py range.log --csv range.csv --plot range.png

Lines are matched on `seq=N` and `rssi=N`; the heartbeat line (no seq) is ignored.
Exit code is 1 when no frames are found, which makes a typo in the log name obvious.
"""

from __future__ import annotations

import argparse
import csv
import re
import statistics
import sys
from pathlib import Path

FRAME = re.compile(r"seq=(?P<seq>\d+).*?rssi=(?P<rssi>-?\d+)")
UPTIME = re.compile(r"^[A-Z] \((?P<ms>\d+)\)")


def parse(text: str) -> list[dict[str, int]]:
    rows: list[dict[str, int]] = []
    for line in text.splitlines():
        match = FRAME.search(line)
        if not match:
            continue
        up = UPTIME.search(line)
        rows.append(
            {
                "uptime_ms": int(up.group("ms")) if up else 0,
                "seq": int(match.group("seq")),
                "rssi": int(match.group("rssi")),
            }
        )
    return rows


def summarise(rows: list[dict[str, int]]) -> None:
    rssi = [r["rssi"] for r in rows]
    print(f"frames: {len(rows)}   "
          f"rssi: min {min(rssi)}  median {statistics.median(rssi):.0f}  max {max(rssi)}")

    # Sequence numbers restart at 1 after every TX deep sleep, so only count gaps
    # inside a monotonic run.
    runs, gaps, current = 1, 0, rows[0]["seq"]
    for row in rows[1:]:
        if row["seq"] <= current:
            runs += 1
        elif row["seq"] > current + 1:
            gaps += row["seq"] - current - 1
        current = row["seq"]
    print(f"seq: {len(rows)} frames, {gaps} missing in-run, {runs} run(s) "
          f"(a deep-sleep restart looks like a new run)")


def write_csv(rows: list[dict[str, int]], path: Path) -> None:
    with path.open("w", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["uptime_s", "seq", "rssi"])
        for row in rows:
            writer.writerow([f"{row['uptime_ms'] / 1000:.3f}", row["seq"], row["rssi"]])
    print(f"wrote {path}")


def write_plot(rows: list[dict[str, int]], path: Path) -> None:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib not installed; skipping plot", file=sys.stderr)
        return

    x = [row["uptime_ms"] / 1000 for row in rows]
    y = [row["rssi"] for row in rows]
    fig, ax = plt.subplots(figsize=(9, 3.2), dpi=140)
    ax.plot(x, y, linewidth=1, color="#2b6cb0")
    ax.scatter(x, y, s=8, color="#2b6cb0")
    ax.set_xlabel("uptime (s)")
    ax.set_ylabel("RSSI (dBm)")
    ax.set_title("BLIP link quality")
    ax.grid(True, alpha=0.25)
    fig.tight_layout()
    fig.savefig(path)
    print(f"wrote {path}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log", type=Path, help="captured RX console log")
    parser.add_argument("--csv", type=Path, help="write uptime_s,seq,rssi CSV")
    parser.add_argument("--plot", type=Path, help="write a PNG (needs matplotlib)")
    args = parser.parse_args()

    rows = parse(args.log.read_text(errors="replace"))
    if not rows:
        print(f"no frames found in {args.log}", file=sys.stderr)
        return 1

    summarise(rows)
    if args.csv:
        write_csv(rows, args.csv)
    if args.plot:
        write_plot(rows, args.plot)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
