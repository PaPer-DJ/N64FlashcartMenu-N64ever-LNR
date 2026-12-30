#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include "ui_components/constants.h"
int ui_margin_x=16,ui_margin_y=12,ui_offset_x,ui_offset_y;
static int scroll_row, fav_count, total_rows, grid_tab, pitch;
#define FAVORITES_COUNT 2048
#include "grid_cells.h"
static int row_of[2048],row_first[2048],row_h[2048];
static bool grid_sq=true,grid_large,grid_caption_favs;
static int caption_box_h(int n){return n*pitch+2;}
static int orientation;
static bool fav_is_portrait(int i){return orientation==1 || (orientation==2 && (i+grid_tab)%3==0);}
#include "grid.inc"
int main(void) {
    int tests=0;
    int margins[][2]={{16,12},{32,24},{8,6},{17,17},{31,20},{22,21}};
    for(unsigned m=0;m<sizeof(margins)/sizeof(margins[0]);m++){
    ui_margin_x=margins[m][0]; ui_margin_y=margins[m][1];
    for(int corner=-1;corner<4;corner++){
    ui_offset_x=corner<0?0:corner&1?ui_margin_x:-ui_margin_x;
    ui_offset_y=corner<0?0:corner&2?ui_margin_y:-ui_margin_y;
    assert(GRID_X0>=0 && GRID_X1<=640 && GRID_Y0>=0 && GRID_Y1<=480);
    for(int shape=0;shape<2;shape++) for(orientation=0;orientation<3;orientation++)
    for(grid_tab=0;grid_tab<=8;++grid_tab) for(int enabled=0;enabled<=1;++enabled) {
        grid_sq=shape; grid_caption_favs=enabled; fav_count=grid_tab?1024:2048;
        assert(grid_captions_on()==enabled);
        for (pitch=14;pitch<=22;++pitch) {
            compute_flow();
            assert(total_rows==(fav_count+4)/5);
            for (int i=0;i<fav_count;i++){
                assert(row_of[i]==i/5 && grid_pos[i].x>=GRID_X0 && grid_pos[i].x+cell_w(i)<=GRID_X1);
                assert(cell_w(i)==104);
                int max=(GRID_Y1-GRID_Y0-2*G_GAP)/3;
                int expect=(grid_sq?104:fav_is_portrait(i)?112:74)+(enabled?pitch+2:0);
                if(expect>max) expect=max;
                assert(max>=104);
                assert(cell_h(i)==expect);
            }
            for(scroll_row=0;scroll_row<total_rows;++scroll_row) {
                int n=total_rows-scroll_row;
                int rows=visible_last_row()-scroll_row+1;
                assert(rows==(n<3?n:3));
                tests++;
            }
        }
    }
    }
    }
    ui_offset_x=ui_offset_y=0;
    ui_margin_x=32;ui_margin_y=24;grid_large=true; grid_sq=false; grid_caption_favs=false;
    orientation=1; fav_count=15;scroll_row=0;compute_flow();
    assert(cell_w(0)==104 && cell_h(0)==145 && visible_last_row()==1);
    printf("Small square + box, JP, horizontal and mixed OK: %d scroll positions, 9 tabs, labels on/off, 14..22 px. 5x3 for every small shape, 6 CRT sizes x 5 positions. Large JP unchanged.\n",tests);
}
