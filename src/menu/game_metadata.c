/**
 * @file game_metadata.c
 * @brief Game metadata lookup — custom files, then built-in DB.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "game_metadata.h"
#include "ui_language.h"
#ifdef LNR_SC64_FULL
#include "game_metadata_rom.h"
#else
#include "game_metadata_db.h"
#include "game_catalog_es.h"
#endif
#include "ini_parser.h"
#include "utils/fs.h"

/* Static buffers for custom-file results (overwritten on each custom lookup). */
static char cm_title[64];
static char cm_developer[64];
static char cm_genre[32];
static char cm_release_jp[16];
static char cm_release_us[16];
static char cm_release_eu[16];
static char cm_description[512];

static void attach_details(game_meta_t *meta, const game_db_entry_t *item) {
#ifdef LNR_SC64_FULL
    meta->description_offset = item->description_offset;
#else
    const catalog_es_t *es = &catalog_es[item - game_db];
    if (!meta->developer)   meta->developer = item->developer;
    if (!meta->release_jp)  meta->release_jp = item->release_jp;
    if (!meta->release_us)  meta->release_us = item->release_us;
    if (!meta->release_eu)  meta->release_eu = item->release_eu;
    if (!meta->description) meta->description = UI(item->description, es->description);
    if (!meta->genre) meta->genre = UI(es->genre_en, es->genre_es);
#endif
}

unsigned game_metadata_resolve_card(game_meta_t *meta, char market, uint64_t check) {
    unsigned limit=0;
#ifdef LNR_SC64_FULL
    /* One active card. The same 1 KiB as the original English-only buffer. */
    static char text[1024];
    if (!meta || !meta->description_offset) return 0;
    FILE *f = fopen("rom:/descriptions.bin", "rb");
    if (!f) return 0;
    setbuf(f, NULL);
    unsigned char len[4];
    if (fseek(f, meta->description_offset, SEEK_SET) || fread(len,1,4,f)!=4) goto out;
    size_t en = ((unsigned)len[0]<<8) | len[1], es = ((unsigned)len[2]<<8) | len[3];
    size_t n = UI(en, es);
    if (en>sizeof(text) || n<6 || n>sizeof(text)) goto out;
    if (ui_spanish && fseek(f, meta->description_offset + 4 + en, SEEK_SET)) goto out;
    if (fread(text,1,n,f)!=n) goto out;
    const char *fields[6], *p = text;
    for (int i=0; i<6; ++i) {
        const char *end = memchr(p, 0, text+n-p);
        if (!end) goto out;
        fields[i] = p==end ? NULL : p;
        p = end+1;
    }
    /* The base code already selected this record. Compare the two header
       words in network byte order without assuming aligned storage. */
    size_t tail=(size_t)(text+n-p);
    if (market && check && tail%10==0) {
        for (;p<text+n;p+=10) {
            if (p[0]!=market) continue;
            uint64_t value=0;
            for (int j=2;j<10;j++) value=(value<<8)|(unsigned char)p[j];
            if (value==check) {
                if (p[1]>=1 && p[1]<=4) limit=p[1];
                break;
            }
        }
    }
    /* Preserve partial user overrides. Never replace a custom description. */
    if (!meta->developer)   meta->developer = fields[0];
    if (!meta->release_jp)  meta->release_jp = fields[1];
    if (!meta->release_us)  meta->release_us = fields[2];
    if (!meta->release_eu)  meta->release_eu = fields[3];
    if (!meta->genre)       meta->genre = fields[4];
    if (!meta->description) meta->description = fields[5];
    meta->description_offset = 0;
out:
    fclose(f);
#else
    (void)meta;
    (void)market;
    (void)check;
#endif
    return limit;
}

static int db_compare(const void *key, const void *entry) {
    return strncmp((const char *)key, ((const game_db_entry_t *)entry)->base, 3);
}

bool game_metadata_db_lookup(const char *game_code, game_meta_t *out) {
    if (!out || !game_code || game_code[0] == '\0') return false;
    memset(out, 0, sizeof(*out));
    const game_db_entry_t *db_entry = (const game_db_entry_t *)bsearch(
        game_code, game_db, GAME_DB_COUNT, sizeof(game_db[0]), db_compare);
    if (!db_entry) return false;
    out->title       = db_entry->title;
    attach_details(out, db_entry);
    return true;
}

int game_metadata_db_count(void) {
    return GAME_DB_COUNT;
}

const char *game_metadata_db_base(int index) {
    if (index < 0 || index >= GAME_DB_COUNT) return NULL;
    return game_db[index].base;
}

bool game_metadata_get(const char *storage_prefix, const char *game_code, game_meta_t *out) {
    if (!out || !game_code || game_code[0] == '\0') return false;
    memset(out, 0, sizeof(*out));

    /* ------------------------------------------------------------------ */
    /* 1. User custom file: <prefix>/menu/n64ever/gameconfigs/<GAMECODE>.meta.ini */
    /*    (falls back to the legacy /menu/custom/gameconfigs/ location).      */
    /* ------------------------------------------------------------------ */
    char custom_path[160];
    snprintf(custom_path, sizeof(custom_path),
             "%s/menu/n64ever/gameconfigs/%.4s.meta.ini", storage_prefix, game_code);
    if (!file_exists(custom_path)) {
        snprintf(custom_path, sizeof(custom_path),
                 "%s/menu/custom/gameconfigs/%.4s.meta.ini", storage_prefix, game_code);
    }

    bool found_custom = false;
    if (file_exists(custom_path)) {
        ini_t *ini = ini_try_load(custom_path);
        if (ini) {
            const char *v;
            v = ini_get_string(ini, "meta", "title",       NULL);
            if (v && v[0]) { strncpy(cm_title,       v, sizeof(cm_title)       - 1); out->title       = cm_title;       found_custom = true; }
            v = ini_get_string(ini, "meta", "developer",   NULL);
            if (v && v[0]) { strncpy(cm_developer,   v, sizeof(cm_developer)   - 1); out->developer   = cm_developer;   found_custom = true; }
            v = ini_get_string(ini, "meta", UI("genre_en", "genre_es"), NULL);
            if (!v || !v[0]) v = ini_get_string(ini, "meta", "genre", NULL);
            if (v && v[0]) { strncpy(cm_genre, v, sizeof(cm_genre) - 1); out->genre = cm_genre; found_custom = true; }
            v = ini_get_string(ini, "meta", "release_jp",  NULL);
            if (v && v[0]) { strncpy(cm_release_jp,  v, sizeof(cm_release_jp)  - 1); out->release_jp  = cm_release_jp;  }
            v = ini_get_string(ini, "meta", "release_us",  NULL);
            if (v && v[0]) { strncpy(cm_release_us,  v, sizeof(cm_release_us)  - 1); out->release_us  = cm_release_us;  }
            v = ini_get_string(ini, "meta", "release_eu",  NULL);
            if (v && v[0]) { strncpy(cm_release_eu,  v, sizeof(cm_release_eu)  - 1); out->release_eu  = cm_release_eu;  }
            v = ini_get_string(ini, "meta", UI("description_en", "description_es"), NULL);
            if (!v || !v[0]) v = ini_get_string(ini, "meta", "description", NULL);
            if (v && v[0]) { strncpy(cm_description, v, sizeof(cm_description) - 1); out->description = cm_description; }
            ini_free(ini);
        }
    }

    /* ------------------------------------------------------------------ */
    /* 2. Built-in database (binary search on 3-char base code)           */
    /* ------------------------------------------------------------------ */
    const game_db_entry_t *db_entry = (const game_db_entry_t *)bsearch(
        game_code, game_db, GAME_DB_COUNT, sizeof(game_db[0]), db_compare);

    if (db_entry) {
        /* Custom file takes precedence field-by-field; DB fills the rest. */
        if (!out->title)       out->title       = db_entry->title;
        attach_details(out, db_entry);
        return true;
    }

    return found_custom || out->description || out->release_us || out->release_jp || out->release_eu; /* custom partial match still counts */
}
