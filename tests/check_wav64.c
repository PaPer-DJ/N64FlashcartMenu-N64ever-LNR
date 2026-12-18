/* Reference decoder for the strict, no-Huffman stereo profile. */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "libvadpcm.h"
static unsigned be(const unsigned char *p) {
    return p[0]*16777216u+p[1]*65536u+p[2]*256u+p[3];
}
int main(int argc,char **argv){
    assert(argc==3);
    FILE *f=fopen(argv[1],"rb"),*pcm=fopen(argv[2],"wb");assert(f&&pcm);
    unsigned char h[380];
    assert(fread(h,1,sizeof h,f)==sizeof h && !memcmp(h,"WV64",4) && h[4]==6 &&
           h[5]==1 && h[6]==2 && h[7]==16 && be(h+8)==22050 &&
           be(h+20)==380 && be(h+24)==48 && be(h+28)==0x04020000);
    struct vadpcm_vector book[2][8], state[2]={0};
    for(int j=0;j<128;j++)
        book[j/64][(j/8)%8].v[j%8]=(int16_t)(256*h[124+j*2]+h[125+j*2]);
    unsigned samples=be(h+12),frames=(samples+31)/32*2;
    double sum=0;unsigned clipped=0;
    for(unsigned i=0;i<frames;i++) {
        int16_t out[2][16];
        for(int ch=0;ch<2;ch++) {
            unsigned char code[9];assert(fread(code,1,9,f)==9);
            assert(!vadpcm_decode(4,2,book[ch],&state[ch],1,out[ch],code));
        }
        for(unsigned j=0;j<16&&16*i+j<samples;j++)for(int ch=0;ch<2;ch++) {
            int16_t x=out[ch][j];
            if (abs(x)>=32767)clipped++;
            sum+=(double)x*x;
            assert(fwrite(&x,2,1,pcm)==1);
        }
    }
    assert(fgetc(f)==EOF && !fclose(f)&&!fclose(pcm));
    printf("WV64 v6 VADPCM stereo, %.3f s, RMS %.1f dBFS, %u full-scale samples\n",samples/22050.,10*log10(sum/(2.*samples*32768.*32768.)),clipped);
}
