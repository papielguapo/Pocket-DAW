"""Check the label, waveform and selected interval in captured GBC frames."""
from pathlib import Path
import sys

def check(path, count, key):
    raw = path.read_bytes()
    if len(raw) != 160 * 144 * 4:
        raise ValueError(path)
    def colors(left, top, width, height):
        return {raw[i:i+3] for y in range(top, top+height)
                for i in range((160*y+left)*4, (160*y+left+width)*4, 4)}
    orange = bytes((248, 144, 32))
    bg = bytes((16, 24, 40))
    ink, = colors(8, 16, 72, 8) - {bg}
    assert ink != orange
    width = 128 // count
    for j in range(count):
        pixels = colors(16+j*width, 40, width, 32)
        assert (orange in pixels) == (j == key), (path, j)
        assert (ink in pixels) == (j != key), (path, j)
    print(path.name, ink.hex(), "orange slice", key+1)

if __name__ == "__main__":
    root = Path(sys.argv[1])
    check(root / "slicer26.rgba", 8, 2)
    if (root / "slicerPlay.rgba").exists():
        check(root / "slicerPlay.rgba", 16, 1)
        check(root / "slicer4.rgba", 4, 0)
        check(root / "slicer16.rgba", 16, 15)
