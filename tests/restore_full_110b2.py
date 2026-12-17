"""Restore original compiled artwork, audio and fonts for v1.1.0-beta.2.

Pass the distributed sc64menu.n64 and the new filesystem directory.
Only data resources from a known ROM are used. Build all code and both
catalogs from source. The directory must not already exist.
"""
from collections import Counter
import hashlib
from pathlib import Path
import struct
import sys

ROM_SHA256 = "22da5c1559492906a7ed080737712adf04f066a9c7a6b2e6a29b6bfaf7c03dbf"


def restore(rom, dest):
    data = rom.read_bytes()
    if hashlib.sha256(data).hexdigest() != ROM_SHA256:
        raise ValueError("Expected the original v1.1.0-beta.2 FULL SC64 image")
    base = data.index(b'DragonFS 2.1') - 12
    size, magic, index = struct.unpack_from('>III', data, base)
    count, strings = struct.unpack_from('>II', data, base + index)
    if magic != 0xffffffff or size != 8 + 16 * count or count != 2777:
        raise ValueError('Invalid DragonFS table')
    dest.mkdir()
    for i in range(count):
        off = base + index + 8 + 16 * i
        _, entry, offset, length = struct.unpack_from('>4I', data, off)
        start = base + strings + (entry & 0xfffff)
        name = data[start:start+(entry >> 20)-1].decode('ascii').lstrip('/')
        if name in ('descriptions.bin', 'screensaver.idx'):
            continue
        path = dest / name
        if '..' in Path(name).parts or path.suffix not in ('.sprite', '.font64', '.wav64'):
            raise ValueError(name)
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open('xb') as f:
            f.write(data[base+offset:base+offset+length])
    counts = Counter(p.stem for p in (dest / 'boxart').glob('*/*.sprite'))
    if counts != dict(front=765, box3d=722, cart=428, cart3d=429, logo=415):
        raise ValueError('Artwork catalog mismatch')
    print('Restored 2,759 game images and 16 original menu assets.')


if __name__ == '__main__':
    restore(Path(sys.argv[1]), Path(sys.argv[2]))
