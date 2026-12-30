#ifndef LNR_GRID_CELLS_H
#define LNR_GRID_CELLS_H
#include <stdint.h>
/* compute_flow uses exactly two geometries per layout. Cache their sizes
 * once and retain the actual orientation until the next layout pass, even
 * if metadata resolves while drawing. The signed x range is -16384..16383. */
typedef struct { int16_t x:15; uint16_t portrait:1; } grid_cell_t;
typedef struct { uint8_t w,h; } grid_size_t;
_Static_assert(sizeof(grid_cell_t)==2,"cell storage");
static grid_cell_t grid_pos[FAVORITES_COUNT];
static grid_size_t grid_sizes[2];
static inline int cell_w(int i) { return grid_sizes[grid_pos[i].portrait].w; }
static inline int cell_h(int i) { return grid_sizes[grid_pos[i].portrait].h; }
#endif
