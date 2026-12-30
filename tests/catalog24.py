"""Run supplied XML from its existing folder. All fixture writes stay in temp."""
from pathlib import Path
import os,sys,subprocess,re,xml.etree.ElementTree as ET
from html import escape
tmp=Path(sys.argv[1])
def check(p,expect):
    keys=sorted(expect,key=lambda x:re.sub('[A-Z]',lambda m:m.group(0).lower(),x).encode())
    (tmp/'names').write_text(str(len(keys))+'\n'+'\n'.join(keys)+'\n')
    out=subprocess.check_output([tmp/'catalog',p,tmp/'names']).decode().split('\n')[:-1]
    assert len(out)==len(keys)
    for line in out:
        idx,found,name,desc=line.split('\t')
        value=expect[keys[int(idx)]]
        assert (found=='1')==(value is not None),(idx,found,keys[int(idx)])
        if value is not None:
            assert (name,desc)==value,(keys[int(idx)],len(desc),len(value[1]),name[:12])
def test(records,names):
    f=tmp/'gamelist.xml'
    f.write_text('<gameList>'+''.join('<game id="1"><path>'+escape(path)+'</path><name>'+title+'</name><desc><![CDATA[Acción & carreras]]></desc></game>' for path,title in records)+'</gameList>')
    check(tmp,{k:(v,'Acción & carreras') if v else None for k,v in names.items()})
test([('./A (USA).zip','zip'),('./A (USA).7Z','seven'),('./A (USA).sfc','exact'),
      ('./B.7z','other'),('./B.ZIP','second'),('./C.zip','ambig'),('D.usa.v2.7Z','dots'),
      (r'E:\ROMs\NES\F (USA).zip','win'),('/userdata/roms/gb/Test.zip','abs'),
      ('./a/b/X.7z','nested'),('./Q.nes','nes'),('./Z (Europe).zip','region'),
      ('../USA/No.7z','usa'),('EU/No.zip','eu'),('A & B.zip','amp'),('./GB.zip','gb')],
     {'A (USA).sfc':'exact','B.gb':None,'C.smc':None,'C.sfc':None,'D.USA.v2.smc':'dots',
      'F (USA).nes':'win','Test.gb':'abs','X.gg':'nested','Q.sms':None,'Z (USA).nes':None,
      'No.gb':None,'A & B.sfc':'amp','GB.gbc':'gb'})
test([('./R.7z','R'),('./R.B.7z','RB'),('Foo.zip','OK'),('folder/Foo.7z','sub'),
      ('./N (Rev 1).zip','rev'),('One.gb','gb'),('one.zip','zip'),('./Alt.zip','alt')],
     {'R.smc':'R','R.B.sfc':'RB','Foo.chf':'OK','N (Rev 2).nes':None,'One.gb':'gb','Alt.mx1':'alt'})
test([('./Game%04d.zip'%i,str(i)) for i in range(3000)],{'Game%04d.sfc'%i:str(i) for i in range(3000)})
if len(sys.argv)>2:
    # Optional external NES sample. The original XML is read but never copied into the package.
    xml=Path(sys.argv[2]).resolve()
    assert xml.name=='gamelist.xml'
    def norm(s):return re.sub(r'[ \t\r\n]+',' ',s or '').strip(' ').replace('^','_').replace('$','_')
    records=ET.parse(xml).findall('game')
    expect={os.path.splitext(os.path.basename(r.findtext('path')))[0]+'.nes':
            (norm(r.findtext('name')),norm(r.findtext('desc'))) for r in records}
    assert len(expect)==len(records)
    check(xml.parent,expect)
    print("All expected names and full normalized description strings match.")
