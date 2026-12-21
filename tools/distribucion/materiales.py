"""Materiales de usuario, textos de licencia y galería local."""
from pathlib import Path
from html import escape
import json,re,shutil,textwrap
ROOT=Path(__file__).resolve().parent

def plain(p,txt):
    # Bloc de notas también en equipos antiguos. Los avisos de origen se copian aparte.
    p.parent.mkdir(parents=True,exist_ok=True)
    s=txt.replace('\r\n','\n').rstrip()+'\n'
    p.write_bytes(s.replace('\n','\r\n').encode('utf-8-sig'))

def copy(p,d):
    d.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(p,d)

def read(p):return p.read_text(encoding='utf-8-sig')
def wrap(s,initial='',other=''):
    return textwrap.fill(s,76,initial_indent=initial,subsequent_indent=other,
                         break_long_words=False,break_on_hyphens=False)
def history(p,cfg):
    v=cfg['version']
    s=read(p/'CHANGELOG.md')
    if '## '+v+' ' not in s:raise ValueError('El historial no corresponde a '+v)
    out=['N64ever-LNR   |   HISTORIAL DE VERSIONES ESTABLES','='*74,'',
         v+'   ·   Revisión documental '+cfg['revision']+'   ·   '+cfg['fecha'],'',
         'Se mantiene la compilación original y se renueva la descarga FULL.',
         'El LEEME y la guía rápida están junto a sc64menu.n64. Docs reúne el',
         'manual, la galería y las sumas de verificación. Tools contiene el',
         'conversor y Extras los materiales opcionales. Licenses reúne los avisos.',
         'Las notas siguientes describen cada entrega en su fecha original.',
         '']
    for l in s.splitlines():
        if l.startswith(('# ','[','<','|---')): continue
        l=l.replace('**','').replace(chr(96),'').strip()
        if l.startswith('## '): l=l[3:]+'\n'+'-'*74
        elif l.startswith('### '):l=l[4:].upper()
        elif l.startswith('|'):
            a,b=(j.strip() for j in l.strip('|').split('|'))
            if a=='Release':continue
            l=wrap(b,a.ljust(9),' '*9)
        elif l.startswith('- '):l=wrap(l[2:],'  - ','    ')
        else:l=wrap(l)
        out.append(l)
    out+=['Historial técnico y mediciones',cfg['repo']+'/blob/'+v+'/CHANGELOG.md',cfg['repo']+'/blob/'+v+'/BUILD-VERSIONS.md']
    return '\n'.join(out)

def converter(base):
    out=[]
    for l in read(base/'docs/Conversor.md').splitlines():
        if l.startswith(('[','<',chr(96)*3,'|---')): continue
        l=l.replace('**','').replace(chr(96),'').replace('Opcional/Conversor-Windows/','Tools/LNR-Music-Converter/')
        l=l.replace('[Inicio](../README.md)','LEEME-README.txt')
        if l.startswith('#'):l=l.lstrip('# ').upper()+'\n'+'-'*74
        elif l.startswith('|'):
            k,v=(i.strip() for i in l.strip('|').split('|'))
            if k=='Entrada o salida':continue
            l=wrap(v,k.ljust(23),' '*23)
        elif l.startswith('Start-Process'):pass
        elif re.match(r'^\d+\. ',l):l=wrap(l[3:],l[:3],'   ')
        else:l=wrap(l)
        out.append(l)
    out+=['','Código / Source     Fuentes-LNR-Music.zip','Licencias / Terms   ../../Licenses/CREDITOS.txt']
    return '\n'.join(out)
def data(src,cfg):
    source=read(src/'docs/players-140b2.md')
    records=[l for l in source.splitlines() if l.startswith('| [')]
    if len(records)!=3: raise ValueError('Revisar las fuentes del número de jugadores')
    parts=['N64ever-LNR   |   JUGADORES LOCALES   |   '+cfg['version'],'='*74,'']
    parts+=[wrap(i)+'\n' for i in source.split('\n\n')[2:4]]
    for l in records:
        name,href,use=re.match(r'^\| \[(.*?)\]\((https://[^)]+)\) \| (.*?) \|$',l).groups()
        parts.extend([name,href,wrap(use),''])
    parts+=['Casos especiales contrastados con Nintendo']
    for t,link in re.findall(r'\[(.*?)\]\((https://www.nintendo.com/[^)]+)\)',source):
        parts.extend([t,link])
    parts+=['','El proyecto omite los desacuerdos sin resolver. Para consultar las',
            'excepciones y repetir la comprobación, véase la nota técnica original.',
            cfg['repo']+'/blob/'+cfg['version']+'/docs/players-140b2.md']
    return '\n'.join(parts)
def opus(src):
    # Copia los avisos completos del SDK. Agrupa únicamente los que son idénticos.
    folder=src/'libdragon/src/audio/opus'
    groups={}
    for f in sorted(folder.rglob('*')):
        if f.suffix not in ('.h','.c'):continue
        s=read(f)
        blocks=list(re.finditer(r'/\*.*?\*/',s,re.S))
        license_blocks=[b for b in blocks if re.search('redistribution and use|permission is hereby|redistributions in binary',b[0],re.I)]
        if not license_blocks:
            if 'copyright' in s.lower():raise ValueError('Revisar '+str(f))
            continue
        ls=[]
        for block in blocks:
            if block.start()>license_blocks[-1].start():break
            if block in license_blocks or re.search(r'copyright|modified by|\(c\)',block[0],re.I):
                ls.append(block[0])
        groups.setdefault('\n'.join(ls),[]).append(f.relative_to(folder).as_posix())
    if not groups:raise RuntimeError('No se encontraron avisos de Opus')
    out=['Opus, CELT and KISS FFT · libdragon/src/audio/opus',
         'Original notices grouped by identical text. File names refer to the SDK.',
         'The inventory covers the directory, including optional modules.','']
    for block,files in groups.items():out+=['-'*74,wrap(', '.join(files)),'',block,'']
    return '\n'.join(out)
def materials(p,src,root,cfg):
    reg={'LEEME-README.txt':'LEEME-README.txt','CREDITOS.txt':'Licenses/CREDITOS.txt',
         'Arte.txt':'Licenses/Artwork/Procedencia.txt','Audio.txt':'Licenses/Audio/Procedencia.txt'}
    for t,target in reg.items():plain(root/target,read(ROOT/t).format(**cfg))
    plain(root/'Docs/CHANGELOG.txt',history(p,cfg))
    plain(root/'Tools/LNR-Music-Converter/LEEME.txt',converter(p))
    plain(root/'Licenses/GameData/Jugadores.txt',data(src,cfg))
    lic=root/'Licenses';old=p/'license'
    for f,d in [('NOTICE','NOTICE.txt'),('LICENSE.md','LICENSE-AGPL-3.0.txt'),('ART_SOURCE_NOTICE.txt','Artwork/ART_SOURCE_NOTICE.txt')]:
        copy(old/f,lic/d)
    for f in (old/'assets/fonts').glob('*.txt'):copy(f,lic/'Fonts'/f.name)
    for f in ['IBMPlex-OFL.txt','DMMono-OFL.txt']:copy(ROOT/'fonts'/f,lic/'Fonts'/f)
    if read(old/'assets/fonts/Atkinson-LICENSE.txt').strip()!=read(ROOT/'fonts/Atkinson-OFL.txt').strip():
        copy(ROOT/'fonts/Atkinson-OFL.txt',lic/'Fonts/Atkinson-OFL.txt')
    for f in (old/'conversor').glob('*.txt'):copy(f,lic/'Converter'/f.name)
    if (old/'conversor/libdragon.md').read_bytes()!=(src/'libdragon/LICENSE.md').read_bytes():
        raise ValueError('Revisar las dos versiones de la licencia de libdragon')
    copy(src/'libdragon/LICENSE.md',lic/'Software/libdragon.txt')
    for mod in ('libspng','minimp3','miniz'):copy(src/'src/libs'/mod/'LICENSE',lic/'Software'/(mod+'.txt'))
    fat=(src/'libdragon/src/fatfs/ff.c').read_bytes().split(b'*/',1)[0]+b'*/'
    if b'ChaN' not in fat or b'Redistribution' not in fat: raise ValueError('Revisar FatFs')
    (lic/'Software/FatFs.txt').write_bytes(fat+b'\r\n')
    plain(lic/'Software/Opus-CELT.txt',opus(src))
    for f in (p/'docs/screenshots').glob('*.png'):copy(f,root/'Docs/Screenshots'/f.name)
    for f in sorted((p/'Opcional/Ejemplo').rglob('*')):
        if f.is_file():copy(f,root/'Extras/Ejemplo-EmulationStation'/f.relative_to(p/'Opcional/Ejemplo'))
def galeria(root,cfg,pages):
    html=read(ROOT/'Galeria.html')
    nav=[];blocks=[];found=set()
    for i,(name,lo,hi,add) in enumerate(json.loads(read(ROOT/'galeria.json')),1):
        nav.append(f'<a href="#s{i}">{escape(name)}</a>')
        cards=[]
        grouped=[[k,l,n] for n,p in enumerate(pages,3) if lo<=n<=hi for k,l in p['shots'] if k not in cfg['historicas']]
        for k,caption,num in grouped+add:
            if k in found or not 1<=num<=cfg['manual_paginas']:raise ValueError(k)
            found.add(k);url='Screenshots/'+k+'.png';caption=escape(caption)
            cards.append(f'<figure><a href="{url}"><img width="640" height="480" loading="lazy" src="{url}" alt="{caption}"></a><figcaption>{caption}<a href="Manual-N64ever-LNR.pdf#page={num}">Manual · pág. {num}</a></figcaption></figure>')
        blocks.append(f'<section id="s{i}"><h2><a href="#inicio">Subir ↑</a><small>{i:02}</small>{escape(name)}</h2><div>'+''.join(cards)+'</div></section>')
    actual={p.stem for p in (root/'Docs/Screenshots').glob('*.png')}
    if found!=actual or len(found)!=cfg['galeria_total']:raise ValueError(('Revisar capturas',found^actual,len(found)))
    html=html.replace('__NAV__',''.join(nav)).replace('__GALERIA__','\n'.join(blocks)).replace('__TOTAL__',str(len(found))).replace('__VERSION__',cfg['version'])
    (root/'Docs/Galeria.html').write_text(html,encoding='utf8')
