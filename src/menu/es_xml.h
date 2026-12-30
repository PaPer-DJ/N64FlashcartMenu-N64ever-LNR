#ifndef LNR_ES_XML_H
#define LNR_ES_XML_H
/* Streaming subset of EmulationStation gameList. Unknown elements, DTDs and
 * external resources never trigger reads. The directory index uses only basenames for metadata. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
typedef struct {
    char path[300],name[128],desc[3072],year[16],studio[84],genre[64],players[24],
         image[320],wheel[320],publisher[84];
} es_game_t;
typedef struct {
    es_game_t game;
    char tag[64],entity[16],*dest;
    int space,n,entities,brackets;
    uint32_t cursor,tag_at,game_at;
    bool paths_only;
    bool inside,tagging,cdata,comment,found,overflow;
} es_xml_t;

static void es_put(es_xml_t *x,unsigned char c) {
    if(!x->dest) return;
    if(c<=32) {
        if(x->space==x->brackets || x->dest[-1]==' ') return;
        c=' ';
    }
    if(x->space<2) { x->overflow=true; return; }
    *x->dest++=c; *x->dest=0; x->space--;
}
static void es_entity(es_xml_t *x) {
    char *e=x->entity;
    e[x->entities]=0;
    int v=0;
    if(!strcmp(e,"&amp")) v='&';
    else if(!strcmp(e,"&apos")) v=39;
    else if(!strcmp(e,"&quot")) v=34;
    else if(!strcmp(e,"&lt")) v='<';
    else if(!strcmp(e,"&gt")) v='>';
    else if(e[1]=='#') {
        bool hex=e[2]=='x' || e[2]=='X';
        unsigned long c=strtoul(e+(hex?3:2),NULL,hex?16:10);
        if(c<=65535 && !(c>=0xd800 && c<=0xdfff)) v=c;
    }
    if(!v) v='?';
    if(v>=2048) es_put(x,224|(v>>12));
    if(v>=128) es_put(x,(v<2048?192:128)|((v>>6)&63));
    es_put(x,v<128?v:(128|(v&63)));
    x->entities=0;
}
/* Revalidate the targeted record after seeking. Never use a path from
 * the XML to open a ROM or to search outside the selected folder. */
static bool es_matches(const char *path,const char *rom) {
    const char *base=path;
    for(const char *s=path;*s;s++)if(*s=='/' || *s=='\\')base=s+1;
    if(!strcasecmp(base,rom))return true;
    const char *d=strrchr(base,'.'),*r=strrchr(rom,'.');
    return d && d!=base && r && (d-base)==(r-rom) &&
           (!strcasecmp(d,".zip") || !strcasecmp(d,".7z")) &&
           !strncasecmp(base,rom,d-base);
}
static void es_tag(es_xml_t *x,const char *rom) {
    char *t=x->tag;
    t[x->n]=0;
    bool empty=x->n && t[x->n-1]=='/';
    t[strcspn(t," \t\r\n")]=0;
    if(x->dest) {
        if(x->space<x->brackets && x->dest[-1]==' ') x->dest[-1]=0;
        if(x->overflow && (x->brackets==sizeof(x->game.path) || x->brackets==sizeof(x->game.image))) {
            *(x->dest-(x->brackets-x->space))=0;
        }
    }
    x->dest=NULL; x->entities=x->brackets=0; x->overflow=false;
    if(empty) return;
    if(!strcmp(t,"game")) {
        x->game_at=x->tag_at;
        if(x->paths_only)x->game.path[0]=0;
        else memset(&x->game,0,sizeof(x->game));
        x->inside=true;
    } else if(x->inside && !strcmp(t,"/game")) {
        const char *path=x->game.path;
        if(!strncmp(path,"./",2) || !strncmp(path,".\\",2)) path+=2;
        x->found=!rom || (*path && !strchr(path,'/') && !strchr(path,'\\') && !strcasecmp(path,rom));
        x->inside=false;
    } else if(x->inside) {
#define ES_FIELD(tag,f) if(!strcmp(t,tag)) { x->dest=x->game.f; x->space=x->brackets=sizeof(x->game.f); *x->dest=0; return; }
        ES_FIELD("path",path)
        if(x->paths_only)return;
        ES_FIELD("name",name) ES_FIELD("desc",desc)
        ES_FIELD("releasedate",year) ES_FIELD("developer",studio) ES_FIELD("publisher",publisher)
        ES_FIELD("genre",genre) ES_FIELD("players",players)
        ES_FIELD("image",image) ES_FIELD("marquee",wheel)
#undef ES_FIELD
    }
}
static size_t es_feed(es_xml_t *x,const unsigned char *data,size_t bytes,const char *rom) {
    size_t i=0;
    for(;i<bytes && !x->found;i++) {
        /* During indexing, do not visit the description, artwork paths
         * or other payload one byte at a time. Leave XML lexical states
         * alone so path entities, comments and CDATA still span blocks. */
        if(x->paths_only && !x->dest && !x->comment && !x->cdata && !x->tagging) {
            const unsigned char *tag=memchr(data+i,'<',bytes-i);
            if(!tag) { i=bytes;break; }
            i=(size_t)(tag-data);
            if(bytes-i>=2 && tag[1]!='g' && tag[1]!='p' && tag[1]!='!' &&
               (tag[1]!='/' || (bytes-i>=3 && tag[2]!='g'))) {
                continue;
            }
        }
        unsigned char c=data[i];
        if(x->comment) {
            if(c=='>' && x->n>=2) x->comment=false;
            x->n=c=='-' && x->n<2 ? x->n+1 : c=='-'?2:0;
        } else if(x->cdata) {
            if(c=='>' && x->n==2) { x->cdata=false; x->n=0; continue; }
            if(c==']' && x->n<2) { x->n++; continue; }
            while(x->n>0) { es_put(x,']'); x->n--; }
            es_put(x,c);
        } else if(x->tagging) {
            if(c=='>') { es_tag(x,rom); x->tagging=false; }
            else if(x->n<63) {
                x->tag[x->n++]=c;
                if(x->n==8 && !memcmp(x->tag,"![CDATA[",8)) { x->cdata=true; x->tagging=false; x->n=0; }
                if(x->n==3 && !memcmp(x->tag,"!--",3)) { x->comment=true; x->tagging=false; x->n=0; }
            }
        } else if(c=='<') { x->tag_at=x->cursor+i; x->n=0; x->tagging=true; }
        else if(x->dest) {
            if(x->entities && c==';') es_entity(x);
            else if((x->entities || c=='&') && x->entities<15) x->entity[x->entities++]=c;
            else { x->entities=0; es_put(x,c); }
        }
    }
    x->cursor+=i;
    return i;
}
static const char *es_relative(const char *p) {
    if(!strncmp(p,"./",2)) p+=2;
    if(strncasecmp(p,"media/",6) || strchr(p,':') || strchr(p,'\\') || strstr(p,"../") || strstr(p,"/..")) return NULL;
    return p;
}
#endif
