#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static int sel_fav;
static int16_t fav_indices[2048],prev[2048];
#include "move.inc"
int main(void) {
    srand(64);
    int trials=0;
    for(int slots=1024;slots<=2048;slots+=1024) {
        for(int i=0;i<slots;i++) prev[i]=fav_indices[i]=(slots==1024?i*2:i);
        for(int loop=0;loop<1000;loop++) {
            int from=sel_fav=rand()%slots;
            for(int step=0;step<40;step++){
                int dest=rand()%slots;
                preview_move(dest);
                assert(sel_fav==dest&&fav_indices[sel_fav]==prev[from]);
            }
            preview_move(from);
            assert(!memcmp(prev,fav_indices,slots*sizeof(*prev)));
            trials++;
        }
    }
    printf("Preview cancel OK: %d trials of 40 moves with 1024 sparse and 2048 occupied slots. Original order restored.\n",trials);
}
