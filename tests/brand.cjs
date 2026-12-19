const {createCanvas,loadImage}=require('@napi-rs/canvas')
;(async()=>{
let logo=await loadImage('screenshots/N64ever-LNR.png')
let c=createCanvas(72,22).getContext('2d')
c.imageSmoothingQuality='high';c.drawImage(logo,0,0,72,22)
let d=c.getImageData(0,0,72,22).data
console.log('/* 72 x 22, RGBA5551. Source: screenshots/N64ever-LNR.png. */')
for(let i=0;i<d.length;i+=4){
let v=d[i+3]<100?0:((d[i]>>3)<<11)|((d[i+1]>>3)<<6)|((d[i+2]>>3)<<1)|1
process.stdout.write('0x'+v.toString(16).padStart(4,'0')+','+(i%48===44?'\n':' '))
}
})()
