/* Only the SC64 session module writes these paths. Work on one exact game
 * and feature at a time, before building sector maps. FatFs f_rename never
 * replaces a destination. Move within this volume, without copying 8 MiB
 * per slot. If interrupted, the private staging directory is retried on
 * the next launch. Never publish a partial set as the new active directory. */
static int lnr_dir_status(const char *p) {
    FILINFO f;
    int r=f_stat(p,&f);
    if(r==FR_NO_FILE || r==FR_NO_PATH)return 0;
    return r==FR_OK && (f.fattrib&AM_DIR) ? 1 : -1;
}

static int lnr_entry(const char *ext,bool pak) {
    if(pak)return !strcasecmp(ext,".pak") ? 0 : !strcasecmp(ext,".txt") ? 1 : -1;
    if(!strcasecmp(ext,".stx"))return 256;
    if(!strcasecmp(ext,".stash"))return 257;
    if(strncasecmp(ext,".st",3))return -1;
    const char *q=ext+3;
    if(!*q || (*q=='0' && q[1]))return -1;
    unsigned n=0;
    while(*q) {
        if(*q<'0' || *q>'9')return -1;
        n=n*10+(*q++-'0');
        if(n>=256)return -1;
    }
    return (int)n;
}

static bool lnr_prepare_dir(const char *final,uint64_t id,bool pak) {
    const char *root=pak ? LNR_PAKS : LNR_STATES;
    const char *old=pak ? OLD_PAKS : OLD_STATES;
    char key[17],stage[64];
    snprintf(key,sizeof(key),"%08lX%08lX",(unsigned long)(id>>32),(unsigned long)(uint32_t)id);
    snprintf(stage,sizeof(stage),"%s/~%s.tmp",root,key);
    int dst=lnr_dir_status(final),tmp=lnr_dir_status(stage);
    if(dst<0 || tmp<0 || (dst && tmp))return false;
    bool entries[258]={0},seen=false;
    DIR dir;
    int r=f_opendir(&dir,old);
    if(r==FR_OK) {
        FILINFO f;
        while((r=f_readdir(&dir,&f))==FR_OK && f.fname[0]) {
            if(strncasecmp(f.fname,key,16))continue;
            int k=lnr_entry(f.fname+16,pak);
            if(k<0)continue;
            if((f.fattrib&AM_DIR) || entries[k] || dst) {
                f_closedir(&dir);
                return false;
            }
            seen=entries[k]=true;
        }
        if(f_closedir(&dir)!=FR_OK || r!=FR_OK)return false;
    } else if(r!=FR_NO_FILE && r!=FR_NO_PATH)return false;
    if(dst)return true;
    if(!tmp) {
        int exists=lnr_dir_status(root);
        if(exists<0 || (!exists && f_mkdir(root)!=FR_OK))return false;
        if(!seen)return f_mkdir(final)==FR_OK;
        if(f_mkdir(stage)!=FR_OK)return false;
    }
    for(unsigned i=0;i<258;i++)if(entries[i]) {
        char file[28],from[96],to[96];
        if(pak || i>=256)
            snprintf(file,sizeof(file),"%s.%s",key,pak?(i?"txt":"pak"):(i==256?"stx":"stash"));
        else snprintf(file,sizeof(file),"%s.st%u",key,i);
        snprintf(from,sizeof(from),"%s/%s",old,file);
        snprintf(to,sizeof(to),"%s/%s",stage,file);
        if(f_rename(from,to)!=FR_OK)return false;
    }
    return f_rename(stage,final)==FR_OK;
}

static path_t *lnr_game_dir(menu_t *menu,bool pak) {
    char dir[LNR_DIR_CAP];
    uint64_t id=menu->load.rom_info.check_code;
    lnr_path(dir,pak ? LNR_PAKS : LNR_STATES,menu->load.rom_info.title,id);
    if(!id || !lnr_prepare_dir(dir,id,pak))return NULL;
    return path_init(menu->storage_prefix,dir);
}
