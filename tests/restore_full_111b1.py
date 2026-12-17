"""Restore unchanged images and audio for the stable v1.1.1 build.

Pass the v1.0.0, v1.1.0 or v1.1.1 sc64menu.n64 and the new filesystem directory.
Only data resources from a known ROM are used. Rebuild both fonts, all code and both
catalogs from source. The directory must not already exist.
"""
from collections import Counter
import hashlib
from pathlib import Path
import struct
import sys

V111_SHA256 = "1de6863efbf5df54c17a107f2880b37cb1ac430447835b9dbb6755314158b73e"
V100_SHA256 = "d27cc9d6a7f0af270845ec82278f4cafe033df0f51f7c05b00a0a860dafac025"
BETA4_SHA256 = "e5bd03fe887d47b8f8766dc535307fa6337f414dd8aea63a92acb9f55305ca0d"
BETA2_SHA256 = "22da5c1559492906a7ed080737712adf04f066a9c7a6b2e6a29b6bfaf7c03dbf"
BETA3_SHA256 = "93fdad5490d3d083d7251939c9a82b4684d4157f2a6ec71281e0521cfa38c40a"


def restore(rom, dest):
    data = rom.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest not in (V111_SHA256, V100_SHA256, BETA2_SHA256, BETA3_SHA256, BETA4_SHA256):
        raise ValueError("Expected a supported FULL SC64 reference menu")
    base = data.index(b'DragonFS 2.1') - 12
    size, magic, index = struct.unpack_from('>III', data, base)
    count, strings = struct.unpack_from('>II', data, base + index)
    expected = {V111_SHA256: 2777, V100_SHA256: 3178, BETA2_SHA256: 2777}.get(digest, 2778)
    if magic != 0xffffffff or size != 8 + 16 * count or count != expected:
        raise ValueError('Invalid DragonFS table')
    dest.mkdir()
    backs = 0
    for i in range(count):
        off = base + index + 8 + 16 * i
        _, entry, offset, length = struct.unpack_from('>4I', data, off)
        start = base + strings + (entry & 0xfffff)
        name = data[start:start+(entry >> 20)-1].decode('ascii').lstrip('/')
        if name in ('descriptions.bin', 'screensaver.idx') or name.endswith('.font64'):
            continue
        if name.startswith("boxart/") and name.endswith("/back.sprite"):
            backs += 1
            continue
        path = dest / name
        if '..' in Path(name).parts or path.suffix not in ('.sprite', '.font64', '.wav64'):
            raise ValueError(name)
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open('xb') as f:
            f.write(data[base+offset:base+offset+length])
    if backs != (401 if digest == V100_SHA256 else 0):
        raise ValueError("Unexpected back cover count")
    counts = Counter(p.stem for p in (dest / 'boxart').glob('*/*.sprite'))
    if counts != dict(front=765, box3d=722, cart=428, cart3d=429, logo=415):
        raise ValueError('Artwork catalog mismatch')
    print('Restored 2,759 game images and 14 original images and sounds.')


if __name__ == '__main__':
    restore(Path(sys.argv[1]), Path(sys.argv[2]))
