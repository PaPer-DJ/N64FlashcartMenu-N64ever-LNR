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
    bool valid;
} es_huff_t;
typedef struct {
    int w,h,n,hx,vy,interval,mcus,x,y,bits,byte;
    FILE *f;
    bool bad;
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
static int ej_bit(es_jpg_t *j) {
    if(!j->bits) {
        j->byte=ej_u8(j); j->bits=8;
        if(j->byte==255 && ej_u8(j)) j->bad=true;
    }
    return (j->byte>>--j->bits)&1;
}
static int ej_symbol(es_jpg_t *j,es_huff_t *t) {
    int code=0,index=0;
    for(int i=0;i<16;i++) {
        code=2*code+ej_bit(j);
        if(code<t->count[i]) return t->values[index+code];
        index+=t->count[i]; code-=t->count[i];
    }
    j->bad=true; return 0;
}
static int ej_extend(es_jpg_t *j,int n) {
    if(!n) return 0;
    int v=0;
    for(int i=0;i<n;i++) v=2*v+ej_bit(j);
    return v<(1<<(n-1))?v+1-(1<<n):v;
}
static int ej_clip(int n) { return n<0?0:n>255?255:n; }
static bool ej_block(es_jpg_t *j,int i,uint8_t *dst) {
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
        if(zig[k]>=lim) lim=zig[k]+1;
        k++;
    }
    if(lim==1) { memset(dst,ej_clip(128+((dc+4)>>3)),64); return !j->bad; }
    int rows=(lim+7)/8;
    for(int y=0;y<rows;y++) for(int x=0;x<8;x++) {
        int sum=0;
        for(int k=0;k<8;k++) sum+=coeff[8*y+k]*basis[x][k];
        tmp[8*y+x]=sum;
    }
    for(int y=0;y<8;y++) for(int x=0;x<8;x++) {
        int sum=0;
        for(int k=0;k<rows;k++) sum+=tmp[8*k+x]*basis[y][k];
        dst[8*y+x]=ej_clip(128+((sum+8192)>>14));
    }
    return !j->bad;
}
static int ej_step(es_jpg_t *j,uint16_t *pixels,int dw,int dh,int pitch) {
    if(j->interval && j->mcus && !(j->mcus%j->interval)) {
        j->bits=0;
        if(ej_u8(j)!=255 || ej_u8(j)!=208+((j->mcus/j->interval-1)&7)) return -1;
        for(int i=0;i<3;i++) j->c[i].dc=0;
    }
    j->mcus++;
    for(int i=0;i<j->n;i++)
        for(int k=0;k<j->c[i].h*j->c[i].v;k++)
            if(!ej_block(j,i,j->pixel[j->c[i].base+k])) return -1;
    int x1=j->x+8*j->hx,y1=j->y+8*j->vy;
    for(int y=(j->y*dh+j->h-1)/j->h;y<dh && y*j->h<y1*dh;y++) {
        int v=y*j->h/dh-j->y;
        for(int x=(j->x*dw+j->w-1)/j->w;x<dw && x*j->w<x1*dw;x++) {
            int u=x*j->w/dw-j->x;
            int l=j->pixel[v/8*j->hx+u/8][(v%8)*8+u%8];
            int p=(v/j->vy)*8+u/j->hx;
            int cb=j->n==1?0:j->pixel[j->c[1].base][p]-128;
            int cr=j->n==1?0:j->pixel[j->c[2].base][p]-128;
            int r=ej_clip(l+((359*cr)>>8)),g=ej_clip(l-((88*cb+183*cr)>>8)),b=ej_clip(l+((454*cb)>>8));
            pixels[y*pitch+x]=((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|1;
        }
    }
    if((j->x=x1)>=j->w) { j->x=0; j->y=y1; }
    if(j->y<j->h) return 0;
    return ej_u16(j)==0xffd9 && !j->bad ? 1 : -1;
}
#endif
