/* Drive the same FAT fast path, card and list lifecycle as the cartridge. */
static int open_card25(const char *dir,entry_t *items,int n) {
    es_begin(dir,items[n/2].name,0,true,&workspace);
    const es_view_t *view=NULL;
    int steps=0;
    do {view=es_step();assert(view && ++steps<10000);}while(view->busy);
    assert(view->name && *view->name && !catalog.fp && !handles);
    es_cancel();
    return steps;
}
static void catalog25(int fmt,const char *xml,const char *names) {
    FATFS fs;disk=calloc(SECTORS,512);
    BYTE buf[8192];
    MKFS_PARM opts={.fmt=fmt|FM_SFD,.au_size=fmt==FM_FAT32?512:4096};
    assert(f_mkfs("0:",&opts,buf,sizeof buf)==FR_OK && f_mount(&fs,"0:",1)==FR_OK);
    assert(f_mkdir("/menu")==FR_OK && f_mkdir("/menu/cache")==FR_OK);
    assert(f_mkdir("/NES")==FR_OK && f_mkdir("/SNES")==FR_OK);
    FILE *f=fopen(xml,"rb");assert(f && !fseek(f,0,SEEK_END));
    int len=ftell(f);assert(len>16384 && len<24000000);rewind(f);
    unsigned char *data=malloc(len+16);assert(data && fread(data,1,len,f)==(unsigned)len);fclose(f);
    put("/NES/gamelist.xml",data,len);
    f=fopen(names,"rb");int n;
    assert(f && fscanf(f,"%d\n",&n)==1 && n>3);
    entry_t *list=calloc(n,sizeof *list);
    for(int i=0;i<n;i++) {
        char s[400];assert(fgets(s,sizeof s,f));s[strcspn(s,"\r\n")]=0;
        list[i]=(entry_t){.type=ENTRY_TYPE_EMULATOR,.name=strdup(s)};
        if(i)assert(strcasecmp(list[i-1].name,s)<0);
    }
    fclose(f);
    entry_t snes={.name="Viaje (USA).smc",.type=ENTRY_TYPE_EMULATOR};
    char second[]="<gameList><game><path>./Viaje (USA).7z</path><name>SNES</name></game></gameList>";
    put("/SNES/gamelist.xml",(unsigned char*)second,strlen(second));
    for(ram=4;ram<=8;ram+=4) {
        es_catalog_clear();index_bytes=index_reads=0;ready=true;
        es_catalog_bind(list,n);
        int cold=open_card25("sd:/NES",list,n);
        assert(index_bytes==(unsigned)len && cold>1);
        for(int i=0;i<n;i++)assert(list[i].index && !(list[i].index&REF_AMBIG));
        size_t cold_reads=index_reads;
        /* Real FAT reads after closing the menu and discarding all RAM.
         * Warm visits must not rewrite the card or scan the full XML. */
        char path[80],tmpname[80];
        snprintf(path,sizeof path,INDEX_ROOT "/%08X.lni",catalog.folder);
        snprintf(tmpname,sizeof tmpname,INDEX_ROOT "/%08X.tmp",catalog.folder);
        FILINFO info={0};
        unsigned size=24+n*4;
        assert(f_stat(path,&info)==FR_OK && info.fsize==size && f_stat(tmpname,&info)==FR_NO_FILE);
        unsigned writes=disk_writes;
        es_catalog_bind(NULL,0);es_catalog_clear();
        assert(f_mount(NULL,"0:",0)==FR_OK && f_mount(&fs,"0:",1)==FR_OK);
        size_t scan=index_bytes;cache_bytes=0;
        es_catalog_bind(list,n);
        assert(open_card25("sd:/NES",list,n)==1 && index_bytes==scan && cache_bytes==size);
        assert(writes==disk_writes);
        for(int i=0;i<n;i++)assert(list[i].index && !(list[i].index&REF_AMBIG));
        for(int k=0;k<8;k++) {
            es_catalog_bind(list,n);assert(open_card25("sd:/NES",list,n)==1);
            assert(index_bytes==scan && cache_bytes==size && disk_writes==writes);
        }
        printf("%s %d MiB: restart, %u index bytes, 0 XML scan bytes, 0 writes. RAM x8: no further cache reads.\n",
            fmt==FM_FAT32?"FAT32":"exFAT",ram,size);
        /* Damaged payload and truncated file must both rebuild. */
        unsigned char *saved=malloc(size);
        FIL cf;UINT got;
        assert(saved && f_open(&cf,path,FA_READ)==FR_OK && f_read(&cf,saved,size,&got)==FR_OK &&
            got==size && f_close(&cf)==FR_OK);
        saved[18]^=17;
        for(int k=0;k<2;k++){
            es_catalog_bind(NULL,0);es_catalog_clear();
            put(path,saved,k?size-3:size);scan=index_bytes;
            es_catalog_bind(list,n);open_card25("sd:/NES",list,n);
            assert(index_bytes-scan==len && f_stat(path,&info)==FR_OK && info.fsize==size);
        }
        free(saved);
        /* A short write or a write-protected card cannot disable the
         * in-memory index, or the user's source file. */
        assert(f_unlink(path)==FR_OK);
        for(int failure=1;failure<=2;failure++) {
            es_catalog_bind(NULL,0);es_catalog_clear();
            cache_failure=failure;scan=index_bytes;
            es_catalog_bind(list,n);open_card25("sd:/NES",list,n);
            cache_failure=0;
            assert(index_bytes-scan==len && f_stat(path,&info)==FR_NO_FILE && f_stat(tmpname,&info)==FR_NO_FILE);
            es_catalog_bind(list,n);open_card25("sd:/NES",list,n);
            assert(index_bytes-scan==len);
        }
        assert(f_open(&cf,"/NES/gamelist.xml",FA_READ)==FR_OK && f_size(&cf)==(unsigned)len);
        for(int k=0;k<len;){
            unsigned chunk=len-k>sizeof(buf)?sizeof(buf):len-k;
            assert(f_read(&cf,buf,chunk,&got)==FR_OK && got==chunk && !memcmp(data+k,buf,chunk));
            k+=chunk;
        }
        assert(f_close(&cf)==FR_OK);
        es_catalog_bind(NULL,0);es_catalog_clear();
        es_catalog_bind(list,n);open_card25("sd:/NES",list,n);
        /* Leave length, ROMs and FAT timestamp unchanged, shift the
         * record by one byte and require a correct automatic recovery. */
        const char *eq="<gameList><game><path>./Viaje (USA).7z</path><name>Test</name></game></gameList> ";
        char delta[160];snprintf(delta,sizeof delta," %.*s",(int)strlen(eq)-1,eq);
        put("/SNES/gamelist.xml",(const unsigned char*)eq,strlen(eq));
        es_catalog_bind(&snes,1);open_card25("sd:/SNES",&snes,1);
        put("/SNES/gamelist.xml",(const unsigned char*)delta,strlen(delta));
        es_catalog_clear();scan=index_bytes;
        es_catalog_bind(&snes,1);open_card25("sd:/SNES",&snes,1);
        assert(index_bytes-scan==strlen(delta) && catalog.bypass);
        es_catalog_bind(NULL,0);
        puts("Re-index on changed path at cached offset with same stamp and file length OK.");
        puts("Rebuild on checksum or length mismatch, space exhaustion and read-only fallback, untouched XML OK.");


        es_catalog_bind(NULL,0);
        es_catalog_bind(&snes,1);open_card25("sd:/SNES",&snes,1);
        es_catalog_bind(NULL,0);
        for(int k=0;k<8;k++) {
            size_t before=index_bytes;
            es_catalog_bind(list,n);
            int hot=open_card25("sd:/NES",list,n);
            assert(hot==1 && index_bytes==before);
            es_catalog_bind(NULL,0);
            es_catalog_bind(&snes,1);open_card25("sd:/SNES",&snes,1);
            assert(index_bytes==before);
            es_catalog_bind(NULL,0);
        }
        printf("%s %d MiB: NES %d ROMs, first index %d bytes in %zu block reads (%d simulated ticks). NES/SNES x8: 0 extra scan bytes. Warm card 1 step.\n",
            fmt==FM_FAT32?"FAT32":"exFAT",ram,n,len,cold_reads,cold);
        size_t before=index_bytes;
        FILINFO stamp={0};stamp.fdate=(46<<9)|(12<<5)|29;stamp.ftime=(ram<<11);
        assert(f_utime("/NES/gamelist.xml",&stamp)==FR_OK);
        es_catalog_bind(list,n);
        assert(!es_catalog_idle("sd:/NES"));es_catalog_pause();
        assert(!catalog.fp && !catalog.block && catalog.parse);
        open_card25("sd:/NES",list,n);
        assert(index_bytes-before==(unsigned)len);es_catalog_bind(NULL,0);
        before=index_bytes;
        char *old=list[n-1].name;list[n-1].name="~~~~ changed.nes";
        es_catalog_bind(list,n);open_card25("sd:/NES",list,n);
        assert(!list[n-1].index && index_bytes-before==(unsigned)len);
        list[n-1].name=old;es_catalog_bind(NULL,0);
        file_calls=0;
        es_catalog_bind(list,n);assert(!es_catalog_idle("sd:/NES") || catalog.complete);
        es_catalog_bind(NULL,0);assert(!catalog.fp);
        es_catalog_clear();
        es_catalog_clear(); es_catalog_bind(NULL,0);
        int cap=ram==4?6:12;
        char sub[80],name[128];
        for(int i=0;i<=cap;i++){
            snprintf(sub,sizeof sub,"sd:/D%02d%d",i,ram);
            assert(f_mkdir(sub+3)==FR_OK);
            snprintf(name,sizeof name,"%s/gamelist.xml",sub+3);
            put(name,(unsigned char*)second,strlen(second));
            es_catalog_bind(&snes,1);open_card25(sub,&snes,1);
            int count=0;for(int z=0;z<RECENT_MAX;z++)if(recent_xml[z])count++;
            assert(count==(i>=cap?cap:i+1));
        }
        scan=index_bytes;cache_bytes=0;
        for(int i=1;i<=cap;i++){
            snprintf(sub,sizeof sub,"sd:/D%02d%d",i,ram);
            es_catalog_bind(&snes,1);open_card25(sub,&snes,1);
        }
        assert(index_bytes==scan && !cache_bytes);
        snprintf(sub,sizeof sub,"sd:/D00%d",ram);
        es_catalog_bind(&snes,1);open_card25(sub,&snes,1);
        assert(index_bytes==scan && cache_bytes==28);
        es_catalog_bind(NULL,0);es_catalog_clear();
        /* Artificially large catalogs exercise the total memory cap. */
        for(int i=0;i<32;i++) {
            catalog.count=2421+(i%3)*350;
            catalog_copy_t *c=copy_space();assert(c);
            c->key=i;c->count=catalog.count;
            remember_xml(c);
            unsigned total=0;
            for(int j=0;j<RECENT_MAX;j++)if(recent_xml[j])total+=24+recent_xml[j]->count*4;
            assert(total<=(ram==4?32768:65536));
        }
        es_catalog_bind(NULL,0);
        printf("%d RAM hits across %d folders, then SD restore of evicted folder, total budget enforced.\n",cap,cap);

        puts("Date and ROM set invalidate index. Mid-scan pause, resume, cancellation and release OK.");
    }
    for(int i=0;i<n;i++)free(list[i].name);
    free(list);free(data);
    assert(!handles && f_mount(NULL,"0:",0)==FR_OK);
    free(disk);
}
