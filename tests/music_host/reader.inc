#include <system.h>
#include <fcntl.h>
#include <unistd.h>
#define MOCK_FD 0x7fff
static int test_open(const char *path,int flags) {
    if(strcmp(path,"lnrmusic:/song.wav64")) return open(path,flags);
    assert(!cookie && mounted_fs);
    cookie=mounted_fs->open("song.wav64",flags);
    return cookie?MOCK_FD:-1;
}
static int test_close(int fd) {
    if(fd!=MOCK_FD) return close(fd);
    assert(cookie);mounted_fs->close(cookie);cookie=NULL;return 0;
}
#define open(path,flags) test_open(path,flags)
#define close(fd) test_close(fd)
#include "../../src/menu/music_stream.c"
#undef close
#undef open
wav64_t *wav64_loadfd(int fd,const char *name,wav64_loadparms_t *params) {
    static wav64_t mock;
    assert(fd==MOCK_FD && cookie && !params && name);
    uint8_t bytes[380];
    assert(mounted_fs->lseek(cookie,0,SEEK_CUR)==0);
    assert(mounted_fs->read(cookie,bytes,28)==28);
    int n=(int)be32(bytes+20)-28;
    assert(mounted_fs->read(cookie,bytes+28,n)==n);
    assert(!memcmp(bytes,reader->bytes,n+28));
    mock.open=true;
    return &mock;
}
static void check_stream(const char *path) {
    FILE *f=fopen(path,"rb"); assert(f);
    fseek(f,0,SEEK_END); int n=ftell(f); rewind(f);
    uint8_t *all=malloc(n);assert(all && fread(all,1,n,f)==(unsigned)n);fclose(f);
    uint8_t buf[846];
    for(int pass=0;pass<2;pass++) {
        expanded=pass;
        assert(music_stream_open(path,2,true)==STREAM_OK);
        assert(reader->cap==(unsigned)(8192<<pass) && running);
        for(int loop=0;loop<3;loop++) {
            int start=be32(all+20);
            assert(virtual_seek(cookie,start,SEEK_SET)==start);
            for(int off=start;off<n;) {
                if(loop!=2) music_stream_idle();
                assert(virtual_seek(cookie,off,SEEK_SET)==off);
                int chunk=off%3==0?846:144;
                if(chunk>n-off) chunk=n-off;
                assert(virtual_read(cookie,buf,chunk)==chunk);
                assert(!memcmp(buf,all+off,chunk));
                off+=chunk;
            }
            assert(!music_stream_failed());
        }
        assert(virtual_seek(cookie,be32(all+20),SEEK_SET)>0);
        reader->bytes[reader->base]=0xff;
        assert(virtual_read(cookie,buf,18)==18 && music_stream_failed());
        for(int i=0;i<18;i++) assert(!buf[i]);
        mixer_ch_stop(2);music_stream_close();assert(!cookie&&!reader);
    }
    free(all);
    printf("8/16 KiB reader: two loop seeks, no idle, data checked and invalid predictor rejected. %s\n",path);
}
