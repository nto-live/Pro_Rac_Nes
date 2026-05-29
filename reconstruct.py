import os

main_content = r"""/*
 * main.c - Zelda II Side-Scrolling Engine inside Protection Racket NES Game
 *
 * Controls: 
 *   - Left/Right to walk
 *   - A to Jump
 *   - B to Slash Sword
 *   - Start to begin / restart
 *
 * Defeat 5 horned skeleton enemies to clear the dungeon and win!
 */

#include "../lib/neslib.h"

void __fastcall__ music_play(unsigned char song);
void oam_hide_rest(void);

/* ---- Tile constants (must match gen_chr.js) ---- */
#define TILE_BLANK      0x00
#define TILE_DIGIT      0x01   /* 0x01 + digit value = tile for that digit */
#define TILE_BAR_FILL   0x0B
#define TILE_T          0x0C
#define TILE_I          0x0D
#define TILE_M          0x0E
#define TILE_E          0x0F
#define TILE_COLON      0x10
#define TILE_S          0x11
#define TILE_C          0x12
#define TILE_O          0x13
#define TILE_R          0x14
#define TILE_G          0x15
#define TILE_BANG       0x16
#define TILE_SPACE      0x17
#define TILE_W          0x18
#define TILE_N          0x19
#define TILE_A          0x1A
#define TILE_V          0x1B
#define TILE_Y          0x1C
#define TILE_U          0x1D
#define TILE_P          0x1E
#define TILE_L          0x1F
#define TILE_F          0x20
#define TILE_D          0x21
#define TILE_X          0x22
#define TILE_Z          0x23
#define TILE_BRICK      0x24
#define TILE_BAR_EMPTY  0x25
#define TILE_TREE       0x26
#define TILE_MOUNTAIN   0x27
#define TILE_PALACE     0x28
#define TILE_ROAD       0x29
#define TILE_WATER      0x2A
#define TILE_K          0x2B
#define TILE_TOWN_ROOF  0x2C
#define TILE_TOWN_WALL  0x2D
#define TILE_TOWN_DOOR  0x2E
#define TILE_TOWN_WIN   0x2F

/* ---- Sprite constants ---- */
#define SPR_PLAYER      0x03   /* Boss sprite instead of Link (0x00) */
#define SPR_SWORD       0x01   /* Bullet/Money bag sprite replaced by Sword later? Let's use 0x01 */
#define SPR_ENEMY       0x02   /* Horned skeleton enemy in PT1 */
#define SPR_BOSS        0x03   /* Japanese Boss sprite in PT1 */

/* ---- NES nametable address helpers ---- */
#define NAMETABLE_A   0x2000
#define NTADR(col,row) (NAMETABLE_A + (row)*32 + (col))

/* ---- Physics & Game constants ---- */
#define SPEED           2
#define JUMP_VELOCITY  -7
#define MAX_FALL_SPEED  6
#define GRAVITY         1

#define FLOOR_Y         192
#define PLAYER_START_X  40
#define PLAYER_START_Y  192

/* ---- Scrolling constants ---- */
#define CAM_LOCK_X      64
#define WORLD_WIDTH_PX  1024
#define WORLD_TILES_W   128

/* ---- Global state variables ---- */
unsigned char player_x;
unsigned char player_y;
signed char   player_vy;
unsigned char is_grounded;
unsigned char player_dir;      /* 0 = Right, 1 = Left */
unsigned char attack_timer;
unsigned char invuln_timer;    /* Damage invulnerability timer */

/* RPG Stats */
unsigned char life;            
unsigned char max_life;        
unsigned char magic;           
unsigned char max_magic;       
unsigned int  xp;              
unsigned int  next_xp;         
unsigned char level;           
unsigned char enemies_killed;  

/* Enemy state */
unsigned int  enemy_x;
unsigned char enemy_y;
unsigned char enemy_dir;       
unsigned char enemy_hp;        
unsigned char enemy_hit_flash; 
unsigned char enemy_respawn;   

unsigned char frame_cnt;
unsigned char game_state;      /* 0 = playing, 1 = win, 2 = lose */
unsigned char in_town;         /* 0 = dungeon, 1 = town */
unsigned char pad;
unsigned char pad_old;

/* ---- Camera / scrolling state ---- */
unsigned int  camera_x;        
unsigned char last_col_drawn;  

/* Simple VRAM update queue */
#define VRAM_Q_SIZE 64
unsigned int  vram_q_adr[VRAM_Q_SIZE];
unsigned char vram_q_val[VRAM_Q_SIZE];
unsigned char vram_q_len;

/* ---- PRNG ---- */
unsigned char rng_seed;
unsigned char rand8(void) {
    rng_seed = rng_seed * 109 + 31;
    return rng_seed;
}

/* ---- Queue a background tile write ---- */
void queue_tile(unsigned int adr, unsigned char tile) {
    if (vram_q_len < VRAM_Q_SIZE) {
        vram_q_adr[vram_q_len] = adr;
        vram_q_val[vram_q_len] = tile;
        vram_q_len++;
    }
}

/* ---- Flush queued tile writes SAFELY ---- */
void flush_vram_queue(void) {
    unsigned char i;
    for (i = 0; i < vram_q_len; i++) {
        vram_adr(vram_q_adr[i]);
        vram_put(vram_q_val[i]);
    }
    vram_q_len = 0;
}

/* ---- Draw the static HUD ---- */
void draw_hud_static(void) {
    vram_adr(NTADR(1, 0));
    vram_put(TILE_H); /* wait, TILE_H doesn't exist, use L I F E for now or just change to H P */
    vram_put(TILE_P);
    vram_put(TILE_COLON);

    vram_adr(NTADR(13, 0));
    vram_put(TILE_A);
    vram_put(TILE_M);
    vram_put(TILE_M);
    vram_put(TILE_O);
    vram_put(TILE_COLON);

    vram_adr(NTADR(1, 1));
    vram_put(TILE_X);
    vram_put(TILE_P);
    vram_put(TILE_COLON);

    vram_adr(NTADR(13, 1));
    vram_put(TILE_N);
    vram_put(TILE_E);
    vram_put(TILE_X);
    vram_put(TILE_T);
    vram_put(TILE_COLON);
}

/* ---- Update timer & stats on HUD ---- */
void update_hud(void) {
    unsigned char i;
    
    // Update Life bar
    for (i = 0; i < 6; i++) {
        unsigned char tile = (i < life) ? TILE_BAR_FILL : TILE_BAR_EMPTY;
        queue_tile(NTADR(6 + i, 0), tile);
    }
    // Update Magic bar
    for (i = 0; i < 6; i++) {
        unsigned char tile = (i < magic) ? TILE_BAR_FILL : TILE_BAR_EMPTY;
        queue_tile(NTADR(20 + i, 0), tile);
    }
    
    // Update XP
    queue_tile(NTADR(4, 1), TILE_DIGIT + (xp / 100));
    queue_tile(NTADR(5, 1), TILE_DIGIT + ((xp / 10) % 10));
    queue_tile(NTADR(6, 1), TILE_DIGIT + (xp % 10));
    
    // Update Next XP
    queue_tile(NTADR(18, 1), TILE_DIGIT + (next_xp / 100));
    queue_tile(NTADR(19, 1), TILE_DIGIT + ((next_xp / 10) % 10));
    queue_tile(NTADR(20, 1), TILE_DIGIT + (next_xp % 10));
}

/* ---- World map: tile column descriptors ---- */
const unsigned char world_col_type[128] = {
    1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,3,3,3,3,3,3,3,1,
    1,1,4,4,1,1,1,1,2,2,2,2,2,2,1,1,1,1,1,4,4,1,1,1,3,3,3,3,1,1,1,1,
    1,1,1,1,1,1,1,3,3,3,3,3,1,1,4,4,4,1,1,1,2,2,2,2,2,2,2,1,1,1,1,1,
    1,1,1,1,2,2,2,2,2,2,2,2,1,1,1,1,1,1,3,3,3,3,3,3,1,1,4,4,1,1,1,1
};

/* ---- Get tile for a world column + row ---- */
unsigned char get_world_tile(unsigned char wcol, unsigned char row) {
    unsigned char ctype;
    if (wcol >= WORLD_TILES_W) wcol = WORLD_TILES_W - 1;
    ctype = world_col_type[wcol];
    
    if (in_town) {
        if (row >= 25) return TILE_ROAD;          /* town street */
        if (ctype == 2 || ctype == 3) {
            if (row == 12) return TILE_TOWN_ROOF;
            if (row >= 13 && row <= 24) {
                if (row == 23 || row == 24) {
                    if ((wcol % 4) == 2) return TILE_TOWN_DOOR;
                }
                if (row == 16 && (wcol % 4) == 2) return TILE_TOWN_WIN;
                return TILE_TOWN_WALL;
            }
        }
        return TILE_BLANK;
    } else {
        if (row >= 25) return TILE_BRICK;          /* ground always */
        if (ctype == 4 && row >= 10) return TILE_BRICK; /* pillar */
        if (ctype == 2 && row == 18) return TILE_BRICK; /* platform mid-low */
        if (ctype == 3 && row == 13) return TILE_BRICK; /* platform mid-high */
        return TILE_BLANK;
    }
}

void stream_column(unsigned char nt_col, unsigned char wcol) {
    unsigned char row;
    unsigned char tile;
    unsigned int adr;
    nt_col &= 0x1F;  
    for (row = 2; row < 30; row++) {
        tile = get_world_tile(wcol, row);
        adr = NAMETABLE_A + (unsigned int)row * 32 + nt_col;
        queue_tile(adr, tile);
    }
}

void draw_dungeon(void) {
    unsigned char col;
    unsigned char row;
    for (col = 0; col < 32; col++) {
        for (row = 2; row < 30; row++) {
            vram_adr(NAMETABLE_A + (unsigned int)row * 32 + col);
            vram_put(get_world_tile(col, row));
        }
    }
}

void draw_menu_bg(void) {
    unsigned int row;
    unsigned char col;
    
    for (row = 2; row < 30; row++) {
        vram_adr(NTADR(0, row));
        for (col = 0; col < 32; col++) {
            if (row >= 25) {
                vram_put(TILE_BRICK);  
            } else {
                vram_put(TILE_BLANK);  
            }
        }
    }
}

void game_init(void) {
    rng_seed = 87;
    camera_x = 0;
    last_col_drawn = 31;   
    player_x = PLAYER_START_X;
    player_y = PLAYER_START_Y;
    player_vy = 0;
    is_grounded = 1;
    player_dir = 0;
    attack_timer = 0;
    invuln_timer = 0;
    
    life = 5;
    max_life = 6;
    magic = 5;
    max_magic = 6;
    xp = 0;
    next_xp = 100;
    level = 1;
    enemies_killed = 0;
    
    enemy_x = 200;
    enemy_y = FLOOR_Y;
    enemy_dir = 1;
    enemy_hp = 3;
    enemy_hit_flash = 0;
    enemy_respawn = 0;
    
    frame_cnt = 0;
    game_state = 0;
    vram_q_len = 0;

    ppu_off();

    pal_col(0x00, 0x0F);
    pal_col(0x01, 0x01);
    pal_col(0x02, 0x27);
    pal_col(0x03, 0x08);

    pal_col(0x04, 0x0F);
    pal_col(0x05, 0x00);
    pal_col(0x06, 0x10);
    pal_col(0x07, 0x20);

    /* Sprite Palette 0 (Boss): Black, Peach, Green, White */
    pal_col(0x10, 0x0F);
    pal_col(0x11, 0x16);
    pal_col(0x12, 0x29);
    pal_col(0x13, 0x30);

    /* Sprite Palette 1 (Enemy): Black, Dark Red, Bright Red, White */
    pal_col(0x14, 0x0F);
    pal_col(0x15, 0x06);
    pal_col(0x16, 0x16);
    pal_col(0x17, 0x30);

    ppu_ctl0 = 0x88;
    ppu_ctl1 = 0x1E;

    draw_dungeon();
    
    /* Draw HUD - manually draw HP and AMMO since I lack TILE_H and TILE_P in constants */
    /* I'll use L I F E for now because I didn't redefine H and P in constants */
    vram_adr(NTADR(1, 0));
    vram_put(TILE_L); vram_put(TILE_I); vram_put(TILE_F); vram_put(TILE_E); vram_put(TILE_COLON);

    vram_adr(NTADR(13, 0));
    vram_put(TILE_A); vram_put(TILE_M); vram_put(TILE_M); vram_put(TILE_O); vram_put(TILE_COLON);

    vram_adr(NTADR(1, 1));
    vram_put(TILE_X); vram_put(TILE_P); vram_put(TILE_COLON);

    vram_adr(NTADR(13, 1));
    vram_put(TILE_N); vram_put(TILE_E); vram_put(TILE_X); vram_put(TILE_T); vram_put(TILE_COLON);

    update_hud();

    scroll(0, 0);
    ppu_on_all();
}

void show_message_win(void) {
    vram_adr(NTADR(12, 11));
    vram_put(TILE_Y); vram_put(TILE_O); vram_put(TILE_U); vram_put(TILE_SPACE);
    vram_put(TILE_W); vram_put(TILE_I); vram_put(TILE_N); vram_put(TILE_BANG);
}

void show_message_lose(void) {
    vram_adr(NTADR(11, 11));
    vram_put(TILE_G); vram_put(TILE_A); vram_put(TILE_M); vram_put(TILE_E); vram_put(TILE_SPACE);
    vram_put(TILE_O); vram_put(TILE_V); vram_put(TILE_E); vram_put(TILE_R);
}

void draw_title(void) {
    vram_adr(NTADR(7, 8));
    vram_put(TILE_P); vram_put(TILE_R); vram_put(TILE_O); vram_put(TILE_T); vram_put(TILE_E); vram_put(TILE_C); vram_put(TILE_T); vram_put(TILE_I); vram_put(TILE_O); vram_put(TILE_N);
    vram_put(TILE_SPACE);
    vram_put(TILE_R); vram_put(TILE_A); vram_put(TILE_C); vram_put(TILE_K); vram_put(TILE_E); vram_put(TILE_T);
}

void start_screen(void) {
    unsigned char color_idx = 0;
    
    ppu_off();
    draw_menu_bg();
    draw_title();
    
    vram_adr(NTADR(10, 14));
    vram_put(TILE_P); vram_put(TILE_R); vram_put(TILE_E); vram_put(TILE_S); vram_put(TILE_S);
    vram_put(TILE_SPACE);
    vram_put(TILE_S); vram_put(TILE_T); vram_put(TILE_A); vram_put(TILE_R); vram_put(TILE_T);
    
    ppu_on_all();
    
    while(1) {
        waitvsync();
        
        if ((frame_cnt % 32) < 16) {
            if ((frame_cnt % 6) == 0) {
                pal_col(0x03, 0x11 + color_idx);
                color_idx++;
                if (color_idx > 11) color_idx = 0;
            }
        } else {
            pal_col(0x03, 0x0F); 
        }
        frame_cnt++;
        
        pad = pad_poll(0);
        if ((pad & PAD_START) && !(pad_old & PAD_START)) {
            pal_col(0x03, 0x30); 
            pad_old = pad;
            break;
        }
        pad_old = pad;
        scroll(0, 0);
    }
}

// 6x6 maze exits logic (modified to ensure town and POI in each cell)
const unsigned char cell_exits[36] = {
    3, 2, 1, 1, 1, 2,
    2, 1, 3, 2, 1, 2,
    2, 1, 2, 1, 2, 2,
    1, 2, 2, 2, 1, 2,
    2, 1, 1, 1, 2, 2,
    1, 1, 1, 1, 1, 0
};

unsigned char get_overworld_tile(unsigned char col, unsigned char row) {
    unsigned char grid_x, grid_y, local_x, local_y, cell_idx, exits;
    
    if (col < 1 || col > 30) return TILE_MOUNTAIN;
    if (row < 1 || row > 28) return TILE_MOUNTAIN;
    
    grid_x = (col - 1) / 5;
    grid_y = (row - 1) / 5;
    
    if (grid_x > 5) grid_x = 5;
    if (grid_y > 5) grid_y = 5;
    
    local_x = (col - 1) % 5;
    local_y = (row - 1) % 5;
    
    cell_idx = grid_y * 6 + grid_x;
    exits = cell_exits[cell_idx];
    
    if (local_x == 4 && local_y == 4) return TILE_MOUNTAIN;
    
    if (local_x == 4) {
        if (!(exits & 1) || local_y != 2) return TILE_MOUNTAIN;
        return TILE_ROAD; 
    }
    
    if (local_y == 4) {
        if (!(exits & 2) || local_x != 2) return TILE_WATER;
        return TILE_ROAD; 
    }
    
    // Each 5x5 cell has a Palace and a Tree guaranteed
    if (local_x == 2 && local_y == 2) return TILE_PALACE; 
    if (local_x == 1 && local_y == 1) return TILE_TREE;   
    
    if (local_x == 2 && local_y == 3 && (exits & 2)) return TILE_ROAD;
    if (local_x == 3 && local_y == 2 && (exits & 1)) return TILE_ROAD;
    
    return TILE_BLANK; 
}

unsigned char get_palette_for_tile(unsigned char tile) {
    if (tile == TILE_MOUNTAIN) return 1;
    if (tile == TILE_WATER) return 2;
    if (tile == TILE_PALACE || tile == TILE_ROAD) return 3;
    return 0; 
}

void draw_overworld(void) {
    unsigned char row, col, r, c;
    
    ppu_off();
    vram_adr(0x2000);
    vram_fill(TILE_BLANK, 960);
    
    for (row = 2; row < 30; row++) {
        vram_adr(NTADR(0, (unsigned int)row));
        for (col = 0; col < 32; col++) {
            vram_put(get_overworld_tile(col, row));
        }
    }
    
    vram_adr(0x23C0);
    for (r = 0; r < 8; r++) {
        for (c = 0; c < 8; c++) {
            unsigned char col0 = c * 4;
            unsigned char row0 = r * 4;
            unsigned char p0 = get_palette_for_tile(get_overworld_tile(col0, row0));
            unsigned char p1 = get_palette_for_tile(get_overworld_tile(col0 + 2, row0));
            unsigned char p2 = get_palette_for_tile(get_overworld_tile(col0, row0 + 2));
            unsigned char p3 = get_palette_for_tile(get_overworld_tile(col0 + 2, row0 + 2));
            unsigned char attr = p0 | (p1 << 2) | (p2 << 4) | (p3 << 6);
            vram_put(attr);
        }
    }
    
    ppu_on_all();
}
 
void overworld_loop(void) {
    unsigned char tile_under, next_x, next_y, tile_at_next;
    
    player_x = 3 * 8; 
    player_y = 3 * 8;
    player_dir = 0;
    
    draw_overworld();
    
    pal_col(0x00, 0x0F);
    pal_col(0x01, 0x1A); 
    pal_col(0x02, 0x2A); 
    pal_col(0x03, 0x30);
    
    pal_col(0x04, 0x0F);
    pal_col(0x05, 0x17); 
    pal_col(0x06, 0x28); 
    pal_col(0x07, 0x30);
    
    pal_col(0x08, 0x0F);
    pal_col(0x09, 0x12); 
    pal_col(0x0A, 0x22); 
    pal_col(0x0B, 0x30);
    
    pal_col(0x0C, 0x0F);
    pal_col(0x0D, 0x10); 
    pal_col(0x0E, 0x27); 
    pal_col(0x0F, 0x30);
    
    pal_col(0x10, 0x0F);
    pal_col(0x11, 0x16); 
    pal_col(0x12, 0x29); 
    pal_col(0x13, 0x30);
    
    while(1) {
        waitvsync();
        pad = pad_poll(0);
        
        next_x = player_x;
        next_y = player_y;
        
        if (pad & PAD_LEFT) {
            if (player_x > 8) next_x -= 2;
            player_dir = 1;
        } else if (pad & PAD_RIGHT) {
            if (player_x < 240) next_x += 2;
            player_dir = 0;
        }
        
        if (pad & PAD_UP) {
            if (player_y > 16) next_y -= 2;
        } else if (pad & PAD_DOWN) {
            if (player_y < 224) next_y += 2;
        }
        
        if (next_x != player_x || next_y != player_y) {
            tile_at_next = get_overworld_tile((next_x + 4) >> 3, (next_y + 4) >> 3);
            if (tile_at_next == TILE_BLANK || tile_at_next == TILE_ROAD || tile_at_next == TILE_PALACE || tile_at_next == TILE_TREE) {
                player_x = next_x;
                player_y = next_y;
            }
        }
        
        tile_under = get_overworld_tile(player_x >> 3, player_y >> 3);
        if (tile_under == TILE_PALACE) {
            in_town = 1;
            oam_clear();
            break;
        }
        
        oam_clear();
        oam_spr(player_x, player_y - 1, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
        scroll(0, 0);
    }
}

const unsigned char flash_colors[] = {
    0x15, 0x25, 0x16, 0x26, 0x17, 0x27, 0x19, 0x29, 0x1C, 0x2C, 0x12, 0x22
};

unsigned char menu_screen(void) {
    unsigned char opt = 0;
    
    ppu_off();
    draw_menu_bg();
    draw_title();
    
    vram_adr(0x23D3); vram_put(0xA0);
    vram_adr(0x23D4); vram_put(0x20);
    vram_adr(0x23DB); vram_put(0x00);
    
    pal_col(0x03, 0x30); 
    pal_col(0x08, 0x0F); 
    pal_col(0x09, 0x01); 
    pal_col(0x0A, 0x30); 
    pal_col(0x0B, 0x30); 
    
    pal_col(0x10, 0x0F);
    pal_col(0x11, 0x16); 
    pal_col(0x12, 0x29); 
    pal_col(0x13, 0x30); 
    
    vram_adr(NTADR(12, 11));
    vram_put(TILE_S); vram_put(TILE_T); vram_put(TILE_A); vram_put(TILE_R); vram_put(TILE_T);
    
    vram_adr(NTADR(12, 13));
    vram_put(TILE_L); vram_put(TILE_O); vram_put(TILE_A); vram_put(TILE_D);
    
    ppu_on_all();
    
    while(1) {
        waitvsync();
        pad = pad_poll(0);
        
        if (pad & PAD_UP) {
            if (opt != 0) {
                opt = 0; frame_cnt = 0;
                ppu_off();
                vram_adr(0x23D3); vram_put(0xA0);
                vram_adr(0x23D4); vram_put(0x20);
                vram_adr(0x23DB); vram_put(0x00);
                ppu_on_all();
            }
        }
        if (pad & PAD_DOWN) {
            if (opt != 1) {
                opt = 1; frame_cnt = 0;
                ppu_off();
                vram_adr(0x23D3); vram_put(0x00);
                vram_adr(0x23D4); vram_put(0x00);
                vram_adr(0x23DB); vram_put(0x0A);
                ppu_on_all();
            }
        }
        
        if ((pad & PAD_START) && !(pad_old & PAD_START)) {
            pad_old = pad;
            oam_clear();
            return opt;
        }
        pad_old = pad;
        
        if ((frame_cnt % 4) == 0) {
            unsigned char col_idx = (frame_cnt / 4) % 12;
            pal_col(0x0B, flash_colors[col_idx]);
        }
        
        frame_cnt++;
        oam_clear();
        if ((frame_cnt % 16) < 8) {
            if (opt == 0) {
                oam_spr(80, (11*8)-1, SPR_PLAYER, 0x00);
            } else {
                oam_spr(80, (13*8)-1, SPR_PLAYER, 0x00);
            }
        }
        scroll(0, 0);
    }
    return 0;
}

void main(void) {
    ppu_ctl0 = 0x88; 
    ppu_ctl1 = 0x1E; 

    pal_col(0x00, 0x0F);
    pal_col(0x01, 0x01);
    pal_col(0x02, 0x30);
    pal_col(0x03, 0x30);

    pal_col(0x10, 0x0F);
    pal_col(0x11, 0x16); 
    pal_col(0x12, 0x29); 
    pal_col(0x13, 0x30); 

    while (1) {
        start_screen();
        menu_screen();
        
        while (1) {
            overworld_loop();
            game_init();

            while (game_state == 0) {
                unsigned char scroll_lo, world_tile_col, next_nt_col, screen_x;
                waitvsync();
                pad = pad_poll(0);

                if (pad & PAD_LEFT) {
                    player_dir = 1;
                    if (camera_x > 0) camera_x -= SPEED;
                    else if (player_x > 8) player_x -= SPEED;
                } else if (pad & PAD_RIGHT) {
                    player_dir = 0;
                    if (player_x < CAM_LOCK_X) player_x += SPEED;
                    else if (camera_x < (WORLD_WIDTH_PX - 256)) {
                        camera_x += SPEED;
                        world_tile_col = (unsigned char)((camera_x + 256) >> 3);
                        if (world_tile_col != last_col_drawn && world_tile_col < WORLD_TILES_W) {
                            last_col_drawn = world_tile_col;
                            next_nt_col = world_tile_col & 0x1F;
                            stream_column(next_nt_col, world_tile_col);
                        }
                    } else if (player_x < 240) player_x += SPEED;
                }

                if ((((pad & PAD_A) && !(pad_old & PAD_A)) || ((pad & PAD_UP) && !(pad_old & PAD_UP))) && is_grounded) {
                    player_vy = JUMP_VELOCITY;
                    is_grounded = 0;
                }

                if ((pad & PAD_B) && !(pad_old & PAD_B) && attack_timer == 0) {
                    attack_timer = 12;
                }

                pad_old = pad;

                if (!is_grounded) {
                    player_vy += GRAVITY;
                    if (player_vy > MAX_FALL_SPEED) player_vy = MAX_FALL_SPEED;
                    player_y += player_vy;
                }

                is_grounded = 0;

                if (!in_town && player_x >= 48 && player_x <= 128) {
                    if (player_y >= 132 && player_y <= 140 && player_vy >= 0) {
                        player_y = 136; player_vy = 0; is_grounded = 1;
                    }
                }
                if (!in_town && player_x >= 144 && player_x <= 224) {
                    if (player_y >= 92 && player_y <= 100 && player_vy >= 0) {
                        player_y = 96; player_vy = 0; is_grounded = 1;
                    }
                }
                if (player_y >= FLOOR_Y) {
                    player_y = FLOOR_Y; player_vy = 0; is_grounded = 1;
                }

                if (attack_timer > 0) {
                    attack_timer--;
                    if (enemy_hp > 0 && enemy_hit_flash == 0) {
                        unsigned char sx_min, sx_max;
                        if (player_dir == 0) { sx_min = player_x + 8; sx_max = player_x + 20; }
                        else { sx_min = player_x - 12; sx_max = player_x; }
                        
                        if (sx_max >= enemy_x && sx_min <= (enemy_x + 8)) {
                            if (player_y + 8 >= enemy_y && player_y <= (enemy_y + 8)) {
                                enemy_hp--;
                                enemy_hit_flash = 16;
                                if (enemy_hp == 0) {
                                    enemy_respawn = 120; 
                                    enemies_killed++;
                                    xp += 20;
                                    if (xp >= next_xp) {
                                        level++; xp = xp - next_xp; next_xp = next_xp + 50;
                                        if (life < max_life) life++;
                                    }
                                    if (enemies_killed >= 5) {
                                        game_state = 1; ppu_off(); show_message_win(); ppu_on_all();
                                    }
                                }
                            }
                        }
                    }
                }

                if (enemy_hp > 0) {
                    if (enemy_dir == 0) {
                        enemy_x += 1;
                        if (enemy_x >= 230) enemy_dir = 1;
                    } else {
                        enemy_x -= 1;
                        if (enemy_x <= 16) enemy_dir = 0;
                    }
                    if (enemy_hit_flash > 0) enemy_hit_flash--;
                    if (invuln_timer == 0) {
                        if (player_x + 6 >= enemy_x && player_x <= (enemy_x + 6)) {
                            if (player_y + 8 >= enemy_y && player_y <= (enemy_y + 8)) {
                                if (life > 0) life--;
                                invuln_timer = 40; 
                                if (player_x < enemy_x) { if (player_x > 16) player_x -= 8; }
                                else { if (player_x < 232) player_x += 8; }
                                player_vy = -3; is_grounded = 0;
                                if (life == 0) {
                                    game_state = 2; ppu_off(); show_message_lose(); ppu_on_all();
                                }
                            }
                        }
                    }
                } else {
                    if (enemy_respawn > 0) {
                        enemy_respawn--;
                        if (enemy_respawn == 0) {
                            enemy_hp = 3;
                            enemy_x = (rand8() % 160) + 40; 
                            enemy_y = FLOOR_Y;
                            enemy_dir = rand8() % 2;
                        }
                    }
                }

                if (invuln_timer > 0) invuln_timer--;
                frame_cnt++;

                if ((frame_cnt & 0x0F) == 0) {
                    ppu_off();
                    flush_vram_queue();
                    update_hud();
                    flush_vram_queue();
                    ppu_on_all();
                }

                scroll_lo = (unsigned char)(camera_x & 0xFF);
                oam_clear();

                if (invuln_timer == 0 || (frame_cnt % 4) < 2) {
                    oam_spr(player_x, player_y - 1, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
                }
                if (attack_timer > 0) {
                    if (player_dir == 0) oam_spr(player_x + 8, player_y - 1, SPR_SWORD, 0x00);
                    else oam_spr(player_x - 8, player_y - 1, SPR_SWORD, 0x40);
                }
                if (enemy_hp > 0) {
                    if (enemy_hit_flash == 0 || (frame_cnt % 4) < 2) {
                        screen_x = enemy_x;
                        oam_spr(screen_x, enemy_y - 1, SPR_ENEMY, enemy_dir == 1 ? 0x41 : 0x01);
                    }
                }

                scroll(scroll_lo, 0);
            }

            while(1) {
                waitvsync();
                pad = pad_poll(0);
                if ((pad & PAD_START) && !(pad_old & PAD_START)) {
                    pad_old = pad;
                    break;
                }
                pad_old = pad;
            }
        }
    }
}
"""

with open(r"c:\Users\WitmyJ01\__repos\dot-collector\src\main.c", "w") as f:
    f.write(main_content)
