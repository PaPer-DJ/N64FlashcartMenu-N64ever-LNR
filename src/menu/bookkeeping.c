/**
 * @file bookkeeping.c
 * @brief Persist favorites and history without building a second copy of the lists.
 */
#include <libdragon.h>
#include <fatfs/ff.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bookkeeping.h"
#ifdef N64
#include "sound.h"
#endif
#include "utils/fs.h"

static char *favorites_path, *history_path, *legacy_path;
static bool favorites_write_blocked, history_write_blocked;
static bool paths_ready;

void bookkeeping_init(const char *fav, const char *hist, const char *legacy) {
    free(favorites_path);
    free(history_path);
    free(legacy_path);
    favorites_path = fav ? strdup(fav) : NULL;
    history_path = hist ? strdup(hist) : NULL;
    legacy_path = legacy ? strdup(legacy) : NULL;
    paths_ready = (!fav || favorites_path) && (!hist || history_path) && (!legacy || legacy_path);
    favorites_write_blocked = history_write_blocked = true;
}

/* Empty items and unused secondary paths own no heap memory. This also
   handles a reload after an aborted folder import, or a partial read. */
static void clear_item(bookkeeping_item_t *it) {
    path_free(it->primary_path);
    path_free(it->secondary_path);
    *it = (bookkeeping_item_t){0};
}

static void clear_list(bookkeeping_item_t *list, int count) {
    for (int i = 0; i < count; ++i) clear_item(&list[i]);
}

static char *skip_space(char *s) {
    return s + strspn(s, " \t");
}

static void rtrim(char *s) {
    size_t n = strlen(s);
    while (n && (s[n-1] == ' ' || s[n-1] == '\t')) s[--n] = 0;
}

/* Same quoted values and inline comments as ini_parser, parsed in place.
   Never silently truncate a path, even if an input line is malformed. */
static char *parse_value(char *s) {
    s = skip_space(s);
    if (*s != '"' && *s != '\'') {
        s[strcspn(s, ";#")] = 0;
        rtrim(s);
        return s;
    }
    char quote = *s++;
    char *start = s, *out = s;
    while (*s && *s != quote) {
        if (*s == '\\' && (s[1] == quote || s[1] == '\\')) ++s;
        *out++ = *s++;
    }
    if (!*s) return NULL;
    s = skip_space(s + 1);
    if (*s && *s != ';' && *s != '#') return NULL;
    *out = 0;
    return start;
}

static bool load_field(bookkeeping_item_t *it, const char *field, const char *value) {
    if (!strcmp(field, "primary_path") || !strcmp(field, "secondary_path")) {
        path_t **p = field[0] == 'p' ? &it->primary_path : &it->secondary_path;
        path_free(*p);
        *p = *value ? path_try_compact(value) : NULL;
        return !*value || *p;
    }
    if (!strcmp(field, "type") || !strcmp(field, "presents_as")) {
        char *end;
        errno = 0;
        long v = strtol(value, &end, 10);
        if (errno || end == value || *end || v < INT_MIN || v > INT_MAX) return false;
        if (field[0] == 't') {
            if (v < BOOKKEEPING_TYPE_EMPTY || v > BOOKKEEPING_TYPE_DISK) return false;
            it->bookkeeping_type = (bookkeeping_item_types_t)v;
        } else {
            it->presents_as = v>=0 && v<=3 ? (short)v : 0;
        }
    } else if (!strcmp(field, "game_code")) {
        if (strlen(value) >= sizeof(it->game_code)) return false;
        strcpy(it->game_code, value);
    } else if (!strcmp(field, "sort_initial")) {
        it->sort_initial = value[0];
    } else if (!strcmp(field, "sort_name")) {
        if (strlen(value) >= sizeof(it->sort_name)) return false;
        strcpy(it->sort_name, value);
    }
    return true;
}

typedef struct {
    bookkeeping_item_t *items;
    int count;
    const char *group;
    bool active, found, other;
} list_reader_t;

static bool read_line(list_reader_t *reader, char *line) {
    char *s = skip_space(line);
    if (!*s || *s == ';' || *s == '#') return true;
    if (*s == '[') {
        char *end = strchr(++s, ']');
        if (!end) return false;
        *end = 0;
        reader->active = !strcmp(s, reader->group);
        reader->found |= reader->active;
        reader->other |= !strcmp(s, "history") || !strcmp(s, "favorite");
        return true;
    }
    if (!reader->active) return reader->other;
    char *field;
    errno = 0;
    long idx = strtol(s, &field, 10);
    if (errno || field == s || *field != '_' || idx < 0 || idx >= reader->count) return false;
    ++field;
    char *eq = strchr(field, '=');
    if (!eq) return false;
    *eq = 0;
    rtrim(field);
    char *value = parse_value(eq + 1);
    return value && load_field(&reader->items[idx], field, value);
}

/* Bound temporary storage even for a 2048-entry favorites.ini. Both
   split files and the old combined file can have unordered keys. */
#define LIST_LINE_SIZE 2048
static bool read_list(FILE *file, list_reader_t *reader, bool legacy) {
    char chunk[1024], line[LIST_LINE_SIZE];
    size_t used = 0;
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), file)) != 0) {
        for (size_t i = 0; i < n; ++i) {
            char c = chunk[i];
            if (c == '\n' || c == '\r') {
                line[used] = 0;
                if (used && !read_line(reader, line)) return false;
                used = 0;
            } else {
                if (!c || used == sizeof(line) - 1) return false;
                line[used++] = c;
            }
        }
    }
    if (ferror(file) || !feof(file)) return false;
    line[used] = 0;
    if (used && !read_line(reader, line)) return false;
    /* Empty lists were saved as zero-byte files by earlier builds. */
    if (!reader->found && !(legacy && reader->other) && ftell(file) != 0) return false;
    /* Keep live entries compact. A half-written item is never safe to save. */
    int next = 0;
    for (int i = 0; i < reader->count; i++) {
        bookkeeping_item_t *it = &reader->items[i];
        if (it->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) {
            if (it->primary_path || it->secondary_path) return false;
            continue;
        }
        if (!it->primary_path) return false;
        if (i != next) {
            reader->items[next] = *it;
            *it = (bookkeeping_item_t){0};
        }
        ++next;
    }
    return true;
}

/* A writer stages one complete list before replacing its predecessor.
   FatFs rename does not replace an existing file. */
#define LIST_FILE_SIZE 320
static bool side_path(char *out, const char *path, const char *suffix) {
    int len = snprintf(out, LIST_FILE_SIZE, "%s%s", path, suffix);
    return len > 0 && len < LIST_FILE_SIZE;
}

static file_presence_t list_presence(char *path) {
    if (!path) return FILE_PRESENCE_UNKNOWN;
    file_presence_t present = file_presence(path);
    if (present != FILE_PRESENCE_ABSENT) return present;
    /* A power cut between the two renames leaves the old list here. */
    char backup[LIST_FILE_SIZE];
    if (!side_path(backup, path, ".lnr-bak")) return FILE_PRESENCE_UNKNOWN;
    file_presence_t old = file_presence(backup);
    if (old != FILE_PRESENCE_PRESENT) return old;
    return f_rename(strip_fs_prefix(backup), strip_fs_prefix(path)) == FR_OK
        ? FILE_PRESENCE_PRESENT : FILE_PRESENCE_UNKNOWN;
}

static bool load_list(bookkeeping_item_t *items, int count, char *path,
                      const char *group, bool *migrate) {
    clear_list(items, count);
    *migrate = false;
    if (!paths_ready) return false;
    file_presence_t present = list_presence(path);
    if (present == FILE_PRESENCE_UNKNOWN) return false;
    if (present == FILE_PRESENCE_ABSENT) {
        if (!legacy_path) return true;
        file_presence_t old = file_presence(legacy_path);
        if (old == FILE_PRESENCE_ABSENT) return true;
        if (old == FILE_PRESENCE_UNKNOWN) return false;
        path = legacy_path;
        *migrate = true;
    }
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    list_reader_t reader = { .items = items, .count = count, .group = group };
    bool ok = read_list(f, &reader, *migrate);
    if (fclose(f) != 0) ok = false;
    /* Leave working space for menus and audio on 4 MiB machines, even
       when the last path just barely fitted. Release the probe immediately. */
    if (ok && get_memory_size() < (8 << 20) && count == FAVORITES_COUNT) {
        void *probe = malloc(96 * 1024);
        if (!probe) ok = false;
        free(probe);
    }
    if (!ok) {
        clear_list(items, count);
        debugf("[BOOKKEEPING] Incomplete %s, leaving file untouched\n", group);
    }
    return ok;
}

bool bookkeeping_favorites_unavailable(void) {
    return favorites_write_blocked;
}

bool bookkeeping_lists_available(void) {
    return !favorites_write_blocked && !history_write_blocked;
}

void bookkeeping_load(bookkeeping_t *book) {
    bool migrate_hist, migrate_fav;
    history_write_blocked = !load_list(book->history_items, HISTORY_COUNT, history_path,
                                       "history", &migrate_hist);
    favorites_write_blocked = !load_list(book->favorite_items, FAVORITES_COUNT, favorites_path,
                                         "favorite", &migrate_fav);
    if (migrate_hist && !history_write_blocked) bookkeeping_save_history(book);
    if (migrate_fav && !favorites_write_blocked) bookkeeping_save_favorites(book);
}

/* No in-memory key/value tree during a save. Quoting also preserves tabs,
   delimiters, backslashes and quotes in filenames across old and new builds. */
static bool write_string(FILE *f, int i, const char *key, const char *value) {
    if (strpbrk(value, "\r\n")) return false;
    size_t len = strlen(value);
    if (len > (LIST_LINE_SIZE - 64) / 2) return false;
    bool quote = strpbrk(value, ";#\"'") != NULL ||
                 (len && (strchr(" \t", value[0]) || strchr(" \t", value[len-1])));
    if (!quote) return fprintf(f, "%d_%s = %s\n", i, key, value) >= 0;
    if (fprintf(f, "%d_%s = \"", i, key) < 0) return false;
    for (; *value; ++value) {
        if ((*value == '\\' || *value == '"') && fputc('\\', f) == EOF) return false;
        if (fputc(*value, f) == EOF) return false;
    }
    return fputs("\"\n", f) >= 0;
}

static bool skip_item(const unsigned char *skip, int i) {
    return skip && (skip[i >> 3] & (1u << (i & 7)));
}

static bool write_list(FILE *f, const bookkeeping_item_t *items, int count, const char *group,
                       const unsigned char *skip) {
    if (fprintf(f, "[%s]\n", group) < 0) return false;
    int next = 0;
    for (int slot = 0; slot < count; ++slot) {
#ifdef N64
        if ((slot & 15) == 0) sound_checkpoint();
#endif
        const bookkeeping_item_t *it = &items[slot];
        if (it->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY || skip_item(skip, slot)) continue;
        int i = skip ? next++ : slot;
        if (!path_has_value(it->primary_path)) return false;
        if (!write_string(f, i, "primary_path", path_get(it->primary_path)) ||
            !write_string(f, i, "secondary_path", it->secondary_path ? path_get(it->secondary_path) : "") ||
            fprintf(f, "%d_type = %d\n", i, (int)it->bookkeeping_type) < 0) return false;
        if (it->game_code[0] && !write_string(f, i, "game_code", it->game_code)) return false;
        if (it->presents_as && fprintf(f, "%d_presents_as = %d\n", i, it->presents_as) < 0) return false;
        char initial[2] = {it->sort_initial, 0};
        if (initial[0] && !write_string(f, i, "sort_initial", initial)) return false;
        if (it->sort_name[0] && !write_string(f, i, "sort_name", it->sort_name)) return false;
    }
    return !ferror(f);
}

static bool save_list(const bookkeeping_item_t *items, int count, char *path, const char *group,
                      const unsigned char *skip) {
    char tmp[LIST_FILE_SIZE], backup[LIST_FILE_SIZE];
    if (!path || !side_path(tmp, path, ".lnr-tmp") || !side_path(backup, path, ".lnr-bak")) return false;
    file_presence_t present = list_presence(path);
    if (present == FILE_PRESENCE_UNKNOWN) return false;
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = write_list(f, items, count, group, skip);
    if (fclose(f) != 0) ok = false;
    char *dest = strip_fs_prefix(path), *stage = strip_fs_prefix(tmp), *old = strip_fs_prefix(backup);
    if (!ok) { f_unlink(stage); return false; }
    if (present == FILE_PRESENCE_PRESENT) {
        if (file_presence(backup) == FILE_PRESENCE_PRESENT && f_unlink(old) != FR_OK) return false;
        if (f_rename(dest, old) != FR_OK) return false;
    }
    if (f_rename(stage, dest) != FR_OK) {
        if (present == FILE_PRESENCE_PRESENT) f_rename(old, dest);
        return false;
    }
    if (present == FILE_PRESENCE_PRESENT) f_unlink(old);
    return true;
}

/* Filter during staging. Do not copy the full Favorites array on a 4 MiB
   machine, and never unlink game, disk, artwork, or save files. */
bool bookkeeping_prune(bookkeeping_t *book, bool history, const unsigned char *skip) {
    if (!skip || (history ? history_write_blocked : favorites_write_blocked)) return false;
    bookkeeping_item_t *list = history ? book->history_items : book->favorite_items;
    int count = history ? HISTORY_COUNT : FAVORITES_COUNT;
    if (!save_list(list, count, history ? history_path : favorites_path,
                   history ? "history" : "favorite", skip)) return false;
    int next = 0;
    for (int i = 0; i < count; ++i) {
        if (skip_item(skip, i)) clear_item(&list[i]);
        if (list[i].bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) continue;
        if (next != i) list[next] = list[i];
        ++next;
    }
    memset(list + next, 0, (count - next) * sizeof(*list));
    return true;
}

void bookkeeping_save_history(bookkeeping_t *book) {
    if (history_write_blocked || !save_list(book->history_items, HISTORY_COUNT, history_path, "history", NULL))
        debugf("[BOOKKEEPING] history not saved\n");
}

bool bookkeeping_save_favorites(bookkeeping_t *book) {
    if (favorites_write_blocked || !save_list(book->favorite_items, FAVORITES_COUNT, favorites_path, "favorite", NULL)) {
        debugf("[BOOKKEEPING] favorites not saved\n");
        return false;
    }
    return true;
}

bool bookkeeping_library_toggle(bookkeeping_t *book, const bookkeeping_item_t *item, int pos) {
    if (favorites_write_blocked || !item || !path_has_value(item->primary_path)) return false;
    bookkeeping_item_t *list=book->favorite_items;
    if (pos==-1) {
        if (list[FAVORITES_COUNT-1].bookkeeping_type!=BOOKKEEPING_TYPE_EMPTY ||
            !bookkeeping_favorite_add_nosave(book,item->primary_path,item->secondary_path,item->bookkeeping_type))
            return false;
        list[0].save_mark=item->save_mark;
        if (bookkeeping_save_favorites(book)) return true;
        bookkeeping_favorite_remove_nosave(book,0);
        return false;
    }
    if ((unsigned)pos>=FAVORITES_COUNT || !path_are_match(list[pos].primary_path,item->primary_path)) return false;
    /* Retain both paths until the new list is on disk. Roll back in place
       if writing or renaming the temporary file fails. */
    bookkeeping_item_t saved=list[pos];
    size_t tail=(FAVORITES_COUNT-pos-1)*sizeof(*list);
    memmove(list+pos,list+pos+1,tail);
    list[FAVORITES_COUNT-1]=(bookkeeping_item_t){0};
    if (bookkeeping_save_favorites(book)) {
        clear_item(&saved);
        return true;
    }
    memmove(list+pos+1,list+pos,tail);
    list[pos]=saved;
    return false;
}

void bookkeeping_save(bookkeeping_t *book) {
    bookkeeping_save_history(book);
    bookkeeping_save_favorites(book);
}

/* Transfer ownership on reordering. Copying both paths in all 2048 slots
   for every insertion caused heavy allocator churn even for short lists. */
static bool insert_top(bookkeeping_item_t *list, int count, path_t *primary,
                       path_t *secondary, bookkeeping_item_types_t type) {
    if (!path_has_value(primary) || type == BOOKKEEPING_TYPE_EMPTY) return false;
    int pos = 0;
    while (pos < count && list[pos].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
        if (list[pos].bookkeeping_type == type && path_are_match(list[pos].primary_path, primary)
                && path_are_match(list[pos].secondary_path, secondary)) break;
        pos++;
    }
    bookkeeping_item_t head;
    if (pos < count && list[pos].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
        if (!pos) return true;
        head = list[pos];
    } else {
        /* Prepare both paths before evicting or shifting anything. */
        head = (bookkeeping_item_t){ .bookkeeping_type = type };
        head.primary_path = path_try_compact(path_get(primary));
        if (!head.primary_path) return false;
        if (path_has_value(secondary)) {
            head.secondary_path = path_try_compact(path_get(secondary));
            if (!head.secondary_path) { clear_item(&head); return false; }
        }
        if (pos == count) --pos;
        clear_item(&list[pos]);
    }
    memmove(list + 1, list, pos * sizeof(*list));
    list[0] = head;
    return true;
}

void bookkeeping_history_add(bookkeeping_t *book, path_t *primary, path_t *secondary, bookkeeping_item_types_t type) {
    if (!history_write_blocked && insert_top(book->history_items, HISTORY_COUNT, primary, secondary, type))
        bookkeeping_save_history(book);
}

bool bookkeeping_favorite_add_nosave(bookkeeping_t *book, path_t *primary, path_t *secondary, bookkeeping_item_types_t type) {
    return !favorites_write_blocked && insert_top(book->favorite_items, FAVORITES_COUNT, primary, secondary, type);
}

void bookkeeping_favorite_add(bookkeeping_t *book, path_t *primary, path_t *secondary, bookkeeping_item_types_t type) {
    if (bookkeeping_favorite_add_nosave(book, primary, secondary, type))
        bookkeeping_save_favorites(book);
}

void bookkeeping_favorite_remove_nosave(bookkeeping_t *book, int selection) {
    if (selection < 0 || selection >= FAVORITES_COUNT) return;
    bookkeeping_item_t *list = book->favorite_items;
    if (list[selection].bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) return;
    clear_item(&list[selection]);
    memmove(list + selection, list + selection + 1, (FAVORITES_COUNT - selection - 1) * sizeof(*list));
    list[FAVORITES_COUNT - 1] = (bookkeeping_item_t){0};
}

void bookkeeping_favorite_remove(bookkeeping_t *book, int selection) {
    if (selection < 0 || selection >= FAVORITES_COUNT ||
            book->favorite_items[selection].bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) return;
    bookkeeping_favorite_remove_nosave(book, selection);
    bookkeeping_save_favorites(book);
}

void bookkeeping_favorite_clear_all(bookkeeping_t *book) {
    clear_list(book->favorite_items, FAVORITES_COUNT);
    bookkeeping_save_favorites(book);
}

void bookkeeping_history_clear_all(bookkeeping_t *book) {
    clear_list(book->history_items, HISTORY_COUNT);
    bookkeeping_save_history(book);
}
