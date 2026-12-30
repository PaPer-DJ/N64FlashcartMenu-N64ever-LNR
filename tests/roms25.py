"""Use a generated collection by default. An optional NES XML is only read."""
import os,re,sys,subprocess
from pathlib import Path
import xml.etree.ElementTree as ET
tmp=Path(sys.argv[1])
if len(sys.argv)>2:
    xml=Path(sys.argv[2]).resolve()
else:
    xml=tmp/'sample.xml'
    rows=['<gameList><!-- require the lexer to keep comments -->']
    for i in range(500):
        rows.append('<game id="%d"><path>./Demo.%d.%s</path><name>Test %d</name><desc><![CDATA[%s]]></desc></game>'%(i,i,'zip' if i%2 else '7z',i,'Gran aventura. '*90))
    xml.write_text(''.join(rows)+'</gameList>')
records=ET.parse(xml).findall('game')
names=[os.path.splitext(os.path.basename(r.findtext('path')))[0]+'.nes' for r in records]
assert len(set(names))==len(names)
names.sort(key=lambda x:re.sub('[A-Z]',lambda m:m.group(0).lower(),x).encode())
(tmp/'names').write_text(str(len(names))+'\n'+'\n'.join(names)+'\n')
subprocess.run([tmp/'test','--catalog',xml,tmp/'names'],check=True)
