"""Verificación local de un ZIP preparado. No requiere red, Git ni la consola."""
from pathlib import Path,PurePosixPath
from html.parser import HTMLParser
import argparse,hashlib,io,json,re,zipfile
from fuentes_r1 import fuentes
import fitz
from PIL import Image
from reportlab.graphics.barcode.qrencoder import QRCode,QRErrorCorrectLevel
ROOT=Path(__file__).resolve().parent
MANUAL='Docs/Manual-N64ever-LNR.pdf'
GUIA='GUIA-RAPIDA.pdf'
SUMAS='Docs/SHA256SUMS.txt'
BINARIOS=(
    ('sc64menu.n64','sc64menu.n64','rom_sha256'),
    ('Opcional/Classic-JP.font64','Extras/Fuentes-Japonesas/Classic-JP.font64','jp_sha256'),
    ('Opcional/Conversor-Windows/LNR-Music.exe','Tools/LNR-Music-Converter/LNR-Music.exe','exe_sha256'),
    ('Opcional/Conversor-Windows/Fuentes-LNR-Music.zip','Tools/LNR-Music-Converter/Fuentes-LNR-Music.zip','src_exe_sha256'))
def require(b,msg):
    if not b:raise ValueError(msg)
def sha(b):return hashlib.sha256(b).hexdigest()
def config():
    c=json.loads((ROOT/'edicion.json').read_text(encoding='utf-8'))
    v=c['version']
    require(c['version_revisada']==v and re.fullmatch(r'v\d+\.\d+\.\d+',v),'Revisar la versión estable y su documentación')
    require(c['estado']=='ESTABLE' and c['base']=='FULL-SC64' and re.fullmatch('R[0-9]+',c['revision']),'Perfil de edición no válido')
    for k in ('commit','arte','libdragon','version_base'):
        require(re.fullmatch('[a-f0-9]{40}',c[k]) and len(set(c[k]))>1,k)
    for k in ['archivo_fuentes_sha256']+[rec[2] for rec in BINARIOS]:
        require(re.fullmatch('[a-f0-9]{64}',c[k]) and len(set(c[k]))>1,k)
    c['fuente_url']=c['repo']+'/releases/download/'+v+'/N64ever-LNR-'+v+'-source.tar.gz'
    return c
def safe(z):
    seen=set()
    for f in z.infolist():
        n=f.filename
        require(not n.startswith('/') and '\\' not in n and ':' not in n and '..' not in PurePosixPath(n).parts,n)
        require(n.rstrip('/')==PurePosixPath(n).as_posix() and not n.startswith('.') and not any(u.endswith((' ','.')) for u in PurePosixPath(n).parts),n)
        require(n.casefold() not in seen and (f.external_attr>>16)&0o170000!=0o120000,n)
        seen.add(n.casefold())
    require(sum(f.file_size for f in z.infolist())<1024**3,'Revisar el límite de tamaño del paquete')
def destination(l):
    return int(l['page'])+(0 if isinstance(l['page'],str) else 1)
def qrcheck(page,link):
    q=QRCode(None,QRErrorCorrectLevel.M)
    q.addData(link['uri']);q.make()
    n=q.getModuleCount();u=102/(n+8)
    r=link['from'];x0=r.x0+10;y0=(r.y0+r.y1-102)/2
    b=page.get_pixmap(matrix=fitz.Matrix(3,3),colorspace=fitz.csGRAY,clip=fitz.Rect(x0,y0,x0+102,y0+102))
    for j in range(n):
        for i in range(n):
            col=b.pixel(int((x0+(i+4.5)*u)*3)-b.x,int((y0+(j+4.5)*u)*3)-b.y)[0]
            require((col<128)==bool(q.isDark(j,i)),('QR',link['uri'],i,j))
def pdf(blob,c,quick):
    n=c['rapida_paginas' if quick else 'manual_paginas']
    uri=[];count=0;qr=0
    with fitz.open(stream=blob,filetype='pdf') as f:
        require(len(f)==n and len(f.get_toc())==n and c['version'] in f.metadata['title'],'Páginas, marcadores o título')
        for i,p in enumerate(f,1):
            t=p.get_text()
            require(c['version'] in t and not any(x in t for x in ('\ufffd','{ver}','{fecha}','{repo}')),('Texto PDF',i))
            require(all(p.rect.contains(fitz.Rect(w[:4])) for w in p.get_text('words')),('Márgenes',i))
            links=p.get_links();internal=[]
            for a in links:
                r=a['from']
                require(p.rect.contains(r) and not r.is_empty,('Área de enlace',i))
                if 'uri' in a:
                    uri.append(a['uri'])
                    require(a['uri'].startswith(c['repo']) and i==n,'Destino web inesperado')
                    if r.height>100:qrcheck(p,a);qr+=1
                else:
                    d=destination(a);internal.append(d);count+=1
                    require(1<=d<=n,('Destino',i,d))
                    if r.y0>795 and r.x0>350:require(d==i+1,('Siguiente',i,d))
                    if r.y0>795 and 270<=r.x0<350:require(d==i-1,('Anterior',i,d))
            if i==1:require(internal==[2,2],'Portada sin navegación')
            if not quick and i==2:require(set(range(3,n-1,2)).issubset(internal),'Índice general')
            if not quick and i==n-1:
                require(set([6,10,11,13,19,23,29,31,37,39,44,47]).issubset(internal),'Índice temático')
        v=c['version'];base=c['repo']
        expected={base,base+'/releases/tag/'+v}
        if not quick:expected.update({c['fuente_url'],base+'/blob/'+v+'/GUIA-'+v[1:]+'.md',base+'/issues',base+'/blob/'+v+'/ARTWORK.md'})
        require(expected==set(uri) and qr==2,'Referencias externas o códigos QR')
        print('PDF',n,'páginas,',count,'enlaces internos,',len(uri),'enlaces web,',qr,'QR verificados')
class Links(HTMLParser):
    def __init__(self):
        super().__init__();self.urls=[];self.images=[];self.ids=set()
    def handle_starttag(self,k,attrs):
        a=dict(attrs)
        if 'id' in a:self.ids.add(a['id'])
        if k=='a':self.urls.append(a['href'])
        if k=='img':self.images.append(a['src'])
def verificar(archivo,base=None):
    c=config()
    with zipfile.ZipFile(archivo) as z:
        safe(z);names=set(z.namelist())
        require(z.testzip() is None,'Fallo CRC')
        require({u.split('/')[0] for u in names}=={'LEEME-README.txt',GUIA,'sc64menu.n64','Docs','Tools','Extras','Licenses'},'Raíz')
        require(not any(u.lower().endswith(('.md','.log','.py','.pyc','.tmp')) or '__pycache__' in u for u in names),'Material interno')
        lines=z.read(SUMAS).decode('ascii').splitlines()
        sums={l[66:]:l[:64] for l in lines}
        require(len(sums)==len(lines) and set(sums)==names-{SUMAS},'Manifiesto incompleto')
        for f,s in sums.items():require(sha(z.read(f))==s,f)
        for old,dst,key in BINARIOS:
            require(sha(z.read(dst))==c[key],dst)
        require(z.getinfo('sc64menu.n64').file_size==c['rom_bytes'],'Tamaño de ROM')
        if base:
            with zipfile.ZipFile(base) as b:
                for old,dst,key in BINARIOS:
                    raw=b.read(old)
                    if key=='src_exe_sha256':raw=fuentes(raw,c[key],c['version'])
                    require(z.read(dst)==raw,dst)
                notices={sha(z.read(u)) for u in names if u.startswith('Licenses/')}
                for u in b.namelist():
                    if u.startswith('license/') and not u.endswith('/'):require(sha(b.read(u)) in notices,u)
                    if u.startswith('docs/screenshots/') and not u.endswith('/'):require(z.read('Docs/Screenshots/'+u.split('/')[-1])==b.read(u),u)
        for name in ['LEEME-README.txt','Licenses/CREDITOS.txt','Docs/CHANGELOG.txt','Tools/LNR-Music-Converter/LEEME.txt']:
            b=z.read(name);t=b.decode('utf-8-sig')
            require(b.startswith(b'\xef\xbb\xbf') and '\r\n' in t and '0'*40 not in t and '`' not in t and not re.search(r'\{[a-z_]+\}|\]\(|/workspace/|/mnt/data/',t),name)
            if name in ['LEEME-README.txt','Licenses/CREDITOS.txt']:require(c['fuente_url'] in t,name)
        for mod in ('Opus-CELT','FatFs','libdragon','libspng','minimp3','miniz'):
            require(len(z.read('Licenses/Software/'+mod+'.txt'))>150,mod)
        require(c['rom_sha256'] in z.read('LEEME-README.txt').decode('utf-8-sig'),'Huella del menú en el LEEME')
        require(c['commit'] in z.read('Licenses/CREDITOS.txt').decode('utf-8-sig'),'Identificador de fuentes')
        g=Links();g.feed(z.read('Docs/Galeria.html').decode('utf8'))
        imgs={n[5:] for n in names if n.startswith('Docs/Screenshots/')}
        require(imgs==set(g.images) and len(g.images)==len(imgs)==c['galeria_total'],'Galería')
        for u in g.urls:
            path,_,frag=u.partition('#')
            if not path:require(frag in g.ids,u)
            else:
                target=path[3:] if path.startswith('../') else 'Docs/'+path
                require(target in names,u)
                if frag:require(target==MANUAL and 1<=int(frag.split('=')[1])<=c['manual_paginas'],u)
        for im in imgs:
            with Image.open(io.BytesIO(z.read('Docs/'+im))) as t:
                require(t.size==(640,480),im);t.verify()
        pdf(z.read(GUIA),c,True);pdf(z.read(MANUAL),c,False)
        print('ZIP verificado.',len(sums),'huellas,',len(imgs),'capturas y',len(g.urls),'enlaces locales')
        print('sc64menu.n64',c['rom_sha256'])
if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('archivo');a.add_argument('--base')
    p=a.parse_args();verificar(p.archivo,p.base)
