"""Recover unchanged DragonFS inputs from the published v1.1.2 menu."""
from pathlib import Path
import struct, sys, hashlib
rom=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(rom).hexdigest()=='71444a0fb4e802bc890869f5669abfc06c626130284091b226d3c6d1d233a5d4'
dest=Path('filesystem')
dest.mkdir()
base=rom.index(b'DragonFS 2.1')-12
size,magic,index=struct.unpack_from('>3I',rom,base)
count,strings=struct.unpack_from('>2I',rom,base+index)
assert count==2777 and magic==0xffffffff and size==8+16*count
for i in range(count):
    _,entry,offset,length=struct.unpack_from('>4I',rom,base+index+8+i*16)
    start=base+strings+(entry&0xfffff)
    name=rom[start:start+(entry>>20)-1].decode('ascii').lstrip('/')
    if name=='bgm.wav64': continue
    path=dest/name
    assert '..' not in path.parts and base+offset+length<=len(rom)
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as f: f.write(rom[base+offset:base+offset+length])
print('Verified and restored 2776 reference resources. Both music tracks will be encoded from their PCM masters.')
