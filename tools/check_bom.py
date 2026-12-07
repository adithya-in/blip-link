#!/usr/bin/env python3
"""Consistency checks for the hand-maintained design data.

Runs in CI without KiCad, ESP-IDF or any third-party package:
  * BOM-blip-I.csv and BOM-blip-E.csv describe the same board except for U1 and
    the antenna parts
  * every BOM row has a valid Fit value and a positive quantity
  * hardware/pinmap.csv has no duplicate GPIOs and sane module pad numbers
  * every relative link in README.md points at a file that exists
"""

from __future__ import annotations

import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HARDWARE = ROOT / "hardware"

REQUIRED_COLUMNS = ["Ref", "Value", "Footprint", "Qty", "MPN", "Fit", "Notes"]
ALLOWED_FIT = {"All", "Opt", "DNP", "I", "E"}
ALLOWED_DIRECTION = {"in", "out", "od", "adc", "io", "bidir", "pwr"}

errors: list[str] = []


def fail(message: str) -> None:
    errors.append(message)


def read_bom(path: Path) -> dict[str, dict[str, str]]:
    with path.open(newline="") as handle:
        reader = csv.DictReader(handle)
        missing = [c for c in REQUIRED_COLUMNS if c not in (reader.fieldnames or [])]
        if missing:
            fail(f"{path.name}: missing columns {missing}")
            return {}
        rows: dict[str, dict[str, str]] = {}
        for row in reader:
            ref = row["Ref"].strip()
            if not ref:
                fail(f"{path.name}: empty Ref row")
                continue
            if ref in rows:
                fail(f"{path.name}: duplicate Ref {ref}")
            rows[ref] = row
        return rows


def check_boms() -> None:
    bom_i = read_bom(HARDWARE / "BOM-blip-I.csv")
    bom_e = read_bom(HARDWARE / "BOM-blip-E.csv")
    if not bom_i or not bom_e:
        return

    for name, bom in (("BOM-blip-I.csv", bom_i), ("BOM-blip-E.csv", bom_e)):
        for ref, row in bom.items():
            if row["Fit"].strip() not in ALLOWED_FIT:
                fail(f"{name}: {ref} has Fit={row['Fit']!r}")
            if not row["Ref"].strip():
                fail(f"{name}: {ref} has an empty Ref column")
            try:
                qty = int(row["Qty"])
            except ValueError:
                fail(f"{name}: {ref} has non-integer Qty={row['Qty']!r}")
                continue
            if qty < 1:
                fail(f"{name}: {ref} has Qty={qty}")

    only_i = set(bom_i) - set(bom_e)
    only_e = set(bom_e) - set(bom_i)
    if only_i:
        fail(f"rows only in BOM-blip-I.csv: {sorted(only_i)}")
    for ref in sorted(only_e):
        if bom_e[ref]["Fit"].strip() != "E":
            fail(f"{ref} is only in BOM-blip-E.csv but Fit={bom_e[ref]['Fit']!r}")

    for ref in sorted(set(bom_i) & set(bom_e)):
        if ref == "U1":
            continue
        a, b = bom_i[ref], bom_e[ref]
        for field in ("Value", "Footprint", "Qty"):
            if a[field].strip() != b[field].strip():
                fail(f"{ref}: {field} differs between BOMs "
                     f"({a[field]!r} vs {b[field]!r})")

    if bom_i["U1"]["Fit"].strip() != "I":
        fail("BOM-blip-I.csv: U1 should have Fit=I")
    if bom_e["U1"]["Fit"].strip() != "E":
        fail("BOM-blip-E.csv: U1 should have Fit=E")
    if "-1U" not in bom_e["U1"]["MPN"]:
        fail("BOM-blip-E.csv: U1 is not the -1U module")
    if "-1U" in bom_i["U1"]["MPN"]:
        fail("BOM-blip-I.csv: U1 should not be the -1U module")

    print(f"boms: {len(bom_i)} rows (I), {len(bom_e)} rows (E), "
          f"{len(only_e)} variant-only row(s)")


def check_pinmap() -> None:
    path = HARDWARE / "pinmap.csv"
    seen: dict[str, str] = {}
    with path.open(newline="") as handle:
        reader = csv.DictReader(handle)
        required = {"signal", "gpio", "module_pin", "direction"}
        if not required.issubset(reader.fieldnames or []):
            fail(f"pinmap.csv: missing columns {sorted(required - set(reader.fieldnames or []))}")
            return
        for row in reader:
            gpio = row["gpio"].strip()
            if gpio.startswith("IO"):
                if gpio in seen:
                    fail(f"pinmap.csv: {gpio} used by both {seen[gpio]} and {row['signal']}")
                seen[gpio] = row["signal"]
            if not row["module_pin"].strip().isdigit():
                fail(f"pinmap.csv: {row['signal']} has module_pin={row['module_pin']!r}")
            if row["direction"].strip() not in ALLOWED_DIRECTION:
                fail(f"pinmap.csv: {row['signal']} has direction={row['direction']!r}")
    print(f"pinmap: {len(seen)} unique GPIOs")


def check_links() -> None:
    text = (ROOT / "README.md").read_text()
    targets = re.findall(r"\]\(([^)#]+)\)", text)
    targets += re.findall(r'src="([^"]+)"', text)
    checked = 0
    for target in targets:
        target = target.strip()
        if not target or target.startswith(("http://", "https://", "mailto:")):
            continue
        checked += 1
        if not (ROOT / target).exists():
            fail(f"README.md: broken link {target!r}")
    print(f"links: {checked} relative link(s) checked")


def main() -> int:
    check_boms()
    check_pinmap()
    check_links()
    if errors:
        for message in errors:
            print(f"FAIL {message}", file=sys.stderr)
        print(f"\n{len(errors)} problem(s)", file=sys.stderr)
        return 1
    print("ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
