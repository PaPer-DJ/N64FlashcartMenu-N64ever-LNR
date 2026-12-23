"""Reassemble the exact SC64 ROM from the previous release and publish matching sources."""
from pathlib import Path
import hashlib,sys,struct,zipfile,shutil,lzma,subprocess,json
root=Path(__file__).resolve().parents[2]
src=root/'docs/v2.0.0-beta.7'
base=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
out.mkdir(parents=True,exist_ok=True)
stage=out/'stage'
stage.mkdir()
tag='v2.0.0-beta.7'
prefix='N64ever-LNR-'+tag
def sha(data):return hashlib.sha256(data).hexdigest()
def digest(p):return sha(p.read_bytes())
def index(data):
    pos=data.index(b'DragonFS 2.1')-12
    offset=struct.unpack_from('>I',data,pos+8)[0]
    n,strings=struct.unpack_from('>II',data,pos+offset)
    assert 2700<n<2800
    for i in range(n):
        _,record,addr,size=struct.unpack_from('>4I',data,pos+offset+8+i*16)
        start=pos+strings+(record&0xFFFFF)
        key=bytes(data[start:start+(record>>20)-1]).decode('ascii').lstrip('/')
        assert pos+addr+size<=len(data)
        yield key,pos+addr,size
assert digest(base/'public2.zip')=='4dd66e8562b4b6bae02ff5adb6cb139b47d97511543704629e5c1fd8264b885c'
assert digest(base/'base.tar.gz')=='d783cf01eef4912398b7496a67eb76f9e4c8b2f6614d1a1cf7d6a666b027dae0'
with zipfile.ZipFile(base/'public2.zip') as z:old=z.read('sc64menu.n64')
assert sha(old)=='bb5107c6ee84cb8c031b13e30eee8c6162e283912def9274c6e850e4ec45d66c'
slots={k:old[t:t+l] for k,t,l in index(old)}
rom=bytearray(lzma.decompress((src/'sc64menu.delta.xz').read_bytes()))
count=0
for k,t,l in index(rom):
    if k in slots:
        data=slots.pop(k)
        assert len(data)==l and rom[t:t+l]==bytes(l)
        rom[t:t+l]=data
        count+=1
assert not slots and count==2780 and len(rom)==46448640
assert sha(rom)=='5f2d97cc7e6e8d8864fa30b8315ec8af028e01118f5ef77a27d303e41bbdceeb'
(stage/'sc64menu.n64').write_bytes(rom)
with zipfile.ZipFile(src/'referencia.zip') as z:
    assert all(n.startswith(('Ejemplos/','Licenses/')) and '..' not in Path(n).parts for n in z.namelist())
    z.extractall(stage)
for fn in ['LEEME.txt','PRUEBAS.txt']:
    shutil.copyfile(src/fn,stage/fn)
    shutil.copyfile(src/fn,out/fn)
def checklist(f,items):
    f.write_text(''.join(f'{digest(p)}  {p.relative_to(f.parent)}\n' for p in sorted(items) if p.is_file()))
checklist(stage/'SHA256SUMS.txt',stage.rglob('*'))
menu=out/(prefix+'-FULL-SC64.zip')
with zipfile.ZipFile(menu,'x',zipfile.ZIP_DEFLATED) as z:
    for p in sorted(stage.rglob('*')):
        if not p.is_file():continue
        zi=zipfile.ZipInfo(p.relative_to(stage).as_posix(),(2026,12,23,0,0,0))
        zi.external_attr=0o100644<<16
        z.writestr(zi,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=6)
with zipfile.ZipFile(menu) as z:assert z.testzip() is None and z.read('sc64menu.n64')==rom
tree=out/'source'
tree.mkdir()
subprocess.run(['tar','-xzf',str(base/'base.tar.gz'),'-C',str(tree)],check=True)
subprocess.run(['git','apply','--whitespace=nowarn',str(src/'rspq.patch')],cwd=tree,check=True)
entries=json.loads((src/'source-hashes.json').read_text())
for k in list(entries)+['tests/reproduce_200b7.sh','COMPILAR-BETA7.txt','RELEASE-NOTES.md','README.md','LEEME.txt']:
    assert not Path(k).is_absolute() and '..' not in Path(k).parts
    dest=tree/k
    if not k.startswith('libdragon/'):
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(root/k,dest)
    if k in entries:assert digest(dest)==entries[k],k
subprocess.run(['tar','--sort=name','--owner=0','--group=0','--mtime=2026-12-23 00:00:00 UTC','-czf',str(out/(prefix+'-source.tar.gz')),'-C',str(tree),'.'],check=True)
checklist(out/'SHA256SUMS.txt',out.iterdir())
print('Verified',len(entries),'source files, ROM',sha(rom))
