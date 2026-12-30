#ifndef LNR_FF_SCRATCH_H
#define LNR_FF_SCRATCH_H
#include "ff_core.h"
#define FF_MAX_REC    12u                   /* task records of the game's kept from the RAM scan */

struct ff_view {
    uint32_t vi_control,vi_origin,vi_width,vi_scale,saved_sp;
    struct ff_map map;
    uint32_t task[16];
    fx yaw, pitch, pos[3];
    fx delta[4][4], out[4][4];
    uint8_t raw[64];
    uint32_t buf[2], cur, frames, cmd_seq, far_x, prev, line_off;
    fx zoom;                                /* the field of view: 1.0 = the game's */
    fx roll;                                /* the tilt about the view axis */
    uint32_t r_stick;                       /* the stick moved during the R hold (then R was not a tap) */
    uint32_t msg_frames;                    /* frames the screenshot's message still shows for */
    const char *msg;
    uint32_t spare;                         /* a colour buffer of our own in memory the frame never touches (0: none) */
    uint32_t cfg_base;                      /* the staged cfg on the cart, KSEG1: the PC's words live there */
    uint32_t data_src, data_len;            /* the microcode's data segment in RAM (the original, not a yield buffer) */
    uint32_t segtab_off;                    /* the family's segment table in DMEM */
    uint32_t segtab[16];                    /* as the state left it: put back after the data goes in */
    uint32_t seed_ok;                       /* DMEM is this task's (the RSP ran it last): the table above applies */
    uint32_t src_ram;                       /* the record came from RAM (its 16 words go to DMEM 0xFC0 for the boot) */
    uint32_t n_rec, rec[FF_MAX_REC];        /* the game's task records in RAM (type 1, plausible) */
    uint32_t rec_cimg[FF_MAX_REC];          /* the main colour image of each record's list (0: no clean walk) */
    uint32_t hud_off, fog_off;              /* the layers: the 2D rectangles and ortho passes hidden; the fog words zeroed */
    uint32_t zc[16] __attribute__((aligned(16)));   /* the depth clear: six RDP commands of our own (whole cache lines) */
    uint32_t width, height;                 /* the frame's colour image, pixels */
    uint32_t rect_w0[FF_MAX_RECT];          /* the originals, to put back */
    uint32_t fog_w1[FF_MAX_FOG];
    uint32_t ortho_save[FF_MAX_ORTHO][16];
};
#endif
