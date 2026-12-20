/* Compare both records for every NUS ID against the actual source database. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ui_language.h"
#include "game_metadata.h"
#include "game_metadata_db.h"
#include "game_catalog_es.h"
bool ui_spanish;
bool file_exists(char *path) {
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    fclose(f);
    return true;
}

static void check(const char *a, const char *b) {
    assert(a && b ? !strcmp(a,b) : a == b);
}

/* Instrument the actual FULL reader, including absent and mismatched keys.
   Rendering the badge may not reopen the ROM or consult the SD. */
static unsigned opens, reads, seeks;
FILE *__real_fopen(const char *,const char *);
FILE *__wrap_fopen(const char *p,const char *m) {
    ++opens;
    return __real_fopen(p,m);
}
size_t __real_fread(void *,size_t,size_t,FILE *);
size_t __wrap_fread(void *p,size_t n,size_t count,FILE *f) {
    ++reads;
    return __real_fread(p,n,count,f);
}
#if defined(__GLIBC__) && defined(__USE_FORTIFY_LEVEL) && __USE_FORTIFY_LEVEL > 0
/* With fortified glibc, a variable-length fread can use the checked ABI.
   Count that path too and forward the original buffer bound unchanged. */
size_t __real___fread_chk(void *,size_t,size_t,size_t,FILE *);
size_t __wrap___fread_chk(void *p,size_t bytes,size_t n,size_t count,FILE *f) {
    ++reads;
    return __real___fread_chk(p,bytes,n,count,f);
}
#endif
int __real_fseek(FILE *,long,int);
int __wrap_fseek(FILE *f,long off,int base) {
    ++seeks;
    return __real_fseek(f,off,base);
}
static const struct { char code[5]; uint64_t check; unsigned cap; } limits[]={
#include "../tools/player_limits.inc"
};
static void test_players(void) {
    unsigned count=sizeof(limits)/sizeof(limits[0]);
    for (unsigned i=0;i<count;i++) for (int lang=0;lang<2;++lang) {
        ui_spanish=lang;
        const char *code=limits[i].code;
        uint64_t check=limits[i].check;
        for(int variant=0;variant<4;variant++) {
            game_meta_t m;
            opens=reads=seeks=0;
            assert(game_metadata_db_lookup(code,&m));
            assert(!opens && !reads && !seeks);
            unsigned n=game_metadata_resolve_card(&m,variant==1?'?':code[3],
                    variant==2?(check^1):variant==3?0:check);
            assert(n==(variant?0:limits[i].cap));
            assert(m.description && m.genre && !m.description_offset);
            assert(!game_metadata_resolve_card(&m,code[3],check));
            assert(opens==1 && reads==2 && seeks==1u+(unsigned)lang);
        }
    }
    game_meta_t m;
    assert(game_metadata_db_lookup("NCFE",&m));
    assert(!game_metadata_resolve_card(&m,'E',0xF03C24CAC5237BCCULL));
    assert(m.description);
    assert(game_metadata_db_lookup("NGEE",&m));
    assert(!game_metadata_resolve_card(&m,'E',0x635A2BFF8B022326ULL));
    printf("Players: %u header pairs per language, wrong ID/market/CRC, stale and missing data OK. "
           "Title lookup: zero I/O. Inspect: one open, two reads and 1/2 seeks, as before.\n",count);
}

int main(void) {
    test_players();
    assert(game_metadata_db_count() == GAME_DB_COUNT);
    for (int i=0; i<GAME_DB_COUNT; ++i) {
        const game_db_entry_t *g = game_db+i;
        const catalog_es_t *es = catalog_es+i;
        check(game_metadata_db_base(i), g->base);
        check(es->base,g->base);
        for(int lang=0;lang<2;lang++) {
            game_meta_t m;
            ui_spanish=lang;
            assert(game_metadata_db_lookup(g->base,&m));
            check(m.title,g->title);
            assert(!m.description && !m.developer && !m.genre && m.description_offset);
            game_metadata_resolve_description(&m);
            check(m.developer,g->developer);
            check(m.release_jp,g->release_jp);
            check(m.release_us,g->release_us);
            check(m.release_eu,g->release_eu);
            check(m.description,UI(g->description,es->description));
            check(m.genre,UI(es->genre_en,es->genre_es));
            assert(!m.description_offset);
            assert(game_metadata_db_lookup(g->base,&m));
            m.description="custom $01 ^33"; m.release_us="2025";
            game_metadata_resolve_description(&m);
            check(m.description,"custom $01 ^33"); check(m.release_us,"2025");
            check(m.developer,g->developer);
        }
    }
    game_meta_t m;
    assert(!game_metadata_db_lookup("ZZZ",&m));
    assert(game_metadata_db_lookup("NGEE",&m));
    assert(!rename("rom:/descriptions.bin","bak"));
    game_metadata_resolve_description(&m);
    assert(!m.description && !m.genre && !strcmp(m.title,"GoldenEye 007"));
    FILE *f=fopen("rom:/descriptions.bin","wb");
    assert(f && !fseek(f,m.description_offset,SEEK_SET));
    fwrite("\0\6\0\6ABCDEFGHIJKL",1,16,f);fclose(f);
    game_metadata_resolve_description(&m);
    assert(!m.description && !m.developer);
    assert(!rename("bak","rom:/descriptions.bin"));
    /* Exercise the real INI parser as well as direct partial overrides. */
    f=fopen("sd/menu/n64ever/gameconfigs/NGEE.meta.ini","w");
    assert(f);
    fputs("[meta]\ntitle=Mi edición\ngenre=General\ngenre_es=Acción\n"
          "description=Test\ndescription_es=Texto de prueba\n",f);
    assert(!fclose(f));
    for (int lang=0;lang<2;++lang) {
        ui_spanish=lang;
        assert(game_metadata_get("sd","NGEE",&m));
        assert(game_metadata_resolve_card(&m,'E',0xDCBC50D109FD1AA3ULL)==4);
        check(m.title,"Mi edición");
        check(m.description,UI("Test","Texto de prueba"));
        check(m.genre,UI("General","Acción"));
        check(m.developer,"Rare");
        check(m.release_us,"1997-08-25");
    }
    f=fopen("sd/menu/n64ever/gameconfigs/ZZZE.meta.ini","w");
    assert(f); fputs("[meta]\ndescription_en=Homebrew\n",f); assert(!fclose(f));
    assert(!game_metadata_get("sd","ZZZE",&m));
    ui_spanish=false;
    assert(game_metadata_get("sd","ZZZE",&m));
    check(m.description,"Homebrew");
    assert(!m.genre && !m.title);
    printf("Verified %d English and %d Spanish records, all dates, genres, developer fields, partial overrides and missing/malformed record fallback.\n", GAME_DB_COUNT,GAME_DB_COUNT);
}
