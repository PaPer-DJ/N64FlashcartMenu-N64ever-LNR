#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include "ui_components/constants.h"
static int scroll_row, fav_count, total_rows, grid_tab, pitch;
static int row_of[2048],xof[2048],wof[2048],hof[2048],row_first[2048],row_h[2048];
static bool grid_sq=true,grid_large,grid_caption_favs;
static int caption_box_h(int n){return n*pitch+2;}
static int orientation;
static bool fav_is_portrait(int i){return orientation==1 || (orientation==2 && (i+grid_tab)%3==0);}
#include "grid.inc"
int main(void) {
    int tests=0;
    for(int shape=0;shape<2;shape++) for(orientation=0;orientation<3;orientation++)
    for(grid_tab=0;grid_tab<=8;++grid_tab) for(int enabled=0;enabled<=1;++enabled) {
        grid_sq=shape; grid_caption_favs=enabled; fav_count=grid_tab?1024:2048;
        assert(grid_captions_on()==enabled);
        for (pitch=14;pitch<=22;++pitch) {
            compute_flow();
            assert(total_rows==(fav_count+4)/5);
            for (int i=0;i<fav_count;i++){
                assert(row_of[i]==i/5 && xof[i]>=GRID_X0 && xof[i]+wof[i]<=GRID_X1);
                assert(wof[i]==104);
                int expect=grid_sq ? (enabled?109:104) : fav_is_portrait(i)?109:74+(enabled?pitch+2:0);
                assert(hof[i]==expect);
            }
            for(scroll_row=0;scroll_row<total_rows;++scroll_row) {
                int n=total_rows-scroll_row;
                int rows=visible_last_row()-scroll_row+1;
                if (grid_sq || orientation) assert(rows==(n<3?n:3));
                else assert(rows>=(n<3?n:3));
                tests++;
            }
        }
    }
    grid_large=true; grid_sq=false; grid_caption_favs=false;
    orientation=1; fav_count=15;scroll_row=0;compute_flow();
    assert(wof[0]==104 && hof[0]==145 && visible_last_row()==1);
    printf("Small square + box, JP, horizontal and mixed OK: %d scroll positions, 9 tabs, labels on/off, 14..22 px. 5x3 for JP and squares. Large JP unchanged.\n",tests);
}
