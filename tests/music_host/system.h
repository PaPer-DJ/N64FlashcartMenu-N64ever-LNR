#pragma once
#include <sys/stat.h>
typedef struct {
    void *(*open)(char*,int);
    int (*read)(void*,uint8_t*,int);
    int (*lseek)(void*,int,int);
    int (*close)(void*);
    int (*fstat)(void*,struct stat*);
} filesystem_t;
static filesystem_t *mounted_fs;
static void *cookie;
static bool expanded;
static bool is_memory_expanded(void) {return expanded;}
static int attach_filesystem(const char *prefix, filesystem_t *fs) {
    assert(!mounted_fs && !strcmp(prefix,"lnrmusic:/"));
    mounted_fs=fs; return 0;
}
typedef struct {int unused;} wav64_loadparms_t;
