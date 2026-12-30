#pragma once
#define FR_OK 0
#define AM_DIR 16
typedef struct { int n,depth; } DIR;
typedef struct { char fname[256]; int fattrib; unsigned fsize; } FILINFO;
int f_opendir(DIR *, const char *);
int f_readdir(DIR *, FILINFO *);
int f_closedir(DIR *);
