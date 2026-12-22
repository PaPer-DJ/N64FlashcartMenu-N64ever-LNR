#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(int argc,char**argv){
 uint32_t v=33501;int bound=atoi(argv[1]),w=497,h=680;
 printf("P6\n%d %d\n255\n",w,h);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  v=v*1664525+1013904223; unsigned a=v>>24;
  if(y<bound) {putchar(a);putchar(v>>16);putchar(v>>8);}
  else {putchar((x>>2)+(y>>3));putchar((y>>2));putchar(((x+y)/4)&0xff);}
 }
}
