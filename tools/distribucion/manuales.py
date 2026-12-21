"""Publicación de N64ever-LNR. Maquetación del manual y la guía para A4."""
from pathlib import Path
import math, json, html, collections
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.graphics.barcode.qrencoder import QRCode,QRErrorCorrectLevel
from reportlab.lib.utils import ImageReader
ROOT=Path(__file__).resolve().parent
W,H=A4
M=39;T=W-2*M
navy='#091932'; ink='#0B2442';gray='#455872';line='#C7D6E4';white='#FFFFFF'
bright=['#56DCA9','#5DC9FF','#FFCB43','#FF6F77']
inks=['#00635A','#114CB3','#8D4708','#9F2645','#4C398D','#00557E']
hits=['#58E8B4','#6ECDFF','#FFD656','#FF8499','#C8AAFF','#7CEAF4']
pale=['#E0F7F1','#E3EFFD','#FFF1D6','#FCE6EA','#F0EBFC','#E3F6FB']
for f in ('Regular','Head','Bold','Mono'):
    fm.registerFont(TTFont(f, str(ROOT/'fonts'/(f+'.ttf'))))
def render(txt,cfg):
    return txt.replace('{ver}',cfg['version']).replace('{fecha}',cfg['fecha']).replace('{repo}',cfg['repo'])
def parse(s,cfg):
    pages=[]
    for n,l in enumerate(render((ROOT/s).read_text(encoding='utf8'),cfg).splitlines(),1):
        if not l or l.startswith('//'):continue
        kind=l[0];values=l[1:].split('|')
        if kind=='@':
            assert len(values)==2,(n,l)
            p=dict(id=values[0],title=values[1],shots=[],rows=[],art='',lead='',tip=None)
            pages.append(p)
        elif kind=='>':p['lead']=values[0]
        elif kind=='%':p['art']=values[0]
        elif kind in '+-!':
            assert len(values)==2,(n,l)
            if kind=='!':p['tip']=values
            else:p['shots' if kind=='+' else 'rows'].append(values)
        else: raise ValueError((n,l))
    assert len({p['id'] for p in pages})==len(pages)
    return pages
def width(s,f,z):return fm.stringWidth(s,f,z)
def wrap(s,size,font,w):
    out=[]
    for part in s.split('~'):
        a=''
        for word in part.split():
            test=(a+' '+word).strip()
            if width(test,font,size)>w and a: out.append(a);a=word
            else:a=test
            if width(a,font,size)>w:raise ValueError((a,size,w))
        out.append(a)
    return out
def slug(k):return k.lstrip('/')
def qr(c,address,x,y,w):
    q=QRCode(None,QRErrorCorrectLevel.M)
    q.addData(address);q.make()
    n=q.getModuleCount();u=w/(n+8)
    c.setFillColor(HexColor(white));c.rect(x,H-y-w,w,w,fill=1,stroke=0)
    c.setFillColor(HexColor(navy))
    path=c.beginPath()
    for r in range(n):
        for j in range(n):
            if q.isDark(r,j):
                path.rect(x+(4+j)*u,H-y-(5+r)*u,u+.035,u+.035)
    c.drawPath(path,stroke=0,fill=1)
class Book:
    def __init__(self,cfg,shots,out,quick):
        self.quick=quick;self.cfg=cfg;self.version=cfg['version'];self.shots=shots
        self.title='Guía rápida' if quick else 'Manual de usuario'
        self.cc=Canvas(str(out),pagesize=A4,pageCompression=1,invariant=1,lang='es-ES')
        self.cc.setTitle('N64ever-LNR '+self.version+'  |  '+self.title)
        self.cc.setAuthor('PaPer-DJ / LaNaveRETRO');self.cc.setCreator('LaNaveRETRO')
        self.cc.setSubject('SummerCart64 FULL. Instalación, controles y uso con 4 y 8 MB.')
        self.cc.setViewerPreference('DisplayDocTitle','true')
        self.repo=cfg['repo']; self.tag=self.repo+'/releases/tag/'+self.version
        self.tree=self.repo+'/blob/'+self.version+'/'
        self.data=parse('rapida.txt' if quick else 'manual.txt',cfg)
        self.n=len(self.data)+(1 if quick else 2)
        assert self.n==cfg['rapida_paginas' if quick else 'manual_paginas'],self.n
        self.idx={a['id']:n+(2 if quick else 3) for n,a in enumerate(self.data)}
        self.idx.update({'cover':1,'index':2})
        self.toc=(ROOT/'indice.txt').read_text(encoding='utf8').strip().splitlines() if not quick else []
        self.chapter=['El proyecto','La colección','Archivos y emulación','Imagen y lectura','Sonido y sistema','Consulta']
        self.group=lambda page:sum(page>=i for i in [9,17,25,37,45])
        self.imgmap={};self.seen=set()
        self.sizes=[]
    def box(self,x,y,w,h,cl,r=0):
        c=self.cc;c.setFillColor(HexColor(cl))
        if r:c.roundRect(x,H-y-h,w,h,r,fill=1,stroke=0)
        else:c.rect(x,H-y-h,w,h,fill=1,stroke=0)
    def circle(self,x,y,r,cl):
        self.cc.setFillColor(HexColor(cl));self.cc.circle(x,H-y,r,fill=1,stroke=0)
    def poly(self,arr,cl):
        c=self.cc;p=c.beginPath();p.moveTo(arr[0][0],H-arr[0][1])
        for x,y in arr[1:]:p.lineTo(x,H-y)
        p.close();c.setFillColor(HexColor(cl));c.drawPath(p,fill=1,stroke=0)
    def text(self,x,y,s,z=12,f='Regular',cl=ink,align='l',limit=0):
        c=self.cc;s=str(s)
        if limit and width(s,f,z)>limit:z=limit/width(s,f,1)
        if z<7.6:raise ValueError(('too small',z,s,self.i))
        glyphs=fm.getFont(f).face.charWidths
        if any(ord(a) not in glyphs for a in s):raise ValueError((s,[a for a in s if ord(a) not in glyphs]))
        l=width(s,f,z)
        if align=='r':x-=l
        if align=='c':x-=l/2
        if x<0 or x+l>W+.1 or y>H or y<0:raise ValueError((x,l,y,s))
        c.setFillColor(HexColor(cl));c.setFont(f,z);c.drawString(x,H-y,s)
    def lines(self,x,y,lines,z=12,f='Regular',cl=ink,step=16):
        for t in lines:
            self.text(x,y,t,z,f,cl);y+=step
        return y
    def mark(self,x,y,m=1):
        for j,cl in enumerate(bright):
            a=x+j*10*m
            self.poly([(a,y+11*m),(a+4*m,y),(a+11*m,y),(a+7*m,y+11*m)],cl)
    def link(self,x,y,w,h,d):
        rect=(x,H-y-h,x+w,H-y)
        if d.startswith('https://'):self.cc.linkURL(d,rect,relative=0,thickness=0)
        else:self.cc.linkRect('',d,rect,relative=0,thickness=0)
    def show(self,ident,x,y,w,frame=False):
        self.seen.add(ident)
        if ident not in self.imgmap:self.imgmap[ident]=ImageReader(str(self.shots[ident]))
        im=self.imgmap[ident]; iw,ih=im.getSize();h=w*ih/iw
        if frame:
            self.box(x-4,y-4,w+8,h+8,navy,5)
        self.cc.drawImage(im,x,H-y-h,w,h,mask='auto')
    def start(self,num,name,ident,outline=0):
        self.i=num;self.cc.bookmarkPage(ident)
        self.cc.addOutlineEntry(name,ident,level=outline,closed=False)
        self.color=(num+2)%4 if self.quick else self.group(num)
        self.ac=inks[self.color];self.tint=pale[self.color];self.lit=hits[self.color]
    def finish(self):
        self.cc.showPage()
    def cover(self):
        self.start(1,'Portada','cover')
        self.box(0,0,W,H,navy)
        col=hits[0 if self.quick else 1]
        for x,y,r in [(505,94,5),(527,94,5),(505,116,5),(527,116,5)]:
            self.circle(x,y,r,('#234467' if x==505 else '#213854'))
        self.mark(M,38,1.5)
        self.text(M+76,52,'LaNaveRETRO',16,'Bold',white)
        self.text(W-M,51,'SUMMERCART64   /   FULL',11,'Mono',white,'r')
        self.box(M,74,T,1,'#36516E')
        self.text(M,119,('PRIMEROS PASOS' if self.quick else 'MANUAL DE REFERENCIA')+'    /    '+self.version,13,'Mono',col)
        self.text(M-3,184,'N64ever-LNR',59,'Head',white)
        self.text(M-1,230,self.title,38,'Head',col)
        self.text(M,261,'Instalación, primera partida y ajustes de imagen' if self.quick else 'De la primera galería a los ajustes avanzados',15,'Regular',white)
        self.box(0,311,W,362,('#0E3750' if self.quick else '#0D3158'))
        for j in range(0,13):
            y=322+j*26
            self.box(0,y,W,.6,'#245276')
        for side in [0,1]:
            for j in range(4):
                x=(W-57 if side else -5);y=399+37*j
                self.poly([(x,y+24),(x+18,y),(x+64,y),(x+46,y+24)],bright[j if not side else 3-j])
        self.box(54,291,W-108,391,'#051124',11)
        self.box(54,287,W-108,391,'#D6E6EB',11)
        self.box(57,290,W-114,385,'#12253B',9)
        self.show('modern-favoritos' if self.quick else 'retrowave-favoritos',(W-464)/2,306,464)
        self.circle(77,665,2.6,bright[0]);self.text(W-72,668,'4 : 3    /    640 × 480',8.4,'Mono','#AFC6DF','r')
        self.text(M,723,'Jumper Pak  4 MB     /     Expansion Pak  8 MB',15,'Head',white)
        self.text(M,747,'Edición en castellano     /     '+self.cfg['fecha'],11.3,'Regular','#BED0E3')
        self.box(M,773,T,1,'#36516E')
        self.text(M,800,'PaPer-DJ    /    LaNaveRETRO',11.5,'Bold',white)
        self.text(W-M,800,'ABRIR LA GUÍA   >' if self.quick else 'ABRIR EL ÍNDICE   >',11.7,'Mono',col,'r')
        self.link(W-M-160,779,160,29,self.data[0]['id'] if self.quick else 'index')
        self.link(M,285,T,396,self.data[0]['id'] if self.quick else 'index')
        self.finish()
    def header(self,chapter,title):
        self.box(0,0,W,46,navy)
        self.mark(M,17)
        self.text(M+54,29,'N64ever-LNR',12,'Bold',white)
        self.text(W-M,28, self.title.upper()+'    /    '+self.version,10.3,'Mono','#DEE8F1','r')
        self.text(M,76,chapter.upper(),10.6,'Mono',self.ac)
        self.box(W-19,56,19,24,self.ac,0)
        self.text(M-1,114,title,31,'Head',ink,limit=T)
        self.link(M,9,147,32,'cover')
    def footer(self):
        self.box(M,791,T,.8,line)
        self.text(M,813,'LaNaveRETRO',10,'Bold',ink)
        self.text(M+87,813,'/   '+('Portada' if self.quick else 'Índice'),10.3,'Regular',self.ac)
        self.link(M,797,155,25,'cover' if self.quick else 'index')
        if self.i>2:
            self.text(347,813,'<  Anterior',10.3,'Bold',self.ac,'r')
            self.link(272,797,79,25,self.data[self.i-(3 if self.quick else 4)]['id'] if self.quick or self.i>3 else 'index')
        if self.i<self.n:
            self.text(373,813,'Siguiente  >',10.3,'Bold',self.ac)
            self.link(362,797,81,25,self.data[self.i-(1 if self.quick else 2)]['id'])
        self.text(W-M,813,'%02d / %02d'%(self.i,self.n),11.2,'Mono',ink,'r')
        self.finish()
    def contents(self):
        self.start(2,'Índice interactivo','index')
        self.header('Mapa del manual','Encuentra lo que necesitas')
        self.text(M,143,'Pulsa un capítulo. En cada página, Índice te trae aquí de vuelta.',13.1,'Regular',gray)
        assert len(self.toc)==24
        for n,t in enumerate(self.toc):
            x=M; y=166+n*24.4
            idx=3+2*n;k=self.group(idx)
            if n%2==0:self.box(x,y,T,24.4,'#F1F6FA')
            self.box(x,y,3.8,24.5,inks[k]);self.text(x+14,y+16.3,str(n+1).zfill(2),10.7,'Mono',inks[k])
            self.text(x+45,y+16.5,t,12,'Bold',ink,limit=384)
            self.text(W-M-11,y+16.5,'%02d / %02d'%(idx,idx+1),10.6,'Mono',inks[k],'r')
            self.link(M,y,T,24.4,self.data[n*2]['id'])
        self.text(M,774,'Consulta por tareas y enlaces del proyecto',11.6,'Bold',self.ac)
        self.text(W-M,774,'51 / 52',10.6,'Mono',self.ac,'r')
        self.link(M,753,T,29,self.data[48]['id'])
        self.footer()
    def art(self,k,y,h):
        x=M
        if k=='sd':
            self.box(x,y,T,h,navy,8)
            a=x+23;b=y+(h-98)/2
            self.poly([(a,b+17),(a+17,b),(a+69,b),(a+69,b+98),(a,b+98)],'#C6DFEE')
            for j in range(6):self.box(a+18+j*7.7,b+6,5.4,17,'#946200')
            self.box(a+1,b+35,67,61,'#205393')
            self.text(a+34,b+60,'micro',11,'Bold',white,'c');self.text(a+34,b+81,'SD',20,'Head',white,'c')
            a=x+118;self.text(a,b+9,'RAÍZ DE LA TARJETA',10.5,'Mono',hits[1])
            for i,(name,txt) in enumerate([('sc64menu.n64','Copia el menú aquí'),('menu/','Conserva tus ajustes'),('ROMS/N64/','Ejemplo para tus juegos')]):
                py=b+33+i*28
                self.box(a,py-9,7,9,hits[0 if not i else 2],1.5);self.text(a+17,py,name,12.5,'Mono',white)
                self.text(a+158,py,txt,11.8,'Regular','#E8F1FC')
        elif k=='pad':
            self.box(x,y,T,h,navy,8)
            for i,(key,cap,color) in enumerate([('A','Ver','#5088FF'),('B','Mover','#28C690'),('Z','Opciones','#D4DDE8'),('C','Saltar','#FFDA55'),('START','Jugar','#FF777B')]):
                cx=x+T*(i+.5)/5;cy=y+h/2-9
                self.circle(cx,cy+3,19,'#021124');self.circle(cx,cy,19,color)
                self.text(cx,cy+(3 if i==4 else 6),key,9.3 if i==4 else 17,'Head',navy,'c')
                self.text(cx,cy+37,cap,10.8,'Bold',white,'c')
        elif k=='links':
            for j,(label,sub,url) in enumerate([('LaNaveRETRO','Proyecto en GitHub',self.repo),('Descargas','Versión '+self.version,self.tag)]):
                a=x+j*((T+10)/2);b=y+(h-102)/2
                self.box(a,y,(T-10)/2,h,navy,6);qr(self.cc,url,a+10,b,102)
                self.text(a+124,b+36,label,14,'Head',white)
                self.text(a+124,b+56,sub,10.1,'Regular','#CBDBF2')
                self.text(a+124,b+80,'ABRIR  >',10.6,'Mono',hits[0])
                self.link(a,y,(T-10)/2,h,url)
        elif k=='mem':
            self.box(x,y,T,h,navy,8)
            for j,(label,sz) in enumerate([('Primera FULL de referencia',1742332),('Estable '+self.version,self.cfg['static_bytes'])]):
                py=y+h/2-36+j*57
                self.text(x+17,py,label,11.6,'Bold',white)
                self.text(x+T-18,py,format(sz,',').replace(',','.')+' bytes',11.5,'Mono',white,'r')
                self.box(x+17,py+10,(T-34)*sz/1742332,13,hits[1-j],2)
        elif k=='dirs':
            self.box(x,y,T,h,navy,8)
            for j,(title,text) in enumerate([('Docs','Manual y galería'),('Tools','Conversor para PC'),('Extras','Ejemplos y fuente'),('Licenses','Créditos y avisos')]):
                a=M+17+j*(T-20)/4;b=y+h/2-20
                self.box(a,b,24,16,bright[j],2);self.box(a,b-3,11,5,bright[j],1)
                self.text(a,b+36,title,13,'Bold',white);self.text(a,b+52,text,9.8,'Regular','#DEE7F6')
        else:raise ValueError(k)
    def page(self,number,p):
        quick=self.quick
        ident=p['id']
        sub=(number-3)//2
        label='Guía rápida   /   '+('%02d'% (number-1)) if quick else ('%02d    /    '% (sub+1)+self.toc[sub] if sub<24 else 'Consulta    /    Referencias')
        self.start(number,p['title'],ident,0 if quick or number%2==1 else 1)
        self.header(label,p['title'])
        lead=wrap(p['lead'],13.3,'Regular',T-4)
        y=self.lines(M,140,lead,13.3,'Regular',gray,17.1)+6
        if not quick and sub<24 and len(label)>67:raise ValueError(label)
        y0=y
        labelw=137
        shots=p['shots']; a=p['art'];tip=p['tip']; n=len(p['rows'])
        if tip:
            msg=wrap(tip[1],11.3,'Regular',T-30)
            htip=36+len(msg)*14.4
            yt=773-htip
            self.box(M,yt,T,htip,self.tint,6)
            self.box(M,yt,4,htip,self.ac)
            self.text(M+15,yt+18,tip[0],10.7,'Bold',self.ac,limit=T-29)
            self.lines(M+15,yt+35,msg,11.3,'Regular',ink,14.4)
        else: yt=785
        maxmedia=yt-y-12
        if len(shots)==2:foot=215
        elif len(shots)==1:foot=241
        elif a:foot={'pad':92,'sd':128,'dirs':102,'mem':132,'links':123}[a]
        else:foot=0
        z=12.4 if n<=5 else 12.0
        if n>7 or (not a and not shots):labelw=154
        while True:
            rows=[]; total=0;lh=z*1.30
            for key,body in p['rows']:
                left=wrap(key,z-.1,'Bold',labelw-15)
                right=wrap(body,z,'Regular',T-labelw-9)
                rows.append((left,right))
                total+=max(len(left),len(right))*lh
            budget=maxmedia-total-foot
            if budget>=n*11 or z<=10.35:break
            z-=.15
        if len(shots)==1:
            foot=min(313,max(226,foot+budget-n*17))
        if a: foot+=min(max(0,budget-n*21),38)
        extra=(maxmedia-total-foot)
        if extra<n*7:raise ValueError(('page too full',number,p['title'],z,extra))
        self.sizes.append(z)
        if len(shots)==2:
            for j,(im,cap) in enumerate(shots):
                w=(T-28)/2;x=M+4+j*(w+20)
                self.show(im,x,y+3,w,True)
                self.text(x+w/2,y+3+.75*w+19,cap,10.5,'Bold',self.ac,'c',w+5)
            y+=foot
        elif shots:
            im,cap=shots[0]
            ratio=ImageReader(str(self.shots[im])).getSize()
            w=(foot-33)*ratio[0]/ratio[1]
            self.show(im,(W-w)/2,y+2,w,True)
            self.text(W/2,y+foot-11,cap,10.8,'Bold',self.ac,'c',T)
            y+=foot
        elif a and a!='links':
            self.art(a,y,foot-11);y+=foot
        space=extra/n
        for j,(left,right) in enumerate(rows):
            self.box(M,y,T,.62,line)
            baseline=y+space*.48+z
            self.lines(M+2,baseline,left,z-.1,'Bold',self.ac,lh)
            self.lines(M+labelw,baseline,right,z,'Regular',ink,lh)
            y+=space+max(len(left),len(right))*lh
        if a=='links':self.art(a,y+1,foot-1);y+=foot
        assert abs(yt-y-12)<.5
        if ident=='enlaces':
            urls=[self.tag,self.tree+'GUIA-'+self.version[1:]+'.md',self.repo+'/releases/download/'+self.version+'/N64ever-LNR-'+self.version+'-source.tar.gz',self.repo+'/issues',self.tree+'ARTWORK.md']
            for j,url in enumerate(urls):
                left,right=rows[j]
                h0=sum(space+max(len(l),len(r))*lh for l,r in rows[:j])
                self.link(M,y0+h0,T,space+max(len(left),len(right))*lh,url)
        if ident=='consulta':
            for j,(ll,rr) in enumerate(rows):
                h0=sum(space+max(len(l),len(r))*lh for l,r in rows[:j])
                target=int(ll[0].split()[0])
                self.link(M,y0+h0,T,space+max(len(ll),len(rr))*lh,self.data[target-3]['id'])
        self.footer()
    def write(self):
        self.cover()
        if not self.quick:self.contents()
        for i,page in enumerate(self.data): self.page(i+(2 if self.quick else 3),page)
        print(self.title,self.n,'páginas,',len(self.seen),'imágenes, cuerpo mínimo %.2f pt'%min(self.sizes))
        self.cc.save()
def paths(pkg,src,cfg):
    return dict({p.stem:p for p in (pkg/'docs/screenshots').glob('*.png')},**{k:src/v for k,v in cfg['historicas'].items()})
if __name__=='__main__':
    import sys
    cfg=json.loads((ROOT/'edicion.json').read_text(encoding='utf8'))
    Book(cfg,paths(Path(sys.argv[1]),Path(sys.argv[2]),cfg),sys.argv[3],sys.argv[4]=='quick').write()
