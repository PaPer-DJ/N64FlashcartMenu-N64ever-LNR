#ifndef LNR_DISK_SWAP_H
#define LNR_DISK_SWAP_H
#include <stdbool.h>
#include <string.h>
#include <strings.h>
/* Rolling into a random .ndd in the directory can write a different title.
 * Only accept explicit, directionally supported pairs (n64brew 17_64dd). */
static inline bool dd_artist(const char *id) {
    return !memcmp(id,"DMPJ",4)||!memcmp(id,"DMTJ",4)||!memcmp(id,"DMGJ",4)||!memcmp(id,"DMBJ",4);
}
static inline bool dd_pair(const char *from,const char *to) {
    return (dd_artist(from) && (dd_artist(to)||!memcmp(to,"EFZJ",4))) ||
           (!memcmp(from,"DKKJ",4) && (!memcmp(to,"DKKJ",4)||!memcmp(to,"DKDJ",4))) ||
           (!memcmp(from,"DSCJ",4) && !memcmp(to,"DMPJ",4));
}
static inline bool dd_name(const char *name) {
    size_t n=strlen(name);
    return n>4 && n<=255 && *name!='.' && !strpbrk(name,"/\\:*?\"<>|") && !strcasecmp(name+n-4,".ndd");
}
#endif
