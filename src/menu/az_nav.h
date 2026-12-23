#ifndef LNR_AZ_NAV_H
#define LNR_AZ_NAV_H
#include <stdint.h>
#include <stdbool.h>
/* Index keys are displayed positions + 1. Zero is a missing group.
 * No names, pointers or allocations survive a view transition. */
typedef struct { int first[37]; bool ready; } az_index_t;
static inline char first_initial(const char *nm) {
    for(const char *p=nm;p && *p;p++){
        char c=*p;
        if(c>='a' && c<='z')return (char)(c-32);
        if((c>='A' && c<='Z') || (c>='0' && c<='9'))return c;
    }
    return '#';
}
static inline int az_order(char c) {
    if(c>='0' && c<='9')return c-'0';
    if(c>='A' && c<='Z')return c-'A'+10;
    return 36;
}
static inline void az_record(az_index_t *index,char c,int pos) {
    int k=az_order(c);
    if(!index->first[k]) index->first[k]=pos+1;
}
static inline int az_target(const az_index_t *index,char c,int pos,int dir) {
    for(int k=az_order(c)+dir;(unsigned)k<37u;k+=dir)
        if(index->first[k])return index->first[k]-1;
    return pos;
}
/* Only a successful C-left/right letter jump arms the quiet interval.
 * Cached pixels can be shown at once. Unsigned subtraction tolerates wrap. */
static inline bool az_wait(char letter,int target,int selected,uint32_t now,uint32_t last) {
    return letter && target==selected && (uint32_t)(now-last)<500u;
}
#endif
