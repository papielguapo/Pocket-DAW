"""Run the clock workloads on a ROM and its matching .noi. Print one JSON object per line."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import json
import os
import subprocess

ROOT = Path(__file__).resolve().parents[1]
MODES = ("rack", "loop", "bassFxOpen", "piano", "playlist", "monitor", "monitorXY", "idle", "adsr",
         "bassDrive", "oscLevel")


def run(job):
    rom, model, mode = job
    with TemporaryDirectory() as output:
        env = dict(os.environ, POCKET_PREVIEWS=output,
                   POCKET_TEST_ROM=str(rom), POCKET_TEST_NOI=str(rom.with_suffix(".noi")))
        result = subprocess.run(
            ["node", "tests/emulate.cjs", model, "stepClock", mode],
            cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            timeout=160, text=True, errors="replace"
        )
    line = next((s for s in result.stdout.splitlines() if s.startswith('{"model":')), None)
    if result.returncode or not line or "PASS stepClock" not in result.stdout:
        raise RuntimeError(f"{model} {mode} failed\n{result.stdout}")
    parsed = json.loads(line)
    if (parsed["model"], parsed["mode"]) != (model, mode):
        raise RuntimeError(f"Unexpected result for {model} {mode}: {line}")
    return line


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, nargs="?", default=ROOT/"build/pocket-daw.gb")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    rom = args.rom.resolve(strict=True)
    if not rom.with_suffix(".noi").is_file():
        parser.error(f"Missing symbol file beside {rom}")
    jobs = [(rom, model, mode) for mode in MODES for model in ("dmg", "cgb")]
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for line in pool.map(run, jobs):
            print(line, flush=True)
