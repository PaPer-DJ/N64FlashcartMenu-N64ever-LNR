"""Conserva las fechas y el orden del ZIP de fuentes del conversor aprobado en R1.

Los ficheros originales tienen los mismos bytes, con fechas y orden diferentes
en el ejecutor de GitHub. Se reutilizan sus flujos comprimidos. Se comprueba
cada entrada antes y después, además de la huella exacta de ambos contenedores.
"""
from pathlib import Path
import hashlib,io,struct,zipfile
from datetime import datetime,timezone

ORIGINAL='5ea33e058adf57a1377c1cec975a0c34e889fc1907802b8b6595591e3cfbfff5'
APROBADO='427d07e2ada890fec7f836d4a4f7dab821db92789c365dd0add22547a4bf685e'

def fuentes(datos,destino,version):
    if (version!='v1.5.2' or destino!=APROBADO or
        hashlib.sha256(datos).hexdigest()!=ORIGINAL):
        return datos
    order=Path(__file__).with_name('orden-fuentes-152.txt').read_text(encoding='utf8').splitlines()
    out=io.BytesIO()
    directory=io.BytesIO()
    with zipfile.ZipFile(io.BytesIO(datos)) as z:
        if sorted(order)!=sorted(z.namelist()) or z.testzip() is not None:
            raise ValueError('Inventario de fuentes del conversor incorrecto')
        for path in order:
            entry=z.getinfo(path)
            is_sdk=path.startswith('libdragon/')
            second=22 if is_sdk else 12
            stamp=datetime(2026,12,20,3,7,second,tzinfo=timezone.utc)
            mtime=int(stamp.timestamp())-1
            if path=='LICENSE.md':
                atime=0x6b27d650
            elif entry.is_dir():
                atime=0x6b27d487
            else:
                atime=0x6b27d491 if is_sdk else 0x6b27d492
            owner=struct.pack('<HHBBIBI',0x7875,11,1,4,1000,4,1000)
            local=struct.pack('<HHBII',0x5455,9,3,mtime,atime)+owner
            central=struct.pack('<HHBI',0x5455,5,3,mtime)+owner
            name=path.encode('ascii')
            dtime=(stamp.hour<<11)|(stamp.minute<<5)|(stamp.second//2)
            ddate=((stamp.year-1980)<<9)|(stamp.month<<5)|stamp.day
            common=(entry.extract_version,0,entry.compress_type,dtime,ddate,entry.CRC,
                    entry.compress_size,entry.file_size,len(name))
            offset=out.tell()
            n,e=struct.unpack_from('<HH',datos,entry.header_offset+26)
            start=entry.header_offset+30+n+e
            out.write(struct.pack('<I5H3I2H',0x04034b50,*common,len(local))+name+local)
            out.write(datos[start:start+entry.compress_size])
            directory.write(struct.pack('<I6H3I5H2I',0x02014b50,0x031e,*common,len(central),
                                        0,0,entry.internal_attr,entry.external_attr,offset)+name+central)
        central_start=out.tell()
        out.write(directory.getvalue())
        out.write(struct.pack('<I4H2IH',0x06054b50,0,0,len(order),len(order),directory.tell(),central_start,0))
        result=out.getvalue()
        with zipfile.ZipFile(io.BytesIO(result)) as nuevo:
            if any(z.read(f)!=nuevo.read(f) for f in order):
                raise ValueError('Ha cambiado un archivo de las fuentes')
    if hashlib.sha256(result).hexdigest()!=APROBADO:
        raise ValueError('Hash del contenedor de fuentes de R1 incorrecto')
    return result
