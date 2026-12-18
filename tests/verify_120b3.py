"""Verify the FULL SC64 delta against the ROM in the 1.2.0-beta.2 ZIP, if provided."""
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



import subprocess, re
new = Path('output/sc64menu.n64').read_bytes()
after = dfs(new)
assert len(after)==2777
song = after['bgm.wav64']
assert len(song)==673686
assert digest(song)=='3f9967f950a813a0ccc1b2ce0538e5589d28ba149dedd6f08836af7eee57186e'
assert struct.unpack('>4s4B5I',song[:28]) == (b'WV64',6,1,2,16,22050,661504,661504,420,48)
assert digest(Path('assets/sounds/bgm.wav').read_bytes())=='a24f6a3dd6d304ad0c34a46a9f2fa4f9dc2add25db4d4b6221ab5af6583e4c9b'
if len(sys.argv)>1:
    old = Path(sys.argv[1]).read_bytes()
    assert digest(old)=='59eb40e9c278e76b2696e4e2e04770cb47fc487eab888af62a2ad8b9b31fc03a'
    assert old[:16] == new[:16] and old[24:64] == new[24:64]
    before = dfs(old)
    assert before==after
    print(f"v1.2.0-beta.2 resource diff: all files identical. ROM delta {len(new)-len(old):+d} bytes.")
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
          'v1.2.0-beta.3-FULL','rom:/Firple-Bold.font64','rom:/LNRAccess-Bold.font64',
          'Atkinson Hyperlegible','Braille Institute','Firple','PaPer-DJ / LaNaveRETRO',
          'Kunstbanause','Bjerreman','NetworkFusion','Polprzewodnikowy','GPL-3.0',
          'Press any button / Pulsa un botón','Añade tu primer favorito','Add your first favorite',
          'Sonido y vibración','Títulos de juegos','Información y créditos','Carátulas de todos los juegos',
          'use_legacy_font','grid_selection_zoom','3D Box','Extra Large','rom:/credits_logo.sprite'):
    assert m.encode() in elf, m
for m in ('rom:/Pixel','PixelMplus','boxart_back.png','back.sprite','Box Back'):
    assert m.encode() not in elf, m

for key in ('rom:/bgm.wav64','Órbita 64','bgm_enabled','bgm_source','bgm_volume','bgm_selected_track','/menu/n64ever/bgm','/menu/n64ever/music','Música de la SD','lnrmusic:/','song.wav64','En orden','Aleatorio','Audio RAM','RAM de audio'):
    assert key.encode() in elf, key
# Explicitly check that LTO has NOT optimized away the temporary
# contiguous memory probes on the N64 target.
def tool(*args):
    return subprocess.check_output(['mips64-elf-'+args[0],*args[1:],'build/N64FlashcartMenu.elf'],text=True)
nm=tool('nm')
probe=re.search(r'(?m)^\w+ [Tt] (room(?:\.\S+)?)$',nm).group(1)
for name in (probe,'mp3player_play'):
    code=tool('objdump','--disassemble='+name)
    assert '<malloc>' in code and '<free>' in code, name
guard=tool('objdump','--disassemble=art_can_fit')
assert '<memalign>' in guard and '<free>' in guard
assert '24204' in tool('objdump','--disassemble=mp3player_init')
print('Approved Órbita 64 original WAV and WV64 v6 VADPCM SHA-256 verified. Stereo, 22050 Hz, loop 661504 samples.')
print('SC64 ROM header, 2777 resources, 2759 sprites, 445 bilingual records, labels, decoder size and memory probes OK.')
print('ROM',len(new),digest(new))
