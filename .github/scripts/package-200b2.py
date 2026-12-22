#!/usr/bin/env python3
"""Stage and verify the SC64 test release without rebuilding its tested executable."""
from pathlib import Path
import hashlib,sys,struct,zipfile,shutil,zlib,subprocess,os
root=Path(__file__).resolve().parents[2]
src=root/'docs/v2.0.0-beta.2'
base=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
dst=out/'stage'
dst.mkdir(parents=True)
tag="v2.0.0-beta.2"
name='N64ever-LNR-'+tag
rom='bb5107c6ee84cb8c031b13e30eee8c6162e283912def9274c6e850e4ec45d66c'
def digest(data):return hashlib.sha256(data).hexdigest()
def sha(p):return digest(p.read_bytes())
def make_zip(path,arts):
    with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED) as z:
        for p in sorted(arts):
            zi=zipfile.ZipInfo(p.relative_to(dst).as_posix(),(2026,12,22,0,0,0))
            zi.external_attr=0o100644<<16
            z.writestr(zi,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=6)
    with zipfile.ZipFile(path) as z:assert z.testzip() is None
stable=base/'baser1.zip'
assert sha(stable)=='c96c338d0056883dfe1ec4068219fedde34420dbf961443ed44a4fe2d3ac9b62'
with zipfile.ZipFile(stable) as z:z.extractall(dst)
(dst/'Docs/Manual-N64ever-LNR.pdf').unlink()
with zipfile.ZipFile(src/'documentacion.zip') as h:
    assert not any('..' in Path(n).parts or Path(n).is_absolute() for n in h.namelist())
    h.extractall(dst)
for k,j in [('Manual-N64ever-LNR.pdf','Manual-de-Usuario.pdf'),('GUIA-RAPIDA.pdf','Guia-Rapida.pdf')]:
    shutil.copyfile(src/k,dst/k)
    shutil.copyfile(src/k,out/(name+'-'+j))
shutil.copyfile(dst/'LEEME-README.txt',out/'LEEME-README.txt')
# Copy the identical DragonFS assets back to their precise locations.
old=(dst/'sc64menu.n64').read_bytes()
assert digest(old)=='0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374'
data=zlib.decompress((src/'sc64menu.delta').read_bytes())
count=struct.unpack_from('>I',data)[0]
assert count==2778
buf=bytearray(data[4+count*12:])
for idx in range(count):
    off,dest,size=struct.unpack_from('>III',data,4+12*idx)
    assert off+size<=len(old) and dest+size<=len(buf)
    buf[dest:dest+size]=old[off:off+size]
assert len(buf)==45973504 and digest(buf)==rom
(dst/'sc64menu.n64').write_bytes(buf)
manifest=dst/'Docs/SHA256SUMS.txt'
assert sha(manifest)=='4cadde134f410f9bee18f36b5ca2602483eed63ec2520d2f9b4b61a23ff7d9b7'
sums={line[66:]:line[:64] for line in manifest.read_text().splitlines()}
files=[p for p in dst.rglob('*') if p.is_file()]
assert {p.relative_to(dst).as_posix():sha(p) for p in files if p!=manifest}==sums
menu=out/(name+'-FULL-SC64.zip')
make_zip(menu,files)
with zipfile.ZipFile(menu) as z:assert digest(z.read('sc64menu.n64'))==rom
make_zip(out/(name+'-Conversor-Windows-x64.zip'),[p for p in files if p.relative_to(dst).parts[0]=='Tools'])
source=base/'src.tar.gz'
assert sha(source)=='d783cf01eef4912398b7496a67eb76f9e4c8b2f6614d1a1cf7d6a666b027dae0'
work=out/'source'
work.mkdir()
subprocess.run(['tar','-xzf',str(source),'-C',str(work)],check=True)
patch=dst/'Docs/Fuentes/v2.0.0-beta.2.patch'
assert sha(patch)=='548065f2273cc5a172a0eb4564dcd50d279f1ba1bd64fb2660fe5f791a224aa3'
subprocess.run(['git','apply','--whitespace=nowarn',str(patch)],cwd=work,check=True)
for path in patch.read_text().splitlines():
    if path.startswith('diff --git a/'):
        f=path.split(' b/')[1]
        if f.startswith('docs/'): continue
        assert (root/f).read_bytes()==(work/f).read_bytes(),f
for f in ['docs/nitidez-200.md','RELEASE-NOTES.md','CHANGELOG.md','README.md']:
    shutil.copyfile(root/f,work/f)
shutil.copyfile(dst/'Docs/Fuentes/COMPILAR.txt',work/'COMPILAR.txt')
shutil.copytree(dst/'Licenses',work/'Licenses',dirs_exist_ok=True)
(work/'BUILD-SOURCE.txt').write_text('N64ever-LNR v2.0.0-beta.2-FULL | SC64\nRelease commit: '+os.environ['GITHUB_SHA']+'\nSHA-256 sc64menu.n64: '+rom+'\nRun bash tests/reproduce_200b2.sh /path/to/toolchain.deb in a clean environment. See COMPILAR.txt. The cumulative release patch is already applied in this archive.\n')
subprocess.run(['tar','-czf',str(out/(name+'-source.tar.gz')),'-C',str(work),'.'],check=True)
(out/'SHA256SUMS.txt').write_text(''.join(f'{sha(f)}  {f.name}\n' for f in sorted(out.iterdir()) if f.is_file() and f.name!='SHA256SUMS.txt'))
print((out/'SHA256SUMS.txt').read_text())
