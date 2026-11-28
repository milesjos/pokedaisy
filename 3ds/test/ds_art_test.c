// DS cart names and icons (core/pd_ds_art.c). PD_DS_ROM = a cart (read in place), PD_DS_GAME = its game code (IPKE),
// PD_DS_ICONS = a folder for icon PNGs, PD_DS_SAVE = a save whose party is printed with names.
#include "../core/pd_ds_art.h"
#include "../desktop/pd_png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

static int fails;
static size_t reads, readBytes;

#define CHECK(c, ...) \
    do { \
        if (!(c)) { \
            printf("FAIL line %d: ", __LINE__); \
            printf(__VA_ARGS__); \
            printf("\n"); \
            fails++; \
        } \
    } while (0)

static size_t file_read(void* ctx, uint32_t off, void* buf, size_t len) {
    FILE* f = ctx;
    if (fseek(f, (long) off, SEEK_SET)) return 0;
    reads++;
    readBytes += len;
    return fread(buf, 1, len, f);
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double) t.tv_sec * 1000 + (double) t.tv_nsec / 1e6;
}

static bool printable(const char* s) {
    if (!*s) return false;
    for (; *s; s++)
        if ((unsigned char) *s < 0x20) return false;
    return true;
}

static void write_icon(const char* dir, const char* tag, const uint32_t* argb) {
    enum { SCALE = 8, N = PD_DS_ICON * SCALE };
    uint32_t* px = malloc(N * N * sizeof *px);
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            uint32_t c = argb[(y / SCALE) * PD_DS_ICON + x / SCALE];
            px[y * N + x] = (c >> 24) ? (c & 0xFFFFFF) : (((x / 8 + y / 8) & 1) ? 0xC8C8C8 : 0xE8E8E8);
        }
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, tag);
    printf("icon %s %s\n", path, pd_png_write(path, N, N, px) ? "written" : "NOT written");
    free(px);
}

int main(void) {
    const char* rom = getenv("PD_DS_ROM");
    if (!rom || !*rom) {
        printf("skipped (no PD_DS_ROM)\n");
        return 0;
    }
    const char* code = getenv("PD_DS_GAME");
    enum pd_ds_game game = pd_ds_game_from_code(code && *code ? code : "IPKE");
    FILE* f = fopen(rom, "rb");
    if (!f) {
        printf("cannot open %s\n", rom);
        return 1;
    }
    struct pd_ds_art* a = malloc(sizeof *a);
    double t0 = now();
    bool ok = pd_ds_art_open(a, file_read, f, game);
    double tOpen = now();
    printf("open: %s %.2f ms, %zu reads, %zu bytes; art struct %zu bytes\n", ok ? "ok" : "FAILED", tOpen - t0, reads, readBytes,
           sizeof *a);
    if (!ok) {
        printf("archives did not resolve for this cart\n");
        free(a);
        fclose(f);
        return 1;
    }
    printf("icon palettes: %d\n", a->palCount);

    const int sp[] = {1, 16, 155, 493, 494};
    for (size_t i = 0; i < sizeof sp / sizeof *sp; i++) printf("species %d = \"%s\"\n", sp[i], pd_ds_species_name(a, sp[i]));
    const int mv[] = {33, 43, 108};
    for (size_t i = 0; i < sizeof mv / sizeof *mv; i++) printf("move %d = \"%s\"\n", mv[i], pd_ds_move_name(a, mv[i]));
    const int it[] = {1, 17};
    for (size_t i = 0; i < sizeof it / sizeof *it; i++) printf("item %d = \"%s\"\n", it[i], pd_ds_item_name(a, it[i]));
    double tNames = now();
    printf("names: all three tables %.2f ms (open + tables %.2f ms); RAM kept: species %u, moves %u, items %u bytes\n",
           tNames - tOpen, tNames - t0, pd_ds_names_ram(a, 0), pd_ds_names_ram(a, 1), pd_ds_names_ram(a, 2));

    CHECK(!strcmp(pd_ds_species_name(a, 1), "BULBASAUR") || !strcmp(pd_ds_species_name(a, 1), "Bulbasaur"), "species 1");
    for (size_t i = 0; i < sizeof sp / sizeof *sp - 1; i++) CHECK(printable(pd_ds_species_name(a, sp[i])), "species %d", sp[i]);
    for (size_t i = 0; i < sizeof mv / sizeof *mv; i++) CHECK(printable(pd_ds_move_name(a, mv[i])), "move %d", mv[i]);
    for (size_t i = 0; i < sizeof it / sizeof *it; i++) CHECK(printable(pd_ds_item_name(a, it[i])), "item %d", it[i]);
    CHECK(!strcasecmp(pd_ds_species_name(a, 155), "CYNDAQUIL"), "155 is Cyndaquil");
    CHECK(!strcasecmp(pd_ds_species_name(a, 16), "PIDGEY"), "16 is Pidgey");
    CHECK(!strcasecmp(pd_ds_move_name(a, 33), "TACKLE"), "move 33");
    CHECK(!strcasecmp(pd_ds_move_name(a, 108), "SMOKESCREEN"), "move 108");
    CHECK(!strcasecmp(pd_ds_item_name(a, 1), "MASTER BALL"), "item 1");
    CHECK(!strcasecmp(pd_ds_item_name(a, 17), "POTION"), "item 17");

    double t1 = now();
    uint32_t icon[PD_DS_ICON * PD_DS_ICON];
    const char* dir = getenv("PD_DS_ICONS");
    const int ic[] = {16, 155, 1, 493};
    for (size_t i = 0; i < sizeof ic / sizeof *ic; i++) {
        bool got = pd_ds_icon(a, ic[i], false, icon);
        CHECK(got, "icon %d", ic[i]);
        int opaque = 0;
        for (int k = 0; k < PD_DS_ICON * PD_DS_ICON; k++) opaque += (icon[k] >> 24) != 0;
        CHECK(!got || opaque > 100, "icon %d has %d opaque pixels", ic[i], opaque);
        if (got && dir && (ic[i] == 16 || ic[i] == 155)) {
            char tag[32];
            snprintf(tag, sizeof tag, "icon_%d", ic[i]);
            write_icon(dir, tag, icon);
        }
    }
    CHECK(pd_ds_icon(a, 0, true, icon), "egg icon");
    if (dir) write_icon(dir, "icon_egg", icon);
    CHECK(!pd_ds_icon(a, 0, false, icon) && !pd_ds_icon(a, 495, false, icon), "out of range refused");
    printf("5 icons: %.2f ms\n", now() - t1);

    const char* savePath = getenv("PD_DS_SAVE");
    if (savePath && *savePath) {
        FILE* sf = fopen(savePath, "rb");
        uint8_t* buf = malloc(PD_DS_SAVE_SIZE + 0x1000);
        struct pd_ds_save* s = malloc(sizeof *s);
        size_t n = sf ? fread(buf, 1, PD_DS_SAVE_SIZE + 0x1000, sf) : 0;
        if (sf) fclose(sf);
        if (pd_ds_save_read(buf, n, game, s)) {
            printf("party of %d (%s):\n", s->partyCount, s->trainer);
            for (int i = 0; i < s->partyCount; i++) {
                const struct pd_ds_mon* m = &s->party[i];
                printf("  %s \"%s\" Lv%d item=%s moves:", m->egg ? "EGG" : pd_ds_species_name(a, m->species), m->nickname, m->level,
                       m->heldItem ? pd_ds_item_name(a, m->heldItem) : "-");
                for (int k = 0; k < 4; k++)
                    if (m->moves[k]) printf(" %s", pd_ds_move_name(a, m->moves[k]));
                printf("\n");
                CHECK(pd_ds_icon(a, m->species, m->egg, icon), "party icon %d", i);
            }
        } else {
            printf("save not read\n");
            fails++;
        }
        free(buf);
        free(s);
    }

    pd_ds_art_close(a);
    free(a);
    fclose(f);
    printf(fails ? "FAILED: %d\n" : "ok\n", fails);
    return fails ? 1 : 0;
}
