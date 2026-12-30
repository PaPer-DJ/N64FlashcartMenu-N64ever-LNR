/* Compile the cartridge's readers against the same SPNG/miniz, simulating
 * only the RDP surface, clock, and mixer. All ROM names below are fixtures. */
#include <assert.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <libspng/spng/spng.h>
#include <stdbool.h>
#include "settings.h"
#include "cover_cache.h"
#include "es_xml.h"
#include "es_jpeg.h"
typedef struct {void *buffer; int width,height,stride;} surface_t;
#define surface_make(p,f,w,h,s) ((surface_t){p,w,h,s})
#define rspq_wait() ((void)0)
#define sound_before_art() true
#define ui_components_boxart_forget_focus() ((void)0)
static unsigned decoded;
#define data_cache_hit_writeback_invalidate(p,n) (++decoded)
static unsigned tick;
#define get_ticks_ms() (tick++/16)
void sound_checkpoint(void) {}
typedef struct { char *name; int type,index; } entry_t;
enum { ENTRY_TYPE_EMULATOR=5 };
#include "reader.inc"
#include "snapshots.h"
static cover_work_t workspace;
static const es_view_t *read_all(const char *file,int mode,bool card) {
    decoded=0;
    es_begin("roms",file,mode,card,&workspace);
    const es_view_t *v;
    int n=0;
    do { v=es_step(); assert(++n<10000); } while(v && v->busy);
    assert(decoded==(unsigned)(v && v->art.buffer)); /* at most one texture per request */
    return v;
}
static void write_file(const char *path,const char *s) {
    FILE *f=fopen(path,"wb"); assert(f && fputs(s,f)>=0 && !fclose(f));
}
static void identical(const char *path,const char *s) {
    FILE *f=fopen(path,"rb"); assert(f);
    for(;*s;s++) assert(fgetc(f)==*s);
    assert(fgetc(f)==EOF); fclose(f);
}
static void backups(void) {
    const char *a="menu/config-lnr.ini",*b="menu/n64ever/favorites.ini",*c="menu/n64ever/libraries.ini";
    write_file(a,"[menu]\nmargin_x = 18\n");
    FILE *f=fopen(b,"wb"); assert(f);
    for(int i=0;i<100000;i++) fputc(i%251,f);
    fclose(f);
    assert(snapshot_export(""));
    write_file(a,"settings");write_file(b,"favorites");write_file(c,"folders");
    assert(snapshot_request("") && !snapshot_export("") && !snapshot_request(""));
    identical(a,"settings");identical(b,"favorites");identical(c,"folders");
    assert(!rename("menu/config-lnr.ini.restore",a)); /* Simulated interrupted activation */
    assert(snapshot_apply("") && snapshot_apply(""));
    identical(a,"[menu]\nmargin_x = 18\n");identical(c,"");
    f=fopen(b,"rb"); assert(f); for(int i=0;i<100000;i++) assert(fgetc(f)==i%251);
    assert(fgetc(f)==EOF);fclose(f);
    assert(snapshot_export(""));
    f=fopen("menu/n64ever/collection.lnr","r+b");assert(f);
    fseek(f,100,SEEK_SET); fputc(253,f); fclose(f);
    assert(!snapshot_request("")); assert(snapshot_apply(""));
    identical(a,"[menu]\nmargin_x = 18\n");
    assert(snapshot_export("") && snapshot_request(""));
    write_file("menu/n64ever/libraries.ini.restore","truncated");
    assert(!snapshot_apply(""));identical(a,"[menu]\nmargin_x = 18\n");
    puts("Backups: export, verify, absent library, 100000-byte list, restart, interrupted rename, corrupt archive and damaged stage OK.");
}
static void dump_texture(surface_t s,const char *file) {
    if(!getenv("SHELF_DIR")) return;
    char name[512];snprintf(name,sizeof(name),"%s/%s",getenv("SHELF_DIR"),file);
    FILE *f=fopen(name,"wb");assert(f);
    fwrite(&s.width,4,1,f);fwrite(&s.height,4,1,f);
    for(int y=0;y<s.height;y++) fwrite((char*)s.buffer+y*s.stride,2,s.width,f);
    fclose(f);
}
int main(void) {
    backups();
    es_xml_t parser={0};
    const char *xml="<gameList><!--<game><path>demo.nes</path></game>--><game><path>./sub/demo.nes</path></game>"
        "<game id=\"1\"><name> Té &amp; &#x41; &#241; </name><desc><![CDATA[1 < 3 & 4]]></desc><path> ./Demo.NES </path></game></gameList>";
    for(const char *p=xml;*p;p++) es_feed(&parser,(const unsigned char*)p,1,"demo.nes");
    assert(parser.found && !strcmp(parser.game.name,"Té & A ñ") && !strcmp(parser.game.desc,"1 < 3 & 4"));
    assert(!es_relative("../test") && !es_relative("media/sub/../../a.png") && !es_relative("sd:/x") && es_relative("./media/wheel/test.png"));
    FILE *f=fopen("roms/gamelist.xml","wb");assert(f);
    fputs("<gameList>",f);
    for(int i=0;i<2000;i++) fprintf(f,"<game><path>./Other%d.nes</path><name>Test</name><genre>Test</genre></game>",i);
    fputs("<game id=\"123\"><name>Demo &amp; LNR</name><path>./Demo.nes</path><desc>Line 1\nLine 2</desc>"
        "<developer>Test</developer><releasedate>19900503T000000</releasedate><players>1-2</players><genre>Retro</genre></game>"
        "<game><path>Custom.gb</path><image>./media/box2dfront/Demo.png</image><marquee>./media/wheel/Demo.png</marquee></game></gameList>",f);
    fclose(f);
    const es_view_t *v=read_all("Demo.nes",1,false);
    assert(v && v->art.buffer && !v->name && v->art.width==152 && v->art.height==114);
    dump_texture(v->art,"preview.raw");
    v=read_all("Demo.nes",1,true);
    assert(v && v->name && !strcmp(v->name,"Demo & LNR") && !strcmp(v->description,"Line 1 Line 2"));
    assert(!strcmp(v->genre,"Retro") && !strcmp(v->players,"1-2") && !strcmp(v->developer,"Test") && !strncmp(v->date,"1990",4));
    assert(v->art.width==200 && v->art.height==150);
    dump_texture(v->art,"front.raw");
    v=read_all("Demo.nes",2,true);
    assert(v && v->art.width==200 && v->art.height==113);
    dump_texture(v->art,"mix.raw");
    v=read_all("Demo.nes",EMU_ART_WHEEL,true);
    assert(v && v->name && v->art.width==200 && v->art.height==50);
    dump_texture(v->art,"wheel.raw");
    v=read_all("Demo.nes",EMU_ART_WHEEL,false);
    assert(v && !v->name && v->art.width==152 && v->art.height==38);
    dump_texture(v->art,"wheel-preview.raw");
    /* A direct name match wins for Portada/Mix2, Wheel picks a logo first. */
    assert(!link("roms/media/mix2/Demo.jpg","roms/media/Demo.jpg"));
    v=read_all("Demo.nes",1,true);assert(v->art.height==113);
    v=read_all("Demo.nes",1,false);assert(v->art.height==86 && !v->name);
    assert(!link("roms/media/box2dfront/Demo.png","roms/media/Demo.png"));
    v=read_all("Demo.nes",2,true);assert(v->art.height==150);
    v=read_all("Demo.nes",2,false);assert(v->art.height==114 && !v->name);
    v=read_all("Demo.nes",3,true);assert(v->art.height==50 && v->name);
    v=read_all("Demo.nes",3,false);assert(v->art.height==38 && !v->name);
    v=read_all("Demo.nes",99,true);assert(v->art.height==150);

    assert(!link("roms/media/Demo.png","roms/media/SuperNaboBros.png"));
    assert(!link("roms/media/Demo.jpg","roms/media/SuperNaboBros.v2 (USA).jpeg"));
    v=read_all("SuperNaboBros.nes",1,true);assert(v->art.height==150 && !v->name);
    v=read_all("SuperNaboBros.nes",3,true);assert(v->art.height==150);
    v=read_all("SuperNaboBros.nes",3,false);assert(v->art.height==114);
    v=read_all("SuperNaboBros.v2 (USA).nes",2,false);assert(v->art.height==86);
    v=read_all("SuperNaboBros.v2.nes",1,false);assert(!v->art.buffer);
    v=read_all("Demo.nes",0,true);assert(!v->art.buffer && v->name);
    assert(!remove("roms/media/Demo.png"));
    write_file("roms/media/Demo.png","\x89PNG");
    v=read_all("Demo.nes",1,false);assert(v->art.height==86);
    assert(!remove("roms/media/Demo.jpg"));
    v=read_all("Demo.nes",1,true);assert(v->art.height==150);
    v=read_all("Demo.nes",2,false);assert(v->art.height==86);
    puts("media/ first: PNG > JPEG, Portada/Mix2, literal names, damaged images, Wheel priority, fallback and Off OK.");
    v=read_all("Demo.nes",0,true);assert(v && !v->art.buffer && v->name);
    assert(!read_all("Demo.nes",0,false));
    v=read_all("Custom.gb",1,true);assert(v && v->art.height==150);
    v=read_all("Custom.gb",3,true);assert(v && v->art.height==50);
    v=read_all("Custom.gb",3,false);assert(v && !v->art.buffer);
    write_file("roms/media/wheel/SuperNaboBros.png","broken");
    v=read_all("SuperNaboBros.nes",3,true);assert(v->art.height==150);
    v=read_all("SuperNaboBros.nes",3,false);assert(v->art.height==114);
    puts("Exactly one successful decode when art is available, zero in Off. Wheel preview, card, XML, corrupt and missing logo OK.");
    v=read_all("Missing.gb",1,true);assert(v && !v->art.buffer && !v->name);
    for(int i=0;i<40;i++) {
        es_begin("roms","Demo.nes",i%3+1,true,&workspace);
        for(int p=0;p<i;p++) es_step();
        es_cancel(); assert(!active);
    }
    remove("roms/media/box2dfront/Demo.png");
    v=read_all("Demo.nes",1,false);assert(v && v->art.width==152 && v->art.height==86);
    write_file("roms/media/mix2/Demo.jpg","\xff\xd8\xff\xc4");
    write_file("roms/media/box2dfront/Demo.png","\x89PNG");
    v=read_all("Demo.nes",1,false);assert(v && v->art.buffer && v->art.width==152 && v->art.height==38);
    v=read_all("Demo.nes",2,true);assert(v && v->art.height==50);
    es_cancel();
    puts("Emulators: 2002 games, split XML/CDATA, entities, same basename, PNG, JPEG, wheel, Mix2, missing, corrupt, cancel, disabled, alternate paths OK.");
}
