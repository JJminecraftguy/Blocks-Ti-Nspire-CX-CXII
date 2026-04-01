#pragma once
#include <libndls.h>
#include <nspireio/nspireio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/time.h>
// ── Type aliases ──────────────────────────────────────────────────────────────
typedef int32_t  int24_t;
typedef uint32_t uint24_t;

// ── Screen dimensions (identical to CE) ───────────────────────────────────────
#define LCD_WIDTH   320
#define LCD_HEIGHT  240
#define LCD_CNT     (LCD_WIDTH * LCD_HEIGHT)

// ── Key type ──────────────────────────────────────────────────────────────────
// Ndless KEY_NSPIRE_* constants are "static const t_key" — NOT constexpr.
// This means they CANNOT be used in switch/case statements regardless of how
// we extract their fields. The only solution is if/else if chains.
//
// We represent keys as plain uint32_t values built directly from the raw
// hardware row/col values found in keys.h, bypassing the t_key struct entirely.
// This gives us true compile-time constants usable anywhere.
typedef uint32_t sk_key_t;

// Build a key code directly from raw hardware scan matrix values.
// These match the KEY_(row, col) and KEYTPAD_(row, col, ...) macros in keys.h.
// Compare a runtime sk_key_t against a KEY_NSPIRE_* constant
#define RAW_KEY(row, col) ((((uint32_t)(row)) << 16) | ((uint32_t)(col) & 0xFFFF))

#define KEY_IS(code, nspire_key) \
((code) == RAW_KEY((nspire_key).row, (nspire_key).col))

// Key code constants built from KEY_NSPIRE_* at startup
// These are now guaranteed to match exactly what isKeyPressed returns
#define sk_Enter   RAW_KEY(KEY_NSPIRE_ENTER.row,    KEY_NSPIRE_ENTER.col)
#define sk_Left    RAW_KEY(KEY_NSPIRE_LEFT.row,     KEY_NSPIRE_LEFT.col)
#define sk_Right   RAW_KEY(KEY_NSPIRE_RIGHT.row,    KEY_NSPIRE_RIGHT.col)
#define sk_Up      RAW_KEY(KEY_NSPIRE_UP.row,       KEY_NSPIRE_UP.col)
#define sk_Down    RAW_KEY(KEY_NSPIRE_DOWN.row,     KEY_NSPIRE_DOWN.col)
#define sk_2nd     RAW_KEY(KEY_NSPIRE_ESC.row,      KEY_NSPIRE_ESC.col)
#define sk_Del     RAW_KEY(KEY_NSPIRE_DEL.row,      KEY_NSPIRE_DEL.col)
#define sk_1       RAW_KEY(KEY_NSPIRE_1.row,        KEY_NSPIRE_1.col)
#define sk_2       RAW_KEY(KEY_NSPIRE_2.row,        KEY_NSPIRE_2.col)
#define sk_3       RAW_KEY(KEY_NSPIRE_3.row,        KEY_NSPIRE_3.col)
#define sk_4       RAW_KEY(KEY_NSPIRE_4.row,        KEY_NSPIRE_4.col)
#define sk_5       RAW_KEY(KEY_NSPIRE_5.row,        KEY_NSPIRE_5.col)
#define sk_6       RAW_KEY(KEY_NSPIRE_6.row,        KEY_NSPIRE_6.col)
#define sk_7       RAW_KEY(KEY_NSPIRE_7.row,        KEY_NSPIRE_7.col)
#define sk_8       RAW_KEY(KEY_NSPIRE_8.row,        KEY_NSPIRE_8.col)
#define sk_9       RAW_KEY(KEY_NSPIRE_9.row,        KEY_NSPIRE_9.col)
#define sk_Mul     RAW_KEY(KEY_NSPIRE_MULTIPLY.row, KEY_NSPIRE_MULTIPLY.col)
#define sk_Sub     RAW_KEY(KEY_NSPIRE_MINUS.row,    KEY_NSPIRE_MINUS.col)
#define sk_dbg     RAW_KEY(KEY_NSPIRE_DOC.row,      KEY_NSPIRE_DOC.col)
// ── Input ─────────────────────────────────────────────────────────────────────
// Non-blocking: returns 0 when no key is pressed.
// We build the same RAW_KEY(row, col) from the t_key struct at runtime.
inline sk_key_t os_GetCSC() {
    if (isKeyPressed(KEY_NSPIRE_LEFT))   return sk_Left;
    if (isKeyPressed(KEY_NSPIRE_RIGHT))  return sk_Right;
    if (isKeyPressed(KEY_NSPIRE_UP))     return sk_Up;
    if (isKeyPressed(KEY_NSPIRE_DOWN))   return sk_Down;
    if (isKeyPressed(KEY_NSPIRE_ENTER))  return sk_Enter;
    if (isKeyPressed(KEY_NSPIRE_ESC))    return sk_2nd;
    if (isKeyPressed(KEY_NSPIRE_DOC))    return sk_dbg;

    if (isKeyPressed(KEY_NSPIRE_1))      return sk_1;
    if (isKeyPressed(KEY_NSPIRE_2))      return sk_2;
    if (isKeyPressed(KEY_NSPIRE_3))      return sk_3;
    if (isKeyPressed(KEY_NSPIRE_4))      return sk_4;
    if (isKeyPressed(KEY_NSPIRE_5))      return sk_5;
    if (isKeyPressed(KEY_NSPIRE_6))      return sk_6;
    if (isKeyPressed(KEY_NSPIRE_7))      return sk_7;
    if (isKeyPressed(KEY_NSPIRE_8))      return sk_8;
    if (isKeyPressed(KEY_NSPIRE_9))      return sk_9;
    if (isKeyPressed(KEY_NSPIRE_MULTIPLY)) return sk_Mul;
    if (isKeyPressed(KEY_NSPIRE_MINUS))    return sk_Sub;
    if (isKeyPressed(KEY_NSPIRE_DEL))      return sk_Del;

    return 0;
}


// ── Color conversion ──────────────────────────────────────────────────────────
// CE palette: xRGB1555 — bit15=unused, bits14-10=R, bits9-5=G, bits4-0=B
// Nspire LCD: RGB565   — bits15-11=R, bits10-5=G, bits4-0=B
inline uint16_t xrgb1555_to_rgb565(uint16_t c) {
    uint8_t r  = (c >> 10) & 0x1F;
    uint8_t g  = (c >>  5) & 0x1F;
    uint8_t b  = (c >>  0) & 0x1F;
    uint8_t g6 = (uint8_t)((g << 1) | (g >> 4)); // expand 5-bit to 6-bit
    return (uint16_t)((r << 11) | (g6 << 5) | b);
}

// Replacement for CE gfx_RGBTo1555()
inline uint16_t gfx_RGBTo1555(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
}

// ── Software framebuffer ──────────────────────────────────────────────────────
// Renderer writes 8-bit palette indices into nspire_fb1/fb2.
// blit_to_screen() converts through nspire_palette[] to RGB565 then lcd_blit().
// SCREEN_BASE_ADDRESS no longer exists in this SDK — lcd_blit() is the only way.
extern uint8_t  nspire_fb1[LCD_CNT];
extern uint8_t  nspire_fb2[LCD_CNT];
extern uint8_t* VRAM;
extern uint16_t nspire_palette[256];

void blit_to_screen();

inline void key_cooldown_ms(int ms) {
    volatile int i = ms * 30000;
    while(i--);
}

inline void swap_buffers() {
    VRAM = (VRAM == nspire_fb1) ? nspire_fb2 : nspire_fb1;
}

// ── Text rendering ────────────────────────────────────────────────────────────
// nio_vram_pixel_puts writes directly to the hardware LCD surface.
// Always call AFTER blit_to_screen() so text sits on top of the blitted frame.
// bgColor = -1 = transparent background.
inline void ui_print_string(const char *s, int x, int y) {
    // Convert pixel coordinates to character grid coordinates
    // nspireio uses 6x8 pixel characters
    nio_vram_grid_puts(0, 0, x / 6, y / 8, s, 0, 7);
}

// ── LCD / gfx stubs ───────────────────────────────────────────────────────────
inline void gfx_Begin() {
    lcd_init(SCR_320x240_565);
    static nio_console c;  // static so it persists after function returns
    nio_init(&c, 53, 30, 0, 0, 0, 7, false);
    nio_set_default(&c);
}
inline void gfx_End()           {}
inline void gfx_SetDrawScreen() {}
inline void gfx_SetDrawBuffer() {}
