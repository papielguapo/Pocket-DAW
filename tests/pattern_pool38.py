"""Offline capacity experiment. Never writes to a save file."""
from pathlib import Path
import struct
import binascii
import random

COUNT = 20
# Use only the body, side data and mix. Keep both lock records separate.
BLOCK = 1152 + 1284 + 2432
PAGE = BLOCK + 72 + 168
# Leave a second working bank plus undo and redo outside the pool.
# Reserve a worst-case replacement record before retiring its previous copy.
RECORD = 2*PAGE+8
LIMIT = COUNT * BLOCK - 3*8192 - RECORD - (RECORD+127)//128
ENTRY = struct.Struct("<HH")

def legacy(data, i):
    def part(bank, offset, size):
        start = bank * 8192 + offset
        return data[start:start+size]
    if i < 7:
        body, mix, side = (0, i*1152), (5+i, 0), (1+i//4, (i%4)*2048)
    elif i < 17:
        body, mix, side = (i-2, 0x1300), (i-2, 0x980), (i-2, 0x1780)
    else:
        pos = 0x300+(i-17)*0x990
        body, mix, side = (15, pos), (i-5, 0), (15, pos+1152)
    return (part(*body,1152)+part(*mix,2432)+part(*side,1284)
            +part(2,0x1504+72*i,72)+part(5+i//2,0x1e20+(i%2)*168,168))

def pack(raw):
    # Literal and repeated-byte packets are bounded for a streaming reader.
    out = bytearray()
    literals = bytearray()
    def flush():
        if literals:
            out.append(len(literals)-1)
            out.extend(literals)
            literals.clear()
    i = 0
    while i < len(raw):
        j = i+1
        while j < min(i+128,len(raw)) and raw[i] == raw[j]:
            j += 1
        if j-i >= 3:
            flush()
            out.extend((127+j-i, raw[i]))
        else:
            for v in raw[i:j]:
                literals.append(v)
                if len(literals)==128:
                    flush()
        i = j
    flush()
    return bytes(out)

def unpack(src, size):
    out = bytearray()
    i = 0
    while i < len(src):
        tag = src[i]
        n = 1+(tag&127)
        i += 1
        end = i+(1 if tag&128 else n)
        if end > len(src) or len(out)+n > size:
            raise ValueError("invalid packet")
        out.extend(src[i:end]*(n if tag&128 else 1))
        i = end
    if len(out)!=size:
        raise ValueError("short page")
    return bytes(out)

def encode(songs):
    if len(songs)!=COUNT:
        raise ValueError("slot count")
    directory = bytearray(b"EXP38")
    pool = bytearray()
    for song in songs:
        # Two banks plus eight independent occupancy bytes for 64 clips.
        if len(song)!=PAGE*2+8:
            raise ValueError("slot size")
        code = pack(song)
        directory.extend(ENTRY.pack(len(code),binascii.crc_hqx(song,65535)))
        pool.extend(code)
    if len(directory)+len(pool)>LIMIT:
        raise BufferError("SONG MEMORY FULL")
    return bytes(directory+pool)

def decode(buf):
    pos = 5+COUNT*ENTRY.size
    if not buf.startswith(b"EXP38") or not pos<=len(buf)<=LIMIT:
        raise ValueError("header")
    songs = []
    for i in range(COUNT):
        n, crc = ENTRY.unpack_from(buf,5+i*ENTRY.size)
        song = unpack(buf[pos:pos+n],PAGE*2+8)
        if binascii.crc_hqx(song,65535)!=crc:
            raise ValueError("checksum")
        songs.append(song)
        pos += n
    if pos!=len(buf):
        raise ValueError("size")
    return songs

if __name__=="__main__":
    data = Path("Pocket-DAW-Playlist.sav").read_bytes()
    assert len(data)==131072
    old = [legacy(data,i) for i in range(COUNT)]
    valid = [s for s in old if s[:3]==b"PDA"]
    print(len(valid),"source records detected")
    assert valid
    songs = [valid[i%len(valid)]+valid[(i+1)%len(valid)]+bytes([i])*8 for i in range(COUNT)]
    state = encode(songs)
    assert decode(state)==songs
    print(len(state),"of",LIMIT,"bytes in two-bank simulation")
    for damaged in (state[:-1],state[:-1]+bytes([state[-1]^1])):
        try:
            decode(damaged)
        except ValueError:
            continue
        raise AssertionError("accepted damage")
    try:
        state = encode([random.Random(38).randbytes(2*PAGE+8)]*COUNT)
    except BufferError as e:
        print(e)
    else:
        raise AssertionError("overflow")
    assert decode(state)==songs
    print("PASS round trip, truncation, corruption, overflow protection")
