// What the DS companion shows of a save's Pokemon, read from the player's own cart (HeartGold / SoulSilver USA,
// Platinum USA; Diamond / Pearl share Platinum's files): species, move and item names and the party icons. A port of
// NdsArt.readNames / monIcons (companion/data/NdsArt.kt). Nothing is bundled; each name table loads on first use.
#ifndef PD_DS_ART_H
#define PD_DS_ART_H

#include <stdbool.h>
#include <stdint.h>

#include "pd_nds.h"
#include "pd_save_ds.h"

#define PD_DS_ICON 32
#define PD_DS_ICON_CACHE 6
#define PD_DS_SPECIES_MAX 493

struct pd_ds_icon_slot {
    int key; // species, or -1 empty
    uint32_t px[PD_DS_ICON * PD_DS_ICON];
};

struct pd_ds_art {
    struct pd_nds nds;
    enum pd_ds_game game;
    struct pd_narc msg, icons;
    int bankSpecies, bankMoves, bankItems;
    const uint8_t* palIdx;
    uint32_t pal[16][16]; // the icon archive's NCLR rows, 0xAARRGGBB
    int palCount;
    struct pd_msg species, moves, items;
    bool loaded[3];
    struct pd_ds_icon_slot cache[PD_DS_ICON_CACHE];
    int cacheNext;
};

// Finds the archives (reads a few KB). False for a cart this doesn't know. Header code from the cart; the game picks
// the files (SoulSilver = HeartGold's).
bool pd_ds_art_open(struct pd_ds_art* a, pd_nds_read_fn read, void* ctx, enum pd_ds_game game);
void pd_ds_art_close(struct pd_ds_art* a);

// UTF-8, the cart's own casing; "" when the id has no line. Species 1..493 national, 494 = the egg's line if any.
const char* pd_ds_species_name(struct pd_ds_art* a, int species);
const char* pd_ds_move_name(struct pd_ds_art* a, int move);
const char* pd_ds_item_name(struct pd_ds_art* a, int item);

// The bytes the table at index t (0 species, 1 moves, 2 items) holds in RAM, 0 until loaded.
uint32_t pd_ds_names_ram(const struct pd_ds_art* a, int t);

// Icon frame 0 as 32x32 0xAARRGGBB (transparent = 0), species national 1..493 or the egg. False when missing.
bool pd_ds_icon(struct pd_ds_art* a, int species, bool egg, uint32_t* out);

#endif
