#pragma once
#include <stdio.h>
#include "world.h"
#include "player.h"
#include "ui.h"

// Save directory on the Nspire filesystem.
// The directory must exist before saving — create it once manually or add
// a mkdir() call to init() if you want it auto-created.
#define SAVE_DIR "/documents/ndless/Blocks/"

void save(uint8_t world_id, world_t &world, player_t &player) {
    char filename[48];
    snprintf(filename, sizeof(filename), SAVE_DIR "WORLD%c", 'A' + world_id);

    // Save player position and scroll state
    {
        FILE *f = fopen(filename, "wb");
        if(!f) return;

        fputc((uint8_t)player.x,             f);
        fputc((uint8_t)player.y,             f);
        fputc((uint8_t)player.z,             f);
        fputc((uint8_t)player.current_block, f);

        fputc((uint8_t)((scroll_x >> 16) & 0xFF), f);
        fputc((uint8_t)((scroll_x >>  8) & 0xFF), f);
        fputc((uint8_t)((scroll_x >>  0) & 0xFF), f);

        fputc((uint8_t)((scroll_y >> 16) & 0xFF), f);
        fputc((uint8_t)((scroll_y >>  8) & 0xFF), f);
        fputc((uint8_t)((scroll_y >>  0) & 0xFF), f);

        fclose(f);
        // NOTE: ti_SetArchiveStatus(true, var) is dropped — the Nspire
        // filesystem is already persistent, no flash archive step needed.
    }

    char out_name[52];

    // Save world one horizontal slice at a time (same strategy as CE version)
    for(uint8_t i = 0; i < WORLD_HEIGHT; i++) {
        fill_progress_bar(i, WORLD_HEIGHT);
        snprintf(out_name, sizeof(out_name), SAVE_DIR "WORLD%c%02u", 'A' + world_id, i);

        FILE *f = fopen(out_name, "wb");
        if(!f) return;

        fwrite(&world.blocks[i], WORLD_SIZE * WORLD_SIZE, 1, f);
        fclose(f);
    }
}

bool load(uint8_t world_id, world_t &world, player_t &player) {
    char filename[48];
    snprintf(filename, sizeof(filename), SAVE_DIR "WORLD%c", 'A' + world_id);

    // Load player position and scroll state
    {
        FILE *f = fopen(filename, "rb");
        if(!f) return false;

        player.x             = (int24_t)fgetc(f);
        player.y             = (int24_t)fgetc(f);
        player.z             = (int24_t)fgetc(f);
        player.current_block = (Block_t)fgetc(f);

        scroll_x  = (int24_t)fgetc(f) << 16;
        scroll_x |= (int24_t)fgetc(f) <<  8;
        scroll_x |= (int24_t)fgetc(f);

        scroll_y  = (int24_t)fgetc(f) << 16;
        scroll_y |= (int24_t)fgetc(f) <<  8;
        scroll_y |= (int24_t)fgetc(f);

        fclose(f);
    }

    char out_name[52];

    for(uint8_t i = 0; i < WORLD_HEIGHT; i++) {
        snprintf(out_name, sizeof(out_name), SAVE_DIR "WORLD%c%02u", 'A' + world_id, i);

        FILE *f = fopen(out_name, "rb");
        if(!f) return false;

        fread(&world.blocks[i], WORLD_SIZE * WORLD_SIZE, 1, f);
        fclose(f);
    }

    return true;
}

void erase(uint8_t world_id) {
    char filename[48];
    snprintf(filename, sizeof(filename), SAVE_DIR "WORLD%c", 'A' + world_id);
    remove(filename);

    char out_name[52];
    for(uint8_t i = 0; i < WORLD_HEIGHT; i++) {
        snprintf(out_name, sizeof(out_name), SAVE_DIR "WORLD%c%02u", 'A' + world_id, i);
        remove(out_name);
    }
}
