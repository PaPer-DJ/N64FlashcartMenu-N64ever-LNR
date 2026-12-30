"""Run with python3 tests/test_card22.py path/to/PruebaPNG.png [output].
Real Chromium file system handles in a disposable origin. The picker is
redirected to that sandbox, never to the user's data or a mounted volume."""
from pathlib import Path
import base64,os,sys,struct
from playwright.sync_api import sync_playwright
base=Path(sys.argv[1]).read_bytes()
out=Path(sys.argv[2]) if len(sys.argv)>2 else None
if out:out.mkdir(exist_ok=True,parents=True)
with sync_playwright() as pw:
 br=pw.chromium.launch(headless=True,executable_path=os.getenv('CHROMIUM','/usr/bin/chromium'),args=['--no-sandbox'])
 page=br.new_page(viewport={'width':1200,'height':1000})
 errors=[]
 page.on('pageerror',lambda e: errors.append(str(e)))
 html=Path('tools/lnr-covers/LNR-Caratulas.html').resolve()
 page.goto(html.as_uri())
 assert page.evaluate('supported && window.isSecureContext')
 # The origin-private filesystem requires a non-file origin. Serve identical
 # bytes at a loopback URL inside the test, with no external requests.
 page.route('http://localhost:18564/studio',lambda r:r.fulfill(path=html,content_type='text/html'))
 page.goto('http://localhost:18564/studio')
 page.evaluate(r"""async b=>{
 window.img=Uint8Array.from(atob(b),s=>s.charCodeAt(0));
 window.fs=await navigator.storage.getDirectory();
 window.original=await fs.getDirectoryHandle('ROMS',{create:true});
 window.showDirectoryPicker=async cfg=>{if(cfg.mode!=='read')throw Error('write on scan');return original};
 window.allow=true;
 original.requestPermission=async()=>allow?'granted':'denied';
 window.putTest=async(path,data=img)=>{
   let parts=path.split('/'),d=original;
   for(const name of parts.slice(0,-1))d=await d.getDirectoryHandle(name,{create:true});
   const f=await d.getFileHandle(parts.at(-1),{create:true}),w=await f.createWritable();await w.write(data);await w.close()
 };
 window.tree=async()=>{
  let t={};
  async function visit(root,path){
   for await(const f of root.values()){
    const p=path+f.name;
    if(f.kind==='directory')await visit(f,p+'/');
    else{const a=await fileBytes(await f.getFile());t[p]=sameBytes(a,img)?'original':a.length+' '+crc(a)}
   }
  }
  await visit(original,'');return t
 };
 window.newDir=async name=>{window.original=await fs.getDirectoryHandle(name,{create:true});original.requestPermission=async()=>allow?'granted':'denied'};
 for(const path of ['NES/media/boxes/Demo.png','NES/media/Named_Titles/Juego.PNG','NES/media/wheels/Árbol (USA).png','GB/Named_Snaps/Link _ Zelda.png','GB/Named_Logos/1.png','GB/Named_Boxarts/v2.0.png','GB/media.png/boxes/old.png','GB/media/videos/test.png','GB/other.png','GB/media/skip.png','GB/media/keep.png','GB/media/cover.jpg']) await putTest(path);
 await putTest('GB/media/skip.lnra',new Uint8Array([9,8,7]));
 await putTest('GB/media.png/keep.png',new Uint8Array([8]));
 await putTest('GB/media/corrupt.png',img.slice(0,120));
 await putTest('GB/untouched.gb',new Uint8Array([1,2,3]));
 }""",base64.b64encode(base).decode())
 page.click('#cardTab')
 check=lambda s:page.locator('#'+s).is_checked()
 def scan():
    page.click('#scanSD')
    page.locator('#stopSD').wait_for(state='hidden',timeout=20000)
    assert not errors,errors
    assert not check('replacePNG')
    assert page.locator('#applySD').is_disabled()
 def run():
    page.check('#replacePNG');page.click('#applySD')
    page.locator('#stopSD').wait_for(state='hidden',timeout=30000)
    assert not errors,errors
    print(page.locator('#sdStatus').inner_text(),page.locator('#sdLog').inner_text()[:250])
    assert not check('replacePNG')
 tree=lambda:page.evaluate('tree()')
 assert not check('keepPNG') and not check('replacePNG')
 original=tree();scan()
 assert tree()==original
 assert page.evaluate('sd.items.length')==8,page.locator('#sdStatus').inner_text()
 for width in (320,390,860,1100,1200):
    page.set_viewport_size({'width':width,'height':950})
    assert page.evaluate('document.body.scrollWidth')<=width,width
 if out:page.screenshot(path=out/'local.png',full_page=True)
 page.check('#replacePNG');page.check('#keepPNG')
 assert not check('replacePNG')
 page.evaluate('allow=false');run();assert tree()==original
 page.evaluate('allow=true');scan();run()
 t=tree()
 for name,value in original.items():
    if name.startswith('NES/media/') or name.startswith('GB/Named_'):
        assert name not in t and name[:-4]+'.lnra' in t,name
        dest=name.replace('/media/','/media.png/') if '/media/' in name else name.replace('GB/','GB/media.png/')
        assert t[dest]=='original',dest
    else:assert t[name]==value,name
 assert len(t)==len(original)+6
 scan();run();assert tree()==t
 page.uncheck('#keepPNG')
 page.evaluate("""async()=>{await newDir('fresh');await putTest('GB/media/boxes/Juego (USA).png')}""")
 scan();page.check('#replacePNG');page.select_option('#sdSize','168');assert not check('replacePNG')
 page.select_option('#sdSize','240');run()
 assert list(tree())==['GB/media/boxes/Juego (USA).lnra']
 data=page.evaluate("""async()=>{let d=original;for(const n of ['GB','media','boxes'])d=await d.getDirectoryHandle(n);
 return Array.from(await fileBytes(await(await d.getFileHandle('Juego (USA).lnra')).getFile()))}""")
 buf=bytes(data)
 assert struct.unpack('>4sHH',buf[:8])==(b'LNR2',175,240)
 assert len(buf)==520+175*240
 if out:(out/'local.lnra').write_bytes(buf)
 page.evaluate("""async()=>{await newDir('stop');await putTest('NES/media/Test.png');await putTest('NES/media/Next.png');
 const orig=prepareSD;window.normal=orig;prepareSD=async (...a)=>{const job=await orig(...a);if(sd.busy&&!$('stopSD').hidden&&$('replacePNG').checked)document.getElementById('stopSD').click();return job}}""")
 scan(); t=tree();run();assert tree()==t
 page.evaluate("""()=>{prepareSD=normal;window.realStore=storeNew;storeNew=async()=>{throw new Error('card full')}}""")
 scan();run();assert tree()==t
 page.evaluate("""()=>{storeNew=realStore;window.realVerify=verifyFile;verifyFile=async(d,n,h,b)=>{if(n.endsWith('.lnra'))throw Error('readback');await realVerify(d,n,h,b)}}""")
 scan();run()
 assert all(tree().get(n)==v for n,v in t.items())
 page.evaluate("""async()=>{verifyFile=realVerify;await newDir('thumbnails');await putTest('Nintendo - Game Boy/Named_Boxarts/T.png')}""")
 scan();page.check('#keepPNG');run()
 assert sorted(tree())==['Nintendo - Game Boy/Named_Boxarts/T.lnra','Nintendo - Game Boy/media.png/Named_Boxarts/T.png']
 assert not errors,errors
 print('OPFS verified. No writes on scan, denied permissions, both defaults off, sibling backups, safe repeat, existing LNRA/backup, corrupted source, stop, full card, failed verification, nested systems, UTF-8, Names, output and widths OK.')
 br.close()
