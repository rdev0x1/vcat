#!/usr/bin/env python3
import argparse
import csv
import sys


def main() -> int:
    parser = argparse.ArgumentParser(description="Print simple stats from a vcat CSV stream.")
    parser.add_argument("csv_file")
    args = parser.parse_args()

    with open(args.csv_file, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    print(f"rows={len(rows)}")
    if rows and "latency_ns" in rows[0]:
        values = [int(r["latency_ns"]) for r in rows if r.get("latency_ns")]
        if values:
            print(f"latency_ns min={min(values)} avg={sum(values)//len(values)} max={max(values)}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except BrokenPipeError:
        sys.exit(1)
