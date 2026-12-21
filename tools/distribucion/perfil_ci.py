"""Resuelve metadatos de un archivo fuente ya generado sin modificar el perfil del repositorio."""
from pathlib import Path
import argparse,hashlib,json,re,shutil,tarfile
from validar import ROOT,require

def registrar(fuente,commit,salida):
    c=json.loads((ROOT/'edicion.json').read_text(encoding='utf-8'))
    v=c['version']
    require(c['version_revisada']==v,'Falta revisar la documentación')
    require(re.fullmatch('[a-f0-9]{40}',commit) and len(set(commit))>1,'Revisión de Git no válida')
    require(not salida.exists() and not salida.resolve().is_relative_to(ROOT),'Usa una ruta nueva fuera de la plantilla')
    require(fuente.name=='N64ever-LNR-'+v+'-source.tar.gz','El nombre debe coincidir con el enlace que se ofrece en la descarga')
    with tarfile.open(fuente,'r:gz') as f:
        manifest=[m for m in f if m.name in ('BUILD-SOURCE.txt','./BUILD-SOURCE.txt')]
        require(len(manifest)==1 and manifest[0].isfile() and manifest[0].size<256*1024,'Revisa el manifiesto de fuentes')
        lines=f.extractfile(manifest[0]).read().decode('utf-8-sig').splitlines()
        for line in ['Release commit: '+commit,'Menu SHA256: '+c['rom_sha256'],'Console build: '+v+' ESTABLE']:
            require(line in lines,'El manifiesto no acredita '+line)
    with fuente.open('rb') as f:c['archivo_fuentes_sha256']=hashlib.file_digest(f,'sha256').hexdigest()
    c['commit']=commit
    shutil.copytree(ROOT,salida,ignore=shutil.ignore_patterns('*.pyc','__pycache__','.git','.DS_Store','.venv'))
    (salida/'edicion.json').write_text(json.dumps(c,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    print('Perfil listo para',v,commit,c['archivo_fuentes_sha256'])
if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--fuente',required=True,type=Path)
    a.add_argument('--commit',required=True)
    a.add_argument('--salida',required=True,type=Path)
    x=a.parse_args();registrar(x.fuente,x.commit,x.salida)
