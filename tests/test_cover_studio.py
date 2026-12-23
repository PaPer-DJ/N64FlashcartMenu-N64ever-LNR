"""Run from the root of the source tree with the Extras/Prueba-497x680/media path."""
from pathlib import Path
import tempfile,sys,struct,zipfile,io,os
from playwright.sync_api import sync_playwright
from PIL import Image
folder=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
out.mkdir(exist_ok=True,parents=True)
errors=[]
with sync_playwright() as pw:
 br=pw.chromium.launch(headless=True,executable_path=os.getenv('CHROMIUM','/usr/bin/chromium'),args=['--no-sandbox'])
 page=br.new_page(viewport={'width':1200,'height':935},accept_downloads=True)
 page.on('pageerror',lambda e: errors.append(str(e)))
 page.on('console',lambda msg: errors.append(msg.text) if msg.type=='error' else None)
 page.goto(Path('tools/lnr-covers/LNR-Caratulas.html').resolve().as_uri())
 page.set_input_files('#dir',str(folder))
 page.wait_for_function("() => document.querySelector('#out').textContent.length > 0",timeout=5500)
 assert page.locator('#size').input_value()=='158x158'
 print(page.locator('#count').inner_text(),page.locator('#out').inner_text())
 def run(id):
    page.click('#convert')
    page.wait_for_selector('#links a',timeout=6500)
    with page.expect_download() as ev:page.locator('#links a').first.click()
    target=out/(id+'.zip')
    ev.value.save_as(target)
    with zipfile.ZipFile(target) as z:
        assert not z.testzip()
        print(id,z.namelist(),page.locator('#status').inner_text())
        return {name:z.read(name) for name in z.namelist()}
 data=run("native")
 page.screenshot(path=out/'tool.png',full_page=True)
 for name,b in data.items():
    assert name.startswith('media/') and name.endswith('.lnra')
    magic,w,h=struct.unpack('>4sHH',b[:8])
    assert magic==b'LNR1' and w==115 and h==158 and len(b)==8+2*w*h
 assert len(data)==2
 page.select_option('#format','both')
 both=run('both')
 assert len(both)==4 and all(both[k]==v for k,v in data.items())
 for name,b in both.items():
    if name.endswith('.png'):
        im=Image.open(io.BytesIO(b));assert im.mode=='P' and im.size==(115,158) and len(im.getcolors())<=256
 page.select_option('#format','png')
 rgb=run('rgb')
 for name,b in rgb.items():
    im=Image.open(io.BytesIO(b)).convert('RGBA')
    raw=bytearray()
    for r,g,b,a in getattr(im,"get_flattened_data",im.getdata)(): raw.extend(struct.pack('>H',(r>>3)<<11|(g>>3)<<6|(b>>3)<<1|(a>=96)))
    assert bytes(raw)==data[name[:-3]+'lnra'][8:]
 page.click('#clear')
 # Transparent synthetic test card and duplicate handling through DataTransfer.
 page.evaluate("""async () => {
    const c=document.createElement('canvas');c.width=128;c.height=64;
    const g=c.getContext('2d');const grad=g.createLinearGradient(0,0,120,52);
    grad.addColorStop(0,'#0000ff66');grad.addColorStop(1,'#ff5533ff');g.fillStyle=grad;g.fillRect(10,8,90,52);
    const buffer=await new Promise(r=>c.toBlob(r));
    const dt=new DataTransfer();
    for(let n of ['Árbol-wheel.png','Árbol.png','Juego.nes','Corrupta.jpg'])dt.items.add(new File([n.includes('Corrupta')?'bad':buffer],n,{type:'image/png'}));
    document.getElementById('drop').dispatchEvent(new DragEvent('drop',{dataTransfer:dt,bubbles:true,cancelable:true}));
 }""")
 page.check('#strip');page.check('#flat');page.select_option('#format','indexed')
 for i,mode in enumerate(('no','bayer','fs')):
    page.select_option('#colors','16')
    page.select_option('#dither',mode)
    d=run('test'+str(i));assert len(d)==1 and 'media/Árbol.png' in d
    assert 'Destino repetido' in page.locator('#log').inner_text()
    im=Image.open(io.BytesIO(d['media/Árbol.png']));assert im.mode=='P' and len(im.getcolors())<=16
    assert im.size==(128,64) and im.convert('RGBA').getpixel((0,0))[3]==0
    assert 0<im.convert('RGBA').getpixel((30,30))[3]<255
 assert len(set((out/('test%d.zip'%i)).read_bytes() for i in range(3)))==3
 page.select_option('#format','lnra');page.select_option('#size','96x96')
 d=run('alpha');b=d['media/Árbol.lnra'];assert struct.unpack('>4sHH',b[:8])==(b'LNR1',96,48)
 assert not b[9]&1 and b[9+2*(36*96+56)]&1
 page.click('#reset');assert page.locator('#size').input_value()=='158x158'
 page.set_viewport_size({'width':390,'height':800})
 assert page.evaluate('document.body.scrollWidth')<=390
 assert not errors,errors
 br.close()
 print('Folder + drop, RGBA5551 against PNG, palettes, alpha, dithering, Unicode and collisions OK.')
