#include "nspire_compat.h"
#include <stdlib.h>
#include <sys/stat.h>
#include "draw.h"
#include "world.h"
#include "worldgen.h"
#include "world_io.h"
#include "player.h"
#include "ui.h"

int dbg_press_count = 0;

inline void check_dbg_exit(sk_key_t key) {
    if(key == sk_dbg) {
        dbg_press_count++;
        if(dbg_press_count >= 10) {
            exit(0); // immediate program exit
        }
    } else if(key != 0) {
        dbg_press_count = 0; // reset on any other key
    }
}

void init_play(uint8_t world_id, world_t *world, player_t &player) {
    world->clear_world();
    world->init_tri_grid();

    if(!load(world_id, *world, player)) {
        const char* options[4] = {"What type of world?", "Natural", "Flat", "Demo"};

        uint8_t choice = menu(options, 3);
        if      (choice == 0) generate_natural(*world, player);
        else if (choice == 1) generate_flat(*world, player);
        else if (choice == 2) generate_demo(*world, player);

        player.scroll_to_center(scroll_x, scroll_y);
    }

    memset(VRAM, 1, LCD_CNT);
    blit_to_screen();

    progress_bar("Building world...");
    progress_bar("Initializing shadows...");

    for(int y = 0; y < WORLD_HEIGHT; y++) {
        fill_progress_bar(y, WORLD_HEIGHT + WORLD_HEIGHT);
        for(int z = 0; z < WORLD_SIZE; z++) {
            for(int x = 0; x < WORLD_SIZE; x++) {
                if(world->blocks[y][x][z] > WATER)
                    world->set_block_shadow(x, y, z);
            }
        }
    }

    progress_bar("Initializing blocks...");
    for(int y = 0; y < WORLD_HEIGHT; y++) {
        fill_progress_bar(y + WORLD_HEIGHT, WORLD_HEIGHT + WORLD_HEIGHT);
        for(int z = WORLD_SIZE - 1; z >= 0; z--) {
            for(int x = WORLD_SIZE - 1; x >= 0; x--) {
                if(world->blocks[y][x][z] == WATER)
                    world->set_water(x, y, z);
                else if(world->blocks[y][x][z] != AIR)
                    world->set_block(x, y, z, world->blocks[y][x][z]);
            }
        }
    }

    init_palette();
    memset(VRAM, SKY, LCD_CNT);

    draw_x0 = 0; draw_y0 = 0;
    draw_x1 = LCD_WIDTH; draw_y1 = LCD_HEIGHT;

    draw_tri_grid(*world);
    player.draw();
    blit_to_screen();
}

void play(uint8_t world_id) {
    world_t* world = (world_t*)malloc(sizeof(world_t));
    if(!world) return;

    player_t player;
    player.current_block = STONE;

    init_play(world_id, world, player);

    int24_t scroll_goal_x = scroll_x;
    int24_t scroll_goal_y = scroll_y;

    player.world = world;

    sk_key_t key;

    do {
        key = os_GetCSC();
        if(key == 0) { idle(); continue; }

        check_dbg_exit(key);

        // ───────────────────────────────────────────────
        // SCROLL KEYS — cooldown added (CE‑style)
        // ───────────────────────────────────────────────
        if      (key == sk_Left)  {
            scroll_goal_x += SCROLL_SPEED;
            key_cooldown_ms(150);
        }
        else if (key == sk_Right) {
            scroll_goal_x -= SCROLL_SPEED;
            key_cooldown_ms(150);
        }
        else if (key == sk_Down)  {
            scroll_goal_y -= SCROLL_SPEED;
            key_cooldown_ms(150);
        }
        else if (key == sk_Up)    {
            scroll_goal_y += SCROLL_SPEED;
            key_cooldown_ms(150);
        }

        // ───────────────────────────────────────────────
        // MOVEMENT KEYS — NO cooldown (one block per press)
        // ───────────────────────────────────────────────
        else if (key == sk_7) { player.move( 0, 0,  1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_8) { player.move( 1, 0,  1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_9) { player.move( 1, 0,  0); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_4) { player.move(-1, 0,  1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_6) { player.move( 1, 0, -1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_1) { player.move(-1, 0,  0); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_2) { player.move(-1, 0, -1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_3) { player.move( 0, 0, -1); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_Mul) { player.move(0,  1, 0); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }
        else if (key == sk_Sub) { player.move(0, -1, 0); player.scroll_to_contain(scroll_goal_x, scroll_goal_y); }

        // ───────────────────────────────────────────────
        // PLACE / REMOVE BLOCK
        // ───────────────────────────────────────────────
        else if (key == sk_5) {
            empty_draw_region();
            if(player.current_block != WATER) {
                if(world->blocks[player.y][player.x][player.z] == AIR)
                    world->place_block(player.x, player.y, player.z, player.current_block);
                else if(world->blocks[player.y][player.x][player.z] == WATER) {
                    world->remove_block(player.x, player.y, player.z);
                    world->place_block(player.x, player.y, player.z, player.current_block);
                } else {
                    world->remove_block(player.x, player.y, player.z);
                }
            } else {
                if(world->blocks[player.y][player.x][player.z] == AIR) {
                    world->set_water(player.x, player.y, player.z);
                    expand_draw_region(player.x, player.y, player.z);
                } else {
                    world->remove_block(player.x, player.y, player.z);
                }
            }
            draw_tri_grid(*world);
            player.draw();
            blit_to_screen();
        }

        // ───────────────────────────────────────────────
        // BLOCK SELECT
        // ───────────────────────────────────────────────
        else if (key == sk_Enter) {
            player.current_block = block_select(player.current_block);
        }

        // ───────────────────────────────────────────────
        // SCROLL SMOOTHING
        // ───────────────────────────────────────────────
        int24_t scroll_step_x = scroll_goal_x - scroll_x;
        int24_t scroll_step_y = scroll_goal_y - scroll_y;

        if(scroll_step_x >  SCROLL_SPEED) scroll_step_x =  SCROLL_SPEED;
        if(scroll_step_x < -SCROLL_SPEED) scroll_step_x = -SCROLL_SPEED;
        if(scroll_step_y >  SCROLL_SPEED) scroll_step_y =  SCROLL_SPEED;
        if(scroll_step_y < -SCROLL_SPEED) scroll_step_y = -SCROLL_SPEED;

        if(scroll_step_x != 0 || scroll_step_y != 0) {
            scroll_view(*world, scroll_step_x, scroll_step_y);
            player.draw();
            blit_to_screen();
        }

    } while(key != sk_2nd);

    init_ui_palette();
    memset(VRAM, 1, LCD_CNT);
    blit_to_screen();
    progress_bar("Saving...");

    save(world_id, *world, player);
    free(world);
}

void world_select() {
    uint8_t selection = 0;

    while(true) {
        ui_set_color(4);
        ui_fill_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);
        ui_set_color(0);
        ui_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);
        blit_to_screen();

        char name[8]      = "World A";
        char filepath[52] = "";

        for(uint8_t i = 0; i < SAVE_CNT; i++) {
            name[6] = 'A' + i;
            snprintf(filepath, sizeof(filepath), SAVE_DIR "WORLD%c", 'A' + i);
            FILE *f = fopen(filepath, "rb");
            if(f) fclose(f);
            ui_print_string(name, UI_BORDER + 16, UI_BORDER + 16 + i * 32);
            ui_print_string(f ? "48x16x48" : "( Empty )",
                            UI_BORDER + 24, UI_BORDER + 24 + i * 32);
        }
        ui_print_string("Quit", UI_BORDER + 16, LCD_HEIGHT - UI_BORDER - 16 - 8);

        uint8_t selection_old = selection ^ 1;
        sk_key_t key;

        do {
            if(selection != selection_old) {
                ui_set_color(4);
                ui_rect(UI_BORDER + 8,
                        UI_BORDER + 12 + selection_old * 32,
                        LCD_WIDTH - UI_BORDER - UI_BORDER - 16, 24);

                ui_set_color(3);
                ui_rect(UI_BORDER + 8,
                        UI_BORDER + 12 + selection * 32,
                        LCD_WIDTH - UI_BORDER - UI_BORDER - 16, 24);

                blit_to_screen();

                for(uint8_t i = 0; i < SAVE_CNT; i++) {
                    name[6] = 'A' + i;
                    snprintf(filepath, sizeof(filepath), SAVE_DIR "WORLD%c", 'A' + i);
                    FILE *f = fopen(filepath, "rb");
                    if(f) fclose(f);
                    ui_print_string(name, UI_BORDER + 16, UI_BORDER + 16 + i * 32);
                    ui_print_string(f ? "48x16x48" : "( Empty )",
                                    UI_BORDER + 24, UI_BORDER + 24 + i * 32);
                }
                ui_print_string("Quit", UI_BORDER + 16, LCD_HEIGHT - UI_BORDER - 16 - 8);
            }

            selection_old = selection;
            key = os_GetCSC();
            if(key == 0) { idle(); continue; }

            check_dbg_exit(key);

            // ───────────────────────────────────────────────
            // WORLD SELECT — cooldown added
            // ───────────────────────────────────────────────
            if (key == sk_Down && selection < SAVE_CNT) {
                selection++;
                key_cooldown_ms(150);
            }
            else if (key == sk_Up && selection > 0) {
                selection--;
                key_cooldown_ms(150);
            }
            else if (key == sk_Enter) {
                if(selection == SAVE_CNT) return;
                play(selection);
            }
            else if (key == sk_Del) {
                const char* opts[3] = {"Are you sure?", "No", "Yes"};
                if(menu(opts, 2))
                    erase(selection);
            }

        } while(key != sk_Enter && key != sk_Del);
    }
}

void init() {
    srand(*(volatile unsigned int*)0x90090000);

    for(int i = 0; i < TEX_CNT; i++) {
        for(int j = 0; j < TEX_SIZE; j++) {
            textures[i][RIGHT_FACE * 2 + 0][j] |= SHADOW;
            textures[i][RIGHT_FACE * 2 + 1][j] |= SHADOW;
        }
    }

    mkdir("/documents/ndless", 0777);
    mkdir("/documents/ndless/Blocks", 0777);

    gfx_Begin();
    gfx_SetDrawScreen();

    init_ui_palette();

    world_select();
}

int main(void) {
    init();
    gfx_End();
    return 0;
}
