/* John Steinmeyer, sc64-savestates 53e1ff9, AGPL-3.0.
 * Adapted for LNR. Loaded from the menu ROM before switching the cart to
 * a game. No module allocations, writes or hook activation in the 4 MiB path. */
#include "menu/session.h"
void sc64ss_shots_finish(const char *);
#include "../bookkeeping.h"
// SC64SS diagnostics: Perfect Dark boot probe (set by build_ce.sh from SC64SS_PDPROBE)
#ifndef SC64SS_PDPROBE
#define SC64SS_PDPROBE 0
// SC64SS diagnostics (build_ce.sh): Indiana Jones' vector chain copy patched to read
// the relocated words at 0x120 (a bisect against the engine's read watch)
#endif
#include "../cart_load.h"
#include "../datel_codes.h"
#include "../path.h"
#include "../rom_info.h"
#include "../sound.h"
#include "boot/boot.h"
#include "utils/fs.h"
#include "views.h"
#include "../fonts.h"
#include "../ui_components/constants.h"
#include "../../boot/hook_blob.h"
#include "../../boot/hook/slot_request.h"
#include "../../flashcart/flashcart_utils.h"
// SC64SS card-direct: the cart driver's flash and config calls (sc64_ll.h itself clashes with
// rom_info.h's save type names, so the three are declared here; their enums are ints)
extern int sc64_ll_flash_erase_block (void *address);
extern int sc64_ll_flash_wait_busy (void);
extern int sc64_ll_set_config (int cfg, uint32_t value);
#define SC64SS_LL_OK                    (0)
#define SC64SS_CFG_ID_ROM_EXTENDED_ENABLE (14)
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include "../lnr_paths.h"
#include "lnr_migrate.inc"


// SC64SS: one file per card slot on the SD card (sd:/lnr-savestates/<game>/<checkcode>.stN, 8 MiB,
// allocated once with a fresh-file marker in its first sector; the state's header lives
// there too, format v2). The list of files is the game's slot list, with no fixed count:
// see sc64ss_prepare_state_files below.
#define SC64SS_STATE_FILE_SIZE  (8 * 1024 * 1024)
#define SC64SS_STATE_FILE_SIZE_B (SC64SS_STATE_IMAGE_OFF + SC64SS_STATE_IMAGE_LEN_B + 0x2000)   /* borrowed mode: head + all 8 MiB + the RSP's memories (hook v10) */
#define SC64SS_STATE_SECTORS    (SC64SS_SD_FILE_SECTORS)
#define SC64SS_STATE_MARKER     (0x53544652UL)   /* "STFR" */
#define SC64SS_STATE_MAGIC      (0x53543634UL)   /* "ST64" */

// SC64SS: the marker sector (STFR, ROM check code, slot) at the start of a state file.
static bool sc64ss_state_file_mark (char *fp, uint32_t crc1, uint32_t crc2, uint32_t slot) {
    FILE *f = fopen(fp, "r+b");
    if (f) {
        static uint32_t marker[128];
        memset(marker, 0, sizeof(marker));
        marker[0] = SC64SS_STATE_MARKER;
        marker[1] = crc1;
        marker[2] = crc2;
        marker[3] = slot;
        bool ok=fwrite(marker,1,sizeof(marker),f)==sizeof(marker);
        return fclose(f)==0 && ok;
    }
    return false;
}

// SC64SS: the file's sectors as a run table for the hook: SDR1, n, total, n x {sector,
// file sector, count}. false when the file is missing or too fragmented (64 runs).
static bool sc64ss_state_file_runs (char *fp, uint32_t *table, uint32_t *total, uint32_t max_sectors) {
    uint32_t *secs = malloc(max_sectors * sizeof(uint32_t));
    uint32_t n = 0;
    bool ok = false;
    *total = 0;
    if (secs == NULL) {
        return false;
    }
    memset(secs, 0, max_sectors * sizeof(uint32_t));
    if (!fatfs_get_file_sectors(fp, secs, ADDRESS_TYPE_MEM, max_sectors)) {
        ok = true;
        for (uint32_t s = 0; s < max_sectors; s++) {
            if (secs[s] == 0) {
                break;
            }
            if ((n > 0) && (secs[s] == table[3 + 3 * (n - 1)] + table[5 + 3 * (n - 1)])) {
                table[5 + 3 * (n - 1)]++;
            } else {
                if (n >= SC64SS_SD_RUNS_MAX) {
                    ok = false;
                    break;
                }
                table[3 + 3 * n] = secs[s];
                table[4 + 3 * n] = s;
                table[5 + 3 * n] = 1;
                n++;
            }
            (*total)++;
        }
    }
    free(secs);
    if (!ok || (n == 0)) {
        return false;
    }
    table[0] = SC64SS_SD_RUNS_MAGIC;
    table[1] = n;
    table[2] = *total;
    return true;
}

// SC64SS: the state slots live in cart SDRAM above the ROM, SC64SS_STATE_SLOT_LEN apart
// (1 MiB aligned after the ROM), below the hook's staging copy; hook_blob.h carries the
// layout the hook was built with. Returns the slot count (0: the ROM leaves no room).
// A libdragon ROM keeps its slots below the last 8 MiB of the cart's memory: libdragon's USB
// logging puts a game's prints there (usb.c, DEBUG_ADDRESS), inside the slot that reaches it.
#define SC64SS_LIBDRAGON_SLOT_TOP 0x13800000UL
static uint32_t sc64ss_slot_table (int64_t rom_size, uint32_t *slots, uint32_t stride, bool libdragon) {
    uint64_t top = libdragon ? SC64SS_LIBDRAGON_SLOT_TOP : SC64SS_FRAME_STASH_PI;
    uint32_t n = 0;
    if (rom_size <= 0) {
        return 0;
    }
    uint64_t base = 0x10000000ULL + (((uint64_t) rom_size + 0xFFFFFULL) & ~0xFFFFFULL);
    for (uint64_t a = base; ((a + stride) <= top) && (n < SC64SS_SLOTS_MAX); a += stride) {   // below the frame stash (hook.c), which sits below the staging
        slots[n++] = (uint32_t) a;
    }
    return n;
}

// SC64SS: the card slots (1.8). A game's slot list is its files on the card,
// sd:/lnr-savestates/<game>/<checkcode>.st<n> for n from 0 with no fixed count; the cart slots
// (above the ROM, by ROM size) are a cache of them, kept by the hook (hook.c "Card
// slots"). At launch: slots 0..N-1, with a configurable initial minimum
// and expansion by a pair only after confirmation when the last free slot
// is used. Their sector maps are packed at
// SC64SS_SLOT_MAPS_PI ('SLM1', N, N offset words, then the maps), and the index at
// SC64SS_SLOT_INDEX_PI ('SLX1', N, K, flags, lru; +0x40 the cart table {card slot + 1, lru}
// per cart slot; +0x80 the card table {state, date, time} per card slot, state = the
// header's flags | (cart slot + 1) << 8 for a state a cart slot still holds: a leftover in
// the cart is trusted only when its 4 KiB header equals the file's). cfg[45] = N, cfg[46] =
// the card slot (+1) to resume, cfg[47] = flags (bit 0 the card is full, bit 1 the list is
// capped by the map region).
#ifndef SC64SS_SLOT_INDEX_PI                  // (a hook blob from before the card slots)
#define SC64SS_SLOT_MAPS_PI     (0x13F82000UL)
#define SC64SS_SLOT_MAPS_LEN    (0xE000UL)
#define SC64SS_SLOT_INDEX_PI    (0x13F91000UL)
#define SC64SS_CARD_SLOTS_MAX   (256UL)
#endif
#define SC64SS_SLX_MAGIC        (0x534C5831UL)   /* "SLX1" */
#define SC64SS_SLM_MAGIC        (0x534C4D31UL)   /* "SLM1" */
#define SC64SS_CARD_FULL        (1UL)
#define SC64SS_CARD_CAPPED      (2UL)

static bool sc64ss_file_runs (char *fp, uint32_t *table, uint32_t *total, uint32_t max_sectors);
static bool sc64ss_fil_runs (FIL *fil, uint32_t *table, uint32_t *total, uint32_t max_sectors);

static void sc64ss_card_name (char *name, size_t len, uint32_t crc1, uint32_t crc2, uint32_t n) {
    snprintf(name, len, "%08lX%08lX.st%lu", (unsigned long) crc1, (unsigned long) crc2, (unsigned long) n);
}

// the first `bytes` of a slot file
static bool sc64ss_card_head (char *fp, uint32_t *head, size_t bytes) {
    FILE *f = fopen(fp, "rb");
    if (!f) {
        return false;
    }
    bool ok = (fread(head, 1, bytes, f) == bytes);
    fclose(f);
    return ok;
}

/* The hook cannot allocate files while a game runs. Bound SD use separately
   from the number of cache buffers that fit in the cart. Keep a second
   slot for Save & Exit on a new game, but never require it to play. */
static uint32_t sc64ss_slot_goal(int last, uint32_t spare) {
    uint32_t n=(uint32_t)(last+1);
    if(n<spare)n=spare;
    return n<2 ? 2 : n>SC64SS_CARD_SLOTS_MAX ? SC64SS_CARD_SLOTS_MAX : n;
}

/* FatFs caches the count after the first query. Count full clusters, allow
   one more for directory growth, and keep a 16 MiB margin for other files. */
static bool sc64ss_room_for(char *fp, uint32_t bytes, unsigned count) {
    DWORD free_clusters=0;
    FATFS *fs=NULL;
    if(f_getfree(strip_fs_prefix(fp),&free_clusters,&fs)!=FR_OK || !fs || !fs->csize) return false;
    uint64_t unit=(uint64_t)fs->csize*512;
    uint64_t need=((bytes+unit-1)/unit+1)*count+((16u<<20)+unit-1)/unit;
    return free_clusters>=need;
}

static bool sc64ss_room(char *fp, uint32_t bytes) {
    return sc64ss_room_for(fp,bytes,1);
}

static bool sc64ss_empty_marker(const uint32_t *head,uint32_t a,uint32_t b,uint32_t n) {
    return resume_empty(head,a,b,n);
}

// Slot file n. LNR creates missing slots only. A damaged or unexpected file
// stops session startup without overwriting it. Walk the clusters of valid files
// into table (runs_ok says whether it fits the table). 0 none (no room), 1 empty (our marker),
// 2 a state.
static int sc64ss_card_file (char *fp, uint32_t crc1, uint32_t crc2, uint32_t n, uint32_t *head, uint32_t file_size,
                             int64_t size, uint32_t *table, uint32_t *total, uint32_t max_sectors, bool *runs_ok) {
    FIL fil;
    UINT br = 0;
    int kind = 1;
    *runs_ok = false;
    *total = 0;
    if (size >= 0 && size != (int64_t)file_size) return 0;
    if (size < 0) {
        if(file_presence(fp)!=FILE_PRESENCE_ABSENT || !sc64ss_room(fp,file_size)) return 0;
        if (file_allocate(fp, file_size) || file_get_size(fp)!=file_size ||
            !sc64ss_state_file_mark(fp,crc1,crc2,n)) {
            remove(fp);  /* confirmed absent before this attempt */
            debugf("SC64SS: could not allocate %s\n", fp);
            return 0;
        }
        debugf("SC64SS: state file %s created\n", fp);
    }
    if (f_open(&fil, strip_fs_prefix(fp), FA_READ) != FR_OK) {
        if(size<0)remove(fp); /* just created in this call */
        return 0;
    }
    fatfs_fix_file_size(&fil);
    memset(head, 0, 512);
    if ((f_read(&fil, head, 512, &br) != FR_OK) || (br != 512)) {
        f_close(&fil);
        if(size<0)remove(fp);
        return 0;
    }
    if (head[0]==SC64SS_STATE_MAGIC && head[1]>=2 && head[5]==crc1 && head[6]==crc2) {
        kind=2;
    } else if(!sc64ss_empty_marker(head,crc1,crc2,n)) {
        f_close(&fil);
        return 0;
    }
    *runs_ok = sc64ss_fil_runs(&fil, table, total, max_sectors);
    f_close(&fil);
    return kind;
}

// card slot i's map into the packed region (offset words first, the maps after them); a map
// past the region's end caps the list at i
static void sc64ss_map_pack (uint32_t *maps, uint32_t i, const uint32_t *table, bool runs_ok, uint32_t *off, uint32_t *capped) {
    if (!runs_ok) {
        debugf("SC64SS: no run table for state file %lu\n", (unsigned long) i);   // (the hook refuses that slot)
        return;
    }
    uint32_t bytes = 12 + 12 * table[1];
    if ((*off + bytes) > SC64SS_SLOT_MAPS_LEN) {
        if (i < *capped) {
            *capped = i;
        }
        return;
    }
    memcpy((uint8_t *) maps + *off, table, bytes);
    maps[2 + i] = *off;
    *off = (*off + bytes + 15) & ~15UL;
}

// SC64SS card-direct mode (a ROM that fills the cartridge's SDRAM, 64 MiB): the hook64 blob
// with its config, the slot maps, the index, the screenshot file's run table and header and
// the FreeCam scratch file's run table are composed into one 256 KiB image here, written to a
// card file and programmed into the first two erase blocks of the cart's flash ("ROM extended",
// PI 0x14000000), where the boot patcher and the routine read them. While the image is being
// composed sc64ss_cd_stage points at it and the preparation functions copy their tables into
// it instead of writing them to SDRAM.
#ifndef SC64SS_HOOK64_PRESENT
#define SC64SS_HOOK64_PRESENT 0
#endif
#ifndef SC64SS_HOOK64_CB_PRESENT
#define SC64SS_HOOK64_CB_PRESENT 0
#endif
#define SC64SS_CD_STASH_SECTORS (256UL)   // the card-borrowed stash file: 128 KiB, one contiguous run
#define SC64SS_CD_STAGE_LEN     (0x40000UL)
#define SC64SS_CD_BLOCK_LEN     (0x20000UL)
#define SC64SS_CD_STAGE_FILE    "/menu/lnr-ss-stage.bin"
#define SC64SS_CD_OFF(pi)       ((pi) - SC64SS_CD_STAGING_PI)
static uint8_t *sc64ss_cd_stage = NULL;

// a ROM the card-direct mode is for: it reaches the engine's furniture on the cart, it is no
// bigger than the cartridge's 64 MiB (the part of a bigger ROM goes to the flash area the mode
// stages into), and it is a retail ROM (a libdragon ROM's boot goes another way)
static bool sc64ss_card_direct_rom (menu_t *menu, int64_t rom_size) {
    return SC64SS_HOOK64_PRESENT && (rom_size > (int64_t) (SC64SS_FRAME_STASH_PI - 0x10000000UL)) &&
           (rom_size <= (int64_t) (64UL * 1024UL * 1024UL)) && !menu->load.rom_info.libdragon;
}

#if SC64SS_HOOK64_PRESENT
static bool sc64ss_cd_program (menu_t *menu) {
    path_t *p = path_init(menu->storage_prefix, SC64SS_CD_STAGE_FILE);
    char *fp = path_get(p);
    bool ok = false;
    long t0 = (long) TIMER_MICROS(get_ticks());
    // the image to its file (kept from launch to launch, rewritten in place when it has the size)
    int64_t have = file_exists(fp) ? file_get_size(fp) : -1;
    FILE *f = fopen(fp, (have == (int64_t) SC64SS_CD_STAGE_LEN) ? "r+b" : "wb");
    if (f) {
        ok = (fwrite(sc64ss_cd_stage, 1, SC64SS_CD_STAGE_LEN, f) == SC64SS_CD_STAGE_LEN);
        fclose(f);
    }
    if (!ok) {
        debugf("SC64SS: card-direct: could not write %s (%d)\n", fp, errno);
        path_free(p);
        return false;
    }
    // then into the flash: erase a block, the file's sectors straight into the flash window
    // (the SD read programs them, as the menu loads a big ROM's extended part), wait
    FIL fil;
    UINT br = 0;
    ok = false;
    if (f_open(&fil, strip_fs_prefix(fp), FA_READ) == FR_OK) {
        fatfs_fix_file_size(&fil);
        ok = true;
        for (uint32_t blk = 0; ok && (blk < (SC64SS_CD_STAGE_LEN / SC64SS_CD_BLOCK_LEN)); blk++) {
            void *addr = (void *) (SC64SS_CD_STAGING_PI + blk * SC64SS_CD_BLOCK_LEN);
            if (sc64_ll_flash_erase_block(addr) != SC64SS_LL_OK) {
                debugf("SC64SS: card-direct: flash erase failed at %p\n", addr);
                ok = false;
            } else if ((f_read(&fil, addr, SC64SS_CD_BLOCK_LEN, &br) != FR_OK) || (br != SC64SS_CD_BLOCK_LEN)) {
                debugf("SC64SS: card-direct: flash program failed at %p (%lu bytes)\n", addr, (unsigned long) br);
                ok = false;
            } else if (sc64_ll_flash_wait_busy() != SC64SS_LL_OK) {
                debugf("SC64SS: card-direct: flash wait failed at %p\n", addr);
                ok = false;
            }
        }
        f_close(&fil);
    } else {
        debugf("SC64SS: card-direct: could not open %s for the flash\n", fp);
    }
    if (ok && (sc64_ll_set_config(SC64SS_CFG_ID_ROM_EXTENDED_ENABLE, 1) != SC64SS_LL_OK)) {
        debugf("SC64SS: card-direct: the extended window could not be enabled\n");
        ok = false;
    }
    debugf("SC64SS: card-direct staging %s (%ld ms)\n", ok ? "programmed into the cart's flash" : "FAILED", ((long) TIMER_MICROS(get_ticks()) - t0) / 1000);
    path_free(p);
    return ok;
}
#endif

// SC64SS: a second bar under Loading ROM while the game's save-state files are checked, one by
// one at every launch (about a tenth of a second a file: a game with many states starts some
// seconds later, and this says why)
static void sc64ss_prepare_state_files (menu_t *menu, uint32_t *cfg, uint32_t n_cart, bool borrowed, void (*progress)(float)) {
    (void) borrowed;   // one slot layout and one file size for both placements (Slow motion switches freely)
    static uint32_t maps[SC64SS_SLOT_MAPS_LEN / 4] __attribute__((aligned(16)));
    static uint32_t index[1024] __attribute__((aligned(16)));
    static uint32_t table[4 + 3 * SC64SS_SD_RUNS_MAX] __attribute__((aligned(16)));
    static uint32_t head[128] __attribute__((aligned(16)));
    static uint32_t fhdr[1024] __attribute__((aligned(16)));
    static uint32_t chdr[1024] __attribute__((aligned(16)));
    static uint8_t occ[SC64SS_CARD_SLOTS_MAX];
    static int64_t sizes[SC64SS_CARD_SLOTS_MAX];
    const uint32_t file_size = SC64SS_STATE_FILE_SIZE_B, file_sectors = SC64SS_SD_FILE_SECTORS_B;
    uint64_t check_code = (uint64_t) menu->load.rom_info.check_code;
    uint32_t crc1 = (uint32_t) (check_code >> 32), crc2 = (uint32_t) (check_code & 0xFFFFFFFFULL);
    uint32_t spare = sx_spare(menu->load.rom_info.settings.session), flags = 0, resume = 0, N = 0, total = 0;
    uint32_t off = (8 + 4 * SC64SS_CARD_SLOTS_MAX + 15) & ~15UL;   // the maps after the offset words
    uint32_t capped = SC64SS_CARD_SLOTS_MAX;
    int last_used = -1, max_n = -1, pending_at = -1;
    bool runs_ok = false;
    char name[48], prefix[24];

    for (uint32_t i = 0; i < SC64SS_SLOTS_MAX; i++) {
        cfg[16 + i] = 0;               // (1.4 to 1.7 kept a run table per cart slot: none now)
    }
    cfg[27] &= ~0x02000000UL;        // bit 25: explicitly loaded ordinary save (no header write-back)
    cfg[27] &= ~0xF00UL;               // hook_cfg.spare bits 8..11: a resume pending (the slot itself is cfg[46])
    cfg[45] = 0;
    cfg[46] = 0;
    cfg[47] = 0;
    if ((spare < 2) || (spare > 8)) {
        spare = 2;
    }
    memset(index, 0, sizeof(index));
    memset(occ, 0, sizeof(occ));
    memset(maps, 0, sizeof(maps));
    maps[0] = SC64SS_SLM_MAGIC;
    for (uint32_t i = 0; i < SC64SS_CARD_SLOTS_MAX; i++) {
        sizes[i] = -1;
    }
    path_t *dir=lnr_game_dir(menu,false);
    if(!dir)return;
    // the files there: their numbers and sizes, from one walk of the folder
    snprintf(prefix, sizeof(prefix), "%08lX%08lX.st", (unsigned long) crc1, (unsigned long) crc2);
    {
        dir_t entry;
        int r = dir_findfirst(path_get(dir), &entry);
        while (r == 0) {
            if ((entry.d_type == DT_REG) && (strncasecmp(entry.d_name, prefix, 19) == 0)) {
                char *e = NULL;
                long v = strtol(entry.d_name + 19, &e, 10);
                if (e && (e != entry.d_name + 19) && (*e == 0) && (v >= 0) && (v < (long) SC64SS_CARD_SLOTS_MAX)) {
                    sizes[v] = entry.d_size;
                    if (v > max_n) {
                        max_n = (int) v;
                    }
                }
            }
            r = dir_findnext(path_get(dir), &entry);
        }
    }
    // The configured value is a floor, not a per-launch increment.
    uint32_t existing=(uint32_t)(max_n+1), occupied=0;
    bool approved=false;
    uint32_t steps=existing+spare;
    if (progress) {
        progress(0.0f);
    }
    // each of them as it is: a state (its entry from the header), empty, or re-marked; its map packed
    for (int i = 0; i <= max_n; i++) {
        if (progress) {
            progress((float) i / (float) steps);
        }
        sc64ss_card_name(name, sizeof(name), crc1, crc2, (uint32_t) i);
        path_t *file = path_clone(dir);
        path_push(file, name);
        int k = sc64ss_card_file(path_get(file), crc1, crc2, (uint32_t) i, head, file_size, sizes[i], table, &total, file_sectors, &runs_ok);
        /* Only a correctly checksummed request from this ROM and the
           exact old capacity is valid. An old request cannot compound. */
        bool grant=k==2 && head[28] && slot_pair_matches(head[2],existing) &&
            sc64ss_card_head(path_get(file),fhdr,sizeof(fhdr)) &&
            !memcmp(head,fhdr,512) && fhdr[31]==(uint32_t)i+1 &&
            resume_header(fhdr,(uint32_t)i+1,check_code);
        path_free(file);
        if (!k || !runs_ok || total<file_sectors) {
            path_free(dir);
            return;    // don't trim or index unreadable files
        }
        sc64ss_map_pack(maps, (uint32_t) i, table, runs_ok, &off, &capped);
        if (k == 2) {
            occ[i] = 1;
            ++occupied;
            approved |= grant;
            if(grant) pending_at=i;
            last_used = i;
            index[32 + 3 * i] = (head[2] & 7) | thumb_index(head[27]) | ((head[3] < SC64SS_STATE_IMAGE_LEN_B) ? 0x10000UL : 0);   // the header's flags; bit 16: saved with Slow motion on (a 7.75 MiB image)
            index[33 + 3 * i] = head[7];           // stamp (date)
            index[34 + 3 * i] = head[17];          // stamp_time
            if (menu->load.resume.slot) {
                if(resume_match(&menu->load.resume,(unsigned)i+1,head) &&
                   (!borrowed || head[3]==SC64SS_STATE_IMAGE_LEN_B)) {
                    resume=(unsigned)i+1;
                    if(!(head[2]&4)) cfg[27]|=0x02000000UL;
                }
            } else if (!resume && (head[2] & 4)) {
                resume = (uint32_t) i + 1;         // a suspended state: the hook loads it once the game is up
            }
        }
    }
    uint32_t want=sc64ss_slot_goal(last_used,spare);
    /* Preserve an already allocated pair, including across launches with
       no new save. Still release excess empty tail files from old builds. */
    if(existing>want && existing<=(uint32_t)(last_used+1)+2) want=existing;
    /* Manual activation from Saves is for the selected, revalidated
     * state of this ROM and exact capacity. Never persist it in settings.
     * Combining the two requests still reserves just one pair. */
    bool manual=resume && menu->load.resume.slot==resume &&
        menu->load.resume.expand_from==existing && existing>=2 && existing<=254;
    bool pair=(approved || manual) && occupied==existing && want==existing;
    if(pair) {
        if(capped<existing+2 || !sc64ss_room_for(path_get(dir),file_size,2)) {
            flags|=SC64SS_CARD_FULL;
            pair=false;
        } else want+=2;
    }
    for (int i = (int) want; i <= max_n; i++) {   // empty files past that give their space back
        if (!occ[i] && (sizes[i] >= 0)) {
            sc64ss_card_name(name, sizeof(name), crc1, crc2, (uint32_t) i);
            path_t *file = path_clone(dir);
            path_push(file, name);
            /* Recheck the exact empty marker before releasing an old reserve.
               Unknown, foreign, truncated and occupied files are never trimmed. */
            if(file_get_size(path_get(file))==file_size &&
               sc64ss_card_head(path_get(file),head,512) &&
               sc64ss_empty_marker(head,crc1,crc2,(uint32_t)i) && !remove(path_get(file)))
                debugf("SC64SS: state file %s trimmed\n",path_get(file));
            path_free(file);
        }
    }
    N = ((uint32_t) (max_n + 1) < want) ? (uint32_t) (max_n + 1) : want;
    uint32_t created=0;
    for (; N < want; N++) {                        // the empties ahead, made fresh, their maps packed
        if (progress) {
            progress((float) ((N < steps) ? N : steps) / (float) steps);
        }
        sc64ss_card_name(name, sizeof(name), crc1, crc2, N);
        path_t *file = path_clone(dir);
        path_push(file, name);
        int k = sc64ss_card_file(path_get(file), crc1, crc2, N, head, file_size, -1, table, &total, file_sectors, &runs_ok);
        path_free(file);
        if(k==1) ++created;
        if (k != 1 || !runs_ok || total<file_sectors) {
            flags |= SC64SS_CARD_FULL;             // no room: the list ends here
            break;
        }
        sc64ss_map_pack(maps, N, table, runs_ok, &off, &capped);
    }
    if(pair && (N<want || capped<want)) {
        /* Do not expose half a pair if the second allocation or the run
           table fails. Only undo our own newly allocated empty files. */
        for(uint32_t j=existing;j<existing+created;j++) {
            sc64ss_card_name(name,sizeof(name),crc1,crc2,j);
            path_t *file=path_clone(dir);
            path_push(file,name);
            if(file_get_size(path_get(file))==file_size &&
               sc64ss_card_head(path_get(file),head,512) &&
               sc64ss_empty_marker(head,crc1,crc2,j)) remove(path_get(file));
            path_free(file);
        }
        flags|=SC64SS_CARD_FULL;
        N=existing;
    }
    if (progress) {
        progress(1.0f);
    }
    if (N > capped) {                              // the map region is full: the list stops there
        N = capped;
        flags |= SC64SS_CARD_CAPPED;
    }
    /* Keep cart addresses and slot-index fallback within the usable files.
       Card-direct builds have zero cart slots and keep that placement. */
    if(n_cart>N) {
        for(uint32_t p=N;p<n_cart;p++) cfg[2+p]=0;
        cfg[1]=n_cart=N;
    }
    /* Keep a pending request visible only when the pair could not be
       created. Strip stale requests after growth, even in the cache. */
    if(pending_at>=0 && N==existing && occupied==existing)
        index[32+3*pending_at]|=8u;
    maps[1] = N;
    if (resume > N) {
        resume = 0;
    }
    // the index: the cart slots' leftovers mapped to their files by header equality
    index[0] = SC64SS_SLX_MAGIC;
    index[1] = N;
    index[2] = n_cart;
    index[3] = flags;
    for (uint32_t p = 0; p < n_cart; p++) {
        uint32_t base = cfg[2 + p];
        if (!base) {
            continue;
        }
        data_cache_hit_writeback_invalidate(chdr, sizeof(chdr));
        dma_read(chdr, base, sizeof(chdr));
        if ((chdr[0] != SC64SS_STATE_MAGIC) || (chdr[1] < 2) || (chdr[5] != crc1) || (chdr[6] != crc2)) {
            continue;
        }
        uint32_t cand = chdr[0x7C / 4];            // the card slot + 1 it went into (0 before 1.8: a search by stamp)
        for (uint32_t i = 0; i < N; i++) {
            if (!occ[i] || (index[32 + 3 * i] & 0xFF00)) {
                continue;
            }
            if (cand ? (i != (cand - 1)) : ((index[33 + 3 * i] != chdr[7]) || (index[34 + 3 * i] != chdr[17]))) {
                continue;
            }
            sc64ss_card_name(name, sizeof(name), crc1, crc2, i);
            path_t *file = path_clone(dir);
            path_push(file, name);
            bool same = sc64ss_card_head(path_get(file), fhdr, sizeof(fhdr)) && (memcmp(fhdr, chdr, sizeof(fhdr)) == 0);
            path_free(file);
            if (!same) {
                continue;
            }
            index[16 + 2 * p] = i + 1;
            index[32 + 3 * i] |= (p + 1) << 8;
            debugf("SC64SS: cart slot %lu holds card slot %lu\n", (unsigned long) p, (unsigned long) i);
            break;
        }
    }
    for (uint32_t i = N; i < SC64SS_CARD_SLOTS_MAX; i++) {   // entries past the list: none
        index[32 + 3 * i] = 0;
        index[33 + 3 * i] = 0;
        index[34 + 3 * i] = 0;
    }
    if (sc64ss_cd_stage) {
        // card-direct: the tables into the staging image, and the FreeCam scratch file
        // (<checkcode>.stx, a state file that is nobody's slot: its marker names slot
        // SC64SS_CD_SCRATCH_N) with its run table
        memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_MAPS_PI), maps, sizeof(maps));
        memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_INDEX_PI), index, sizeof(index));
        snprintf(name, sizeof(name), "%08lX%08lX.stx", (unsigned long) crc1, (unsigned long) crc2);
        path_t *file = path_clone(dir);
        path_push(file, name);
        int64_t have = file_exists(path_get(file)) ? file_get_size(path_get(file)) : -1;
        int k = sc64ss_card_file(path_get(file), crc1, crc2, SC64SS_CD_SCRATCH_N, head, file_size, have, table, &total, file_sectors, &runs_ok);
        if (k && runs_ok) {
            memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_SCRATCH_TABLE_PI), table, 12 + 12 * table[1]);
            debugf("SC64SS: card-direct: scratch file %s ready\n", path_get(file));
        } else {
            debugf("SC64SS: card-direct: no scratch file (%s): no FreeCam on the live game\n", path_get(file));
        }
        path_free(file);
        // the card-borrowed placement's stash file: 128 KiB in one run (a file twice that is
        // allocated and its first run of the size taken; the FAT hands out runs as it likes)
        snprintf(name, sizeof(name), "%08lX%08lX.stash", (unsigned long) crc1, (unsigned long) crc2);
        file = path_clone(dir);
        path_push(file, name);
        uint32_t stash_sec = 0;
        for (uint32_t attempt = 0; !stash_sec && (attempt < 2); attempt++) {
            int64_t have = file_exists(path_get(file)) ? file_get_size(path_get(file)) : -1;
            if ((have < (int64_t) (2 * 512 * SC64SS_CD_STASH_SECTORS)) &&
                (!sc64ss_room(path_get(file),2 * 512 * SC64SS_CD_STASH_SECTORS) ||
                 file_allocate(path_get(file), 2 * 512 * SC64SS_CD_STASH_SECTORS))) {
                break;
            }
            memset(table, 0, sizeof(table));
            if (sc64ss_file_runs(path_get(file), table, &total, 2 * SC64SS_CD_STASH_SECTORS)) {
                for (uint32_t r = 0; r < table[1]; r++) {
                    if (table[3 + 3 * r + 2] >= SC64SS_CD_STASH_SECTORS) {
                        stash_sec = table[3 + 3 * r];
                        break;
                    }
                }
            }
            if (!stash_sec) {
                remove(path_get(file));   // in too many pieces: made again (the FAT may place it elsewhere)
            }
        }
        {
            uint32_t *info = (uint32_t *) (sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_STASH_INFO_PI));
            info[0] = stash_sec ? 0x53545348UL : 0;   // 'STSH'
            info[1] = stash_sec;
            info[2] = SC64SS_CD_STASH_SECTORS;
        }
        debugf("SC64SS: card-direct: stash file %s %s\n", path_get(file), stash_sec ? "ready" : "NOT AVAILABLE (no contiguous run)");
        path_free(file);
    } else {
        data_cache_hit_writeback(maps, sizeof(maps));
        dma_write(maps, SC64SS_SLOT_MAPS_PI, sizeof(maps));
        data_cache_hit_writeback(index, sizeof(index));
        dma_write(index, SC64SS_SLOT_INDEX_PI, sizeof(index));
    }
    cfg[45] = N;
    cfg[46] = resume;
    cfg[47] = flags;
    if (resume) {
        cfg[27] |= 0x100;
    }
    debugf("SC64SS: %lu card slots (%d used, %lu cart slots, flags %lu)\n", (unsigned long) N, last_used + 1, (unsigned long) n_cart, (unsigned long) flags);
    path_free(dir);
}

// SC64SS: screenshots. A game appends each one as a PNG to sd:/lnr-screenshots/pending.bin, a
// file the menu keeps allocated (the routine in the game can write into a file but not
// create one): its run table on the cart at SC64SS_SHOT_TABLE_PI and its 4 KiB header
// block at SC64SS_SHOT_HDR_PI (magic, the ROM's check code, the count, the capacity, the
// fill point, an entry {first sector, length} per shot, the launching ROM's file name at
// SC64SS_SHOTS_OWNER_OFF), which the routine keeps up to date and copies to the file's
// first sectors after every shot. When the menu starts again, sc64ss_shots_finish copies
// the shots out to sd:/lnr-screenshots/<game>/, named after the time stamp the
// routine put in them, and empties the file.
#define SC64SS_SHOTS_DIR      LNR_SHOTS
#define SC64SS_SHOTS_FILE     "pending.bin"
#define SC64SS_SHOTS_OLD_DIR  "pending"       // (an earlier layout: a few files; cleared away)
#ifndef SC64SS_SHOT_HDR_PI                    // (a hook blob from before screenshots: no file)
#define SC64SS_SHOT_TABLE_PI    (0x13F80000UL)
#define SC64SS_SHOT_HDR_PI      (0x13F81000UL)
#define SC64SS_SHOT_HDR_SECTORS (8UL)
#define SC64SS_SHOT_ENTRIES_MAX (252UL)
#define SC64SS_SD_MAGIC_SHOT    (0x53484354UL)
#endif
#define SC64SS_SHOTS_SIZE_MAX  (64UL * 1024 * 1024)
#define SC64SS_SHOTS_SIZE_MIN  (4UL * 1024 * 1024)
#define SC64SS_SHOTS_OWNER_OFF (2048)
_Static_assert(32+8*SC64SS_SHOT_ENTRIES_MAX<=SC64SS_SHOTS_OWNER_OFF,"shot owner overlap");

// a file's cluster runs as a run table for the hook (SDR1, n, total, n x {sector, file
// sector, count}) from an open file, without a list of every sector: a seek to the second
// sector of each cluster names the cluster, and being sector-aligned it costs the file system
// no data read (a seek into a sector's middle read that sector: 256 reads per slot file,
// 2048 for the screenshot file, a third of a second each launch per slot). A large file fits
// only when it lies in SC64SS_SD_RUNS_MAX pieces or fewer: false when more fragmented.
static bool sc64ss_fil_runs (FIL *fil, uint32_t *table, uint32_t *total, uint32_t max_sectors) {
    uint32_t n = 0;
    bool ok = true;
    *total = 0;
    FATFS *fs = fil->obj.fs;
    uint32_t csize = fs->csize;
    uint32_t sectors = (uint32_t) (f_size(fil) / 512);
    if (sectors > max_sectors) {
        sectors = max_sectors;
    }
    if (csize < 2) {
        return false;                             // (a one-sector cluster has no second sector to name it by)
    }
    for (uint32_t fsec = 0; fsec < sectors; fsec += csize) {
        if (f_lseek(fil, ((FSIZE_t) fsec * 512) + 512) != FR_OK) {
            ok = false;
            break;
        }
        uint32_t cluster = fil->clust;
        if ((cluster < 2) || (cluster >= fs->n_fatent)) {
            ok = false;
            break;
        }
        uint32_t sector = (uint32_t) (fs->database + ((LBA_t) csize * (cluster - 2)));
        uint32_t count = (csize < (sectors - fsec)) ? csize : (sectors - fsec);
        if ((n > 0) && (sector == table[3 + 3 * (n - 1)] + table[5 + 3 * (n - 1)])) {
            table[5 + 3 * (n - 1)] += count;
        } else {
            if (n >= SC64SS_SD_RUNS_MAX) {
                ok = false;
                break;
            }
            table[3 + 3 * n] = sector;
            table[4 + 3 * n] = fsec;
            table[5 + 3 * n] = count;
            n++;
        }
        *total += count;
    }
    if (!ok || (n == 0)) {
        return false;
    }
    table[0] = SC64SS_SD_RUNS_MAGIC;
    table[1] = n;
    table[2] = *total;
    return true;
}

// the same for a file by path; false when it is missing too
static bool sc64ss_file_runs (char *fp, uint32_t *table, uint32_t *total, uint32_t max_sectors) {
    FIL fil;
    if (f_open(&fil, strip_fs_prefix(fp), FA_READ) != FR_OK) {
        return false;
    }
    fatfs_fix_file_size(&fil);
    bool ok = sc64ss_fil_runs(&fil, table, total, max_sectors);
    f_close(&fil);
    return ok;
}

// the header block as the menu writes it at launch: no shots, the fill point after the block
static void sc64ss_shot_header_init (uint32_t *hdr, uint32_t crc1, uint32_t crc2, uint32_t sectors, const char *owner) {
    memset(hdr, 0, 4096);
    hdr[0] = SC64SS_SD_MAGIC_SHOT;
    hdr[1] = crc1;
    hdr[2] = crc2;
    hdr[3] = 0;
    hdr[4] = sectors;
    hdr[5] = SC64SS_SHOT_HDR_SECTORS;
    snprintf((char *) hdr + SC64SS_SHOTS_OWNER_OFF, 256, "%s", owner);
}

/* The nominal size is a ceiling. Budget the spool AND the exported files
 * (which coexist with the spool) plus the normal SD safety margin. Reuse an
 * already suitable file even after automatic fallback on a small card. */
static uint32_t lnr_spool_capacity(char *path,uint32_t have,unsigned mb) {
    DWORD free_clusters=0;
    FATFS *fs=NULL;
    if(f_getfree(strip_fs_prefix(path),&free_clusters,&fs)!=FR_OK || !fs || !fs->csize)return 0;
    uint64_t unit=(uint64_t)fs->csize*512;
    uint64_t avail=free_clusters*unit+have;
    uint64_t overhead=(16u<<20)+(SC64SS_SHOT_ENTRIES_MAX+2)*unit;
    for(uint32_t size=lnr_shot_mib(mb)<<20;size>=SC64SS_SHOTS_SIZE_MIN;size>>=1)
        if(avail>=2u*size+overhead)return size;
    return 0;
}

// the screenshot file ready for the routine (allocated when missing, its run table and
// header block on the cart, hook_cfg's fill point and count at their starts); returns
// its size in sectors, 0 when there is none
static uint32_t __attribute__((unused)) sc64ss_prepare_shot_file (menu_t *menu, uint32_t *cfg) {
    static uint32_t table[4 + 3 * SC64SS_SD_RUNS_MAX] __attribute__((aligned(16)));
    static uint32_t hdr[1024] __attribute__((aligned(16)));
    uint64_t check_code = (uint64_t) menu->load.rom_info.check_code;
    uint32_t crc1 = (uint32_t) (check_code >> 32);
    uint32_t crc2 = (uint32_t) (check_code & 0xFFFFFFFFULL);
    uint32_t sectors = 0, total = 0;
    char owner[256];

    sc64ss_shots_finish(menu->storage_prefix);   // (nothing of the last game's is left inside)

    if(!lnr_dir_status(LNR_SHOTS) && lnr_dir_status(OLD_SHOTS)!=0)return 0;
    path_t *dir = path_init(menu->storage_prefix, SC64SS_SHOTS_DIR);
    if (!directory_exists(path_get(dir)) && directory_create(path_get(dir))) {
        debugf("SC64SS: could not create %s (%d)\n", path_get(dir), errno);
    }
    lnr_folder(owner,menu->load.rom_info.title,check_code);

    path_t *file = path_clone(dir);
    path_push(file, SC64SS_SHOTS_FILE);
    char *fp = path_get(file);
    int64_t have = file_exists(fp) ? file_get_size(fp) : 0;
    /* Do not discard pending PNGs if their extraction failed. */
    if(file_presence(fp)!=FILE_PRESENCE_ABSENT &&
       (have<=0 || !sc64ss_card_head(fp,hdr,sizeof(hdr)) ||
        hdr[0]!=SC64SS_SD_MAGIC_SHOT || hdr[3])) {
        path_free(file); path_free(dir); return 0;
    }
    /* Resize only an authenticated empty spool. If export or media access
       failed the previous game still owns its file. Protect room for the
       exported PNGs in addition to the normal card safety margin. */
    if(have && (have<(int64_t)SC64SS_SHOTS_SIZE_MIN || have>(int64_t)SC64SS_SHOTS_SIZE_MAX ||
                (have&511) || hdr[4]!=have/512 || hdr[5]!=SC64SS_SHOT_HDR_SECTORS)){
        path_free(file); path_free(dir); return 0;
    }
    uint32_t want=lnr_spool_capacity(fp,(uint32_t)have,menu->settings.shot_mib);
    if(!want){path_free(file);path_free(dir);return 0;}
    if(have && have!=want){
        if(remove(fp)!=0){path_free(file);path_free(dir);return 0;}
        have=0;
    }
    if (have >= (int64_t) SC64SS_SHOTS_SIZE_MIN) {
        memset(table, 0, sizeof(table));
        if (sc64ss_file_runs(fp, table, &total, (uint32_t) (have / 512)) && total==have/512) {
            sectors = total;
        } else {
            remove(fp);
        }
    }
    for (uint32_t size = want; !sectors && (size >= SC64SS_SHOTS_SIZE_MIN); size /= 2) {
        if(file_presence(fp)!=FILE_PRESENCE_ABSENT)break;
        if (file_allocate(fp, size)) {            // no room for one this big
            remove(fp);
            continue;
        }
        memset(table, 0, sizeof(table));
        if (sc64ss_file_runs(fp, table, &total, size / 512) && total==size/512) {
            sectors = total;
        } else {
            remove(fp);                           // in too many pieces for the run table: smaller
        }
    }
    if (sectors) {
        sc64ss_shot_header_init(hdr, crc1, crc2, sectors, owner);
        FILE *f = fopen(fp, "r+b");
        if (f) {
            if (fwrite(hdr, 1, sizeof(hdr), f) != sizeof(hdr)) {
                sectors = 0;
            }
            if(fclose(f))sectors=0;
        } else {
            sectors = 0;
        }
    }
    if (sectors) {
        if (sc64ss_cd_stage) {                    // card-direct: into the staging image
            memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_SHOT_TABLE_PI), table, sizeof(table));
            memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_SHOT_HDR_PI), hdr, sizeof(hdr));
        } else {
            data_cache_hit_writeback(table, sizeof(table));
            dma_write(table, SC64SS_SHOT_TABLE_PI, sizeof(table));
            data_cache_hit_writeback(hdr, sizeof(hdr));
            dma_write(hdr, SC64SS_SHOT_HDR_PI, sizeof(hdr));
        }
        cfg[43] = SC64SS_SHOT_HDR_SECTORS;        // hook_cfg.shot_fill
        cfg[44] = 0;                              // hook_cfg.shot_count
        debugf("SC64SS: screenshot file %s, %lu sectors\n", fp, (unsigned long) sectors);
    } else {
        debugf("SC64SS: no screenshot file (%d)\n", errno);
    }
    path_free(file);
    path_free(dir);
    return sectors;
}

// the last game's screenshots out of the pending file, into the game's folder
static void lnr_unpack_shots(const char *storage_prefix,const char *root);
void sc64ss_shots_finish (const char *storage_prefix) {
    // The PNG spool is deliberately shared across games. Reuse an existing
    // spool, including pending shots. Never merge two directories by force.
    if(lnr_dir_status(OLD_SHOTS)==1) {
        if(lnr_dir_status(LNR_SHOTS)!=0 || f_rename(OLD_SHOTS,LNR_SHOTS)!=FR_OK)
            lnr_unpack_shots(storage_prefix,OLD_SHOTS);
    }
    lnr_unpack_shots(storage_prefix,LNR_SHOTS);
}
static void lnr_unpack_shots(const char *storage_prefix,const char *root) {
    static uint32_t hdr[1024] __attribute__((aligned(16)));
    char owner[80];
    path_t *file = path_init((char *) storage_prefix, (char *)root);
    path_push(file, SC64SS_SHOTS_FILE);
    char *fp = path_get(file);
    FILE *f = fopen(fp, "r+b");
    if (!f) {
        path_free(file);
        return;
    }
    setbuf(f, NULL);
    if ((fread(hdr, 1, sizeof(hdr), f) != sizeof(hdr)) || (hdr[0] != SC64SS_SD_MAGIC_SHOT) ||
        (hdr[3] == 0) || (hdr[3] > (4096u-32u)/8u)) {
        fclose(f);
        path_free(file);
        return;
    }
    uint32_t count = hdr[3];
    int64_t size = (fseek(f, 0, SEEK_END) == 0) ? ftell(f) : 0;
    /* Beta 14 could overwrite its own name with entry 253. Its complete
       list can still be recovered using the ROM ID as the folder. */
    if(hdr[3]>SC64SS_SHOT_ENTRIES_MAX)
        snprintf(owner,sizeof(owner),"%08lX%08lX",(unsigned long)hdr[1],(unsigned long)hdr[2]);
    else snprintf(owner, sizeof(owner), "%.79s", (const char *) hdr + SC64SS_SHOTS_OWNER_OFF);
    for (char *p = owner; *p; p++) {
        if (strchr("\\/:*?\"<>|\r\n", *p)) {
            *p = '_';
        }
    }
    if (!owner[0] || owner[0]=='.') {
        snprintf(owner, sizeof(owner), "unknown");
    }
    uint8_t *buf = malloc(32768);
    path_t *gdir = path_init((char *) storage_prefix, (char *)root);
    path_push(gdir, owner);
    if (!directory_exists(path_get(gdir))) {
        directory_create(path_get(gdir));
    }
    bool failed=!buf;
    uint32_t seq = 0;
    for (uint32_t i = 0; !failed && (i < count); i++) {
        uint32_t sector = hdr[8 + 2 * i], len = hdr[9 + 2 * i];
        char stamp[32] = "", fname[160];
        uint8_t ch[8];
        uint32_t off = 8;
        bool ok = false;
        if (len<20 || (sector < SC64SS_SHOT_HDR_SECTORS) || (((int64_t) sector * 512 + len) > size)) {
            failed=true; break;
        }
        if ((fseek(f, (long) sector * 512, SEEK_SET) != 0) || (fread(ch, 1, 8, f) != 8) ||
            (memcmp(ch, "\x89PNG\r\n\x1a\n", 8) != 0)) {
            failed=true; break;
        }
        for (int k = 0; k < 64; k++) {    // the chunks up to IEND: the time stamp
            uint32_t clen;
            if (fread(ch, 1, 8, f) != 8) {
                break;
            }
            clen = ((uint32_t) ch[0] << 24) | ((uint32_t) ch[1] << 16) | ((uint32_t) ch[2] << 8) | ch[3];
            if ((uint64_t)off + 12 + clen > len) {
                break;
            }
            off += 12 + clen;
            if ((memcmp(ch + 4, "tEXt", 4) == 0) && (clen < 64)) {
                char t[64];
                if (fread(t, 1, clen, f) != clen) {
                    break;
                }
                t[clen] = 0;
                if ((clen > 14) && (memcmp(t, "Creation Time", 14) == 0)) {
                    snprintf(stamp, sizeof(stamp), "%.31s", t + 14);
                }
                if(fseek(f,4,SEEK_CUR))break;
            } else if (memcmp(ch + 4, "IEND", 4) == 0) {
                ok = clen==0;
                break;
            } else {
                if(fseek(f,(long)(clen+4),SEEK_CUR))break;
            }
        }
        if (!ok || off!=len) {
            failed=true; break;
        }
        if (stamp[0]) {
            for (char *p = stamp; *p; p++) {
                if (strchr("\\/:*?\"<>|\r\n", *p)) {
                    *p = '-';
                }
            }
            snprintf(fname, sizeof(fname), "%s %s.png", owner, stamp);
        } else {
            snprintf(fname, sizeof(fname), "%s %04lu.png", owner, (unsigned long) ++seq);
        }
        path_t *dst = path_clone(gdir);
        path_push(dst, fname);
        for (uint32_t k = 2; file_exists(path_get(dst)) && (k < 100); k++) {   // the same second twice: a suffix
            path_pop(dst);
            if (stamp[0]) {
                snprintf(fname, sizeof(fname), "%s %s (%lu).png", owner, stamp, (unsigned long) k);
            } else {
                snprintf(fname, sizeof(fname), "%s %04lu (%lu).png", owner, (unsigned long) seq, (unsigned long) k);
            }
            path_push(dst, fname);
        }
        FILE *o = file_presence(path_get(dst))==FILE_PRESENCE_ABSENT ? fopen(path_get(dst), "wb") : NULL;
        if(!o)failed=true;
        if (o) {
            uint32_t left = len;
            if (fseek(f, (long) sector * 512, SEEK_SET) != 0) {
                failed=true;
            }
            while (!failed && left) {
                uint32_t n = (left > 32768) ? 32768 : left;
                if ((fread(buf, 1, n, f) != n) || (fwrite(buf, 1, n, o) != n)) {
                    break;
                }
                left -= n;
            }
            if(fclose(o) || left){failed=true;remove(path_get(dst));}
            debugf("SC64SS: screenshot %lu -> %s (%s)\n", (unsigned long) i, path_get(dst), left ? "short" : "ok");
        }
        path_free(dst);
    }
    free(buf);
    path_free(gdir);
    if(failed){fclose(f); path_free(file); return;}
    hdr[3] = 0;                                   // the file empty again
    hdr[5] = SC64SS_SHOT_HDR_SECTORS;
    memset(&hdr[8], 0, sizeof(hdr)-32u);
    if (fseek(f, 0, SEEK_SET) == 0) {
        fwrite(hdr, 1, sizeof(hdr), f);
    }
    fclose(f);
    path_free(file);
}

// SC64SS: a freshly formatted Controller Pak image (one bank), laid out the way
// libdragon's cpakfs_format writes a real one: the ID block at 0x20/0x60/0x80/0xC0
// (serial, device id 1, one bank, two checksums), the FAT at 0x100 with a backup at
// 0x200 (five reserved pages, the rest free, a checksum byte in entry 0), an empty
// note table at 0x300.
void sc64ss_pak_format (uint8_t *img, uint32_t crc1, uint32_t crc2) {
    uint8_t id[32];
    uint32_t seed = crc1 ^ (crc2 * 2654435761u) ^ (uint32_t) get_ticks();
    uint32_t sum = 0;
    memset(img, 0, SC64SS_VPAK_LEN);
    memset(id, 0, sizeof(id));
    for (int i = 0; i < 16; i++) {
        seed = seed * 1103515245u + 12345u;
        id[i] = (uint8_t) (seed >> 24);
    }
    memcpy(id + 16, "SC64SS", 6);
    id[24] = 0x00; id[25] = 0x01;      // device id
    id[26] = 0x01; id[27] = 0x00;      // one bank
    for (int i = 0; i < 28; i += 2) {
        sum += (uint32_t) ((id[i] << 8) | id[i + 1]);
    }
    sum &= 0xFFFF;
    id[28] = (uint8_t) (sum >> 8); id[29] = (uint8_t) sum;
    sum = (0xFFF2 - sum) & 0xFFFF;
    id[30] = (uint8_t) (sum >> 8); id[31] = (uint8_t) sum;
    memcpy(img + 0x20, id, 32);
    memcpy(img + 0x60, id, 32);
    memcpy(img + 0x80, id, 32);
    memcpy(img + 0xC0, id, 32);
    uint8_t *fat = img + 0x100;
    uint32_t chk = 0;
    for (int i = 5; i < 128; i++) {
        fat[2 * i] = 0;
        fat[2 * i + 1] = 3;
    }
    for (int i = 1; i < 128; i++) {
        chk += fat[2 * i] + fat[2 * i + 1];
    }
    fat[0] = 0;
    fat[1] = (uint8_t) chk;
    memcpy(img + 0x200, fat, 256);
}

// SC64SS: the accessory data CRC (polynomial 0x85) of a 32-byte block, as the controller
// answers it; the borrowed-mode server answers a read with the block's bytes and this
// word from a table on the cart (hook/monitor.S mp_read), its write path keeps the table
static uint8_t sc64ss_pak_data_crc (const uint8_t *d) {
    uint32_t crc = 0;
    for (int i = 0; i < 32; i++) {
        uint32_t x = crc ^ d[i];
        crc = 0;
        if (x & 0x80) crc ^= 0x89;
        if (x & 0x40) crc ^= 0x86;
        if (x & 0x20) crc ^= 0x43;
        if (x & 0x10) crc ^= 0xE3;
        if (x & 0x08) crc ^= 0xB3;
        if (x & 0x04) crc ^= 0x9B;
        if (x & 0x02) crc ^= 0x8F;
        if (x & 0x01) crc ^= 0x85;
    }
    return (uint8_t) (crc & 0xFF);
}

// SC64SS: the game's virtual Controller Pak: sd:/lnr-paks/<game>/<checkcode>.pak (32 KiB, a
// plain pak image the menu's Controller Pak tools can read), created formatted, loaded
// into cart memory at SC64SS_VPAK_PI with its run table after it. true = the hook may
// enable the pak (cfg spare bit 2).
static void label_path (const char *pak_path, char *out, size_t len) {
    snprintf(out, len, "%s", pak_path);
    char *dot = strrchr(out, '.');
    if (dot && (strlen(dot) == 4)) {
        strcpy(dot, ".txt");
    }
}

void sc64ss_vpak_label_store (const char *pak_path, const char *rom_name) {
    char p[160];
    char cur_name[160];
    if (!rom_name || !rom_name[0]) {
        return;
    }
    label_path(pak_path, p, sizeof(p));
    FILE *f = fopen(p, "rb");
    if (f) {
        size_t n = fread(cur_name, 1, sizeof(cur_name) - 1, f);
        fclose(f);
        cur_name[n] = '\0';
        char *nl = strpbrk(cur_name, "\r\n");
        if (nl) {
            *nl = '\0';
        }
        if (strcmp(cur_name, rom_name) == 0) {
            return;                         // the same name already
        }
    }
    f = fopen(p, "wb");
    if (f) {
        fprintf(f, "%s\n", rom_name);
        fclose(f);
    }
}

static bool sc64ss_prepare_pak (menu_t *menu) {
    static uint8_t img[SC64SS_VPAK_LEN] __attribute__((aligned(16)));
    static uint32_t table[4 + 3 * SC64SS_SD_RUNS_MAX] __attribute__((aligned(16)));
    uint64_t check_code = (uint64_t) menu->load.rom_info.check_code;
    uint32_t crc1 = (uint32_t) (check_code >> 32);
    uint32_t crc2 = (uint32_t) (check_code & 0xFFFFFFFFULL);
    uint32_t total = 0;
    bool ok = false;
    char name[48];
    path_t *dir=lnr_game_dir(menu,true);
    if(!dir)return false;
    snprintf(name, sizeof(name), "%08lX%08lX.pak", (unsigned long) crc1, (unsigned long) crc2);
    path_t *file = path_clone(dir);
    path_push(file, name);
    char *fp = path_get(file);
    FILE *f = fopen(fp, "rb");
    bool foreign = !f && file_presence(fp)!=FILE_PRESENCE_ABSENT;
    if (f) {
        long size = (fseek(f, 0, SEEK_END) == 0) ? ftell(f) : -1L;
        rewind(f);
        if ((size != 0) && (size != (long) SC64SS_VPAK_LEN)) {
            // not a plain one-bank image but a file copied here by hand: never overwritten (the
            // launch refuses before this); an empty one, a power cut while it was made, is remade
            foreign = true;
        } else {
            size_t got = fread(img, 1, SC64SS_VPAK_LEN, f);
            ok = (got == SC64SS_VPAK_LEN);
            if(!ok && size!=0) foreign=true;
        }
        fclose(f);
    }
    if (!ok && !foreign) {
        sc64ss_pak_format(img, crc1, crc2);
        f = fopen(fp, "wb");
        if (f) {
            ok = (fwrite(img, 1, SC64SS_VPAK_LEN, f) == SC64SS_VPAK_LEN);
            fclose(f);
        }
        debugf("SC64SS: pak file %s %s\n", fp, ok ? "created" : "NOT created");
    }
    if (ok) {
        sc64ss_vpak_label_store(fp, path_last_get(menu->load.rom_path));   // the game's name for the paks view
        memset(table, 0, sizeof(table));
        ok = sc64ss_state_file_runs(fp, table, &total, SC64SS_VPAK_LEN / 512);
        if (ok && (total >= SC64SS_VPAK_LEN / 512)) {
            data_cache_hit_writeback(img, sizeof(img));
            dma_write(img, SC64SS_VPAK_PI, sizeof(img));
            data_cache_hit_writeback(table, sizeof(table));
            dma_write(table, SC64SS_VPAK_PI + SC64SS_VPAK_LEN, sizeof(table));
            // the block CRCs, a word a block, for the borrowed-mode server's reads
            static uint32_t crcs[SC64SS_VPAK_LEN / 32] __attribute__((aligned(16)));
            for (uint32_t b = 0; b < SC64SS_VPAK_LEN / 32; b++) {
                crcs[b] = sc64ss_pak_data_crc(img + b * 32);
            }
            data_cache_hit_writeback(crcs, sizeof(crcs));
            dma_write(crcs, SC64SS_VPAK_CRC_PI, sizeof(crcs));
            // borrowed mode: the pak's control block starts clean ('VPK1', state 0: the
            // hook installs the game's handler patch in a service borrow, the monitor's
            // server keeps its dirty stamp and bank byte here)
            static uint32_t ctl[16] __attribute__((aligned(16)));
            memset(ctl, 0, sizeof(ctl));
            ctl[0] = 0x56504B31UL;
            // +0x38 the live word (hook.c PAK_LIVE_*): the port's channel, inserted; the
            // panel changes it in the game
            ctl[14] = (uint32_t) ((sx_port(menu->load.rom_info.settings.session) - 1) & 3) | 0x10;
            data_cache_hit_writeback(ctl, sizeof(ctl));
            dma_write(ctl, SC64SS_VPAK_CTL_PI, sizeof(ctl));
            debugf("SC64SS: virtual pak loaded from %s\n", fp);
        } else {
            debugf("SC64SS: no run table for %s\n", fp);
            ok = false;
        }
    }
    path_free(file);
    path_free(dir);
    return ok;
}

// SC64SS: the size of this game's virtual pak file on the card, -1 with no file, and its
// name (<checkcode>.pak) for a message
static long sc64ss_pak_file_size (menu_t *menu, char *name, size_t name_len) {
    uint64_t check_code = (uint64_t) menu->load.rom_info.check_code;
    snprintf(name, name_len, "%08lX%08lX.pak", (unsigned long) (check_code >> 32), (unsigned long) (check_code & 0xFFFFFFFFULL));
    char dir[LNR_DIR_CAP];
    lnr_path(dir,LNR_PAKS,menu->load.rom_info.title,check_code);
    path_t *file = path_init(menu->storage_prefix, lnr_dir_status(dir)==0 ? OLD_PAKS : dir);
    path_push(file, name);
    long size = -1L;
    FILE *f = fopen(path_get(file), "rb");
    if (f) {
        size = (fseek(f, 0, SEEK_END) == 0) ? ftell(f) : -1L;
        fclose(f);
    }
    path_free(file);
    return size;
}

static bool vpak_allowed(int port) {
    if(port<1 || port>4 || !joypad_is_connected(port-1) || joypad_get_style(port-1)!=JOYPAD_STYLE_N64)return false;
    int a=joypad_get_accessory_type(port-1);
    return a==JOYPAD_ACCESSORY_TYPE_NONE || a==JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK;
}

static bool vpak_port_holds_pak (int port) {
    joypad_port_t p = (joypad_port_t) (port - 1);
    return (port >= 1) && (port <= 4) && joypad_is_connected(p) && (joypad_get_accessory_type(p) == JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK);
}
static bool sc64ss_full_ram_title (const rom_info_t *rom_info) {
    static const char codes[][3] = {
        { 'N', 'P', 'D' },      // Perfect Dark
        { 'N', 'D', 'O' },      // Donkey Kong 64
        { 'N', 'I', 'J' },      // Indiana Jones and the Infernal Machine
        { 'N', 'R', 'U' },      // San Francisco Rush 2049
        { 'N', '3', 'T' },      // Tony Hawk's Pro Skater 3 (its high-resolution mode)
        { 'N', 'R', 'E' },      // Resident Evil 2 (its cutscenes)
    };
    for (uint32_t k = 0; k < sizeof(codes) / sizeof(codes[0]); k++) {
        if (memcmp(rom_info->game_code, codes[k], 3) == 0) {
            return true;
        }
    }
    return false;
}
#include <miniz.h>
#include "menu/session.h"
#include "menu/ui_language.h"
#include "boot/hook_blob.c"
#include "../state_id.h"
static uint64_t rom_content_check_code(path_t *path) {
    static uint8_t buf[4096] __attribute__((aligned(16)));
    return state_content_id(path,buf);
}

// SC64SS: libdragon's entry code from before it had its own boot code (2010 to early 2023)
// began, for all those years, with the stack set from the memory-size word the retail boot
// code leaves at 0x80000318: lui t0,0x8000; lw t0,0x318(t0); lui t1,0x7FFF; ori t1,t1,0xFFF0;
// addu sp,t0,t1. Such a game then copies its own exception vectors over the routine's way in
// and never comes up with it installed, so the routine stays out for it.
static bool rom_old_libdragon_entry (path_t *path) {
    static uint32_t code[64] __attribute__((aligned(16)));
    static const uint32_t stack_words[5] = { 0x3C088000, 0x8D080318, 0x3C097FFF, 0x3529FFF0, 0x0109E821 };
    FILE *f = fopen(path_get(path), "rb");
    if (f == NULL) {
        return false;
    }
    setbuf(f, NULL);
    size_t n = 0;
    if (fseek(f, 0x1000, SEEK_SET) == 0) {
        n = fread(code, sizeof(uint32_t), 64, f);
    }
    fclose(f);
    for (size_t i = 0; i + 5 <= n; i++) {
        if (memcmp(&code[i], stack_words, sizeof(stack_words)) == 0) {
            return true;
        }
    }
    return false;
}

// SC64SS: libdragon's boot code hands the game over with a `jr a0` whose delay slot sets the
// stack pointer, between the boot code and the ELF header (the menu's boot code points that
// jump at the routine's stub). The same search as boot.c's, on the file: the ELF header at a
// 256-byte boundary within the first 128 KiB, the pair exactly once before it. A boot code
// newer than this (nothing found, or more than one) keeps the routine out, so the game runs
// as it always did.
static bool rom_libdragon_handoff (path_t *path) {
    static uint32_t buf[1024] __attribute__((aligned(16)));
    FILE *f = fopen(path_get(path), "rb");
    if (f == NULL) {
        return false;
    }
    setbuf(f, NULL);
    uint32_t elf = 0;
    uint32_t found = 0;
    uint32_t prev = 0;
    for (uint32_t off = 0x1000; (off < 0x20000) && (elf == 0); off += sizeof(buf)) {
        if ((fseek(f, off, SEEK_SET) != 0) || (fread(buf, sizeof(uint32_t), 1024, f) != 1024)) {
            break;
        }
        for (uint32_t i = 0; i < 1024; i++) {
            uint32_t w = buf[i];
            if ((((off + (4 * i)) & 0xFF) == 0) && (w == 0x7F454C46UL)) {
                elf = off + (4 * i);
                break;
            }
            if ((prev == 0x00800008UL) && (((w & 0xFC1FFFFFUL) == 0x0000E825UL) || ((w & 0xFC1FFFFFUL) == 0x0000E821UL))) {
                found++;
            }
            prev = w;
        }
    }
    fclose(f);
    return (elf != 0) && (found == 1);
}


const char *lnr_ss_check(menu_t *menu, bool codes) {
    rom_info_t *r=&menu->load.rom_info;
    unsigned opts=r->settings.session;
    path_t *path=menu->load.rom_path;
    int64_t bytes=file_get_size(path_get(path));
    bool direct=bytes>(int64_t)(SC64SS_FRAME_STASH_PI-0x10000000UL);
    if(!is_memory_expanded() || bytes<=0 || bytes>64LL*1024*1024 ||
       r->features.disk_conversion || r->features.combo_rom_disk_game || r->settings.patches_enabled)
        return UI("Session unavailable for this ROM.","Sesión no disponible para esta ROM.");
    if(direct && (!(opts&SX_DIRECT)||r->libdragon))
        return UI("Large ROM. Enable flash staging in Game session.","ROM grande. Activa el uso de flash en Sesión de juego.");
    if(!direct && (opts&SX_STATES)) {
        uint32_t slots[SC64SS_SLOTS_MAX];
        if(!sc64ss_slot_table(bytes,slots,SC64SS_STATE_SLOT_LEN_B,r->libdragon))
            return UI("No space for a state in cart RAM.","La ROM no deja espacio para un estado en el cartucho.");
    }
    if(!r->check_code) {
        r->check_code=rom_content_check_code(path);
        r->check_code_from_content=true;
        if(!r->check_code) return UI("Cannot identify this ROM.","No se pudo identificar la ROM.");
    }
    if(menu->load.resume.slot && ((uint64_t)r->check_code!=
        (((uint64_t)menu->load.resume.hi<<32)|menu->load.resume.lo)))
        return UI("Wrong ROM for this state.","El estado no coincide con la ROM.");
    if(!r->features.known || r->libdragon) {
        if(r->libdragon)r->libdragon_handoff=rom_libdragon_handoff(path);
        else r->libdragon_old=rom_old_libdragon_entry(path);
        if(r->libdragon_old || (r->libdragon&&!r->libdragon_handoff))
            return UI("Unsupported libdragon boot code.","Arranque libdragon no compatible.");
    }
    if((sc64ss_full_ram_title(r)||!memcmp(r->game_code,"NP3",3)) && (codes||(opts&SX_SLOW)))
        return UI("Disable codes, sharpness and slow motion for this game.",
                  "Desactiva trucos, nitidez y cámara lenta en este juego.");
    if(sx_port(opts)){
        if(direct||!memcmp(r->game_code,"NGEE",4)||!memcmp(r->game_code,"NIJ",3))
            return UI("Disable the virtual Pak for this game.","Desactiva el Pak virtual en este juego.");
        if(vpak_port_holds_pak(sx_port(opts)))
            return UI("Physical Controller Pak detected. Choose another port.",
                      "Controller Pak físico conectado. Elige otro puerto.");
        if(!vpak_allowed(sx_port(opts)))
            return UI("Choose a connected controller with a free port or Rumble.",
                      "Elige un mando conectado sin accesorio o con Rumble.");
        char name[48];
        long size=sc64ss_pak_file_size(menu,name,sizeof(name));
        if(size>=0 && size !=(long)SC64SS_VPAK_LEN)
            return UI("Invalid virtual Pak. Keep a backup and check the file.",
                      "Pak virtual incorrecto. Guarda una copia y revisa el archivo.");
    }
    return NULL;
}
static uint32_t no_codes[2];
bool lnr_ss_arm(menu_t *menu,void (*draw_states_progress)(float)){
    unsigned opts=menu->load.rom_info.settings.session;
    bool ce_states=opts&SX_STATES, ce_vpak=sx_port(opts)>0, ce_shots=opts&SX_SHOT;
    bool ce_cheats=menu->boot_params->cheat_list!=NULL, ce_codes=ce_cheats;
    uint32_t *cheats=ce_codes ? menu->boot_params->cheat_list:no_codes;
    no_codes[0]=no_codes[1]=0;
    uint16_t ce_key_save=(opts&SX_KEYS)?0x0034:0x0830, ce_key_load=(opts&SX_KEYS)?0x0038:0x0430;
    uint16_t ce_key_panel=(opts&SX_KEYS)?0x3020:0x3010, ce_key_step=0x0020, ce_key_shot=ce_shots?0x2030:0;
    if(!ce_states)ce_key_save=ce_key_load=ce_key_panel=ce_key_step=0;
    bool ce_ok=true;
static const struct { char code[4]; bool watch_reads; bool resident; bool scratch_hi; bool lp_alt; } sc64ss_titles[] = {
        { {'N', 'B', 'K', 'E'}, false, false, false, false },     // Banjo-Kazooie
        { {'N', 'G', 'E', 'E'}, false, false, true, false },      // GoldenEye 007
        { {'N', 'P', '3', '*'}, true, false, false, true },       // Pokemon Stadium 2
    };
    bool ce_watch_reads = true;
    bool ce_resident_title = false;
    bool ce_lp_alt = false;
    bool ce_scratch_hi = false;
    for (uint32_t k = 0; k < sizeof(sc64ss_titles) / sizeof(sc64ss_titles[0]); k++) {
        if ((memcmp(menu->load.rom_info.game_code, sc64ss_titles[k].code, 3) == 0) &&
            ((sc64ss_titles[k].code[3] == '*') || (menu->load.rom_info.game_code[3] == sc64ss_titles[k].code[3]))) {
            if (!sc64ss_titles[k].watch_reads) {
                ce_watch_reads = false;
                debugf("SC64SS: %.4s boots with the watchpoint on writes only (a title on the built-in list)\n", menu->load.rom_info.game_code);
            }
            if (sc64ss_titles[k].resident) {
                ce_resident_title = true;
                debugf("SC64SS: %.4s takes the resident hook (a title on the built-in list)\n", menu->load.rom_info.game_code);
            }
            if (sc64ss_titles[k].lp_alt) {
                ce_lp_alt = true;
                debugf("SC64SS: %.4s clears the vector page at boot: the alternate layout (a title on the built-in list)\n", menu->load.rom_info.game_code);
            }
            if (sc64ss_titles[k].scratch_hi) {
                ce_scratch_hi = true;
                debugf("SC64SS: %.4s gets the monitor with its scratch at 0x2A8, and no virtual pak (a title on the built-in list)\n", menu->load.rom_info.game_code);
            }
        }
    }
    if (ce_scratch_hi && ce_vpak) {
        ce_vpak = false;                      // the pak stub's home (0x060) is inside the game's own handler
    }
    if (ce_lp_alt && ce_codes && (ce_states || ce_vpak || ce_shots)) {
        // the codes need the resident placement, and the alternate layout is the borrowed engine's
        // only (the resident engine's page is what this game clears at boot): the codes alone
        debugf("SC64SS: %.4s with codes: the codes alone, no save states, screenshots or pak\n", menu->load.rom_info.game_code);
        ce_states = false;
        ce_vpak = false;
        ce_shots = false;
    }
    menu->boot_params->watch_reads = ce_watch_reads;
    // SC64SS borrowed-RAM mode: no resident hook; the vector-page gate and the cart
    // monitor borrow the hook's home per action, for states and for the virtual pak alike
    // (the monitor serves the pak from the cart). Codes need the classic placement.
    // The Slow motion option (hook_borrowed=0 in the ROM's ini) keeps the resident hook.
    bool ce_borrowed = (ce_states || ce_vpak || ce_shots) && !(opts&SX_SLOW) && !ce_codes && !ce_resident_title;
    if (!ce_borrowed && (ce_states || ce_vpak || ce_shots) && !ce_codes && !ce_resident_title && sc64ss_full_ram_title(&menu->load.rom_info)) {
        ce_borrowed = true;                   // the resident hook's home is this game's RAM: the borrowed engine, whatever an old ini says
        debugf("SC64SS: %.4s uses all of the Expansion Pak: the borrowed engine, whatever the ini says\n", menu->load.rom_info.game_code);
    }
    if (ce_borrowed && menu->load.rom_info.libdragon) {
        ce_borrowed = false;                  // a libdragon ROM keeps the resident hook: its boot code clears all of
        debugf("SC64SS: libdragon ROM, resident placement\n");   // RAM and the borrowed placement is not settled for it yet
    }
    menu->boot_params->hook_borrowed = ce_borrowed;
    uint32_t ce_slots[SC64SS_SLOTS_MAX];
    uint32_t ce_slots_n = 0;
    int64_t rom_size = 0;
    menu->boot_params->cheat_list = NULL;
    menu->boot_params->hook_blob = NULL;
    menu->boot_params->hook_size = 0;
    menu->boot_params->boot_patches = NULL;
    menu->boot_params->boot_patch_count = 0;
    bool ce_direct = false;                   // SC64SS card-direct mode: the hook64 blob, staged in the cart's flash
    if (ce_states || ce_vpak || ce_shots) {
        // SC64SS: the engine's furniture on the cart (the frame stash, the hook staging,
        // the virtual pak, the monitor, the stash) sits from SC64SS_FRAME_STASH_PI up; a
        // ROM that reaches it (64 MiB: Conker, Resident Evil 2, Pokemon Stadium 2) gets the
        // card-direct hook when this menu carries it: resident placement, the staging copy
        // and the launch tables in the cart's flash, states and screenshots streamed to the
        // card through the data buffer, no virtual pak. Otherwise it boots without the engine.
        rom_size = file_get_size(path_get(menu->load.rom_path));
        if ((rom_size <= 0) || (rom_size > (int64_t) (SC64SS_FRAME_STASH_PI - 0x10000000UL))) {
            if (sc64ss_card_direct_rom(menu, rom_size) && (ce_states || ce_shots) && (sc64ss_hook64_blob_size <= SC64SS_HOOK_STAGING_LEN)) {
                ce_direct = true;
                if (ce_vpak) {
                    debugf("SC64SS: card-direct mode: the virtual pak is off for a %lld byte ROM\n", rom_size);
                }
                ce_vpak = false;
                // the placement as for any game: borrowed unless the Slow motion option keeps
                // the hook resident (or codes want the classic engine); the borrowed monitor
                // then runs from the cart's flash with its stash on the card
                ce_borrowed = (!(opts&SX_SLOW) || sc64ss_full_ram_title(&menu->load.rom_info)) &&
                              !ce_codes && !ce_resident_title && SC64SS_HOOK64_CB_PRESENT;   // (a refused title: borrowed whatever an old ini says)
                if (ce_lp_alt && SC64SS_HOOK64_ALT_PRESENT && !ce_codes && !ce_borrowed) {
                    ce_borrowed = true;               // the alternate layout needs the cart monitor: the borrowed engine, whatever the ini says
                    debugf("SC64SS: %.4s: the alternate layout takes the borrowed engine, whatever the ini says\n", menu->load.rom_info.game_code);
                }
                menu->boot_params->hook_borrowed = ce_borrowed;
                debugf("SC64SS: card-direct mode for a %lld byte ROM (hook64 %lu bytes, %s placement)\n", rom_size, sc64ss_hook64_blob_size, ce_borrowed ? "borrowed" : "resident");
            } else {
                debugf("SC64SS: a %lld byte ROM leaves no room on the cart, save states and the virtual pak off\n", rom_size);
                ce_states = false;
                ce_vpak = false;
                ce_shots = false;
            }
        }
    }
    const uint32_t *ce_blob = ce_direct ? sc64ss_hook64_blob : sc64ss_hook_blob;
    uint32_t ce_blob_size = ce_direct ? sc64ss_hook64_blob_size : sc64ss_hook_blob_size;
    uint32_t ce_cfg_off = ce_direct ? SC64SS_HOOK64_CFG_OFFSET : SC64SS_HOOK_CFG_OFFSET;
    if (ce_states && !ce_direct) {
        ce_slots_n = sc64ss_slot_table(rom_size, ce_slots, SC64SS_STATE_SLOT_LEN_B, menu->load.rom_info.libdragon);   // one layout for both placements
        if (ce_slots_n == 0) {
            debugf("SC64SS: no room for a state slot above a %lld byte ROM, save states off\n", rom_size);
            ce_states = false;
        } else if (ce_blob_size > SC64SS_HOOK_STAGING_LEN) {
            debugf("SC64SS: hook blob too large (%lu bytes), save states off\n", ce_blob_size);
            ce_states = false;
        }
    }
    if ((ce_vpak || ce_shots) && (ce_blob_size > SC64SS_HOOK_STAGING_LEN)) {
        ce_vpak = false;
        ce_shots = false;
    }
    if(!(ce_states||ce_vpak||ce_shots) || ce_states!=!!(opts&SX_STATES) ||
       ce_vpak!=(sx_port(opts)>0) || ce_shots!=!!(opts&SX_SHOT) ||
       (ce_cfg_off&3) || ce_cfg_off+SC64SS_HOOK_CFG_WORDS*4>ce_blob_size ||
       ce_blob[ce_cfg_off/4]!=SC64SS_HOOK_CFG_MAGIC) return false;
    menu->boot_params->cheat_list=cheats;
    {
                    menu->boot_params->hook_blob = ce_blob;
                    menu->boot_params->hook_size = ce_blob_size;
                    menu->boot_params->hook_staging_pi = ce_direct ? SC64SS_CD_STAGING_PI : SC64SS_HOOK_STAGING_PI;
                    menu->boot_params->hook_monitor_pi = (ce_direct && ce_borrowed) ? SC64SS_CD_MONITOR_PI : 0;
                    menu->boot_params->hook_lp_alt = ce_direct && ce_borrowed && ce_lp_alt && SC64SS_HOOK64_ALT_PRESENT;   // the alternate vector-page layout (the cart monitor's alt build goes with it)
                    if (ce_direct) {
                        // SC64SS card-direct: the staging image is composed in RAM and programmed
                        // into the cart's flash once everything is in it (sc64ss_cd_program)
                        sc64ss_cd_stage = malloc(SC64SS_CD_STAGE_LEN);
                        if (sc64ss_cd_stage) {
                            memset(sc64ss_cd_stage, 0xFF, SC64SS_CD_STAGE_LEN);
                            memcpy(sc64ss_cd_stage, ce_blob, ce_blob_size);
                        } else {
                            debugf("SC64SS: card-direct: no memory for the staging image\n");
                            menu->boot_params->hook_blob = NULL;
                            ce_states = false;
                            ce_shots = false;
                        }
                    } else {
                        // SC64SS: stage the hook in cart SDRAM (SC64SS_HOOK_STAGING_PI); the boot
                        // patcher copies it into RDRAM after IPL3 has run, and the reinstall stub
                        // copies it again if the game's boot-time RAM sweep wipes it.
                        data_cache_hit_writeback((void *) ce_blob, ce_blob_size);
                        dma_write(ce_blob, SC64SS_HOOK_STAGING_PI, ((ce_blob_size + 1) & ~1));
                    }
                    debugf("SC64SS hook armed, %lu bytes, %lu slots for a %lld byte ROM%s\n", ce_blob_size, ce_slots_n, rom_size, ce_direct ? " (card-direct)" : "");
                    // SC64SS: patch the hook's config block in the staged copy with the slot
                    // table (the boot patcher copies that copy into RDRAM).
                    if ((menu->boot_params->hook_blob != NULL) && (ce_cfg_off + SC64SS_HOOK_CFG_WORDS * 4 <= ce_blob_size)) {
                        static uint32_t sc64ss_cfg[SC64SS_HOOK_CFG_WORDS] __attribute__((aligned(16)));
                        memcpy(sc64ss_cfg, &ce_blob[ce_cfg_off / 4], sizeof(sc64ss_cfg));
                        if (sc64ss_cfg[0] == SC64SS_HOOK_CFG_MAGIC) {
                            for (uint32_t i = 0; i < SC64SS_SLOTS_MAX; i++) {
                                sc64ss_cfg[2 + i] = (i < ce_slots_n) ? ce_slots[i] : 0;
                            }
                            sc64ss_cfg[1] = ce_slots_n;
                            sc64ss_cfg[15] = (uint32_t) rom_size;
                            sc64ss_cfg[10] = ce_key_save;     // hook_cfg.combo_save
                            sc64ss_cfg[11] = ce_key_load;     // hook_cfg.combo_load
                            sc64ss_cfg[24] = ce_key_panel;    // hook_cfg.combo_menu
#if SC64SS_HOOK_CFG_WORDS > 44
                            sc64ss_cfg[40] = ce_key_step;     // hook_cfg.combo_step
                            sc64ss_cfg[41] = ce_key_shot;     // hook_cfg.combo_shot
                            sc64ss_cfg[42] = 0;   // allow the state files and Pak to take priority
#endif
                            // Always capture the full 8 MiB. The 4 MiB "half the
                            // freeze" shortcut trusted rom_info's Expansion Pak
                            // flag, but that database is incomplete: Banjo-Tooie
                            // (and any Pak game the DB does not list) fell through
                            // to EXPANSION_PAK_NONE, so its states caught only the
                            // lower half of RAM and the game drifted into a crash a
                            // few seconds after a load. Correctness over 0.7 s.
                            sc64ss_cfg[25] = 0;
                            /* IGR locale travels in a spare bit, never in the save format. */
                            if(ui_spanish) sc64ss_cfg[27] |= 0x01000000u;
                            /* A resident hook can be required for reasons unrelated to slow motion. */
                            if((opts&SX_SLOW) && !ce_borrowed) sc64ss_cfg[27] |= 0x04000000u;
                            if (ce_borrowed) {
                                sc64ss_cfg[25] = SC64SS_STATE_IMAGE_LEN_B;   // hook_cfg.image_len: all 8 MiB
                                sc64ss_cfg[27] |= 0x20;                      // hook_cfg.spare bit 5: borrowed
                            }
                            // hook_cfg.spare bit 22 with bits 20..21: the console's own TV type, as this menu
                            // was booted with it. The game gets its ROM's (or the TV type option's), so Exit
                            // to menu takes this one back to the bootloader: a PAL game on an NTSC console
                            // left the menu in PAL, a rolling picture on an NTSC TV
                            sc64ss_cfg[27] = (sc64ss_cfg[27] & ~0x700000UL) | 0x400000UL | (((uint32_t) get_tv_type() & 3) << 20);
                            if (ce_direct) {
                                sc64ss_cfg[27] |= 0x10000;                   // hook_cfg.spare bit 16: card-direct (for the PC tools; the blob knows)
                                if (menu->boot_params->hook_lp_alt) {
                                    sc64ss_cfg[27] |= 0x20000;               // hook_cfg.spare bit 17: the alternate vector-page layout (the hook keeps its boot words by it)
                                }
                            }
                            if (ce_states) {
                                sc64ss_prepare_state_files(menu, sc64ss_cfg, ce_slots_n, ce_borrowed,
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
                                    menu->settings.loading_progress_bar_enabled ? draw_states_progress : NULL
#else
                                    draw_states_progress
#endif
                                );
                            }
                            if(ce_states && !sc64ss_cfg[45]) ce_ok=false;
                            if(menu->load.resume.slot && (!ce_states || sc64ss_cfg[46]!=menu->load.resume.slot)) ce_ok=false;
                            if (ce_vpak && !sc64ss_prepare_pak(menu)) ce_ok=false;
                            else if(ce_vpak) {
                                /* Limit in-game choices to real, safe ports at launch. */
                                for(int j=1;j<=4;j++) if(vpak_allowed(j))sc64ss_cfg[27]|=1u<<(26+j);
                                if(!(sc64ss_cfg[27]&(1u<<(26+sx_port(opts)))))ce_ok=false;
                                sc64ss_cfg[27] |= 4;       // hook_cfg.spare bit 2: the virtual pak is in
                                sc64ss_cfg[27] |= (uint32_t) ((sx_port(opts) - 1) & 3) << 12;   // bits 12..13: its port at launch
                            }
                            if(ce_shots && !(sc64ss_cfg[42]=sc64ss_prepare_shot_file(menu,sc64ss_cfg)))ce_ok=false;
                            if (ce_direct) {
#if SC64SS_HOOK64_PRESENT
                                memcpy(sc64ss_cd_stage + ce_cfg_off, sc64ss_cfg, sizeof(sc64ss_cfg));
#if SC64SS_HOOK64_CB_PRESENT
                                if (ce_borrowed) {   // the monitor into the flash tables' block
                                    memcpy(sc64ss_cd_stage + SC64SS_CD_OFF(SC64SS_CD_MONITOR_PI), menu->boot_params->hook_lp_alt ? sc64ss_monitor64b_blob : sc64ss_monitor64_blob, menu->boot_params->hook_lp_alt ? sc64ss_monitor64b_blob_size : sc64ss_monitor64_blob_size);   // the alt layout's monitor carries the installer's alt version
                                }
#endif
                                if (!ce_ok || !sc64ss_cd_program(menu)) {
                                    debugf("SC64SS: card-direct staging failed: the game boots without the routine\n");
                                    menu->boot_params->hook_blob = NULL;
                                    menu->boot_params->hook_size = 0;
                                } else {
                                    // the cfg's mirror in the data buffer (the truth between borrows) and the
                                    // monitor's flags word zeroed: after the flash step, whose SD reads into the
                                    // flash window bounce through the buffer's first 4 KiB (measured: a mirror
                                    // written before it read back as the staging image's 0xFF padding)
                                    static uint32_t sc64ss_mirror[64] __attribute__((aligned(16)));
                                    memset(sc64ss_mirror, 0, sizeof(sc64ss_mirror));
                                    memcpy(sc64ss_mirror, sc64ss_cfg, sizeof(sc64ss_cfg));
                                    data_cache_hit_writeback(sc64ss_mirror, sizeof(sc64ss_mirror));
                                    dma_write(sc64ss_mirror, SC64SS_CD_CFG_MIRROR_PI, sizeof(sc64ss_mirror));
                                }
                                free(sc64ss_cd_stage);
                                sc64ss_cd_stage = NULL;
#endif
                            } else {
                                data_cache_hit_writeback(sc64ss_cfg, sizeof(sc64ss_cfg));
                                dma_write(sc64ss_cfg, SC64SS_HOOK_STAGING_PI + SC64SS_HOOK_CFG_OFFSET, sizeof(sc64ss_cfg));
                            }
                            if (menu->load.rom_info.check_code_from_content) {
                                // the hook tells a ROM by the check code words of its header. A ROM
                                // whose header has none gets the computed one written there (nothing
                                // of the ROM's reads those words), so its states and files agree.
                                static uint32_t sc64ss_ident[4] __attribute__((aligned(16)));
                                sc64ss_ident[0] = (uint32_t) (menu->load.rom_info.check_code >> 32);
                                sc64ss_ident[1] = (uint32_t) (menu->load.rom_info.check_code & 0xFFFFFFFFULL);
                                data_cache_hit_writeback(sc64ss_ident, sizeof(sc64ss_ident));
                                dma_write(sc64ss_ident, 0x10000010, 8);
                            }
                            if (ce_borrowed && !ce_direct) {
                                // the monitor, run in place from the cart by the vector-page gate
                                const uint32_t *mon = sc64ss_monitor_blob;
                                static uint32_t sc64ss_monitor_copy[SC64SS_MONITOR_LEN / 4] __attribute__((aligned(16)));
                                if (ce_scratch_hi) {
                                    // the same code with its register scratch at 0x2A8: the words that
                                    // differ, applied to a copy (hook_blob.c, from build.sh)
                                    memcpy(sc64ss_monitor_copy, sc64ss_monitor_blob, sc64ss_monitor_blob_size);
                                    for (uint32_t i = 0; i < sc64ss_monitor_hi_patch_pairs; i++) {
                                        sc64ss_monitor_copy[sc64ss_monitor_hi_patch[2 * i]] = sc64ss_monitor_hi_patch[2 * i + 1];
                                    }
                                    mon = sc64ss_monitor_copy;
                                }
                                data_cache_hit_writeback((void *) mon, sc64ss_monitor_blob_size);
                                dma_write(mon, SC64SS_MONITOR_PI, ((sc64ss_monitor_blob_size + 1) & ~1));
                                debugf("SC64SS: borrowed-RAM mode, monitor %lu bytes at 0x%08lX%s\n", (unsigned long) sc64ss_monitor_blob_size, (unsigned long) SC64SS_MONITOR_PI, ce_scratch_hi ? " (scratch at 0x2A8)" : "");
                                {   // the frame-buffer history the monitor keeps in the data buffer (monitor.S VIHIST):
                                    // a stale one from an earlier game cleared (the card-direct launch's mirror write covers it)
                                    static uint32_t sc64ss_vihist[4] __attribute__((aligned(16)));
                                    memset(sc64ss_vihist, 0, sizeof(sc64ss_vihist));
                                    data_cache_hit_writeback(sc64ss_vihist, sizeof(sc64ss_vihist));
                                    dma_write(sc64ss_vihist, 0x1FFE0EE0UL, sizeof(sc64ss_vihist));
                                }
                            }
                        }
                    }
                }
                // SC64SS: libultra 2.0K+ (Smash Bros, Paper Mario, Pokemon Stadium,
                // Turok 2, Resident Evil 2, Diddy Kong Racing...) writes CP0 WatchLo
                // in __osInitialize_common, which disarms the engine's watchpoint
                // before the game installs its exception handler: neither codes nor
                // the hook then ever run. Find every `mtc0 rt, $18` in the boot segment
                // (the 1 MiB IPL3 copies from ROM 0x1000 to the entry point) and have
                // the boot patcher NOP it after that copy. Nothing else in a game writes
                // WatchLo.
                {
                    static uint32_t sc64ss_boot_patches[2 * 192];
                    uint32_t n_patches = 0;
                    uint8_t *raw = malloc(65536 + 16);
                    if (raw) {
                        uint32_t *abuf = (uint32_t *) (((uintptr_t) raw + 15) & ~(uintptr_t) 15);
                        for (uint32_t off = 0; (off < 0x100000) && (n_patches < 8); off += 65536) {
                            data_cache_hit_writeback_invalidate(abuf, 65536);
                            dma_read(abuf, 0x10001000 + off, 65536);
                            for (uint32_t i = 0; (i < 65536 / 4) && (n_patches < 8); i++) {
                                if ((abuf[i] & 0xFFE0FFFF) == 0x40809000) {
                                    uint32_t ram = (uint32_t) menu->load.rom_info.boot_address + off + 4 * i;
                                    sc64ss_boot_patches[2 * n_patches] = ram;
                                    sc64ss_boot_patches[2 * n_patches + 1] = 0;
                                    n_patches++;
                                    debugf("SC64SS: WatchLo write at 0x%08lX -> nop\n", ram);
                                }
                            }
                        }
                        free(raw);
                    }
                    // SC64SS: games that inflate their libultra at boot (Mario Tennis, Excitebike
                    // 64) write WatchLo from code the scan above cannot see, and the engine's
                    // watchpoint is gone before their vectors go in (README, "The compressed-code
                    // scrub"). For those a 20-word stub at 0x2A8 (the 6105 IPL3's window: these
                    // are 6102/6103 titles) scans the inflated program for `mtc0 rt, $18`, NOPs
                    // every hit (written back, dropped from the I-cache) and goes on where the boot
                    // code was going, hooked where that code leaves its decompressor: Mario Tennis
                    // at its `j 0x80031000`, Excitebike after its four-segment inflate loop (a `jal`;
                    // the stub ends with a `j` to the same routine, ra is the jal's). The site's
                    // word is checked in the ROM first. Not at 0x200: the IPL3 leaves its epilogue
                    // at 0x200..0x2A7 (the routine it runs from RAM once it is done with the RSP's
                    // memories; the menu's patcher hooks its last jump), and Excitebike 64 checks
                    // that its first word is still 0xAC290000: with the stub over it the game set
                    // its cheat-device flag (0x800C3960) and spun a busy loop that grew by 100
                    // iterations every pass, the intro down from 30 to 3 frames a second in two
                    // minutes. 0x2A8..0x2FF is free, and the stub fits when it uses t0..t4.
                    {
                        static const struct { char code[4]; uint32_t site, word, hook, start, end, next; } scrubs[] = {
                            { "NM8E", 0x80300070, 0x0800C400, 0x080000AA, 0x80031000, 0x80200000, 0x0800C400 },
                            { "NMXE", 0x800014E8, 0x0C0006A9, 0x0C0000AA, 0x80300000, 0x80600000, 0x080006A9 },
                        };
                        static uint32_t sbuf[8] __attribute__((aligned(16)));
                        for (uint32_t k = 0; k < sizeof(scrubs) / sizeof(scrubs[0]); k++) {
                            const typeof(scrubs[0]) *s = &scrubs[k];
                            if (memcmp(menu->load.rom_info.game_code, s->code, 4) != 0) continue;
                            debugf("SC64SS: scrub table match %.4s, CIC %d, boot 0x%08lX\n", s->code, (int) rom_info_get_cic_type(&menu->load.rom_info), (unsigned long) (uint32_t) menu->load.rom_info.boot_address);
                            if (rom_info_get_cic_type(&menu->load.rom_info) == ROM_CIC_TYPE_x105) continue;
                            uint32_t rom_off = 0x1000 + (s->site - (uint32_t) menu->load.rom_info.boot_address);
                            data_cache_hit_writeback_invalidate(sbuf, sizeof(sbuf));
                            dma_read(sbuf, (0x10000000 + rom_off) & ~0xFUL, sizeof(sbuf));
                            uint32_t found = sbuf[(rom_off & 0xF) / 4];
                            if (found != s->word) {
                                debugf("SC64SS: scrub site 0x%08lX holds %08lX, not %08lX: no scrub\n", (unsigned long) s->site, (unsigned long) found, (unsigned long) s->word);
                                continue;
                            }
                            // t0..t4: caller-saved, so both sites allow them (Excitebike's site is
                            // a jal to a C function that sets its own arguments; Mario Tennis' is a
                            // jump into the inflated entry with its arguments in a0..a2), and an
                            // interrupt handler saves them, unlike k0/k1 (the exception scratch: a
                            // first stage that runs with interrupts on, Excitebike's, wrecked the
                            // walk's pointers until the stub ran with Status cleared; no need now).
                            const uint32_t stub[20] = {
                                0x3C080000 | (s->start >> 16),          // 0x2A8 lui  t0, hi(start)
                                0x35080000 | (s->start & 0xFFFF),       // 0x2AC ori  t0, t0, lo(start)
                                0x3C090000 | (s->end >> 16),            // 0x2B0 lui  t1, hi(end)
                                0x35290000 | (s->end & 0xFFFF),         // 0x2B4 ori  t1, t1, lo(end)
                                0x3C0BFFE0,                             // 0x2B8 lui  t3, 0xFFE0
                                0x356BFFFF,                             // 0x2BC ori  t3, t3, 0xFFFF     (the mask: rt out)
                                0x3C0C4080,                             // 0x2C0 lui  t4, 0x4080
                                0x358C9000,                             // 0x2C4 ori  t4, t4, 0x9000     (mtc0 rt, $18)
                                0x8D0A0000,                             // 0x2C8 lw   t2, 0(t0)          (L)
                                0x014B5024,                             // 0x2CC and  t2, t2, t3
                                0x154C0004,                             // 0x2D0 bne  t2, t4, next
                                0x00000000,                             // 0x2D4 nop
                                0xAD000000,                             // 0x2D8 sw   zero, 0(t0)        (mtc0 rt, $18 -> nop)
                                0xBD190000,                             // 0x2DC cache Hit_Writeback_D, 0(t0)
                                0xBD100000,                             // 0x2E0 cache Hit_Invalidate_I, 0(t0)
                                0x25080004,                             // 0x2E4 addiu t0, t0, 4        (next)
                                0x1509FFF7,                             // 0x2E8 bne  t0, t1, L
                                0x00000000,                             // 0x2EC nop
                                s->next,                                // 0x2F0 j    where the boot code was going
                                0x00000000,                             // 0x2F4 nop
                            };
                            for (uint32_t i = 0; i < 20; i++) {
                                sc64ss_boot_patches[2 * n_patches] = 0x800002A8 + 4 * i;
                                sc64ss_boot_patches[2 * n_patches + 1] = stub[i];
                                n_patches++;
                            }
                            sc64ss_boot_patches[2 * n_patches] = s->site;
                            sc64ss_boot_patches[2 * n_patches + 1] = s->hook;
                            n_patches++;
                            debugf("SC64SS: compressed-code scrub for %.4s: site 0x%08lX, scan 0x%08lX..0x%08lX, stub at 0x2A8\n", s->code, (unsigned long) s->site, (unsigned long) s->start, (unsigned long) s->end);
                            break;
                        }
                    }
                    // A boot patch can also plant a probe in a game's own code (a generator script
                    // emits such a list: Indiana Jones' page-in handler dumping its registers to the
                    // cart buffer). Nothing of that stays in the build.
#if SC64SS_PDPROBE
                    // SC64SS diagnostics (SC64SS_PDPROBE, build_ce.sh): Perfect Dark boot probe.
                    // A stub at RAM 0x200 (the 6105 IPL3 window; PD reads only its word 0x2E8)
                    // calls osInitialize in PD's place and then writes 'INI2', Cause and Status
                    // to the cart buffer +0x1FD0 through the vector-page PIO writer at 0x130
                    // (borrowed mode), both reached through PD's TLB alias 0x70000000; the
                    // call at 0x8000182C in PD's boot segment is redirected to the stub.
                    if (memcmp(menu->load.rom_info.game_code, "NPDE", 4) == 0) {
                        static const uint32_t pdprobe_stub[] = {
                            0x27BDFFE0, 0xAFBF001C, 0x0C0016D8, 0x00000000, 0x3C04BFFF, 0x24840010,
                            0x3C055F55, 0x0C00004C, 0x24A54E4C, 0x3C054F43, 0x0C00004C, 0x24A54B5F,
                            0x3C04BFFE, 0x24841FD0, 0x3C05494E, 0x0C00004C, 0x24A54932, 0x24840004,
                            0x0C00004C, 0x40056800, 0x24840004, 0x0C00004C, 0x40056000, 0x40084800,
                            0x3C090400, 0x01094021, 0x40885800, 0x8FBF001C, 0x27BD0020, 0x03E00008,
                            0x00000000
                        };
                        static const uint32_t pdprobe_stub2[] = {
                            0x00808025, 0x3C04BFFF, 0x24840010, 0x3C055F55, 0x0C00004C, 0x24A54E4C,
                            0x3C054F43, 0x0C00004C, 0x24A54B5F, 0x3C04BFFE, 0x24841FE0, 0x3C055448,
                            0x0C00004C, 0x24A55231, 0x02002025, 0x080006A9, 0x00000000
                        };
                        for (uint32_t i = 0; i < sizeof(pdprobe_stub) / sizeof(pdprobe_stub[0]); i++) {
                            sc64ss_boot_patches[2 * n_patches] = 0x80000200 + 4 * i;
                            sc64ss_boot_patches[2 * n_patches + 1] = pdprobe_stub[i];
                            n_patches++;
                        }
                        for (uint32_t i = 0; i < sizeof(pdprobe_stub2) / sizeof(pdprobe_stub2[0]); i++) {
                            sc64ss_boot_patches[2 * n_patches] = 0x80000280 + 4 * i;
                            sc64ss_boot_patches[2 * n_patches + 1] = pdprobe_stub2[i];
                            n_patches++;
                        }
                        sc64ss_boot_patches[2 * n_patches] = 0x80001878;    // the main thread's entry -> stub 2 (addiu a2, a2, 0x0280)
                        sc64ss_boot_patches[2 * n_patches + 1] = 0x24C60280;
                        n_patches++;
                        sc64ss_boot_patches[2 * n_patches] = 0x8000182C;
                        sc64ss_boot_patches[2 * n_patches + 1] = 0x0C000080;    // jal 0x70000200
                        n_patches++;
                        debugf("SC64SS: PD boot probe planted (%lu patches)\n", (unsigned long) n_patches);
                    }
#endif
                    menu->boot_params->boot_patches = n_patches ? sc64ss_boot_patches : NULL;
                    menu->boot_params->boot_patch_count = n_patches;
    }
    return ce_ok && menu->boot_params->hook_blob!=NULL;
}
