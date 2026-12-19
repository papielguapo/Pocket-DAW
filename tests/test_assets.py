import sys,unittest,json,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from assets import encode_tile,generate
from check_rom import check

class AssetTests(unittest.TestCase):
    def test_known_bitplanes(self):
        tile=[0,1,2,3,0,1,2,3]+[0]*56
        self.assertEqual(encode_tile(tile)[:2],[0x55,0x33])
    def test_invalid_pixel_rejected(self):
        for pixels in ([0]*63,[4]*64,[True]*64):
            with self.assertRaises(ValueError):encode_tile(pixels)
    def test_theme_byte_size(self):self.assertEqual(len(generate()),112*16)
    def test_tile_indices_used_by_rom(self):
        t=json.loads((ROOT/'assets/theme.json').read_text())
        self.assertNotEqual(t['tiles'][96]['pixels'],t['tiles'][97]['pixels'])
        self.assertNotEqual(t['tiles'][97]['pixels'],t['tiles'][99]['pixels'])
    def test_rom_header(self):
        if not (ROOT/'build/pocket-daw.gb').exists():self.skipTest('ROM not built')
        check(ROOT/'build/pocket-daw.gb')

if __name__=='__main__':unittest.main()
