/*
 * neslib.h - Minimal NES library header
 * Based on Shiru's neslib (public domain)
 */
#pragma once

/* PPU control */
void ppu_off(void);
void ppu_on_all(void);

/* Wait for NMI/vsync */
void waitvsync(void);

/* Controller buttons */
#define PAD_RIGHT  0x01
#define PAD_LEFT   0x02
#define PAD_DOWN   0x04
#define PAD_UP     0x08
#define PAD_START  0x10
#define PAD_SELECT 0x20
#define PAD_B      0x40
#define PAD_A      0x80

unsigned char pad_poll(unsigned char pad);

/* Sprites (OAM) */
void oam_clear(void);
/* x, y = screen position; tile = CHR tile index; attr = palette/flip flags */
void oam_spr(unsigned char x, unsigned char y,
             unsigned char tile, unsigned char attr);
void __fastcall__ oam_meta_spr(unsigned char x, unsigned char y, const unsigned char *data);

/* VRAM write */
void vram_adr(unsigned int adr);
void vram_put(unsigned char val);
void vram_fill(unsigned char val, unsigned int len);

/* MMC1 Bank Switching */
void __fastcall__ set_chr_bank_0(unsigned char bank);
void __fastcall__ set_chr_bank_1(unsigned char bank);

/* Palette */
void pal_col(unsigned char idx, unsigned char val);

/* Scroll */
void scroll(unsigned int x, unsigned int y);

/* Music */
void __fastcall__ music_init(const unsigned char *data);
void __fastcall__ music_play(unsigned char song);
void __fastcall__ music_stop(void);
void __fastcall__ music_pause(unsigned char pause);

extern const unsigned char overworld_music_data[];
extern const unsigned char town_music_data[];
extern const unsigned char title_music_data[];
extern unsigned char music_lock;

/* Exposed zero-page vars used by crt0.s */
extern unsigned char nmi_ready;
extern unsigned char scroll_x;
extern unsigned char scroll_y;
extern unsigned char ppu_ctl0;
extern unsigned char ppu_ctl1;
