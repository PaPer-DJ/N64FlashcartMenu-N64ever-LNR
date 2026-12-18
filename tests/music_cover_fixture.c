/* Separate translation unit so the host libdragon asset implementation and
 * the audio mock do not shadow one another's SDK headers. */
#define main standalone_covers
#include "cover_assets_test.c"
#undef main
void cover_step(int n) {
    if(!n) init_host_assets();
    static const char *names[]={"box3d","front","cart","cart3d","logo"};
    char path[80];
    snprintf(path,sizeof(path),"filesystem/boxart/NGEE/%s.sprite",names[n%5]);
    FILE *f=fopen(path,"rb"); assert(f);
    setbuf(f,NULL);
    int size=cover_file_size(f),need=sizeof(scratch);
    int ok=asset_loadf_into(f,&size,scratch.bytes,&need);
    fclose(f);
    assert(ok && size>0 && need<=(int)sizeof(scratch));
}
