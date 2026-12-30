/* This file runs inside native_art21.c against libdragon's FatFs. */
static unsigned scan(const char *dir,int flags) {
    es_reset_sources(flags);
    ready=false; unsigned before=reads;
    es_discover(dir);assert(reads==before && !walk);
    ready=true;
    int frames=0;
    while(es_options&ES_PENDING) {
        es_discover(dir);
        assert(++frames<3000);
    }
    assert(!walk && !live_dirs);
    return es_options;
}
static void verify_src(const char *dir,const char *rom,unsigned pref,const char *want,int lane) {
    flushes=0;
    unsigned old=dir_calls;
    file_calls=0; last_art[0]=0;
    if(lane==2)es_begin(dir,rom,pref,true,&workspace);
    else es_preview_begin(dir,rom,pref,&workspace,lane);
    int ticks=0;
    const es_view_t *v;
    do {v=es_step(); assert(++ticks<1000 && v);} while(v->busy);
    if((v->art.buffer!=NULL)!=(want!=NULL))fprintf(stderr,"FAILED %s/%s prev=%u want=%s last=%s mask=%x calls=%d lane=%d\n",dir,rom,pref,want?want:"null",last_art,es_options,file_calls,lane);
    assert((v->art.buffer!=NULL)==(want!=NULL));
    if(want) { assert(strstr(last_art,want));draw(v->art); }
    es_cancel();
    assert(!handles && !live_dirs && old==dir_calls);
}
static void sources22(const unsigned char *src,int n,int fmt) {
    const char *dir="sd:/06 - ROMS/NINTENDO-GAMEBOY";
    const char *rom="1942 (USA).gbc";
    const char *dirs[]={"/06 - ROMS","/06 - ROMS/NINTENDO-GAMEBOY",
        "/06 - ROMS/NINTENDO-GAMEBOY/MeDiA",
        "/06 - ROMS/NINTENDO-GAMEBOY/media/BoXeS",
        "/06 - ROMS/NINTENDO-GAMEBOY/media/images",
        "/06 - ROMS/NINTENDO-GAMEBOY/media/wheels"};
    for(unsigned i=0;i<sizeof dirs/sizeof *dirs;i++)assert(f_mkdir(dirs[i])==FR_OK);
    assert(f_chmod(dirs[2],AM_HID,AM_HID)==FR_OK);
    char file[512];
    put("/06 - ROMS/NINTENDO-GAMEBOY/media/images/Thumbs.db",src,16);
    put("/06 - ROMS/NINTENDO-GAMEBOY/media/images/.ghost.png",src,16);
    put("/06 - ROMS/NINTENDO-GAMEBOY/media/wheels/empty.png",src,0);
    put("/06 - ROMS/NINTENDO-GAMEBOY/media/boxes/1942 (USA).LNRA",src,n);
    int flags=ES_ROMS|ES_MEDIA;
    assert(scan(dir,flags)==(1<<EMU_ART_FRONT));
    assert(f_unlink("/06 - ROMS/NINTENDO-GAMEBOY/media/images/Thumbs.db")==FR_OK);
    assert(f_unlink("/06 - ROMS/NINTENDO-GAMEBOY/media/images/.ghost.png")==FR_OK);
    assert(f_unlink("/06 - ROMS/NINTENDO-GAMEBOY/media/wheels/empty.png")==FR_OK);
    assert(es_choice(EMU_ART_SHOT)==EMU_ART_FRONT && !es_choice(0));
    verify_src(dir,rom,EMU_ART_FRONT,"/boxes/1942 (USA).lnra",0); assert(file_calls==1);
    verify_src(dir,rom,EMU_ART_MIX,"/boxes/",1); assert(file_calls==1);
    verify_src(dir,rom,EMU_ART_FRONT,"/boxes/",2); assert(file_calls==2);
    for(int i=0;i<240;i++){
        snprintf(file,sizeof file,"%s/media/boxes/Extra %03d.lnra",dir+3,i);
        put(file,src,16);
    }
    for(int i=4;i<=5;i++){
        snprintf(file,sizeof file,"%s/1942 (USA).lnra",dirs[i]);put(file,src,n);
    }
    dir_calls=0;
    int actual=(1<<EMU_ART_FRONT)|(1<<EMU_ART_IMAGES)|(1<<EMU_ART_WHEEL);
    assert(scan(dir,flags)==actual);
    unsigned total=dir_calls;
    assert(total==7); /* four media entries (incl. EOF), one per child */
    for(int j=0;j<90;j++) {
        unsigned i=3+j%3;
        verify_src(dir,rom,i==3?EMU_ART_FRONT:i==4?EMU_ART_IMAGES:EMU_ART_WHEEL,
                   i==3?"/boxes/":i==4?"/images/":"/wheels/",j&1);
        assert(file_calls==1);
    }
    assert(dir_calls==total);
    printf("%s: boxes, images, wheels (+240 entries). %u f_readdir calls once. 90/90 matching previews at one fopen each, zero directory scans on changes.\n",fmt==FM_FAT32?"FAT32":"exFAT",total);
    const char *extras[]={"box2dfront","mix2","wheel","mix1","box3d","screenshot","screenshots","marquee","marquees",
                        "video","videos","videonormalized","Named_Boxarts","Named_Snaps","Named_Titles","Named_Logos"};
    const unsigned mods[]={1,2,3,5,6,7,7,8,8,0,0,0,1,7,EMU_ART_MARQUEE,EMU_ART_WHEEL};
    for(unsigned i=0;i<sizeof extras/sizeof *extras;i++){
        snprintf(file,sizeof file,"%s/media/%s",dir+3,extras[i]);
        assert(f_mkdir(file)==FR_OK);
        if(mods[i]) {
            snprintf(file,sizeof file,"%s/media/%s/B%u.lnra",dir+3,extras[i],i);
            put(file,src,n);
            actual|=1<<mods[i];
        } else {
            assert(scan(dir,flags)&ES_VIDEO);
            assert(f_unlink(file)==FR_OK);
        }
    }
    assert(scan(dir,flags)==actual);
    for(unsigned i=0;i<sizeof extras/sizeof *extras;i++) if(mods[i]) {
        snprintf(file,sizeof file,"B%u.gb",i);
        verify_src(dir,file,mods[i],extras[i],i%3);
    }
    put("/06 - ROMS/NINTENDO-GAMEBOY/media/1942 (USA).lnra",src,n);
    assert(scan(dir,flags)==ES_IMAGES);
    verify_src(dir,rom,EMU_ART_DIRECT,"/media/1942",0);
    verify_src(dir,rom,EMU_ART_WHEEL,"/wheels/",1);
    const char *roots[]={"/gg","/thumbnails","/thumbnails/gg","/RetroArch","/RetroArch/thumbnails","/RetroArch/thumbnails/gg"};
    for(unsigned i=0;i<sizeof roots/sizeof *roots;i++)assert(f_mkdir(roots[i])==FR_OK);
    const char *paths[]={"/gg/Named_Boxarts","/thumbnails/gg/Named_Snaps","/RetroArch/thumbnails/gg/Named_Titles","/gg/Named_Logos"};
    const unsigned ml[]={1,7,EMU_ART_MARQUEE,EMU_ART_WHEEL};
    flags=ES_ROMS; actual=0;
    for(int i=0;i<4;i++){
        assert(f_mkdir(paths[i])==FR_OK);
        if(i==0||i==3)flags|=es_sibling(strrchr(paths[i],'/')+1);
        actual|=1<<ml[i];
        snprintf(file,sizeof file,"%s/A _ B (USA).LNRA",paths[i]);
        put(file,src,n);
    }
    assert(scan("sd:/gg",flags)==actual);
    for(int i=0;i<4;i++) {
        verify_src("sd:/gg","A & B (USA).gg",ml[i],paths[i],i%3);
        assert(file_calls==1+(i%3==2));
    }
    /* Coexisting native and Libretro names must only add two choices.
     * Exact matches in wheel/marquee win per ROM. Other ROMs still pick
     * up a corresponding Libretro image in previews and on the card. */
    assert(f_mkdir("/pad")==FR_OK && f_mkdir("/pad/named_logos")==FR_OK &&
           f_mkdir("/pad/NAMED_TITLES")==FR_OK);
    put("/pad/named_logos/Other.lnra",src,n);
    put("/pad/NAMED_TITLES/Other.lnra",src,n);
    flags=ES_ROMS|es_sibling("named_logos")|es_sibling("NAMED_TITLES");
    actual=(1<<EMU_ART_WHEEL)|(1<<EMU_ART_MARQUEE);
    assert(scan("sd:/pad",flags)==actual);
    verify_src("sd:/pad","Other.gb",EMU_ART_WHEEL,"/Named_Logos/",0);assert(file_calls==1);
    verify_src("sd:/pad","Other.gb",EMU_ART_MARQUEE,"/Named_Titles/",1);assert(file_calls==1);
    assert(f_mkdir("/pad/media")==FR_OK && f_mkdir("/pad/media/wheel")==FR_OK &&
           f_mkdir("/pad/media/marquees")==FR_OK);
    put("/pad/media/wheel/Both.lnra",src,n);
    put("/pad/media/marquees/Both.lnra",src,n);
    put("/pad/named_logos/Both.lnra",src,n);
    put("/pad/NAMED_TITLES/Both.lnra",src,n);
    assert(scan("sd:/pad",flags|ES_MEDIA)==actual);
    for(int lane=0;lane<=2;lane++){
        verify_src("sd:/pad","Both.gb",EMU_ART_WHEEL,"/wheel/",lane);assert(file_calls==1+(lane==2));
        verify_src("sd:/pad","Both.gb",EMU_ART_MARQUEE,"/marquees/",lane);assert(file_calls==1+(lane==2));
        verify_src("sd:/pad","Other.gb",EMU_ART_WHEEL,"/Named_Logos/",lane);
        verify_src("sd:/pad","Other.gb",EMU_ART_MARQUEE,"/Named_Titles/",lane);
    }
    puts("Named_Logos -> Wheel, Named_Titles -> Marquee: single choices, mixed paths, priority, per-ROM fallback, previews & card OK.");
    assert(!es_sibling("Named_Other") && es_sibling("named_titles")==4);
    assert(scan("sd:/06 - ROMS",ES_ROMS)==0);
    verify_src("sd:/06 - ROMS",rom,1,NULL,0); assert(!file_calls);
    es_reset_sources(ES_MEDIA|ES_ROMS);ready=true;
    es_discover(dir);assert(walk);es_reset_sources(0);
    assert(!live_dirs && !walk);
    es_reset_sources(ES_MEDIA|ES_ROMS);
    assert(load(dir,rom,1).buffer);
    while(es_options&ES_PENDING)es_discover(dir);
    assert(!walk && !live_dirs);
    es_reset_sources(0);
    assert(!walk && !live_dirs && !handles);
    puts("Empty, hidden, mixed case, videos (detection only), aliases, Libretro local/SD/RetroArch, &, modes, card, cancellation and reset OK.");
}
