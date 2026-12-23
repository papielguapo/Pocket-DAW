"""Measure how quickly a live control change appears in VRAM at several input rates."""
from concurrent.futures import ThreadPoolExecutor
from itertools import product
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import json
import os
import subprocess

ROOT = Path(__file__).resolve().parents[1]
INTERVALS = (16, 24, 32, 48, 52, 64, 80)


def measure(job):
    model, control, interval = job
    with TemporaryDirectory() as output:
        env = dict(os.environ, POCKET_PREVIEWS=output)
        result = subprocess.run(
            ["node", "tests/emulate.cjs", model, "editClock", control, str(interval), "--tiles"],
            cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            timeout=160, text=True, errors="replace"
        )
    line = next((s for s in result.stdout.splitlines() if s.startswith('{"model":')), None)
    if result.returncode or not line or "PASS editClock" not in result.stdout:
        raise RuntimeError(f"{job} failed\n{result.stdout}")
    data = json.loads(line)
    if (data["model"], data["mode"], data["interval"]) != job or data["skipped"]:
        raise RuntimeError(f"Unexpected result for {job}: {line}")
    if control != "bassDrive" and "PASS chart" not in result.stdout:
        raise RuntimeError(f"Missing chart check for {job}")
    return line


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("--intervals", type=int, nargs="+", default=INTERVALS)
    parser.add_argument("--max-ms", type=float, help="Fail if any VRAM response exceeds this limit")
    args = parser.parse_args()
    jobs = product(("dmg", "cgb"), ("oscLevel", "adsr", "bassDrive"), args.intervals)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for record in pool.map(measure, jobs):
            print(record, flush=True)
            if args.max_ms is not None and json.loads(record)["max"] > args.max_ms:
                raise SystemExit(f"VRAM response exceeded {args.max_ms} ms")
