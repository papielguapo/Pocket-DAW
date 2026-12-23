"""Validate all standard live edit runs, including their per-model ceilings."""
import json
from pathlib import Path
import sys
from itertools import product

from edit_clock import INTERVALS

limits = {"dmg": 75, "cgb": 60}
controls = ("oscLevel", "adsr", "bassDrive")
expected = set(product(limits, controls, INTERVALS))
rows = [json.loads(line) for line in Path(sys.argv[1]).read_text().splitlines() if line.strip()]
for row in rows:
    key = row["model"], row["mode"], row["interval"]
    if key not in expected:
        raise SystemExit(f"Duplicate or unexpected run {key}")
    expected.remove(key)
    if row["edits"] != 32 or row["skipped"] or not 0 < row["max"] <= limits[key[0]]:
        raise SystemExit(f"Failed timing check {row}")
if expected:
    raise SystemExit(f"Missing runs {sorted(expected)}")
for model in limits:
    runs = [r for r in rows if r["model"] == model]
    print(model, sum(r["edits"] for r in runs), "edits, peak", max(r["max"] for r in runs), "ms")
