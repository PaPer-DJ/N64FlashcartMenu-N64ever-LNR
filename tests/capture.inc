static unsigned char rgb[480][640][3];
static void capture(char**argv);
static void pix(int x, int y, unsigned col, int alpha) {
    if(x<0||y<0||x>=640||y>=480)return;
    for(int k=0;k<3;k++){
        unsigned char *p=&rgb[y][x][k];
        *p=(*p*(255-alpha)+((col>>(16-k*8))&255)*alpha+127)/255;
    }
}
static void raster(int x,int y,int r,int b,int u,int v,int w,int h,int style,const uint8_t *spr) {
    unsigned ink=style==STL_YELLOW?0xffff70:style==STL_BLUE?0x70bcff:style==STL_KEY_INK?0x0f192d:style==STL_RED?0xff4040:style==STL_GREEN?0x60ff84:style==STL_GRAY?0xa0a0a0:0xffffff;
    for(int j=y;j<b;++j)for(int i=x;i<r;++i){
        int sx=u+((2*(i-x)+1)*w)/(2*(r-x)), sy=v+((2*(j-y)+1)*h)/(2*(b-y));
        unsigned s=spr[8+sy*u16(spr)+sx];
        unsigned a=(s&15)*17, c=(s>>4);
        unsigned color=(((ink>>16)*c/15)<<16)|((((ink>>8)&255)*c/15)<<8)|((ink&255)*c/15);
        pix(i,j,color,a);
    }
}
