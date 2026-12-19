import sys
from pathlib import Path

def check(path):
    rom=Path(path).read_bytes()
    assert len(rom)==65536, f'Expected 64 KiB ROM, got {len(rom)}'
    assert rom[0x143]==0x80, 'Dual DMG/CGB flag missing'
    assert rom[0x147]==0x1b and rom[0x149]==2, 'Expected MBC5 battery + 8K SRAM'
    value=0
    for v in rom[0x134:0x14d]: value=(value-v-1)&255
    assert value==rom[0x14d], 'Header checksum mismatch'
    value=(sum(rom)-rom[0x14e]-rom[0x14f])&65535
    assert value==int.from_bytes(rom[0x14e:0x150],'big'), 'Global checksum mismatch'
    print('PASS: 64 KiB, DMG/CGB, MBC5, 8 KiB SRAM, both checksums')

if __name__=='__main__': check(sys.argv[1])
