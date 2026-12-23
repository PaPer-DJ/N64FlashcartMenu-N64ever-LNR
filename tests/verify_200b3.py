"""Verify the FULL SC64 delta against the ROM in the beta.2 ZIP, if provided."""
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
assert digest(new)=='4fad7234287b66d309657f4f8c4ef8563029c126fe8defcf2e2ff712df673cd1' and len(new)==46448640
after = dfs(new)
assert len(after)==2782
added={'lnr_ss.dso','lnr_ss.dso.sym'}
session=after['lnr_ss.dso']
assert session[:4]==b'DSO0' and 0<len(session)<512*1024
for symbol in ('lnr_ss_check','lnr_ss_arm','sc64ss_shots_finish','/savestates-lnr','/screenshots-lnr'):
    assert symbol.encode()+b'\0' in session,symbol
print("Session DSO: entries, directories and size",len(session))
dso=after['lnr_flac.dso']
assert dso[:4]==b'DSO0' and 0<len(dso)<128*1024
for symbol in ('flac_begin','flac_end','flac_pcm','flac_move','flac_fraction'):
    assert symbol.encode()+b'\0' in dso
imports=Path("build/N64FlashcartMenu.msym").read_bytes()
assert imports and imports in new
for sym in re.findall(r'EXTERN\(([^)]+)\)',Path('build/N64FlashcartMenu.externs').read_text()):
    assert sym.encode()+b'\0' in imports,sym
print("FLAC: bounded overlay, exported functions and all ROM import names verified.")
track='01-Anden-de-neon.wav64'
neon=after[track]
assert digest(neon)=='5922629269950dc23dd721b91b12e7946e5f681ab7fbfb06a034f1e9e3e06c9a'
assert digest(Path('tools/lnr-music/demo/01-Anden-de-neon.wav').read_bytes())=='0aab75b61a27cc540881a9fc3cc7e098e92e2fcf7eafe59487c7661b15372543'
assert struct.unpack('>4s4B5I',neon[:28]) == (b'WV64',6,1,2,16,22050,2116800,2116800,420,48)
print("Andén de neón: 96 s, loop 2116800 samples, 22050 Hz, stereo, VADPCM verified.")
song = after['bgm.wav64']
assert len(song)==673686
assert digest(song)=='3f9967f950a813a0ccc1b2ce0538e5589d28ba149dedd6f08836af7eee57186e'
assert struct.unpack('>4s4B5I',song[:28]) == (b'WV64',6,1,2,16,22050,661504,661504,420,48)
assert digest(Path('assets/sounds/bgm.wav').read_bytes())=='a24f6a3dd6d304ad0c34a46a9f2fa4f9dc2add25db4d4b6221ab5af6583e4c9b'
if len(sys.argv)>1:
    old = Path(sys.argv[1]).read_bytes()
    assert digest(old)=='bb5107c6ee84cb8c031b13e30eee8c6162e283912def9274c6e850e4ec45d66c'
    assert old[:16] == new[:16] and old[24:64] == new[24:64]
    before = dfs(old)
    assert before=={k:v for k,v in after.items() if k not in added}
    print(f"beta.2 resource diff: all 2780 resources identical. ROM delta {len(new)-len(old):+d} bytes.")
assert digest(Path("build/N64FlashcartMenu.dfs").read_bytes())=="636029acfefc636a7db945e346c85af71e33f660a0de36725b77e00ef1d55b81"
assert digest(after['LNRAccess-Bold.font64'])=='20cb3456339b628440c1b9fae6348116fb5e32ed5a7154a1ae38d3ef3cf28843'
catalog=after['descriptions.bin']
assert catalog[:4]==b'GD03'
assert digest(catalog)=='5eb508b3acb7ac3ab11d7fd582392acdb1d02f79b56ab88a7515124067504957'
bases=re.findall(r'\{ "([A-Z0-9]{3})", "',Path('src/menu/game_metadata_db.h').read_text())
assert len(bases)==445
limits={}
for code,check,n in re.findall(r'\{"(....)", 0x([A-F0-9]{16})ULL, ([1-4])\}',Path('tools/player_limits.inc').read_text()):
    limits[(code,int(check,16))]=int(n)
assert len(limits)==779 and len({c[:3] for c,k in limits})==338
maxsize=0
verified=[{},{}]
pos=4
for i in range(445):
    lengths=struct.unpack_from('>2H',catalog,pos)
    pos+=4
    for lang,length in enumerate(lengths):
        assert 6<=length<=1024
        maxsize=max(maxsize,length)
        chunk=catalog[pos:pos+length]
        assert len(chunk)==length
        fields=chunk.split(bytes(1),6)
        assert len(fields)==7 and fields[4] and fields[5]
        for field in fields[:6]: field.decode('utf-8')
        assert len(fields[6])%10==0 and len(fields[6])<=90
        for region,n,check in struct.iter_unpack('>BBQ',fields[6]):
            key=(bases[i]+chr(region),check)
            assert key not in verified[lang] and limits[key]==n
            verified[lang][key]=n
        pos+=length
assert verified[0]==verified[1]==limits
print('779 exact header keys for 338 base titles in both languages. Largest GD03 record:',maxsize,'of 1024 bytes.')
assert pos==len(catalog)
assert all((Path('filesystem')/s).read_bytes()==v for s,v in after.items())
artwork = [s for s in after if s.startswith('boxart/') and s.endswith('.sprite')]
assert len(artwork)==2759
assert collections.Counter(Path(s).stem for s in artwork)==dict(front=765,box3d=722,cart=428,cart3d=429,logo=415)
elf = Path('build/N64FlashcartMenu.elf').read_bytes()
for m in ('Sinopsis','Synopsis','Género','Genre','Lanzamiento','USA','EUR','JAP','CAN','KOR','Creando partida','emulators.ini','rom:/lnr_flac.dso','2.17.0','2.18.1','clear_rdram_enabled','description_es','rom:/descriptions.bin',
          'Modern','Classic','Premium','Retrowave','Pantalla y tema','Screen and theme',
          'smooth_interlaced','Salida de vídeo','Video output','Entrelazado suavizado','Progresivo',
          'Forzar PAL60','Pulsa START para guardar el cambio',
          'show_hardware','show_audio','show_fps','margin_x','margin_y','offset_x','offset_y',
          'config-lnr.ini','Desfijar biblioteca','Quita solo la pestaña.','Revisar biblioteca',
          'Cruceta o stick','Cargando juego','Sin conectar','Sin accesorio','Loading game','FPS del menú',
          'B: Añadir *','B: Quitar *','A: Ver','+ Biblioteca','+ Library','A: View',
          'N64ever-LNR v2.0.0-beta.3-FULL','Pestaña Historial','history_tab','lnra','Nitidez: Mejorada','Nitidez: No','Sesión de juego','rom:/lnr_ss.dso','lnr_session','Controller Pak virtual','Guardado instantáneo','Game sharpness','Nitidez en juegos','Nitidez del juego','Máxima','Mejorada','game_sharpness','2026-12-22 04:15:00 +01:00','show_clock','Indicador superior derecho','Top right indicator','1 Player','2 Players Max.','3 Players Max.','4 Players Max.','8 MB obligatorios','8 MB recomendados',
          '8 MB opcionales','Rumble Pak','Controller Pak','Ini/Fin','Expansion Pak ?',
          'B: Cancelar','B: Cancel','A: Colocar','S: Colocar','rom:/Firple-Bold.font64','rom:/LNRAccess-Bold.font64',
          'Atkinson Hyperlegible','Braille Institute','Firple','PaPer-DJ / LaNaveRETRO',
          'Kunstbanause','Bjerreman','NetworkFusion','Polprzewodnikowy','GPL-3.0',
          'Press any button / Pulsa un botón','Añade tu primer favorito','Add your first favorite',
          'Sonido y vibración','Títulos de juegos','Información y créditos','Carátulas de todos los juegos',
          'use_legacy_font','grid_selection_zoom','3D Box','Extra Large','rom:/credits_logo.sprite'):
    assert m.encode() in elf, m
for m in ('Norteamérica','North America','rom:/Pixel','PixelMplus','boxart_back.png','back.sprite','Box Back'):
    assert m.encode() not in elf, m

for key in ('rom:/01-Anden-de-neon.wav64','Andén de neón','rom:/bgm.wav64','Órbita 64','bgm_enabled','bgm_source','bgm_volume','bgm_selected_track','/menu/n64ever/bgm','/menu/n64ever/music','Música de la SD','lnrmusic:/','song.wav64','En orden','Aleatorio','Audio RAM','RAM de audio'):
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
guard_name=re.search(r'(?m)^\w+ [Tt] (art_can_fit(?:\.\S+)?)$',nm).group(1)
guard=tool('objdump','--disassemble='+guard_name)
assert '<memalign>' in guard and '<free>' in guard
assert '24204' in tool('objdump','--disassemble=mp3player_init')
print('Approved Órbita 64 original WAV and WV64 v6 VADPCM SHA-256 verified. Stereo, 22050 Hz, loop 661504 samples.')
print('SC64 ROM header, 2782 resources, 2759 sprites, 445 bilingual records, labels, decoder size and memory probes OK.')
assert len(new)%16384==0
assert b'v1.5.2 ESTABLE' not in elf and b'v1.5.0-beta.' not in elf and b'N64ever pre-release' not in elf
print('ROM',len(new),digest(new))
for label in ('B: Colocar','B: Place','pad / Max','pads / Max','mando / Máx.', 'mandos / Máx.', 'Pinned folders appear here as tabs.', 'Fijar como biblioteca'):
    assert label.encode() not in elf,label
print("B cancel, A/START place and absence of obsolete player counts and library prompts verified.")

for label in ("Fijar Carpeta (Nueva Pestaña)","Fijar Biblioteca (Nueva Galería)","Dos formas de fijar una carpeta","Añadir carpeta a favoritos (Galería N64)","Quitar carpeta de favoritos (Galería N64)","Gestionar Archivos (MicroSD)","Desfijar carpeta","Desfijar esta pestaña","Carpeta no disponible","Carátulas de emuladores","Wheel","Una imagen en la vista previa y en la ficha.","Perfiles de imagen","Buscar juego","Sorpréndeme","gamelist.xml","Gestionar favoritos","Iniciar emulador","Diagnóstico de galería"):
    assert label.encode() in elf,label
sizes=list(map(int,tool("size").splitlines()[1].split()[:3]))
assert sum(sizes)<1250000 and "siscanf" in nm and "bbfs_" not in nm.lower()
print("SC64 code + data + BSS",sizes,"total",sum(sizes),"byte delta compared with beta.2:",sum(sizes)-1234808)
