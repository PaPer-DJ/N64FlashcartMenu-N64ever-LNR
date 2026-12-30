/* Synthetic PNG8, 400x400, and equivalent straight-alpha RGBA PNG.
   Run from the temporary directory used by run_covers_200b3.sh, Node >=22. */
const {deflateSync,crc32}=require('node:zlib');
const fs=require('node:fs');
const block=(...x)=>Buffer.concat(x);
function u32(n){const r=Buffer.alloc(4);r.writeUInt32BE(n);return r;}
function chunk(name,data){
    const run=block(Buffer.from(name),data);
    return block(u32(data.length),run,u32(crc32(run)));
}
fs.mkdirSync('refpng');
const plte=Buffer.alloc(768),trns=Buffer.alloc(128);
for(let i=0;i<256;i++){
    plte[3*i]=i;plte[3*i+1]=i*37;plte[3*i+2]=255-i;
    if(i<128)trns[i]=[0,95,96,255][i%4];
}
let seed=118;
for(const alpha of [false,true]){
    const name=alpha?'Alpha':'Opaque';
    const indexed=Buffer.alloc(401*400),rgba=Buffer.alloc(1601*400);
    for(let y=0;y<400;y++)for(let x=0;x<400;x++){
        seed=(Math.imul(seed,1664525)+1013904223)>>>0;
        const i=x<215?seed>>>24:0;
        indexed[y*401+1+x]=i;
        const off=y*1601+1+x*4;
        rgba[off]=plte[3*i];rgba[off+1]=plte[3*i+1];rgba[off+2]=plte[3*i+2];
        rgba[off+3]=alpha&&i<128?trns[i]:255;
    }
    function png(ci){
        const header=block(u32(400),u32(400),Buffer.from([8,ci?3:6,0,0,0]));
        const parts=[Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header)];
        if(ci)parts.push(chunk('PLTE',plte));
        if(ci&&alpha)parts.push(chunk('tRNS',trns));
        parts.push(chunk('IDAT',deflateSync(ci?indexed:rgba)),chunk('IEND',Buffer.alloc(0)));
        return block(...parts);
    }
    const data=png(true);
    console.log(name,'PNG8, bytes',data.length);
    fs.writeFileSync('sim/media/'+name+'.png',data);
    fs.writeFileSync('refpng/'+name+'.png',png(false));
}
