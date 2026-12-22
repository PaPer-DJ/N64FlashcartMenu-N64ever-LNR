#ifndef LNR_ES_JPEG_H
#define LNR_ES_JPEG_H
/* Bounded baseline JPEG reader. Decode a single MCU at a time, sample directly
 * into the destination texture and yield between runs. No full-size raster. */
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
typedef struct {
    uint8_t count[16],values[256];
    uint16_t fast[128]; /* length:symbol for common codes, 0 = slow path */
    bool valid;
} es_huff_t;
typedef struct {
    int w,h,n,hx,vy,interval,mcus,x,y,bits;
    FILE *f;
    bool bad;
    unsigned bitpool;
    int pos,end,marker;
    /* Prepared once per image. The VR4300 can shift by one instead of
       dividing for each chroma sample. These tables live in the decoder. */
    uint16_t src_x[200],src_y[184];
    int next_x,next_y;
    unsigned char stream[4096];
    uint8_t q[4][64],pixel[6][64];
    es_huff_t huff[2][4];
    struct { int id,dc,q,h,v,t0,t1,base; } c[3];
} es_jpg_t;
static int ej_u8(es_jpg_t *j) {
    int n=fgetc(j->f);
    if(n<0) { j->bad=true; return 0; }
    return n;
}
static int ej_u16(es_jpg_t *j) {
    int n=ej_u8(j);
    return n*256+ej_u8(j);
}
static bool ej_open(es_jpg_t *j,FILE *f) {
    j->f=f;
    if(ej_u16(j)!=0xffd8) return false;
    for(int segment=0;segment<128 && !j->bad;segment++) {
        if(ej_u8(j)!=255) return false;
        int code=ej_u8(j);
        while(code==255) code=ej_u8(j);
        int size=ej_u16(j)-2;
        if(size<0) return false;
        if(code==0xdb) {
            while(size>0) {
                int t=ej_u8(j);
                if(size<65 || t>3 || fread(j->q[t],1,64,f)!=64 || memchr(j->q[t],0,64)) return false;
                size-=65;
            }
        } else if(code==0xc4) {
            while(size>0) {
                int t=ej_u8(j);
                if(size<17 || (t&0xec)) return false;
                es_huff_t *p=&j->huff[t>>4][t&3];
                int n=0,left=1;
                for(int k=0;k<16;k++) {
                    n+=(p->count[k]=ej_u8(j));
                    left=left*2-p->count[k];
                    if(left<0) return false;
                }
                if(n>256 || size<17+n || (int)fread(p->values,1,n,f)!=n) return false;
                memset(p->fast,0,sizeof(p->fast));
                unsigned slot=0,k=0;
                for(unsigned length=1;length<=7;length++) {
                    for(int i=0;i<p->count[length-1];i++) {
                        unsigned symbol=p->values[k++],copies=128u>>length;
                        if(slot+copies>128) return false;
                        while(copies--) p->fast[slot++]=(length<<8)|symbol;
                    }
                }
                p->valid=true; size-=17+n;
            }
        } else if(code==0xc0) {
            if(j->n || ej_u8(j)!=8) return false;
            j->h=ej_u16(j); j->w=ej_u16(j); j->n=ej_u8(j);
            if(!j->w || !j->h || j->w>2048 || j->h>2048 ||
                (j->n!=1 && j->n!=3) || size!=6+3*j->n) return false;
            int base=0;
            for(int i=0;i<j->n;i++) {
                j->c[i].id=ej_u8(j);
                int r=ej_u8(j);
                if((r!=17 && r!=18 && r!=33 && r!=34) || ((i || j->n==1) && r!=17)) return false;
                j->c[i].h=r>>4; j->c[i].v=r&15;
                j->c[i].base=base; base+=j->c[i].h*j->c[i].v;
                j->c[i].q=ej_u8(j);
                if(j->c[i].q>3) return false;
            }
            j->hx=j->c[0].h; j->vy=j->c[0].v;
        } else if(code==0xdd) {
            if(size!=2) return false;
            j->interval=ej_u16(j);
        } else if(code==0xda) {
            if(!j->n || size!=4+2*j->n || ej_u8(j)!=j->n) return false;
            for(int i=0;i<j->n;i++) {
                if(ej_u8(j)!=j->c[i].id) return false;
                int t=ej_u8(j);
                if((t&0xcc) || !j->huff[0][t>>4].valid || !j->huff[1][t&15].valid ||
                   !j->q[j->c[i].q][0]) return false;
                j->c[i].t0=t>>4; j->c[i].t1=t&15;
            }
            return ej_u16(j)==63 && !ej_u8(j) && !j->bad;
        } else if(code==0xfe || (code>=0xe0 && code<=0xef)) {
            if(fseek(f,size,SEEK_CUR)) return false;
        } else return false;
    }
    return false;
}
/* Batch entropy bytes. Keep marker lookahead separate from the bit pool:
 * EOI / restart can follow a short code with <7 bits still pending. */
static inline int ej_byte(es_jpg_t *j) {
    if(j->pos==j->end) {
        j->end=(int)fread(j->stream,1,sizeof(j->stream),j->f);
        j->pos=0;
        if(!j->end) { j->bad=true; return 0; }
    }
    return j->stream[j->pos++];
}
static inline int ej_marker(es_jpg_t *j) {
    int m=j->marker;
    j->marker=0;
    if(!m) {
        if(ej_byte(j)!=255) return -1;
        do { m=ej_byte(j); } while(m==255 && !j->bad);
    }
    return j->bad?-1:m;
}
static inline bool ej_fill(es_jpg_t *j,int n) {
    while(j->bits<n) {
        if(j->marker || j->bad) return false;
        int a=ej_byte(j);
        if(a==255) {
            int b;
            do { b=ej_byte(j); } while(b==255 && !j->bad);
            if(b) { j->marker=b; return false; }
        }
        if(j->bad) return false;
        j->bitpool=(j->bitpool<<8)|(unsigned)a;
        j->bits+=8;
    }
    return true;
}
static int ej_symbol(es_jpg_t *j,es_huff_t *t) {
    if(ej_fill(j,7)) {
        uint16_t v=t->fast[(j->bitpool>>(j->bits-7))&127];
        if(v) { j->bits-=v>>8; return v&255; }
    }
    int code=0,index=0;
    for(int i=0;i<16;i++) {
        if(!ej_fill(j,1)) break;
        code=2*code+((j->bitpool>>--j->bits)&1);
        if(code<t->count[i]) return t->values[index+code];
        index+=t->count[i]; code-=t->count[i];
    }
    j->bad=true; return 0;
}
static int ej_extend(es_jpg_t *j,int n) {
    if(!n) return 0;
    if(!ej_fill(j,n)) { j->bad=true; return 0; }
    j->bits-=n;
    int v=(j->bitpool>>j->bits)&((1u<<n)-1);
    return v<(1<<(n-1))?v+1-(1<<n):v;
}
static int ej_clip(int n) { return n<0?0:n>255?255:n; }
static bool ej_block(es_jpg_t *j,int i,uint8_t *dst,unsigned xs,unsigned ys) {
    static const uint8_t zig[64]={
        0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,
        7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,
        31,39,46,53,60,61,54,47,55,62,63};
    static const int8_t basis[8][8]={
        {45,63,59,53,45,36,24,12},{45,53,24,-12,-45,-63,-59,-36},
        {45,36,-24,-63,-45,12,59,53},{45,12,-59,-36,45,53,-24,-63},
        {45,-12,-59,36,45,-53,-24,63},{45,-36,-24,63,-45,-12,59,-53},
        {45,-53,24,12,-45,63,-59,36},{45,-63,59,-53,45,-36,24,-12}};
    int16_t coeff[64]={0};
    int tmp[64];
    uint8_t *q=j->q[j->c[i].q];
    int n=ej_symbol(j,&j->huff[0][j->c[i].t0]);
    if(n>11) return false;
    j->c[i].dc+=ej_extend(j,n);
    int dc=j->c[i].dc*q[0];
    if(dc>4095 || dc< -4095) return false;
    coeff[0]=dc;
    int lim=1;
    uint8_t last[8]={1};
    for(int k=1;k<64;) {
        int s=ej_symbol(j,&j->huff[1][j->c[i].t1]);
        if(j->bad) return false;
        if(!s) break;
        if(s==240) { k+=16; if(k>64) return false; continue; }
        k+=s>>4;
        if(k>=64 || !(s&15) || (s&15)>10) return false;
        int v=ej_extend(j,s&15)*q[k];
        if(v>4095 || v< -4095) return false;
        coeff[zig[k]]=v;
        last[zig[k]>>3]=(zig[k]&7)+1; /* zigzag runs left to right within each row */
        if(zig[k]>=lim) lim=zig[k]+1;
        k++;
    }
    /* Entropy and DC predictors must always advance. The inverse transform
     * only needs the rows and columns actually sampled by the output.
     * Same coefficients, integer rounding and chroma position as v1.5.2. */
    if(!xs || !ys) return !j->bad;
    if(lim==1) { memset(dst,ej_clip(128+((dc+4)>>3)),64); return !j->bad; }
    int rows=(lim+7)/8;
    for(int y=0;y<rows;y++) for(int x=0;x<8;x++) if(xs&(1u<<x)) {
        int sum=0;
        for(int k=0;k<last[y];k++) sum+=coeff[8*y+k]*basis[x][k];
        tmp[8*y+x]=sum;
    }
    for(int y=0;y<8;y++) if(ys&(1u<<y)) for(int x=0;x<8;x++) if(xs&(1u<<x)) {
        int sum=0;
        for(int k=0;k<rows;k++) sum+=tmp[8*k+x]*basis[y][k];
        dst[8*y+x]=ej_clip(128+((sum+8192)>>14));
    }
    return !j->bad;
}
static int ej_step(es_jpg_t *j,uint16_t *pixels,int dw,int dh,int pitch) {
    if(dw<1 || dh<1 || dw>j->w || dh>j->h || pitch<dw || !pixels) return -1;
    if(dw>200 || dh>184) return -1;
    if(!j->mcus) {
        for(int x=0;x<dw;x++) j->src_x[x]=x*j->w/dw;
        for(int y=0;y<dh;y++) j->src_y[y]=y*j->h/dh;
    }
    if(j->interval && j->mcus && !(j->mcus%j->interval)) {
        j->bits=0;
        if(ej_marker(j)!=208+((j->mcus/j->interval-1)&7)) return -1;
        for(int i=0;i<3;i++) j->c[i].dc=0;
    }
    j->mcus++;
    int x1=j->x+8*j->hx,y1=j->y+8*j->vy;
    int x0=j->next_x,y0=j->next_y;
    int sx=j->hx-1,sy=j->vy-1;
    uint8_t xx[16],yy[16];
    unsigned xm=0,ym=0,cxm=0,cym=0;
    int nx=0,ny=0;
    for(int x=x0;x<dw && j->src_x[x]<x1;x++) {
        int u=j->src_x[x]-j->x;
        xx[nx++]=u; xm|=1u<<u; cxm|=1u<<((u>>sx));
    }
    for(int y=y0;y<dh && j->src_y[y]<y1;y++) {
        int v=j->src_y[y]-j->y;
        yy[ny++]=v; ym|=1u<<v; cym|=1u<<((v>>sy));
    }
    for(int i=0;i<j->n;i++) {
        for(int k=0;k<j->c[i].h*j->c[i].v;k++) {
            unsigned xs=i?cxm:(xm>>(8*(k&sx)))&255u;
            unsigned ys=i?cym:(ym>>(8*(k>>sx)))&255u;
            if(!ej_block(j,i,j->pixel[j->c[i].base+k],xs,ys)) return -1;
        }
    }
    for(int y=y0;y<y0+ny;y++) {
        int v=yy[y-y0];
        for(int x=x0;x<x0+nx;x++) {
            int u=xx[x-x0];
            int l=j->pixel[v/8*j->hx+u/8][(v%8)*8+u%8];
            int p=((v>>sy))*8+(u>>sx);
            int cb=j->n==1?0:j->pixel[j->c[1].base][p]-128;
            int cr=j->n==1?0:j->pixel[j->c[2].base][p]-128;
            int r=ej_clip(l+((359*cr)>>8)),g=ej_clip(l-((88*cb+183*cr)>>8)),b=ej_clip(l+((454*cb)>>8));
            pixels[y*pitch+x]=((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|1;
        }
    }
    j->next_x+=nx;
    if((j->x=x1)>=j->w) { j->x=0; j->y=y1; j->next_x=0; j->next_y+=ny; }
    if(j->y<j->h) return 0;
    return ej_marker(j)==0xd9 ? 1 : -1;
}
#endif
