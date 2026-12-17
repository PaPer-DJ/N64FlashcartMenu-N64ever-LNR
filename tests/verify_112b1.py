"""Verify the FULL SC64 delta against the ROM in the public 1.1.1 ZIP."""
from pathlib import Path
import collections
import hashlib
import struct
import sys


def digest(b):
    return hashlib.sha256(b).hexdigest()


def dfs(rom):
    assert rom[:4] == bytes.fromhex('80371240') and len(rom) < 64*1024**2
    base = rom.index(b'DragonFS 2.1') - 12
    size, magic, index = struct.unpack_from('>3I', rom, base)
    count, strings = struct.unpack_from('>2I', rom, base+index)
    assert magic == 0xffffffff and size == 8 + 16*count
    table = {}
    for i in range(count):
        _, entry, offset, length = struct.unpack_from('>4I', rom, base+index+8+i*16)
        start = base + strings + (entry & 0xfffff)
        name = rom[start:start+(entry >> 20)-1].decode('ascii').lstrip('/')
        assert name not in table and base+offset+length <= len(rom)
        assert '..' not in Path(name).parts
        table[name] = rom[base+offset:base+offset+length]
    return table



# Run from the canonical build directory. Use the v1.1.1 FULL release for comparison.
old = Path(sys.argv[1]).read_bytes()
new = Path('output/sc64menu.n64').read_bytes()
assert digest(old) == '1de6863efbf5df54c17a107f2880b37cb1ac430447835b9dbb6755314158b73e'
assert digest(new) == '71444a0fb4e802bc890869f5669abfc06c626130284091b226d3c6d1d233a5d4'
assert old[:16] == new[:16] and old[24:64] == new[24:64]
before, after = dfs(old), dfs(new)
assert len(before)==len(after)==2777 and before.keys()==after.keys()
assert {s for s in before if after[s]!=before[s]} == {'descriptions.bin'}
catalog=after['descriptions.bin']
assert catalog[:4]==b'GD02'
pos=4
for i in range(445):
    lengths=struct.unpack_from('>2H',catalog,pos)
    pos+=4
    for length in lengths:
        assert 6<=length<=1024
        chunk=catalog[pos:pos+length]
        assert len(chunk)==length and chunk[-1]==0
        fields=chunk[:-1].decode('utf-8').split(chr(0))
        assert len(fields)==6 and fields[4] and fields[5]
        pos+=length
assert pos==len(catalog)
assert all((Path('filesystem')/s).read_bytes()==v for s,v in after.items())
artwork = [s for s in after if s.startswith('boxart/') and s.endswith('.sprite')]
assert len(artwork)==2759
assert collections.Counter(Path(s).stem for s in artwork)==dict(front=765,box3d=722,cart=428,cart3d=429,logo=415)
elf = Path('build/N64FlashcartMenu.elf').read_bytes()
for m in ('Sinopsis','Synopsis','Género','Genre','Lanzamiento','Norteamérica','description_es','rom:/descriptions.bin',
          'v1.1.2-beta.1-FULL','rom:/Firple-Bold.font64','rom:/LNRAccess-Bold.font64',
          'Atkinson Hyperlegible','Braille Institute','Firple','PaPer-DJ / LaNaveRETRO',
          'Kunstbanause','Bjerreman','NetworkFusion','Polprzewodnikowy','GPL-3.0',
          'Press any button / Pulsa un botón','Añade tu primer favorito','Add your first favorite',
          'Ajustes del menú','Títulos en favoritos: %s','Información del menú','Rumble Feedback: %s',
          'use_legacy_font','grid_selection_zoom','3D Box','Extra Large','rom:/credits_logo.sprite'):
    assert m.encode() in elf, m
for m in ('rom:/Pixel','PixelMplus','boxart_back.png','back.sprite','Box Back'):
    assert m.encode() not in elf, m
print("SC64 header, internal v1.1.2-beta.1-FULL identifier, localized Inspect, startup, settings, zoom, rumble and credits present.")
print("2,759 identical game images. Only descriptions.bin differs in the 2,777 DragonFS files. 445 pairs of localized records checked.")
print(f"{len(new)} bytes ({len(new)-len(old)} bytes larger than v1.1.1). SHA-256 {digest(new)}")
