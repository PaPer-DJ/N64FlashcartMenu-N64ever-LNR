/* Host tests for the actual list reader, writer and path implementation.
   Run in a disposable directory. No real SD card or N64 hardware needed. */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "utils/fs.h"

static int ram = 4;
int get_memory_size(void) { return ram << 20; }
static int fail_rename;
int f_rename(const char *src, const char *dst) {
    if (fail_rename && --fail_rename == 0) return -1;
    return access(dst, F_OK) == 0 ? -1 : rename(src, dst);
}
int f_unlink(const char *p) { return unlink(p); }
char *strip_fs_prefix(char *p) { return p; }
file_presence_t file_presence(char *p) {
    struct stat st;
    if (stat(p, &st) == 0)
        return S_ISREG(st.st_mode) ? FILE_PRESENCE_PRESENT : FILE_PRESENCE_UNKNOWN;
    return errno == ENOENT ? FILE_PRESENCE_ABSENT : FILE_PRESENCE_UNKNOWN;
}

/* Model a remaining heap budget after menu, video, audio and font setup.
   Only application-level allocations are charged, with per-block overhead.
   The 96 KiB probe is charged too. */
static size_t used, peak, budget = 384 * 1024;
static int fail_after = -1;
static void *limited_malloc(size_t n) {
    size_t bytes = (n + 15u) & ~(size_t)7u;
    if (used + bytes > budget || fail_after == 0) return NULL;
    if (fail_after > 0) --fail_after;
    size_t *p = malloc(bytes);
    assert(p);
    *p = bytes;
    used += bytes;
    if (peak < used) peak = used;
    return p + 1;
}
static void limited_free(void *p) {
    if (!p) return;
    size_t *raw = (size_t *)p - 1;
    assert(used >= *raw);
    used -= *raw;
    free(raw);
}
static void *limited_calloc(size_t count, size_t size) {
    void *p = limited_malloc(count * size);
    if (p) memset(p, 0, count * size);
    return p;
}
static void *limited_realloc(void *old, size_t n) {
    void *p = limited_malloc(n);
    if (p && old) {
        size_t size = ((size_t *)old)[-1] - sizeof(size_t);
        memcpy(p, old, size < n ? size : n);
        limited_free(old);
    }
    return p;
}
static char *limited_strdup(const char *s) {
    char *p = limited_malloc(strlen(s) + 1);
    return p ? strcpy(p, s) : NULL;
}
#define malloc limited_malloc
#define calloc limited_calloc
#define free limited_free
#define realloc limited_realloc
#define strdup limited_strdup
#include "../src/menu/path.c"
#include "../src/menu/bookkeeping.c"
#undef malloc
#undef calloc
#undef free
#undef realloc
#undef strdup

static bookkeeping_t b;
static const char fav[] = "favorites.ini", hist[] = "history.ini";
static void put(const char *path, const char *s) {
    FILE *f = fopen(path, "wb");
    assert(f && fputs(s, f) >= 0 && !fclose(f));
}
static void check(const char *path, const char *s) {
    char buf[1024] = {0};
    FILE *f = fopen(path, "rb");
    assert(f && fread(buf, 1, sizeof(buf), f) == strlen(s) && !fclose(f));
    assert(!strcmp(buf, s));
}
static void fixture(const char *path, const char *group, int count) {
    FILE *f = fopen(path, "wb");
    assert(f);
    fprintf(f, "[%s]\r\n", group);
    for (int i = 0; i < count; ++i)
        fprintf(f, "%d_primary_path = sd:/Nintendo 64/Favorites/Example game %04d (USA) (Rev 1).z64\r\n"
                   "%d_secondary_path = \r\n%d_type = 1\r\n%d_game_code = ABCD\r\n"
                   "%d_presents_as = 2\r\n%d_sort_initial = E\r\n%d_sort_name = Example game\r\n",
                   i, i, i, i, i, i, i, i);
    assert(!fclose(f));
}

int main(void) {
    char dir[] = "/tmp/n64-list-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    bookkeeping_init(fav, hist, NULL);
    size_t base = used;
    bookkeeping_load(&b);
    assert(!bookkeeping_favorites_unavailable() && used == base);
    assert(!b.favorite_items[0].primary_path && !b.history_items[63].secondary_path);

    fixture(hist, "history", HISTORY_COUNT);
    fixture(fav, "favorite", FAVORITES_COUNT);
    for (int pass = 0; pass < 3; ++pass) {
        bookkeeping_load(&b);
        assert(!bookkeeping_favorites_unavailable());
        for (int i = 0; i < FAVORITES_COUNT; ++i) {
            bookkeeping_item_t *it = &b.favorite_items[i];
            char code[20];
            snprintf(code, sizeof(code), "game %04d", i);
            assert(it->primary_path && strstr(path_get(it->primary_path), code));
            assert(!it->secondary_path && !strcmp(it->game_code, "ABCD"));
            assert(it->sort_initial == 'E' && it->presents_as == 2);
            assert(!strcmp(it->sort_name, "Example game"));
        }
        assert(b.history_items[HISTORY_COUNT-1].primary_path);
        bookkeeping_save(&b);
    }
    printf("2048 favorites + 64 history: %zu bytes retained, %zu peak including headroom probe\n", used, peak);
    path_t *primary = path_create("sd:/Disk #1; (J) \"A\".ndd");
    path_t *secondary = path_create("sd:/Base game (J).z64");
    assert(bookkeeping_favorite_add_nosave(&b, primary, secondary, BOOKKEEPING_TYPE_DISK));
    assert(bookkeeping_favorite_add_nosave(&b, primary, secondary, BOOKKEEPING_TYPE_DISK));
    bookkeeping_favorite_remove_nosave(&b, 1);
    bookkeeping_save_favorites(&b);
    bookkeeping_load(&b);
    assert(path_are_match(primary, b.favorite_items[0].primary_path));
    assert(path_are_match(secondary, b.favorite_items[0].secondary_path));
    assert(strstr(path_get(b.favorite_items[1].primary_path), "0001"));
    assert(!b.favorite_items[FAVORITES_COUNT - 1].primary_path);
    assert(bookkeeping_favorite_add_nosave(&b, b.favorite_items[10].primary_path, NULL, BOOKKEEPING_TYPE_ROM));
    assert(strstr(path_get(b.favorite_items[0].primary_path), "0010"));
    path_free(primary);
    path_free(secondary);
    bookkeeping_favorite_clear_all(&b);
    bookkeeping_history_clear_all(&b);
    bookkeeping_load(&b);
    assert(used == base);

    const char raw[] = "[favorite]\n0_primary_path = sd:/Keep.z64\n0_type = 1\n"
                       "1_primary_path = sd:/More.z64\n1_type = 1\n";
    put(fav, raw);
    /* Fail both allocations of each path, then the working-space probe. */
    for (int i = 0; i <= 4; ++i) {
        fail_after = i;
        bookkeeping_load(&b);
        fail_after = -1;
        assert(used == base && bookkeeping_favorites_unavailable());
        bookkeeping_favorite_clear_all(&b);
        check(fav, raw);
    }
    bookkeeping_load(&b);
    assert(!bookkeeping_favorites_unavailable());
    fail_rename = 2;
    bookkeeping_favorite_remove(&b, 1);
    check(fav, raw);
    assert(!rename(fav, "favorites.ini.lnr-bak"));
    bookkeeping_load(&b);
    check(fav, raw);
    assert(b.favorite_items[1].primary_path);
    put(fav, "[favorite]\n0_primary_path = sd:/unfinished");
    bookkeeping_load(&b);
    assert(bookkeeping_favorites_unavailable());
    bookkeeping_save(&b);
    check(fav, "[favorite]\n0_primary_path = sd:/unfinished");
    assert(!unlink(fav) && !unlink(hist));
    put("legacy.ini", "[history]\n0_type = 1\n0_primary_path = sd:/Example.z64\n"
                      "[favorite]\n0_primary_path = 'sd:/Game #1.z64' ; comment\n0_type=1");
    bookkeeping_init(fav, hist, "legacy.ini");
    bookkeeping_load(&b);
    assert(!strcmp(path_get(b.favorite_items[0].primary_path), "sd:/Game #1.z64"));
    assert(!strcmp(path_get(b.history_items[0].primary_path), "sd:/Example.z64"));
    ram = 8;
    bookkeeping_load(&b);
    assert(!strcmp(path_get(b.favorite_items[0].primary_path), "sd:/Game #1.z64"));
    assert(!strcmp(path_get(b.history_items[0].primary_path), "sd:/Example.z64"));
    path_t *folder = path_init("sd:/", "Test");
    path_t *child = path_try_child(folder, "Example.z64");
    path_push(child, "more");
    assert(!strcmp(path_get(child), "sd:/Test/Example.z64/more"));
    assert(child->root == child->buffer + 3);
    path_free(folder);
    path_free(child);
    bookkeeping_favorite_clear_all(&b);
    bookkeeping_history_clear_all(&b);
    bookkeeping_init(NULL, NULL, NULL);
    assert(!used);
    assert(!unlink(fav) && !unlink(hist) && !unlink("legacy.ini"));
    assert(!chdir("/") && !rmdir(dir));
    puts("Bookkeeping tests passed");
    return 0;
}
