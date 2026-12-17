"""Re-use only the unmodified DragonFS resources of a verified LNR FULL menu."""
from hashlib import sha256
from pathlib import Path
import struct
import sys

R5 = 'dba0c5ac495e79bd2db9c7c7416d5286b76b05cbba9e6b8a2d9b16452e1b3d8a'
R7 = 'b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6'


def import_assets(menu, dest):
    data = menu.read_bytes()
    if sha256(data).hexdigest() not in (R5, R7):
        raise SystemExit('Expected the original r5 or r7 FULL SC64 menu')
    base = data.index(b'DragonFS 2.1') - 12
    size, magic, index = struct.unpack_from('>III', data, base)
    count, strings = struct.unpack_from('>II', data, base + index)
    if magic != 0xffffffff or size != 8 + 16 * count:
        raise ValueError('Invalid DragonFS table')
    dest.mkdir()
    for i in range(count):
        _, entry, offset, length = struct.unpack_from('>4I', data, base + index + 8 + 16*i)
        start = base + strings + (entry & 0xfffff)
        name = data[start:start+(entry >> 20)-1].decode('ascii').lstrip('/')
        if name == 'descriptions.bin':
            continue  # Always rebuild from the database, including on later replays.
        path = dest / name
        if '..' in Path(name).parts or path.suffix not in ('.sprite', '.font64', '.wav64', '.idx'):
            raise ValueError(name)
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open('xb') as f:
            f.write(data[base+offset:base+offset+length])
    art = list((dest / 'boxart').glob('*/*.sprite'))
    kinds = ('front', 'back', 'box3d', 'cart', 'cart3d', 'logo')
    expected = {(p.parent.name + str(kinds.index(p.stem))).encode('ascii') for p in art}
    idx = (dest / 'screensaver.idx').read_bytes()
    if (len(art) != 3160 or len(expected) != 3160 or len(idx) != 15804 or
            idx[:4] != b'SS01' or {idx[i:i+5] for i in range(4, len(idx), 5)} != expected):
        raise ValueError('Artwork catalog mismatch')
    print('Verified 3,160 original game artwork files and matching screensaver index')


if __name__ == '__main__':
    import_assets(Path(sys.argv[1]), Path(sys.argv[2]))
