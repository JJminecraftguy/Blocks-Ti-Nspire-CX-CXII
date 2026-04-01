#pragma once
#include "nspire_compat.h"
#include "draw.h"
#include "block.h"
#include "textures.h"

// ─────────────────────────────────────────────────────────────
// UI CONSTANTS
// ─────────────────────────────────────────────────────────────
#define UI_BORDER    16
#define ICON_SPACING 40
#define ICON_COLS    6
#define ICON_WIDTH   16
#define ICON_BORDER  ((LCD_WIDTH - (ICON_SPACING * (ICON_COLS - 1))) / 2)
#define SAVE_CNT     5

#define UI_BORDER_COLOR     1
#define UI_SELECT_COLOR     2
#define UI_BACKGROUND_COLOR 3

// ─────────────────────────────────────────────────────────────
// FRAMEBUFFER DRAW HELPERS
// ─────────────────────────────────────────────────────────────
static uint8_t ui_color = 0;

inline void ui_set_color(uint8_t c) { ui_color = c; }

inline void ui_fill_rect(int x, int y, int w, int h) {
    for(int py = y; py < y + h; py++) {
        if(py < 0 || py >= LCD_HEIGHT) continue;
        for(int px = x; px < x + w; px++) {
            if(px < 0 || px >= LCD_WIDTH) continue;
            VRAM[py * LCD_WIDTH + px] = ui_color;
        }
    }
}

inline void ui_rect(int x, int y, int w, int h) {
    for(int px = x; px < x + w; px++) {
        if(px >= 0 && px < LCD_WIDTH) {
            if(y >= 0 && y < LCD_HEIGHT)
                VRAM[y * LCD_WIDTH + px] = ui_color;
            if(y + h - 1 >= 0 && y + h - 1 < LCD_HEIGHT)
                VRAM[(y + h - 1) * LCD_WIDTH + px] = ui_color;
        }
    }
    for(int py = y; py < y + h; py++) {
        if(py >= 0 && py < LCD_HEIGHT) {
            if(x >= 0 && x < LCD_WIDTH)
                VRAM[py * LCD_WIDTH + x] = ui_color;
            if(x + w - 1 >= 0 && x + w - 1 < LCD_WIDTH)
                VRAM[py * LCD_WIDTH + x + w - 1] = ui_color;
        }
    }
}

// ─────────────────────────────────────────────────────────────
// UI PALETTE
// ─────────────────────────────────────────────────────────────
inline void init_ui_palette() {
    nspire_palette[0] = xrgb1555_to_rgb565(gfx_RGBTo1555(  0,   0,   0));
    nspire_palette[1] = xrgb1555_to_rgb565(gfx_RGBTo1555(255, 255, 255));
    nspire_palette[2] = xrgb1555_to_rgb565(gfx_RGBTo1555(255, 102,  64));
    nspire_palette[3] = xrgb1555_to_rgb565(gfx_RGBTo1555(128, 128, 128));
    nspire_palette[4] = xrgb1555_to_rgb565(gfx_RGBTo1555(192, 192, 192));
    nspire_palette[5] = xrgb1555_to_rgb565(gfx_RGBTo1555(160, 160, 160));
}

// ─────────────────────────────────────────────────────────────
// PROGRESS BAR
// ─────────────────────────────────────────────────────────────
inline void progress_bar(const char *text) {
    ui_set_color(0);
    ui_rect(16, (LCD_HEIGHT - 16) / 2, LCD_WIDTH - 32, 16);
    ui_set_color(1);
    ui_fill_rect(16, (LCD_HEIGHT - 32) / 2, LCD_WIDTH - 32, 8);
    blit_to_screen();
    ui_print_string(text, 16, (LCD_HEIGHT - 32) / 2);
}

inline void fill_progress_bar(uint16_t progress, uint16_t total) {
    if(total <= 1) return;
    ui_set_color(2);
    ui_fill_rect(18, (LCD_HEIGHT - 12) / 2,
                 progress * (LCD_WIDTH - 36) / (total - 1), 12);
    blit_to_screen();
}

// ─────────────────────────────────────────────────────────────
// BLOCK SELECT SCREEN
// ─────────────────────────────────────────────────────────────
inline void draw_block_select() {
    ui_set_color(UI_BACKGROUND_COLOR);
    ui_fill_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);

    ui_set_color(UI_BORDER_COLOR);
    ui_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);

    int24_t block_x = ICON_BORDER;
    int24_t block_y = ICON_BORDER - 20;

    for(int i = 0; i < TEX_CNT; i++) {
        draw_block(block_x, block_y, (uint8_t*)textures[i]);
        block_x += ICON_SPACING;
        if(block_x >= LCD_WIDTH - 48) {
            block_x = ICON_BORDER;
            block_y += ICON_SPACING;
        }
    }

    blit_to_screen();
}

// ─────────────────────────────────────────────────────────────
// BLOCK SELECT LOGIC (with cooldown)
// ─────────────────────────────────────────────────────────────
inline Block_t block_select(Block_t block) {
    dim_screen();
    draw_block_select();

    if(block == WATER)
        block = TEX_CNT + STONE;

    uint8_t row = (block - STONE) / ICON_COLS;
    uint8_t col = (block - STONE) % ICON_COLS;
    uint8_t row_old = row ^ 1;
    uint8_t col_old = 0;

    sk_key_t key;

    do {
        if(row != row_old || col != col_old) {
            ui_set_color(UI_BACKGROUND_COLOR);
            ui_rect(ICON_BORDER - ICON_WIDTH - 2 + (col_old * ICON_SPACING),
                    ICON_BORDER - ICON_WIDTH - 6 + (row_old * ICON_SPACING), 36, 36);

            ui_set_color(UI_SELECT_COLOR);
            ui_rect(ICON_BORDER - ICON_WIDTH - 2 + (col * ICON_SPACING),
                    ICON_BORDER - ICON_WIDTH - 6 + (row * ICON_SPACING), 36, 36);

            blit_to_screen();
        }

        row_old = row;
        col_old = col;

        key = os_GetCSC();
        if(key == 0) { idle(); continue; }

        if      (key == sk_Left  && col > 0)             { col--; key_cooldown_ms(150); }
        else if (key == sk_Right && col < ICON_COLS - 1) { col++; key_cooldown_ms(150); }
        else if (key == sk_Down)                          { row++; key_cooldown_ms(150); }
        else if (key == sk_Up    && row > 0)              { row--; key_cooldown_ms(150); }

        if(row * ICON_COLS + col > (uint8_t)TEX_CNT) {
            row = row_old;
            col = col_old;
        }

    } while(key != sk_Enter);

    swap_buffers();
    blit_to_screen();

    block = (row * ICON_COLS) + col + STONE;
    if(block == TEX_CNT + STONE)
        block = WATER;

    return block;
}

// ─────────────────────────────────────────────────────────────
// MENU (with cooldown)
// ─────────────────────────────────────────────────────────────
inline uint8_t menu(const char **options, uint8_t option_cnt) {
    ui_set_color(4);
    ui_fill_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);

    ui_set_color(0);
    ui_rect(UI_BORDER, UI_BORDER, LCD_WIDTH - 2 * UI_BORDER, LCD_HEIGHT - 2 * UI_BORDER);
    blit_to_screen();

    ui_print_string(options[0], UI_BORDER + 16, UI_BORDER + 16);

    for(uint8_t i = 0; i < option_cnt; i++) {
        ui_print_string(options[i + 1],
                        UI_BORDER + 16,
                        LCD_HEIGHT - UI_BORDER - 16 - 16 * (option_cnt - 1 - i));
    }

    uint8_t selection     = 0;
    uint8_t selection_old = selection ^ 1;
    sk_key_t key;

    do {
        if(selection != selection_old) {
            ui_set_color(4);
            ui_rect(UI_BORDER + 8,
                    LCD_HEIGHT - UI_BORDER - 18 - 16 * (option_cnt - 1 - selection_old),
                    LCD_WIDTH - UI_BORDER - UI_BORDER - 16, 12);

            ui_set_color(3);
            ui_rect(UI_BORDER + 8,
                    LCD_HEIGHT - UI_BORDER - 18 - 16 * (option_cnt - 1 - selection),
                    LCD_WIDTH - UI_BORDER - UI_BORDER - 16, 12);

            blit_to_screen();

            for(uint8_t i = 0; i < option_cnt; i++) {
                ui_print_string(options[i + 1],
                                UI_BORDER + 16,
                                LCD_HEIGHT - UI_BORDER - 16 - 16 * (option_cnt - 1 - i));
            }
        }

        selection_old = selection;
        key = os_GetCSC();
        if(key == 0) { idle(); continue; }

        if      (key == sk_Down && selection < option_cnt - 1) { selection++; key_cooldown_ms(150); }
        else if (key == sk_Up   && selection > 0)              { selection--; key_cooldown_ms(150); }

    } while(key != sk_Enter);

    return selection;
}
