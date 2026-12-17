/* Compare every generated entry with its original C literals. The firmware
   translation unit is built separately and uses the generated index. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game_metadata.h"
#include "game_metadata_db.h"

static void check(const char *a, const char *b) {
    assert(a && b ? !strcmp(a,b) : a == b);
}

int main(void) {
    assert(game_metadata_db_count() == GAME_DB_COUNT);
    for (int i=0; i<GAME_DB_COUNT; ++i) {
        const game_db_entry_t *g = game_db+i;
        game_meta_t m;
        check(game_metadata_db_base(i), g->base);
        assert(game_metadata_db_lookup(g->base, &m));
        check(m.title, g->title);
        check(m.developer, g->developer);
        check(m.release_jp, g->release_jp);
        check(m.release_us, g->release_us);
        check(m.release_eu, g->release_eu);
        assert(!m.description);
        game_metadata_resolve_description(&m);
        check(m.description, g->description);
        m.description = "custom";
        game_metadata_resolve_description(&m);
        check(m.description, "custom");
    }
    printf("Verified all %d titles, developers, dates, native descriptions and override priority.\n", GAME_DB_COUNT);
}
