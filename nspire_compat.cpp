#include "nspire_compat.h"


// Two 8-bit software back-buffers — replace CE's hardcoded Safe RAM addresses:
//   BUFFER_1 = 0xD40000
//   BUFFER_2 = 0xD52C00
uint8_t nspire_fb1[LCD_CNT] __attribute__((aligned(4)));
uint8_t nspire_fb2[LCD_CNT] __attribute__((aligned(4)));

// VRAM starts pointing at fb1; swap_buffers() alternates between the two
uint8_t* VRAM = nspire_fb1;

// RGB565 palette — populated by init_palette() from tex_palette[] at startup,
// and overwritten for UI colors by init_ui_palette()
uint16_t nspire_palette[256];

// Intermediate 16-bit output buffer passed to lcd_blit().
// Kept static so it doesn't hit the stack (76800 bytes = 150KB — too big).
static uint16_t lcd_buffer[LCD_CNT] __attribute__((aligned(4)));

// Convert the 8-bit indexed back-buffer to 16-bit RGB565 and push to the LCD.
// Replaces gfx_SwapDraw() everywhere in the original code.
void blit_to_screen() {
    for (int i = 0; i < LCD_CNT; i++) {
        lcd_buffer[i] = nspire_palette[VRAM[i]];
    }
    lcd_blit(lcd_buffer, SCR_320x240_565);
}
