"""Compare RC28 to a known RC27 ROM. Reject changes outside the panel art and global checksum."""
import hashlib
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
old = Path(sys.argv[1]).read_bytes()
new = (root / "build/pocket-daw.gb").read_bytes()
atlas = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", (root / "src/ui_art.h").read_text()))
if len(old) != len(new) or len(new) != 1048576 or len(atlas) != 18 * 16 or new.count(atlas) != 1:
    raise SystemExit("Unexpected ROM or atlas layout")
start = new.index(atlas)
end = start + len(atlas)
if start // 16384 != 11 or (end - 1) // 16384 != 11:
    raise SystemExit("Panel art left bank 11")
diff = [i for i, (a, b) in enumerate(zip(old, new)) if a != b]
bad = [i for i in diff if not (start <= i < end or i in (334, 335))]
if bad:
    raise SystemExit(f"Unexpected changes at {bad[:8]}")
if sum(new[:334]+new[336:]) % 65536 != int.from_bytes(new[334:336], "big"):
    raise SystemExit("Invalid global checksum")
for label, data in [("Baseline",old), ("Candidate",new)]:
    print(label, hashlib.sha256(data).hexdigest())
print("PASS",len(diff),"bytes differ, all inside the 288-byte UI atlas or global checksum")
