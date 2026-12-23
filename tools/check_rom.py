import sys
from pathlib import Path

def check(path):
    rom=Path(path).read_bytes()
    assert len(rom)==1048576 and rom[0x148]==5, f'Expected 1 MiB ROM, got {len(rom)}'
    assert rom[0x143]==0x80, 'Dual DMG/CGB flag missing'
    assert rom[0x147]==0x1b and rom[0x149]==4, 'Expected MBC5 battery + 128K SRAM'
    value=0
    for v in rom[0x134:0x14d]: value=(value-v-1)&255
    assert value==rom[0x14d], 'Header checksum mismatch'
    value=(sum(rom)-rom[0x14e]-rom[0x14f])&65535
    assert value==int.from_bytes(rom[0x14e:0x150],'big'), 'Global checksum mismatch'
    print('PASS: 1 MiB, DMG/CGB, MBC5, 128 KiB SRAM, both checksums')

if __name__=='__main__': check(sys.argv[1])
