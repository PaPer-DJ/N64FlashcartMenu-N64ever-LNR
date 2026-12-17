"""Verify the FULL SC64 delta against the ROM in the public 1.1.0 ZIP."""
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


# Run from the build directory. Optionally export the previous full Classic
# for comparison and for the opt-in microSD font on an Expansion Pak.
old = Path(sys.argv[1]).read_bytes()
new = Path('output/sc64menu.n64').read_bytes()
assert digest(old) == 'e5bd03fe887d47b8f8766dc535307fa6337f414dd8aea63a92acb9f55305ca0d'
assert digest(new) == '1de6863efbf5df54c17a107f2880b37cb1ac430447835b9dbb6755314158b73e'
assert old[:16] == new[:16] and old[24:64] == new[24:64]
before, after = dfs(old), dfs(new)
assert len(before)==2778 and len(after)==2777
assert before.keys()-after.keys() == {'PixelMplus12-Bold.font64','PixelUI.font64'}
assert after.keys()-before.keys() == {'LNRAccess-Bold.font64'}
assert {s for s in before.keys() & after.keys() if after[s]!=before[s]} == {'Firple-Bold.font64'}
assert all((Path('filesystem')/s).read_bytes()==v for s,v in after.items())
artwork = [s for s in after if s.startswith('boxart/') and s.endswith('.sprite')]
assert len(artwork)==2759
assert collections.Counter(Path(s).stem for s in artwork)==dict(front=765,box3d=722,cart=428,cart3d=429,logo=415)
elf = Path('build/N64FlashcartMenu.elf').read_bytes()
for m in ('v1.1.1-beta.1-FULL','rom:/Firple-Bold.font64','rom:/LNRAccess-Bold.font64',
          'Atkinson Hyperlegible','Braille Institute','Firple','PaPer-DJ / LaNaveRETRO',
          'Kunstbanause','Bjerreman','NetworkFusion','Polprzewodnikowy','GPL-3.0',
          'Press any button / Pulsa un botón','Añade tu primer favorito','Add your first favorite',
          'Ajustes del menú','Títulos en favoritos: %s','Información del menú','Rumble Feedback: %s',
          'use_legacy_font','grid_selection_zoom','3D Box','Extra Large','rom:/credits_logo.sprite'):
    assert m.encode() in elf, m
for m in ('rom:/Pixel','PixelMplus','boxart_back.png','back.sprite','Box Back'):
    assert m.encode() not in elf, m
print("SC64 header, internal v1.1.1-beta.1-FULL identifier, bilingual startup, settings, zoom, rumble and credits present.")
print("2,759 identical game images. Only font assets differ from 1.1.0 in DragonFS.")
print(f"{len(new)} bytes ({len(old)-len(new)} bytes smaller). SHA-256 {digest(new)}")

if len(sys.argv) > 2:
    jp = before["Firple-Bold.font64"]
    assert digest(jp) == "73b5cae7c34ff7cabbccb330327a0980a70a117d0089841f36b1f70d0a24118b"
    with Path(sys.argv[2]).open("xb") as f:
        f.write(jp)
    print("Optional full Classic font matches v1.1.0.")
