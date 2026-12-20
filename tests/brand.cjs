const {createCanvas,loadImage}=require('@napi-rs/canvas')
;(async()=>{
let logo=await loadImage('screenshots/N64ever-LNR.png')
// Remove the ten-pixel export border. Bake the result once at display size.
const width=100, height=26
let c=createCanvas(width,height).getContext('2d')
c.imageSmoothingQuality='high'
c.drawImage(logo,10,10,logo.width-20,logo.height-20,0,0,width,height)
let d=c.getImageData(0,0,width,height).data
console.log('/* '+width+' x '+height+', RGBA5551. Source: screenshots/N64ever-LNR.png. */')
for(let i=0;i<d.length;i+=4){
let v=d[i+3]<100?0:((d[i]>>3)<<11)|((d[i+1]>>3)<<6)|((d[i+2]>>3)<<1)|1
process.stdout.write('0x'+v.toString(16).padStart(4,'0')+','+(i%48===44 || i+4===d.length?'\n':' '))
}
})()
