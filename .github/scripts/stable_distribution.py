#!/usr/bin/env python3
"""Build a self-contained, documented stable FULL ZIP without development files."""
from pathlib import Path, PurePosixPath
from hashlib import sha256
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import os, re, sys, struct, posixpath

def digest(data):
    return sha256(data).hexdigest()

def check(test, why):
    if not test:
        raise ValueError(why)

rom, converter, font, output = map(Path, sys.argv[1:])
version = os.environ['LNR_VERSION']
commit = os.environ['GITHUB_SHA']
run = os.environ['GITHUB_RUN_ID']
check(version == 'v1.5.2' and re.fullmatch('[a-f0-9]{40}',commit) and run.isdigit(), 'release identity')
profile = Path('docs/estable')
out = {}
def add(key, data):
    check(key not in out and '..' not in PurePosixPath(key).parts and not key.startswith('/') and '\\' not in key, key)
    out[key] = data
def copy(key, src):
    add(key, Path(src).read_bytes())
copy('sc64menu.n64', rom)
copy('Opcional/Classic-JP.font64', font)
for fn in ['LNR-Music.exe','Fuentes-LNR-Music.zip']:
    copy('Opcional/Conversor-Windows/'+fn, converter/fn)
check(digest(out['sc64menu.n64']) == os.environ['ROM_SHA'], 'unverified ROM')
check(digest(out['Opcional/Conversor-Windows/LNR-Music.exe']) == os.environ['EXE_SHA'], 'unverified converter')
check(digest(out['Opcional/Classic-JP.font64']) == '73b5cae7c34ff7cabbccb330327a0980a70a117d0089841f36b1f70d0a24118b','unverified font')
for fn in ['LICENSE.md','NOTICE','ART_SOURCE_NOTICE.txt']:
    copy('license/'+fn,fn)
for f in sorted(Path('assets/fonts').glob('*LICENSE*')):
    copy('license/'+str(f),f)
seen={digest(v) for k,v in out.items() if k.startswith('license/')}
for f in sorted((converter/'Licencias').iterdir()):
    content=f.read_bytes()
    if digest(content) not in seen:
        add('license/conversor/'+f.name,content)
        seen.add(digest(content))
for f in sorted(Path('docs/Ejemplo').rglob('*')):
    if f.is_file():
        check(f.suffix.lower() in {'.png','.jpg','.xml','.txt'}, f)
        copy('Opcional/'+str(f.relative_to('docs')),f)
guide=Path('GUIA-1.5.2.md').read_text()
guide=guide.replace('screenshots/v1.5.2/','docs/screenshots/').replace('docs/estable/CHANGELOG.md','CHANGELOG.md').replace('docs/estable/','docs/').replace('docs/Ejemplo/','Opcional/Ejemplo/')
guide=guide.replace('`docs/Ejemplo`','`Opcional/Ejemplo`')
add('README.md',guide.encode())
changelog=(profile/'CHANGELOG.md').read_text().replace('../../GUIA-1.5.2.md','README.md').replace('](Creditos.md)','](docs/Creditos.md)')
add('CHANGELOG.md',changelog.encode())
for doc in ['Creditos.md','Conversor.md']:
    doc_text=(profile/doc).read_text().replace('../../GUIA-1.5.2.md','../README.md').replace('](CHANGELOG.md)','](../CHANGELOG.md)')
    doc_text=doc_text.replace('https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.5.2)', 'https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/'+commit+')')
    doc_text=doc_text.replace('https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/release-n64ever-stable.yml)', 'https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/'+run+')')
    for repo_path, local_path in {
        '../../LICENSE.md':'../license/LICENSE.md',
        '../../NOTICE':'../license/NOTICE',
        '../../ARTWORK.md':'../license/ART_SOURCE_NOTICE.txt',
        '../../assets/fonts/':'../license/assets/fonts/',
        '../../tools/lnr-music/Licencias/':'../license/conversor/',
        '../../tools/lnr-music/)' : '../Opcional/Conversor-Windows/Fuentes-LNR-Music.zip)',
    }.items():
        doc_text = doc_text.replace(']('+repo_path, ']('+local_path)
    if doc=='Creditos.md':
        doc_text=doc_text.replace('| Revisión | `v1.5.2` |','| Revisión | `'+commit+'` |')
        for s in [commit,os.environ['ROM_SHA'],os.environ['EXE_SHA']]:
            check(s in doc_text,'missing receipt '+s)
    add('docs/'+doc,doc_text.encode())
pics=set(re.findall(r'docs/screenshots/([a-z0-9-]+\.png)',guide))
check({'anadir.png','desfijar.png','carga.png','selector.png','fijar-carpeta.png','fijar-biblioteca.png','modern-favoritos.png','perfiles.png','musica.png','archivos-4m.png','copia.png','goldeneye.png','wheel.png','buscar.png'} <= pics and len(pics)>=65, 'missing views')
used=set()
for name in sorted(pics):
    data=(Path('screenshots')/version/name).read_bytes()
    check(data[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',data[16:24])==(640,480),name)
    check(digest(data) not in used,'duplicate '+name)
    used.add(digest(data))
    add('docs/screenshots/'+name,data)
check(set(k.split('/')[0] for k in out)=={'README.md','CHANGELOG.md','sc64menu.n64','docs','license','Opcional'},'unexpected root files')
check(len({i.lower() for i in out})==len(out),'case collision')
for k in ['README.md','CHANGELOG.md','docs/Creditos.md','docs/Conversor.md']:
    for url in re.findall(r'\]\(([^)]+)\)',out[k].decode()):
        if url.startswith(('https://','http://')): continue
        fname,_,anchor=url.partition('#')
        target=posixpath.normpath(posixpath.join(posixpath.dirname(k),fname)) if fname else k
        check(target in out or target=='docs/SHA256SUMS.txt',k+' → '+url)
        if anchor:
            check(f'id="{anchor}"' in out[target].decode() or f'name="{anchor}"' in out[target].decode(),k+' → '+url)
add('docs/SHA256SUMS.txt',''.join(digest(out[k])+'  '+k+'\n' for k in sorted(out)).encode())
order=['sc64menu.n64','README.md','CHANGELOG.md']+sorted(k for k in out if '/' in k)
with ZipFile(output,'x',ZIP_DEFLATED) as z:
    for name in order:
        info=ZipInfo(name,(2026,12,20,14,12,0))
        info.create_system=3
        info.external_attr=0o100644<<16
        z.writestr(info,out[name],compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(output) as z:
    check(z.namelist()==order and z.testzip() is None,'ZIP')
    for key in order:
        check(z.read(key)==out[key],key)
print(version,len(out),'files,',len(pics),'distinct screenshots. Menu SHA-256',digest(out['sc64menu.n64']))
