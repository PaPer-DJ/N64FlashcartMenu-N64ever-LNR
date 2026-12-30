/* Drive the real card reader and the incremental scanner in read-only mode. */
#define main texture_reference
#include "ci8_19.c"
#undef main
int main(int argc,char **argv) {
    assert(argc==3);
    FILE *f=fopen(argv[2],"rb"); assert(f);
    int n; assert(fscanf(f,"%d\n",&n)==1 && n>0);
    entry_t *list=calloc(n,sizeof *list);assert(list);
    for(int i=0;i<n;i++){
        char s[400];assert(fgets(s,sizeof s,f));s[strcspn(s,"\r\n")]=0;
        list[i]=(entry_t){.type=ENTRY_TYPE_EMULATOR,.name=strdup(s)};
        if(i)assert(strcasecmp(list[i-1].name,s)<0);
    }
    fclose(f);
    es_catalog_bind(list,n);
    es_catalog_idle(argv[1]);
    es_catalog_pause();
    int found=0,descs=0;
    for(int i=n-1;i>=0;i--){
        es_begin(argv[1],list[i].name,0,true,&workspace);
        const es_view_t *v;int calls=0;
        do{ v=es_step(); assert(++calls<100000); }while(v && v->busy);
        assert(v && !v->art.buffer && catalog.complete && !catalog.fp && !catalog.parse);
        if(v->name)found++;
        if(v->description && *v->description)descs++;
        printf("%d\t%d\t%s\t%s\n",i,!!v->name,v->name?v->name:"",v->description?v->description:"");
        es_cancel();
    }
    es_catalog_bind(NULL,0);
    for(int i=0;i<n;i++)free(list[i].name);
    free(list);
    fprintf(stderr,"%d ROMs, %d matches, %d descriptions. Card, pause, reopen, seek, release OK.\n",n,found,descs);
}
