"""Empaqueta una versión FULL ya compilada. Trabaja sin red y nunca publica."""
import argparse,datetime,json,shutil,tempfile,zipfile,sys
from pathlib import Path
from fuentes_r1 import fuentes
from materiales import materials,galeria,copy
from manuales import Book,paths,ROOT
from validar import config,sha,safe,require,verificar,GUIA,MANUAL,SUMAS,BINARIOS

def files(root):
    return sorted(p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file())
def save_zip(root,output,c):
    date=datetime.date.fromisoformat(c['fecha_iso'])
    first=['LEEME-README.txt',GUIA,'sc64menu.n64',MANUAL,'Docs/Galeria.html','Docs/CHANGELOG.txt']
    with zipfile.ZipFile(output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name in sorted(files(root),key=lambda f:(first.index(f) if f in first else len(first),f)):
            info=zipfile.ZipInfo(name,(date.year,date.month,date.day,12,0,0))
            info.create_system=3;info.external_attr=0o100644<<16
            z.writestr(info,(root/name).read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
def prepare(base,src,out):
    if not __debug__:raise SystemExit('Utiliza Python sin -O para validar también la maquetación')
    c=config();v=c['version'];prefix='N64ever-LNR-'+v+'-'
    require(base.is_file() and src.is_dir(),'Se necesita el ZIP FULL y su árbol de fuentes con submódulos')
    require(not out.exists() or out.is_dir() and not any(out.iterdir()),'El directorio de salida debe estar vacío o ser nuevo')
    for f,token in [('ARTWORK.md',c['libdragon']),('ARTWORK.md',c['arte']),('ARTWORK.md',c['version_base']),('GUIA-'+v[1:]+'.md',v)]:
        require(token in (src/f).read_text(encoding='utf-8-sig'),f+' no concuerda con edicion.json')
    # No se confía en un SHA proporcionado por el ZIP. Se exige el del perfil validado.
    with tempfile.TemporaryDirectory() as td:
        tmp=Path(td);p=tmp/'in';root=tmp/'user';stage=tmp/'output';stage.mkdir()
        with zipfile.ZipFile(base) as b:
            safe(b)
            for original,dest,key in BINARIOS:
                raw=b.read(original)
                if key=='src_exe_sha256':raw=fuentes(raw,c[key],v)
                require(sha(raw)==c[key],'Binario distinto al aprobado. Revisar '+original)
            require(b.getinfo('sc64menu.n64').file_size==c['rom_bytes'],'Tamaño de menú incorrecto')
            b.extractall(p)
        for original,dest,key in BINARIOS:
            if key=='src_exe_sha256':
                archivo=p/original
                archivo.write_bytes(fuentes(archivo.read_bytes(),c[key],v))
            copy(p/original,root/dest)
        materials(p,src,root,c)
        shots=paths(p,src,c)
        for quick,target,name in [(True,GUIA,'Guia-Rapida.pdf'),(False,MANUAL,'Manual-de-Usuario.pdf')]:
            book=Book(c,shots,root/target,quick);book.write()
            if not quick:galeria(root,c,book.data)
            copy(root/target,stage/(prefix+name))
        copy(root/'LEEME-README.txt',stage/'LEEME-README.txt')
        manifest=''.join(sha((root/n).read_bytes())+'  '+n+'\n' for n in files(root))
        (root/SUMAS).write_bytes(manifest.encode('ascii'))
        target=stage/(prefix+c['base']+'-Docs-'+c['revision']+'.zip')
        save_zip(root,target,c)
        verificar(target,base)
        out.mkdir(parents=True,exist_ok=True)
        for file in sorted(stage.iterdir()):
            copy(file,out/file.name)
            print(sha(file.read_bytes()),file.name,file.stat().st_size)
if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--base',required=True,type=Path,help='ZIP FULL antes de la revisión documental')
    a.add_argument('--src',required=True,type=Path,help='Raíz de las fuentes completas de esa versión')
    a.add_argument('--out',required=True,type=Path,help='Carpeta nueva o vacía')
    x=a.parse_args();prepare(x.base,x.src,x.out)
