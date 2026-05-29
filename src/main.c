/*
 * main.c - Classic NES Side-Scrolling Engine inside Protection Racket NES Game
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
#define TILE_BLANK      0xFF
#define TILE_DIGIT      0x01   /* 0x01 + digit value = tile for that digit */
#define TILE_COLON      0x0B
#define TILE_A          0x0C
#define TILE_B          0x0D
#define TILE_C          0x0E
#define TILE_D          0x0F
#define TILE_E          0x10
#define TILE_F          0x11
#define TILE_G          0x12
#define TILE_H          0x13
#define TILE_I          0x14
#define TILE_J          0x15
#define TILE_K          0x16
#define TILE_L          0x17
#define TILE_M          0x18
#define TILE_N          0x19
#define TILE_O          0x1A
#define TILE_P          0x1B
#define TILE_Q          0x1C
#define TILE_R          0x1D
#define TILE_S          0x1E
#define TILE_T          0x1F
#define TILE_U          0x20
#define TILE_V          0x21
#define TILE_W          0x22
#define TILE_X          0x23
#define TILE_Y          0x24
#define TILE_Z          0x25
#define TILE_BANG       0x26
#define TILE_BAR_FILL   0x27
#define TILE_BAR_EMPTY  0x28
#define TILE_BRICK      0x29
#define TILE_CHURCH     0x2A
#define TILE_MOUNTAIN   0x2B
#define TILE_PALACE     0x2C
#define TILE_ROAD       0x2D
#define TILE_SEWER      0x2E
#define TILE_OW_WATER   0x2F
#define TILE_OW_SAND    0x30
#define TILE_OW_GRASS   0x31
#define TILE_TOWN_WIN   0x32
#define TILE_TOWN_BACK_L   0x33
#define TILE_TOWN_BACK_R   0x34
#define TILE_TOWN_BACK_MID 0x35
#define TILE_PILLAR_TOP    0x36
#define TILE_PILLAR_BODY   0x37
#define TILE_PILLAR_BASE   0x38
#define TILE_STATUE_TOP    0x39
#define TILE_STATUE_BOT    0x3A
#define TILE_CHURCH_WALL   0x3B
#define TILE_TOWN_GRASS      0x3C
#define TILE_TREE_CANOPY_ED  0x3D
#define TILE_TREE_CANOPY_DN  0x3E
#define TILE_TREE_TRUNK      0x3F
#define TILE_ROOF_SHINGLE_MD 0x40
#define TILE_ROOF_SHINGLE_LF 0x41
#define TILE_ROOF_SHINGLE_RT 0x42
#define TILE_BRICK_WALL      0x43
#define TILE_WINDOW_ARCH     0x44
#define TILE_WINDOW_LATTICE  0x45
#define TILE_DOOR_ARCH_TOP   0x46
#define TILE_DOOR_BODY       0x47
#define TILE_BUSH            0x48
#define TILE_SPACE      0xFF


/* ---- Sprite constants ---- */
#define SPR_OW_PLAYER   0x15   /* 8x8 Overworld player sprite */
#define SPR_MONEY       0x08   
#define SPR_SWORD       0x17   /* Bullet/Money bag sprite replaced by Sword later? Let's use 0x01 */
#define SPR_ENEMY       0x02   /* Horned skeleton enemy in PT1 */
#define SPR_BOSS        0x03   /* Japanese Boss sprite in PT1 */
#define SPR_BULLET 0x12
#define SPR_UZI    0x13
#define SPR_LOVE   0x14
#define SPR_BOTTLE 0x16

const unsigned char meta_player_r[] = {
    0, 0, 0x00, 0,  8, 0, 0x01, 0,
    0, 8, 0x02, 0,  8, 8, 0x03, 0,
    0,16, 0x04, 0,  8,16, 0x05, 0,
    0,24, 0x06, 0,  8,24, 0x07, 0,
    128
};
const unsigned char meta_player_l[] = {
    8, 0, 0x00, 0x40,  0, 0, 0x01, 0x40,
    8, 8, 0x02, 0x40,  0, 8, 0x03, 0x40,
    8,16, 0x04, 0x40,  0,16, 0x05, 0x40,
    8,24, 0x06, 0x40,  0,24, 0x07, 0x40,
    128
};

unsigned char meta_enemy_r[] = {
    0, 0, 0x09, 1,  8, 0, 0x0A, 1,
    0, 8, 0x0B, 1,  8, 8, 0x0C, 1,
    0,16, 0x0D, 1,  8,16, 0x0E, 1,
    0,24, 0x0F, 1,  8,24, 0x10, 1,
    128
};
unsigned char meta_enemy_l[] = {
    8, 0, 0x09, 0x41,  0, 0, 0x0A, 0x41,
    8, 8, 0x0B, 0x41,  0, 8, 0x0C, 0x41,
    8,16, 0x0D, 0x41,  0,16, 0x0E, 0x41,
    8,24, 0x0F, 0x41,  0,24, 0x10, 0x41,
    128
};

const unsigned char meta_wosu_r[] = {
    0, 0, 0x1A, 1,  8, 0, 0x1B, 1,
    0, 8, 0x1C, 1,  8, 8, 0x1D, 1,
    0,16, 0x1E, 1,  8,16, 0x1F, 1,
    0,24, 0x20, 1,  8,24, 0x21, 1,
    128
};
const unsigned char meta_wosu_l[] = {
    8, 0, 0x1A, 0x41,  0, 0, 0x1B, 0x41,
    8, 8, 0x1C, 0x41,  0, 8, 0x1D, 0x41,
    8,16, 0x1E, 0x41,  0,16, 0x1F, 0x41,
    8,24, 0x20, 0x41,  0,24, 0x21, 0x41,
    128
};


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


/* ---- New Game State & Item System ---- */
#define ITEM_NONE   0
#define ITEM_HAT    1
#define ITEM_BOOZE  2
#define ITEM_MAG    3
#define ITEM_BAZOOKA 4
#define ITEM_KEY     5
#define ITEM_FLOUR   6

unsigned char is_crouching;
unsigned char has_uzi;
unsigned char uzi_x, uzi_y, uzi_active;
unsigned char suit_man_active, suit_man_x, suit_man_y;
unsigned char uzi_burst_left, uzi_burst_timer;
unsigned char level_type;      /* 0 = Palace (Town), 1 = Church, 2 = Sewer, 3 = Road Ambush */
unsigned char inventory[3];    /* exactly three slots */
unsigned char active_dialogue; /* 0 = none, 1 = active dialog popup */
const char* dialogue_line1;
const char* dialogue_line2;

#define MAX_NPCS 4
unsigned int npc_x[MAX_NPCS];
unsigned char npc_y[MAX_NPCS];
unsigned char npc_type[MAX_NPCS];   /* 0 = Talker, 1 = Attacker (Skeleton), 2 = Gift Giver */
unsigned char npc_active[MAX_NPCS];
unsigned char npc_item[MAX_NPCS];   /* For Gift Givers: ITEM_HAT, ITEM_BOOZE, ITEM_MAG */
const char* npc_text1[MAX_NPCS];
const char* npc_text2[MAX_NPCS];
unsigned char npc_dir[MAX_NPCS];
unsigned char npc_hp[MAX_NPCS];
unsigned char npc_hit_flash[MAX_NPCS];

#define MAX_BULLETS 8
unsigned char bullet_x[MAX_BULLETS];
unsigned char bullet_y[MAX_BULLETS];
signed char   bullet_vx[MAX_BULLETS];
unsigned char bullet_active[MAX_BULLETS];
unsigned char bullet_owner[MAX_BULLETS]; // 0 = Player, 1 = Enemy
unsigned char bullet_type[MAX_BULLETS];  // 0 = standard, 1 = rocket
unsigned char enemy_shoot_timer;
unsigned char enemy_aim_high;
unsigned char gun_cooldown;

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
unsigned char world_screen_x;
unsigned char world_screen_y;
unsigned char game_state;      /* 0 = playing, 1 = win, 2 = lose */
unsigned char in_town;         /* 0 = dungeon, 1 = town */
unsigned char pad;
unsigned char pad_old;
unsigned char love_active, love_x, love_y;
unsigned char bottle_active, bottle_x, bottle_y;
unsigned char money;
unsigned char money_bag_active, money_bag_x, money_bag_y;
unsigned char coin_active, coin_x, coin_y;
unsigned char ow_invuln_timer;
unsigned char sfx_coin_timer;
unsigned char ow_enemy_active, ow_enemy_x, ow_enemy_y, ow_enemy_dir;

/* ---- Autosave persistent checkpoint ---- */
unsigned char saved_game_exists;
unsigned char just_exited_town;
unsigned char save_level;
unsigned char save_life;
unsigned char save_max_life;
unsigned char save_magic;
unsigned char save_max_magic;
unsigned int  save_xp;
unsigned int  save_next_xp;
unsigned char save_has_uzi;
unsigned char save_inventory[3];
unsigned char save_money;
unsigned char save_world_screen_x;
unsigned char save_world_screen_y;
unsigned char save_player_x;
unsigned char save_player_y;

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

void draw_string(unsigned int adr, const char* str);
void redraw_dungeon_visible(void);
void show_inventory(unsigned char is_overworld);

unsigned char has_item(unsigned char item) {
    unsigned char j;
    for (j = 0; j < 3; j++) {
        if (inventory[j] == item) return 1;
    }
    return 0;
}
unsigned char get_speed(void) {
    return has_item(ITEM_MAG) ? 3 : 2;
}

unsigned char add_inventory(unsigned char item) {
    unsigned char idx;
    for (idx = 0; idx < 3; idx++) {
        if (inventory[idx] == ITEM_NONE) {
            inventory[idx] = item;
            return 1;
        }
    }
    return 0;
}

void draw_dialogue_box(const char* line1, const char* line2) {
    draw_string(NTADR(2, 20), "============================");
    draw_string(NTADR(2, 21), line1);
    draw_string(NTADR(2, 22), line2);
    draw_string(NTADR(2, 23), "============================");
}

void clear_dialogue_box(void) {
    draw_string(NTADR(2, 20), "                            ");
    draw_string(NTADR(2, 21), "                            ");
    draw_string(NTADR(2, 22), "                            ");
    draw_string(NTADR(2, 23), "                            ");
}

void draw_string(unsigned int adr, const char* str) {
    vram_adr(adr);
    while (*str) {
        char c = *str;
        unsigned char tile = TILE_BLANK;
        if (c >= '0' && c <= '9') {
            tile = TILE_DIGIT + (c - '0');
        } else if (c == ':') {
            tile = TILE_COLON;
        } else if (c == '!') {
            tile = TILE_BANG;
        } else if (c >= 'A' && c <= 'Z') {
            tile = TILE_A + (c - 'A');
        } else if (c >= 'a' && c <= 'z') {
            tile = TILE_A + (c - 'a');
        } else if (c == ' ') {
            tile = TILE_BLANK;
        }
        vram_put(tile);
        str++;
    }
}

void queue_string(unsigned int adr, const char* str) {
    while (*str) {
        char c = *str;
        unsigned char tile = TILE_BLANK;
        if (c >= '0' && c <= '9') {
            tile = TILE_DIGIT + (c - '0');
        } else if (c == ':') {
            tile = TILE_COLON;
        } else if (c == '!') {
            tile = TILE_BANG;
        } else if (c >= 'A' && c <= 'Z') {
            tile = TILE_A + (c - 'A');
        } else if (c >= 'a' && c <= 'z') {
            tile = TILE_A + (c - 'a');
        } else if (c == ' ') {
            tile = TILE_BLANK;
        }
        queue_tile(adr, tile);
        adr++;
        str++;
    }
}

/* ---- Draw the static HUD ---- */
void draw_hud_static(void) {
    vram_adr(NTADR(1, 0));
    vram_put(TILE_L); vram_put(TILE_I); vram_put(TILE_F); vram_put(TILE_E); vram_put(TILE_COLON);

    vram_adr(NTADR(13, 0));
    vram_put(TILE_A); vram_put(TILE_M); vram_put(TILE_M); vram_put(TILE_O); vram_put(TILE_COLON);

    vram_adr(NTADR(1, 1));
    vram_put(TILE_X); vram_put(TILE_P); vram_put(TILE_COLON);

    vram_adr(NTADR(13, 1));
    vram_put(TILE_N); vram_put(TILE_E); vram_put(TILE_X); vram_put(TILE_T); vram_put(TILE_COLON);

    vram_adr(NTADR(22, 1));
    vram_put(TILE_I); vram_put(TILE_N); vram_put(TILE_V); vram_put(TILE_COLON);

    vram_adr(NTADR(27, 0));
    vram_put(TILE_M); vram_put(TILE_COLON);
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

    // Update Inventory slots at col 26, 28, 30
    for (i = 0; i < 3; i++) {
        unsigned char tile = TILE_BLANK;
        if (inventory[i] == ITEM_HAT) tile = TILE_H;
        else if (inventory[i] == ITEM_BOOZE) tile = TILE_B;
        else if (inventory[i] == ITEM_MAG) tile = TILE_P;
        else if (inventory[i] == ITEM_BAZOOKA) tile = TILE_Z;
        else if (inventory[i] == ITEM_KEY) tile = TILE_K;
        else if (inventory[i] == ITEM_FLOUR) tile = TILE_F;
        queue_tile(NTADR(26 + i * 2, 1), tile);
    }
    
    // Update Money value
    queue_tile(NTADR(29, 0), TILE_DIGIT + ((money / 10) % 10));
    queue_tile(NTADR(30, 0), TILE_DIGIT + (money % 10));
}

/* ---- World map: tile column descriptors ---- */
const unsigned char world_col_type[128] = {
    1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,3,3,3,3,3,3,3,1,
    1,1,4,4,1,1,1,1,2,2,2,2,2,2,1,1,1,1,1,4,4,1,1,1,3,3,3,3,1,1,1,1,
    1,1,1,1,1,1,1,3,3,3,3,3,1,1,4,4,4,1,1,1,2,2,2,2,2,2,2,1,1,1,1,1,
    1,1,1,1,2,2,2,2,2,2,2,2,1,1,1,1,1,1,3,3,3,3,3,3,1,1,4,4,1,1,1,1
};

/* Helper to get tiered house properties for Town levels */
unsigned char get_house_params(unsigned char wcol, unsigned char *roof_row, unsigned char *left, unsigned char *right) {
    if (wcol >= 6 && wcol <= 10) {
        *roof_row = 11; *left = 6; *right = 10;
        return 1;
    }
    if (wcol >= 11 && wcol <= 16) {
        *roof_row = 14; *left = 11; *right = 16;
        return 1;
    }
    if (wcol >= 24 && wcol <= 30) {
        *roof_row = 10; *left = 24; *right = 30;
        return 1;
    }
    if (wcol >= 40 && wcol <= 45) {
        *roof_row = 13; *left = 40; *right = 45;
        return 1;
    }
    if (wcol >= 56 && wcol <= 59) {
        *roof_row = 15; *left = 56; *right = 59;
        return 1;
    }
    if (wcol >= 71 && wcol <= 75) {
        *roof_row = 12; *left = 71; *right = 75;
        return 1;
    }
    if (wcol >= 84 && wcol <= 90) {
        *roof_row = 11; *left = 84; *right = 90;
        return 1;
    }
    if (wcol >= 100 && wcol <= 103) {
        *roof_row = 12; *left = 100; *right = 103;
        return 1;
    }
    if (wcol >= 104 && wcol <= 107) {
        *roof_row = 14; *left = 104; *right = 107;
        return 1;
    }
    if (wcol >= 114 && wcol <= 119) {
        *roof_row = 10; *left = 114; *right = 119;
        return 1;
    }
    return 0;
}

/* ---- Get tile for a world column + row ---- */
unsigned char get_world_tile(unsigned char wcol, unsigned char row) {
    unsigned char ctype;
    if (wcol >= WORLD_TILES_W) wcol = WORLD_TILES_W - 1;
    ctype = world_col_type[wcol];
    
    if (in_town) {
        if (level_type == 0) { // Palace / Town
            unsigned char roof_row, left, right;
            if (row >= 25) return TILE_TOWN_GRASS;     /* Lush patterned grass street floor */
            
            if (get_house_params(wcol, &roof_row, &left, &right)) {
                if (row == roof_row) {
                    if (wcol == left) return TILE_ROOF_SHINGLE_LF;   /* Left slant shingle */
                    if (wcol == right) return TILE_ROOF_SHINGLE_RT;  /* Right slant shingle */
                    return TILE_ROOF_SHINGLE_MD;                     /* Center shingle */
                }
                if (row > roof_row && row <= 24) {
                    unsigned char center_col = left + (right - left) / 2;
                    // Arched door centered on ground floor
                    if (wcol == center_col) {
                        if (row == 23) return TILE_DOOR_ARCH_TOP;
                        if (row == 24) return TILE_DOOR_BODY;
                    }
                    // Arched tall windows on upper and lower floors
                    if ((wcol == left + 2 || wcol == right - 2) && wcol != center_col) {
                        if (row == roof_row + 2 && (roof_row + 2) < 23) return TILE_WINDOW_ARCH;
                        if (row == roof_row + 3 && (roof_row + 3) < 23) return TILE_WINDOW_LATTICE;
                        if (roof_row <= 12) {
                            if (row == roof_row + 6 && (roof_row + 6) < 23) return TILE_WINDOW_ARCH;
                            if (row == roof_row + 7 && (roof_row + 7) < 23) return TILE_WINDOW_LATTICE;
                        }
                    }
                    return TILE_BRICK_WALL;                          /* Beautiful running-bond brick wall */
                }
            } else {
                // Foreground round bushes sitting right on the grass
                if (row == 24) {
                    return TILE_BUSH;
                }
                // Thick forest tree canopy at the top rows
                if (row >= 2 && row <= 5) {
                    return TILE_TREE_CANOPY_DN;
                }
                if (row == 6) {
                    return TILE_TREE_CANOPY_ED;
                }
                // Vertical textured tree trunks
                if (row >= 7 && row <= 23 && (wcol % 12 == 3 || wcol % 12 == 9)) {
                    return TILE_TREE_TRUNK;
                }
                // Distant layered cottage skyline silhouette
                if (row >= 18 && row <= 23) {
                    unsigned char m = wcol % 4;
                    if (row == 18) {
                        if (m == 0) return TILE_TOWN_BACK_L;
                        if (m == 1) return TILE_TOWN_BACK_MID;
                        if (m == 2) return TILE_TOWN_BACK_R;
                        return TILE_BLANK;
                    }
                    if (m == 3) return TILE_BLANK;
                    return TILE_TOWN_BACK_MID;
                }
            }
            return TILE_BLANK;
        } else if (level_type == 1) { // Church / Gothic Cathedral (Gilded Indoor Sanctuary)
            unsigned char col_rem;
            if (row >= 25) return TILE_ROAD;          /* stone street floor */
            
            col_rem = wcol % 8;
            
            // Doors for entering/exiting rooms or progression (precedence over pillars/statues)
            if ((row == 23 || row == 24) && (wcol % 16) == 5) {
                return 0x31; /* Door */
            }

            // Draw classical structural columns (pillars) at wcol % 8 == 0 or 1
            if (col_rem == 0 || col_rem == 1) {
                if (row == 2) {
                    return (col_rem == 0) ? 0xC5 : 0xC6; /* Scroll capital */
                }
                if (row == 24) {
                    return (col_rem == 0) ? 0xD9 : 0xDA; /* Pedestal base */
                }
                if (row >= 3 && row <= 23) {
                    return (col_rem == 0) ? 0xEC : 0xED; /* Fluted body shaft */
                }
            }

            // Draw gilded statues standing on the floor at wcol % 8 == 4
            if (col_rem == 4) {
                if (row == 23) return 0xC4; /* Statue top */
                if (row == 24) return 0xF4; /* Statue bottom */
            }

            // Fill all other background spaces with detailed diamond gothic walls
            if (row >= 2 && row <= 24) {
                return (row % 2 == 0) ? 0xCE : 0xAB;
            }

            return TILE_BLANK;
        } else { // Sewer / Pipeline
            if (row >= 25) return TILE_BRICK;          /* sewer floor */
            if (ctype == 2 || ctype == 3) {
                if (row == 12) return TILE_BRICK;      /* ceiling vault */
                if (row >= 13 && row <= 24) {
                    if (row == 16 && (wcol % 4) == 2) return TILE_SEWER; // Sewer grates on the brick walls!
                    return TILE_BRICK;                 /* solid brick walls */
                }
            }
            return TILE_BLANK;
        }
    } else {
        if (row >= 25) return TILE_ROAD;          /* road street ground */
        if (ctype == 4 && row >= 10) return TILE_ROAD; /* paved pillar/wall */
        if (ctype == 2 && row == 18) return TILE_ROAD; /* low platform on road */
        if (ctype == 3 && row == 13) return TILE_ROAD; /* high platform on road */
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
    // Sky/ceiling rows (0-1) using blank tiles
    for (row = 0; row < 2; row++) {
        for (col = 0; col < 32; col++) {
            vram_adr(NTADR(col, row));
            vram_put(TILE_BLANK);
        }
    }
    // Main dungeon tiles (rows 2-29)
    for (col = 0; col < 32; col++) {
        for (row = 2; row < 30; row++) {
            vram_adr(NAMETABLE_A + (unsigned int)row * 32 + col);
            vram_put(get_world_tile(col, row));
        }
    }
    // Initialize Attribute Table to clear background glitched colors
    vram_adr(0x23C0);
    if (level_type == 1) {
        // Gilded Church sanctuary uses Palette 3 (Gold) for all tiles
        for (col = 0; col < 64; col++) {
            vram_put(0xFF);
        }
    } else if (level_type == 0) {
        // Town level attribute table: distinct house colors and sky/grass
        unsigned char attr_row, attr_col;
        for (attr_row = 0; attr_row < 8; attr_row++) {
            for (attr_col = 0; attr_col < 8; attr_col++) {
                unsigned char val = 0;
                if (attr_row >= 6) {
                    // Rows 6-7 (Tile rows 24-29): Grass Floor uses Palette 3
                    val = 0xFF;
                } else if (attr_row == 0) {
                    // Row 0: HUD uses Palette 2 for top-left/right, Palette 0 for bottom sky/trees
                    val = 0x0A;
                } else {
                    // Rows 1 to 5 (Tile rows 4-23): houses and trees background
                    unsigned char pal = 0;
                    if (attr_col == 1 || attr_col == 2) {
                        pal = 2; // Left House is White Stucco (Palette 2)
                    } else if (attr_col == 3 || attr_col == 4) {
                        pal = 1; // Middle House is Orange Brick (Palette 1)
                    } else if (attr_col == 6 || attr_col == 7) {
                        pal = 2; // Right House is White Stucco (Palette 2)
                    } else {
                        pal = 0; // Sky/Forest canopy (Palette 0)
                    }
                    val = pal | (pal << 2) | (pal << 4) | (pal << 6);
                }
                vram_put(val);
            }
        }
    } else {
        // Sewer/Road levels
        for (col = 0; col < 8; col++) {
            vram_put(0x0A);
        }
        for (col = 8; col < 64; col++) {
            vram_put(0x00);
        }
    }
}

void draw_menu_bg(void) {
    unsigned int row;
    unsigned char col;
    
    // Sky background for top rows (0-1)
    for (row = 0; row < 2; row++) {
        vram_adr(NTADR(0, row));
        for (col = 0; col < 32; col++) {
            vram_put(TILE_BLANK); 
        }
    }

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
    music_lock = 1;
    music_init(town_music_data);
    music_play(0);
    music_lock = 0;
    // Switch to reference CHR Banks for towns/dungeons
    set_chr_bank_0(1);
    set_chr_bank_1(2);

    if (level_type == 0) { // Palace / Town Level
        // BG Palette 0: Sky, Trees, and Trunks
        pal_col(0x00, 0x2C); // Color 0: Light Blue Sky (acts as background color)
        pal_col(0x01, 0x0A); // Color 1: Dark Green (for tree canopy shading)
        pal_col(0x02, 0x1A); // Color 2: Bright Green (for tree canopy highlights)
        pal_col(0x03, 0x16); // Color 3: Red-Brown (for tree trunks)

        // BG Palette 1: Orange/Red Brick House
        pal_col(0x04, 0x2C); // Color 0: Light Blue Sky
        pal_col(0x05, 0x06); // Color 1: Dark Red (brick outlines/shades)
        pal_col(0x06, 0x27); // Color 2: Orange/Peach (brick faces)
        pal_col(0x07, 0x0F); // Color 3: Black (doors/window frames)

        // BG Palette 2: White/Grey Stucco/Brick House & HUD
        pal_col(0x08, 0x2C); // Color 0: Light Blue Sky
        pal_col(0x09, 0x10); // Color 1: Medium Grey (shading/plaster)
        pal_col(0x0A, 0x30); // Color 2: White (bright walls/shingles)
        pal_col(0x0B, 0x0F); // Color 3: Black (doors/window frames)

        // BG Palette 3: Grass Floor & Foreground Bushes
        pal_col(0x0C, 0x2C); // Color 0: Light Blue Sky
        pal_col(0x0D, 0x0A); // Color 1: Dark Green
        pal_col(0x0E, 0x1A); // Color 2: Bright Green
        pal_col(0x0F, 0x16); // Color 3: Red-Brown/Dirt
    } else {
        // ---- Palette configuration for sky background (palette 2) ----
        // Light blue sky palette – black background, dark blue, light blue, white
        pal_col(0x08, 0x00); // background black (used by sky rows)
        pal_col(0x09, 0x0C); // dark blue
        pal_col(0x0A, 0x2C); // light blue
        pal_col(0x0B, 0xFF); // white (cloud highlights)

        if (level_type == 1) {
            // Beautiful Cathedral Gold BG Palette 3:
            pal_col(0x0C, 0x0F); // Black background
            pal_col(0x0D, 0x07); // Dark Gold / Bronze
            pal_col(0x0E, 0x27); // Bright Gold
            pal_col(0x0F, 0x30); // White highlights
        }
    }

    // Gold Palette for Coins (Sprite Palette 3)
    pal_col(0x1C, 0x0F); // Transparent/Black
    pal_col(0x1D, 0x07); // Dark Gold
    pal_col(0x1E, 0x27); // Bright Gold
    pal_col(0x1F, 0x30); // White highlight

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
    
    is_crouching = 0;
    uzi_burst_left = 0;
    uzi_burst_timer = 0;
    gun_cooldown = 0;
    for(frame_cnt = 0; frame_cnt < MAX_BULLETS; frame_cnt++) {
        bullet_active[frame_cnt] = 0;
    }
    frame_cnt = 0;
    
    enemies_killed = 0;
    bottle_active = 0;
    money_bag_active = 0;
    coin_active = 0;
    sfx_coin_timer = 0;
    
    active_dialogue = 0;
    for (frame_cnt = 0; frame_cnt < MAX_NPCS; frame_cnt++) {
        npc_active[frame_cnt] = 0;
        npc_hit_flash[frame_cnt] = 0;
    }
    
    // Spawn NPCs based on level_type
    if (level_type == 0) { // Palace / Town Level
        // NPC 0: Friendly Wosu Talker near start
        npc_active[0] = 1;
        npc_type[0] = 3; // Friendly Wosu
        npc_x[0] = 160;
        npc_y[0] = FLOOR_Y;
        npc_text1[0] = "I AM WOSU, THE HORSE WARRIOR!";
        npc_text2[0] = "FIGHT BRAVELY, CHOSEN ONE!";
        npc_dir[0] = 0; // face right
        
        // NPC 1: Attacker (Skeleton) in the middle
        npc_active[1] = 1;
        npc_type[1] = 1;
        npc_x[1] = 360;
        npc_y[1] = FLOOR_Y;
        npc_hp[1] = 3;
        npc_dir[1] = 1;
        
        // NPC 2: Gift Giver further in
        npc_active[2] = 1;
        npc_type[2] = 2; // Gift Giver
        npc_x[2] = 580;
        npc_y[2] = FLOOR_Y;
        npc_item[2] = ITEM_KEY; // Drops Key!
        npc_text1[2] = "TAKE THIS KEY!";
        npc_text2[2] = "OPENS LOCKED POIS!";

        // NPC 3: Hostile Wosu Attacker (Miniboss) near the end
        npc_active[3] = 1;
        npc_type[3] = 4; // Hostile Wosu
        npc_x[3] = 780;
        npc_y[3] = FLOOR_Y;
        npc_hp[3] = 6; // High HP miniboss
        npc_dir[3] = 1;
    } else if (level_type == 1) { // Church Level
        // NPC 0: Priest talker
        npc_active[0] = 1;
        npc_type[0] = 0;
        npc_x[0] = 180;
        npc_y[0] = FLOOR_Y;
        npc_text1[0] = "BLESS YOU MY CHILD!";
        npc_text2[0] = "BE STRONG IN BATTLE!";
        
        // NPC 1: Attacker (Sewer/Church skeleton)
        npc_active[1] = 1;
        npc_type[1] = 1;
        npc_x[1] = 340;
        npc_y[1] = FLOOR_Y;
        npc_hp[1] = 3;
        npc_dir[1] = 1;

        // NPC 2: Gift Giver Priest
        npc_active[2] = 1;
        npc_type[2] = 2;
        npc_x[2] = 560;
        npc_y[2] = FLOOR_Y;
        npc_item[2] = ITEM_BAZOOKA; // Drops Bazooka!
        npc_text1[2] = "TAKE THIS BAZOOKA!";
        npc_text2[2] = "UP+B COST 2 MAGIC!";

        // NPC 3: Attacker near end
        npc_active[3] = 1;
        npc_type[3] = 1;
        npc_x[3] = 800;
        npc_y[3] = FLOOR_Y;
        npc_hp[3] = 3;
        npc_dir[3] = 1;
    } else if (level_type == 2) { // Sewer Level
        // NPC 0: Talker sewer worker
        npc_active[0] = 1;
        npc_type[0] = 0;
        npc_x[0] = 150;
        npc_y[0] = FLOOR_Y;
        npc_text1[0] = "DAMP AND DIRTY HERE!";
        npc_text2[0] = "MOVE FAST TO ESCAPE!";
        
        // NPC 1: Attacker skeleton
        npc_active[1] = 1;
        npc_type[1] = 1;
        npc_x[1] = 380;
        npc_y[1] = FLOOR_Y;
        npc_hp[1] = 3;
        npc_dir[1] = 1;

        // NPC 2: Gift Giver sewer contact
        npc_active[2] = 1;
        npc_type[2] = 2;
        npc_x[2] = 600;
        npc_y[2] = FLOOR_Y;
        npc_item[2] = ITEM_FLOUR; // Drops Bag of Flour!
        npc_text1[2] = "TAKE THE FLOUR!";
        npc_text2[2] = "BAKE A CAKE WITH NPC!";

        // NPC 3: Attacker
        npc_active[3] = 1;
        npc_type[3] = 1;
        npc_x[3] = 820;
        npc_y[3] = FLOOR_Y;
        npc_hp[3] = 3;
        npc_dir[3] = 1;
    } else { // Road Ambush (level_type == 3)
        // All NPCs are hostile patrol skeleton/moblin attackers!
        npc_active[0] = 1;
        npc_type[0] = 1;
        npc_x[0] = 160;
        npc_y[0] = FLOOR_Y;
        npc_hp[0] = 3;
        npc_dir[0] = 1;
        
        npc_active[1] = 1;
        npc_type[1] = 1;
        npc_x[1] = 360;
        npc_y[1] = FLOOR_Y;
        npc_hp[1] = 3;
        npc_dir[1] = 1;
        
        npc_active[2] = 1;
        npc_type[2] = 1;
        npc_x[2] = 580;
        npc_y[2] = FLOOR_Y;
        npc_hp[2] = 4; // Boss gangster on road!
        npc_dir[2] = 1;
        
        npc_active[3] = 1;
        npc_type[3] = 1;
        npc_x[3] = 780;
        npc_y[3] = FLOOR_Y;
        npc_hp[3] = 3;
        npc_dir[3] = 1;
    }
    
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

    // Uzi is now obtained exclusively in the overworld from the Suit & Tie Man
    uzi_active = 0;

    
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
    draw_string(NTADR(6, 11), "THE TOWN PEOPLE ARE");
    draw_string(NTADR(8, 13), "HAPPY WITH YOUR");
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
    ppu_off();
    
    // Clear nametable A and attribute table to black
    vram_adr(0x2000);
    vram_fill(TILE_BLANK, 960);
    vram_fill(0, 64);
    
    vram_adr(NTADR(10, 14));
    vram_put(TILE_P); vram_put(TILE_R); vram_put(TILE_E); vram_put(TILE_S); vram_put(TILE_S);
    vram_put(TILE_SPACE);
    vram_put(TILE_S); vram_put(TILE_T); vram_put(TILE_A); vram_put(TILE_R); vram_put(TILE_T);
    
    ppu_on_all();
    
    while(1) {
        waitvsync();
        
        if ((frame_cnt % 32) < 16) {
            pal_col(0x03, 0x30); // Flashing white
        } else {
            pal_col(0x03, 0x0F); // Flashing off (black)
        }
        frame_cnt++;
        
        pad = pad_poll(0);
        if (pad & (PAD_START | PAD_A | PAD_B | PAD_SELECT)) {
            pal_col(0x03, 0x30); 
            pad_old = pad;
            break;
        }
        pad_old = pad;
        scroll(0, 0);
    }
}


unsigned char get_overworld_tile(unsigned char col, unsigned char row) {
    unsigned char spot_index, poi_type, obstacle_spot;
    unsigned char C, R; // POI quadrant center coordinates
    unsigned char OC, OR; // Obstacle quadrant center coordinates
    unsigned int global_col = (unsigned int)world_screen_x * 32 + col;
    unsigned int global_row = (unsigned int)world_screen_y * 30 + row;

    // 1. Highways (cross pattern) - Keep screen crossings aligned
    if (col >= 14 && col <= 17) return TILE_ROAD;
    if (row >= 13 && row <= 16) return TILE_ROAD;

    // 2. Dynamic POI placement based on active screen coordinates
    spot_index = (world_screen_x + world_screen_y) % 4;
    poi_type = (world_screen_x * 2 + world_screen_y) % 3;

    // Determine quadrant center for POI (C, R)
    if (spot_index == 0) {
        C = 6; R = 6;
    } else if (spot_index == 1) {
        C = 25; R = 6;
    } else if (spot_index == 2) {
        C = 6; R = 23;
    } else {
        C = 25; R = 23;
    }

    // POI Drawing
    if (poi_type == 0) {
        // Town (3x3 palace metatile)
        if (col >= C - 1 && col <= C + 1 && row >= R - 1 && row <= R + 1) return TILE_PALACE;
    } else if (poi_type == 1) {
        // Church (1x1 tile)
        if (col == C && row == R) return TILE_CHURCH;
    } else {
        // Sewer (1x1 tile)
        if (col == C && row == R) return TILE_SEWER;
    }

    // Branch road to POI
    if (spot_index == 0 || spot_index == 1) {
        if (col >= C - 1 && col <= C + 1 && row >= R && row <= 12) return TILE_ROAD;
    } else {
        if (col >= C - 1 && col <= C + 1 && row >= 17 && row <= R) return TILE_ROAD;
    }

    // 3. Ocean & Beach Boundaries
    // Ocean: surrounding boundary of the entire 6x6 overworld map
    if (global_col < 10 || global_col > 181 || global_row < 8 || global_row > 171) {
        return TILE_OW_WATER;
    }
    // Sand: beach transition inside the ocean boundary
    if (global_col <= 13 || global_col >= 178 || global_row <= 11 || global_row >= 168) {
        return TILE_OW_SAND;
    }

    // 4. Mirrored Obstacle Mountain Cluster in opposite quadrant (Skyscrapers)
    obstacle_spot = (spot_index + 2) % 4;
    if (obstacle_spot == 0) {
        OC = 6; OR = 6;
    } else if (obstacle_spot == 1) {
        OC = 25; OR = 6;
    } else if (obstacle_spot == 2) {
        OC = 6; OR = 23;
    } else {
        OC = 25; OR = 23;
    }

    if (col >= OC - 2 && col <= OC + 2 && row >= OR - 2 && row <= OR + 2) {
        return TILE_MOUNTAIN;
    }

    // 5. Parks & Pavement
    if ((col % 4 == 0 && row % 4 == 0) || ((col + row) % 10 == 0)) {
        return TILE_OW_GRASS;
    }

    return 0x00; // Concrete pavement
}

unsigned char get_palette_for_tile(unsigned char tile) {
    if (tile == TILE_MOUNTAIN || tile == TILE_OW_SAND) return 1;
    if (tile == TILE_OW_WATER || tile == TILE_OW_GRASS) return 2;
    if (tile == TILE_PALACE || tile == TILE_ROAD || tile == TILE_CHURCH || tile == TILE_SEWER) return 3;
    return 0; 
}

void draw_overworld(void) {
    unsigned char row, col, r, c;

    ppu_off();
    vram_adr(0x2000);
    vram_fill(TILE_BLANK, 960);

    // ---- Sky background for top two rows (row 0 and 1) ----
    for (row = 0; row < 2; row++) {
        vram_adr(NTADR(0, (unsigned int)row));
        for (col = 0; col < 32; col++) {
            vram_put(TILE_BLANK);
        }
    }

    // ---- Main overworld tiles (rows 2-29) ----
    for (row = 2; row < 30; row++) {
        vram_adr(NTADR(0, (unsigned int)row));
        for (col = 0; col < 32; col++) {
            vram_put(get_overworld_tile(col, row));
        }
    }

    // Attribute table for palettes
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

void redraw_dungeon_visible(void) {
    unsigned char i, col, row;
    unsigned int start_wcol = camera_x >> 3;
    ppu_off();
    // Sky/ceiling rows (0-1) using blank tiles
    for (row = 0; row < 2; row++) {
        for (col = 0; col < 32; col++) {
            vram_adr(NTADR(col, row));
            vram_put(TILE_BLANK);
        }
    }
    // Main dungeon tiles (rows 2-29) for visible world columns
    for (i = 0; i < 32; i++) {
        unsigned int wcol = start_wcol + i;
        unsigned char nt_col = wcol & 0x1F;
        for (row = 2; row < 30; row++) {
            vram_adr(NAMETABLE_A + (unsigned int)row * 32 + nt_col);
            vram_put(get_world_tile(wcol, row));
        }
    }
    // Restore attributes
    vram_adr(0x23C0);
    if (level_type == 1) {
        // Gilded Church sanctuary uses Palette 3 (Gold) for all tiles
        for (col = 0; col < 64; col++) {
            vram_put(0xFF);
        }
    } else if (level_type == 0) {
        // Town level attribute table: distinct house colors and sky/grass
        unsigned char attr_row, attr_col;
        for (attr_row = 0; attr_row < 8; attr_row++) {
            for (attr_col = 0; attr_col < 8; attr_col++) {
                unsigned char val = 0;
                if (attr_row >= 6) {
                    // Rows 6-7 (Tile rows 24-29): Grass Floor uses Palette 3
                    val = 0xFF;
                } else if (attr_row == 0) {
                    // Row 0: HUD uses Palette 2 for top-left/right, Palette 0 for bottom sky/trees
                    val = 0x0A;
                } else {
                    // Rows 1 to 5 (Tile rows 4-23): houses and trees background
                    unsigned char pal = 0;
                    if (attr_col == 1 || attr_col == 2) {
                        pal = 2; // Left House is White Stucco (Palette 2)
                    } else if (attr_col == 3 || attr_col == 4) {
                        pal = 1; // Middle House is Orange Brick (Palette 1)
                    } else if (attr_col == 6 || attr_col == 7) {
                        pal = 2; // Right House is White Stucco (Palette 2)
                    } else {
                        pal = 0; // Sky/Forest canopy (Palette 0)
                    }
                    val = pal | (pal << 2) | (pal << 4) | (pal << 6);
                }
                vram_put(val);
            }
        }
    } else {
        // Sewer/Road levels use Palette 2 (sky) for rows 0-1, Palette 0 for others
        for (col = 0; col < 8; col++) {
            vram_put(0x0A);
        }
        for (col = 8; col < 64; col++) {
            vram_put(0x00);
        }
    }
    // Draw static HUD elements
    draw_hud_static();
    ppu_on_all();
    scroll(camera_x & 0xFF, 0);
}

void show_inventory(unsigned char is_overworld) {
    unsigned char row, col;
    unsigned char exit_menu = 0;
    
    // Save current scroll position so we can draw relative to scroll(0,0)
    // Set scroll to (0,0) so our text is perfectly aligned on screen
    scroll(0, 0);
    
    ppu_off();
    
    // Draw the inventory frame
    // Fill the inside with TILE_BLANK and draw a nice border using TILE_BRICK
    for (row = 3; row < 27; row++) {
        for (col = 2; col < 30; col++) {
            unsigned char tile = TILE_BLANK;
            if (row == 3 || row == 26 || col == 2 || col == 29) {
                tile = TILE_BRICK;
            }
            vram_adr(NTADR(col, row));
            vram_put(tile);
        }
    }
    
    // Draw Header
    draw_string(NTADR(11, 5), "INVENTORY");
    draw_string(NTADR(11, 6), "=========");
    
    // Draw Player Stats
    draw_string(NTADR(5, 8), "LEVEL: ");
    vram_adr(NTADR(12, 8)); vram_put(TILE_DIGIT + level);
    
    draw_string(NTADR(5, 10), "LIFE:  ");
    vram_adr(NTADR(12, 10)); vram_put(TILE_DIGIT + life);
    draw_string(NTADR(14, 10), "OF");
    vram_adr(NTADR(17, 10)); vram_put(TILE_DIGIT + max_life);
    
    draw_string(NTADR(5, 12), "MAGIC: ");
    vram_adr(NTADR(12, 12)); vram_put(TILE_DIGIT + magic);
    draw_string(NTADR(14, 12), "OF");
    vram_adr(NTADR(17, 12)); vram_put(TILE_DIGIT + max_magic);
    
    draw_string(NTADR(5, 14), "XP:    ");
    vram_adr(NTADR(12, 14));
    vram_put(TILE_DIGIT + (xp / 100));
    vram_put(TILE_DIGIT + ((xp / 10) % 10));
    vram_put(TILE_DIGIT + (xp % 10));
    draw_string(NTADR(16, 14), "NEXT: ");
    vram_adr(NTADR(22, 14));
    vram_put(TILE_DIGIT + (next_xp / 100));
    vram_put(TILE_DIGIT + ((next_xp / 10) % 10));
    vram_put(TILE_DIGIT + (next_xp % 10));
    
    draw_string(NTADR(5, 16), "CASH:  ");
    vram_adr(NTADR(12, 16));
    vram_put(TILE_DIGIT + ((money / 10) % 10));
    vram_put(TILE_DIGIT + (money % 10));
    
    // Draw Items Section
    draw_string(NTADR(5, 18), "HELD ITEMS:");
    for (row = 0; row < 3; row++) {
        draw_string(NTADR(7, 19 + row), "- ");
        if (inventory[row] == ITEM_HAT) {
            draw_string(NTADR(9, 19 + row), "FEDORA HAT");
        } else if (inventory[row] == ITEM_BOOZE) {
            draw_string(NTADR(9, 19 + row), "BOOZE BOTTLE");
        } else if (inventory[row] == ITEM_MAG) {
            draw_string(NTADR(9, 19 + row), "MAGAZINE");
        } else if (inventory[row] == ITEM_BAZOOKA) {
            draw_string(NTADR(9, 19 + row), "BAZOOKA");
        } else if (inventory[row] == ITEM_KEY) {
            draw_string(NTADR(9, 19 + row), "GOLDEN KEY");
        } else if (inventory[row] == ITEM_FLOUR) {
            draw_string(NTADR(9, 19 + row), "FLOUR BAG");
        } else {
            draw_string(NTADR(9, 19 + row), "EMPTY");
        }
    }
    
    // Draw Uzi Weapon State
    draw_string(NTADR(5, 23), "WEAPON: ");
    if (has_uzi) {
        draw_string(NTADR(13, 23), "UZI MACHINE GUN");
    } else {
        draw_string(NTADR(13, 23), "NO WEAPON");
    }
    
    draw_string(NTADR(5, 25), "PRESS SELECT TO RESUME");
    
    ppu_on_all();
    
    // Wait until SELECT is released first (to avoid double trigger if held)
    while (1) {
        waitvsync();
        oam_clear(); // Hide all sprites!
        pad = pad_poll(0);
        if (!(pad & PAD_SELECT)) {
            break;
        }
    }
    
    // Loop until SELECT is pressed again
    while (!exit_menu) {
        waitvsync();
        oam_clear(); // Hide all sprites!
        pad = pad_poll(0);
        
        if ((pad & PAD_SELECT) && !(pad_old & PAD_SELECT)) {
            exit_menu = 1;
        }
        pad_old = pad;
    }
    
    // Wait until SELECT is released again before returning to prevent immediate re-trigger in main loop
    while (1) {
        waitvsync();
        oam_clear();
        pad = pad_poll(0);
        if (!(pad & PAD_SELECT)) {
            break;
        }
    }
    
    // Restore gameplay screen based on our location (overworld vs in side-scroller)
    if (is_overworld) {
        draw_overworld();
    } else {
        redraw_dungeon_visible();
    }
}

void overworld_loop(void) {
    unsigned char tile_under, next_x, next_y, tile_at_next;
    
    // Use custom overworld CHR
    set_chr_bank_0(0);
    set_chr_bank_1(0);

    music_lock = 1;
    music_init(overworld_music_data);
    music_play(0);
    music_lock = 0;
    
    player_dir = 0;
    ow_enemy_active = 0;
    
    if (just_exited_town) {
        ow_invuln_timer = 180; // 3 seconds / 180 frames of invulnerability and flickering!
    } else {
        ow_invuln_timer = 0;
    }
    
    while(1) {
        draw_overworld();
        
        // BG Palette 0: Sidewalks & Pavement
        pal_col(0x00, 0x0F); // Black
        pal_col(0x01, 0x00); // Dark Grey
        pal_col(0x02, 0x10); // Light Grey
        pal_col(0x03, 0x30); // White
        
        // BG Palette 1: Beach Sand & Skyscrapers
        pal_col(0x04, 0x0F); // Black
        pal_col(0x05, 0x06); // Dark Orange/Red
        pal_col(0x06, 0x27); // Peach/Sand
        pal_col(0x07, 0x30); // White
        
        // BG Palette 2: Lush Parks & Blue Ocean
        pal_col(0x08, 0x0F); // Black
        pal_col(0x09, 0x0A); // Dark Green
        pal_col(0x0A, 0x2C); // Ocean Blue
        pal_col(0x0B, 0x1A); // Bright Green
        
        // BG Palette 3: Highways & POIs
        pal_col(0x0C, 0x0F); // Black
        pal_col(0x0D, 0x10); // Medium Grey
        pal_col(0x0E, 0x28); // Gold/Yellow
        pal_col(0x0F, 0x30); // White
        
        pal_col(0x10, 0x0F);
        pal_col(0x11, 0x16); 
        pal_col(0x12, 0x29); 
        pal_col(0x13, 0x30);
        
        while(1) {
            waitvsync();
            frame_cnt++; // Fix static spawn timer freeze!
            if (ow_invuln_timer > 0) ow_invuln_timer--;
            pad = pad_poll(0);
            if ((pad & PAD_SELECT) && !(pad_old & PAD_SELECT)) {
                show_inventory(1); // 1 = is_overworld
            }
            
            next_x = player_x;
            next_y = player_y;
            
            if (pad & PAD_LEFT) {
                if (player_x > 0) next_x -= 2;
                player_dir = 1;
            } else if (pad & PAD_RIGHT) {
                if (player_x < 254) next_x += 2;
                player_dir = 0;
            }
            
            if (pad & PAD_UP) {
                if (player_y > 0) next_y -= 2;
            } else if (pad & PAD_DOWN) {
                if (player_y < 238) next_y += 2;
            }
            
            // Screen transition check
            if (player_x <= 2 && (pad & PAD_LEFT)) {
                if (world_screen_x > 0) {
                    world_screen_x--;
                    player_x = 240;
                    break; // redraw map
                }
            }
            if (player_x >= 244 && (pad & PAD_RIGHT)) {
                if (world_screen_x < 5) {
                    world_screen_x++;
                    player_x = 10;
                    break; // redraw map
                }
            }
            if (player_y <= 16 && (pad & PAD_UP)) {
                if (world_screen_y > 0) {
                    world_screen_y--;
                    player_y = 224;
                    break; // redraw map
                }
            }
            if (player_y >= 224 && (pad & PAD_DOWN)) {
                if (world_screen_y < 5) {
                    world_screen_y++;
                    player_y = 20;
                    break; // redraw map
                }
            }
            
            if (next_x != player_x || next_y != player_y) {
                tile_at_next = get_overworld_tile((next_x + 4) >> 3, (next_y + 4) >> 3);
                if (tile_at_next == 0x00 || tile_at_next == TILE_ROAD || tile_at_next == TILE_PALACE || tile_at_next == TILE_CHURCH || tile_at_next == TILE_SEWER || tile_at_next == TILE_OW_SAND || tile_at_next == TILE_OW_GRASS || tile_at_next == TILE_BLANK) {
                    player_x = next_x;
                    player_y = next_y;
                }
            }
            
            tile_under = get_overworld_tile(player_x >> 3, player_y >> 3);
            if (tile_under == TILE_PALACE || tile_under == TILE_CHURCH || tile_under == TILE_SEWER) {
                if (!just_exited_town) {
                    if ((tile_under == TILE_CHURCH || tile_under == TILE_SEWER) && !has_item(ITEM_KEY)) {
                        ppu_off();
                        vram_adr(0x2000);
                        vram_fill(TILE_BLANK, 960);
                        draw_string(NTADR(8, 10), "THIS AREA IS");
                        draw_string(NTADR(8, 12), "LOCKED SECURELY!");
                        draw_string(NTADR(6, 15), "NEED THE GOLDEN KEY");
                        draw_string(NTADR(5, 18), "PRESS START TO RETURN");
                        ppu_on_all();
                        
                        while(1) {
                            waitvsync();
                            pad = pad_poll(0);
                            if ((pad & PAD_START) && !(pad_old & PAD_START)) {
                                pad_old = pad;
                                break;
                            }
                            pad_old = pad;
                        }
                        just_exited_town = 1;
                        break; // Break the inner loop to redraw the overworld!
                    } else {
                        in_town = 1;
                        if (tile_under == TILE_PALACE) level_type = 0;
                        else if (tile_under == TILE_CHURCH) level_type = 1;
                        else level_type = 2;
                        oam_clear();
                        return; // exit overworld loop
                    }
                }
            } else {
                just_exited_town = 0; // reset flag once player steps off town/POI tile
            }
            
            // Randomly spawn love interest in overworld
            if (!love_active && (frame_cnt % 256) == 0 && (rand8() % 4 == 0)) {
                love_active = 1;
                love_x = (rand8() % 200) + 20;
                love_y = (rand8() % 180) + 30;
                // Ensure she spawns on a walkable tile
                if (get_overworld_tile(love_x >> 3, love_y >> 3) == TILE_MOUNTAIN) {
                    love_active = 0; // Cancel spawn if in a wall
                }
            }

            // Randomly spawn skinny black suit & tie man in overworld
            if (!suit_man_active && !has_uzi && !uzi_active && (frame_cnt % 256) == 0 && (rand8() % 5 == 0)) {
                suit_man_active = 1;
                suit_man_x = (rand8() % 200) + 20;
                suit_man_y = (rand8() % 180) + 30;
                // Ensure he spawns on a walkable tile
                if (get_overworld_tile(suit_man_x >> 3, suit_man_y >> 3) == TILE_MOUNTAIN) {
                    suit_man_active = 0; // Cancel spawn if in a wall
                }
            }

            // Spawning enemy patrol on path
            if (!ow_enemy_active && (frame_cnt % 256) == 0 && (rand8() % 3 == 0)) {
                ow_enemy_active = 1;
                ow_enemy_x = 64;
                ow_enemy_y = 104;
                ow_enemy_dir = 1; // 1 = down, 0 = up
            }

            // Patrol movement
            if (ow_enemy_active) {
                if (ow_enemy_dir == 1) {
                    ow_enemy_y += 1;
                    if (ow_enemy_y >= 176) ow_enemy_dir = 0;
                } else {
                    ow_enemy_y -= 1;
                    if (ow_enemy_y <= 104) ow_enemy_dir = 1;
                }
            }

            // Check collision with Overworld Enemy Patrol
            if (ow_enemy_active && ow_invuln_timer == 0) {
                if (player_x + 8 >= ow_enemy_x && player_x <= ow_enemy_x + 8) {
                    if (player_y + 8 >= ow_enemy_y && player_y <= ow_enemy_y + 8) {
                        ow_enemy_active = 0;
                        in_town = 0; // combat side-scroller
                        level_type = 3; // Road Ambush
                        oam_clear();
                        return; // exit overworld to enter combat
                    }
                }
            }

            // Check collision with Love Interest
            if (love_active) {
                if (player_x + 8 >= love_x && player_x <= love_x + 8) {
                    if (player_y + 8 >= love_y && player_y <= love_y + 8) {
                        love_active = 0;
                        if (has_item(ITEM_FLOUR)) {
                            // Cake baking quest!
                            unsigned char j;
                            for (j = 0; j < 3; j++) {
                                if (inventory[j] == ITEM_FLOUR) {
                                    inventory[j] = ITEM_NONE;
                                    break;
                                }
                            }
                            max_life = 8;
                            max_magic = 8;
                            life = max_life;
                            magic = max_magic;
                            xp += 200;
                            
                            ppu_off();
                            vram_adr(0x2000);
                            vram_fill(TILE_BLANK, 960);
                            draw_string(NTADR(8, 10), "CHARLIE BAKED A");
                            draw_string(NTADR(8, 12), "CAKE WITH NPC!");
                            draw_string(NTADR(6, 15), "MAX STATS UPGRADED");
                            draw_string(NTADR(5, 18), "PRESS START TO PLAY");
                            ppu_on_all();
                            
                            while(1) {
                                waitvsync();
                                pad = pad_poll(0);
                                if ((pad & PAD_START) && !(pad_old & PAD_START)) {
                                    pad_old = pad;
                                    break;
                                }
                                pad_old = pad;
                            }
                            just_exited_town = 1; // prevent instant re-entry collision
                            break; // redraw overworld map
                        } else {
                            if (life < max_life) life = max_life; // Heal
                            else xp += 50; // Give XP
                        }
                    }
                }
            }

            // Check collision with Skinny Black Suit & Tie Man
            if (suit_man_active) {
                if (player_x + 8 >= suit_man_x && player_x <= suit_man_x + 8) {
                    if (player_y + 8 >= suit_man_y && player_y <= suit_man_y + 8) {
                        suit_man_active = 0;
                        uzi_active = 1;
                        uzi_x = suit_man_x;
                        uzi_y = suit_man_y;
                    }
                }
            }

            // Check collision with dropped Uzi on the overworld map
            if (uzi_active) {
                if (player_x + 8 >= uzi_x && player_x <= uzi_x + 8) {
                    if (player_y + 8 >= uzi_y && player_y <= uzi_y + 8) {
                        uzi_active = 0;
                        has_uzi = 1;
                        magic = max_magic; // refuel ammo to max!
                    }
                }
            }
            
            oam_clear();
            // Draw player (overworld uses 8x8 sprite)
            if (ow_invuln_timer == 0 || (frame_cnt % 4) < 2) {
                oam_spr(player_x, player_y - 1, SPR_OW_PLAYER, player_dir == 1 ? 0x40 : 0x00);
            }
            if (love_active) {
                oam_spr(love_x, love_y - 1, SPR_LOVE, 0x00);
            }
            if (suit_man_active) {
                oam_spr(suit_man_x, suit_man_y - 1, 0x11, 0x00); // 0x11 is the BOSS_TILE (suit man)
            }
            if (uzi_active) {
                oam_spr(uzi_x, uzi_y - 1, SPR_UZI, 0x01); // 0x01 attribute for palette
            }
            if (ow_enemy_active) {
                oam_spr(ow_enemy_x, ow_enemy_y - 1, 0x09, 0x01); // 0x09 is skeleton enemy tile
            }
            pad_old = pad;
            scroll(0, 0);
        }
    }
}
const unsigned char flash_colors[] = {
    0x15, 0x25, 0x16, 0x26, 0x17, 0x27, 0x19, 0x29, 0x1C, 0x2C, 0x12, 0x22
};

unsigned char menu_screen(void) {
    unsigned char opt = 0;
    unsigned char released_frames = 0;
    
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
    
    vram_adr(NTADR(4, 24));
    vram_put(TILE_S); vram_put(TILE_T); vram_put(TILE_A); vram_put(TILE_R); vram_put(TILE_T);
    
    vram_adr(NTADR(4, 26));
    vram_put(TILE_L); vram_put(TILE_O); vram_put(TILE_A); vram_put(TILE_D);
    
    ppu_on_all();
    
    // Wait for player to release all buttons for 5 consecutive frames to prevent input bleed-through
    released_frames = 0;
    while (released_frames < 5) {
        waitvsync();
        if (pad_poll(0) & (PAD_START | PAD_A | PAD_B | PAD_SELECT)) {
            released_frames = 0;
        } else {
            released_frames++;
        }
    }
    pad = 0;
    pad_old = 0;
    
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
                oam_spr(16, (24*8)-1, SPR_OW_PLAYER, 0x00);
            } else {
                oam_spr(16, (26*8)-1, SPR_OW_PLAYER, 0x00);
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
    
    world_screen_x = 0;
    world_screen_y = 0;
    player_x = 120;
    player_y = 120;
    saved_game_exists = 0; // Clear checkpoint at boot
    just_exited_town = 0;
    while (1) {
        // Start/Restart the FamiTone2 music (Title screen default)
        music_lock = 1;
        music_init(title_music_data);
        music_play(0);
        music_lock = 0;

        start_screen();
        if (menu_screen() == 1) {
            // LOAD selected: Load active session autosave checkpoint if it exists
            if (saved_game_exists) {
                level = save_level;
                life = save_life;
                max_life = save_max_life;
                magic = save_magic;
                max_magic = save_max_magic;
                xp = save_xp;
                next_xp = save_next_xp;
                has_uzi = save_has_uzi;
                money = save_money;
                inventory[0] = save_inventory[0];
                inventory[1] = save_inventory[1];
                inventory[2] = save_inventory[2];
                world_screen_x = save_world_screen_x;
                world_screen_y = save_world_screen_y;
                player_x = save_player_x;
                player_y = save_player_y;
                uzi_active = 0;
                suit_man_active = 0;
                enemies_killed = 0;
            } else {
                // Fallback to upgraded Boss debug save state
                has_uzi = 1;
                uzi_active = 0;
                suit_man_active = 0;
                life = 6;
                max_life = 8;
                magic = 6;
                max_magic = 8;
                xp = 0;
                next_xp = 150;
                level = 3;
                enemies_killed = 0;
                money = 50;
                inventory[0] = ITEM_HAT;
                inventory[1] = ITEM_BOOZE;
                inventory[2] = ITEM_NONE;
                world_screen_x = 2; // Start in center of city overworld
                world_screen_y = 2;
                player_x = 120;
                player_y = 120;
            }
        } else {
            // START selected: Standard new game
            has_uzi = 0;
            uzi_active = 0;
            suit_man_active = 0;
            life = 5;
            max_life = 6;
            magic = 5;
            max_magic = 6;
            xp = 0;
            next_xp = 100;
            level = 1;
            enemies_killed = 0;
            money = 0;
            inventory[0] = ITEM_NONE;
            inventory[1] = ITEM_NONE;
            inventory[2] = ITEM_NONE;
            world_screen_x = 0;
            world_screen_y = 0;
            player_x = 120;
            player_y = 120;
        }
        while (1) {
            overworld_loop();
            game_init();


            while (game_state == 0) {
                unsigned char scroll_lo, world_tile_col, next_nt_col, screen_x, i;

                waitvsync();
                
                // Synthesis state machine for "plickl" coin SFX (overriding Famitone2 right after NMI)
                if (sfx_coin_timer > 0) {
                    if (sfx_coin_timer == 5) {
                        *((volatile unsigned char*)0x4000) = 0x8F; // Constant volume 15, duty 10
                        *((volatile unsigned char*)0x4001) = 0x08; // Sweep disabled
                        *((volatile unsigned char*)0x4002) = 0xA0; // Period low (approx 670Hz)
                        *((volatile unsigned char*)0x4003) = 0x00; // Period high / length load
                        
                        *((volatile unsigned char*)0x400C) = 0x8C; // Constant volume 12
                        *((volatile unsigned char*)0x400E) = 0x02; // Very high frequency
                        *((volatile unsigned char*)0x400F) = 0x18; // Length load
                    } else if (sfx_coin_timer == 4) {
                        *((volatile unsigned char*)0x4002) = 0x80; // Period low (approx 830Hz)
                        
                        *((volatile unsigned char*)0x400C) = 0x88; // Constant volume 8
                        *((volatile unsigned char*)0x400E) = 0x02;
                    } else if (sfx_coin_timer == 3) {
                        *((volatile unsigned char*)0x4002) = 0x60; // Period low (approx 1100Hz)
                        
                        *((volatile unsigned char*)0x400C) = 0x84; // Constant volume 4
                    } else if (sfx_coin_timer == 2) {
                        *((volatile unsigned char*)0x4002) = 0x40; // Period low (approx 1660Hz)
                        
                        *((volatile unsigned char*)0x400C) = 0x90; // Volume 0 (disabled)
                    } else if (sfx_coin_timer == 1) {
                        *((volatile unsigned char*)0x4000) = 0x90; // Pulse 1 volume 0
                        *((volatile unsigned char*)0x400C) = 0x90; // Noise volume 0
                    }
                    sfx_coin_timer--;
                }

                pad = pad_poll(0);
                if ((pad & PAD_SELECT) && !(pad_old & PAD_SELECT)) {
                    show_inventory(0); // 0 = side-scroller
                }

                if (active_dialogue) {
                    if (((pad & PAD_START) && !(pad_old & PAD_START)) || ((pad & PAD_A) && !(pad_old & PAD_A))) {
                        active_dialogue = 0;
                        clear_dialogue_box();
                    }
                    pad_old = pad;
                    continue;
                }


                is_crouching = 0;
                if (pad & PAD_DOWN) {
                    if (is_grounded) {
                        is_crouching = 1;
                    }
                }

                if (!(pad & PAD_DOWN) && (pad & PAD_LEFT)) {
                    player_dir = 1;
                    if (camera_x > 0) camera_x -= get_speed();
                    else if (player_x > 8) player_x -= get_speed();
                } else if (!(pad & PAD_DOWN) && (pad & PAD_RIGHT)) {
                    player_dir = 0;
                    if (player_x < CAM_LOCK_X) player_x += get_speed();
                    else if (camera_x < (WORLD_WIDTH_PX - 256)) {
                        camera_x += get_speed();
                        world_tile_col = (unsigned char)((camera_x + 256) >> 3);
                        if (world_tile_col != last_col_drawn && world_tile_col < WORLD_TILES_W) {
                            last_col_drawn = world_tile_col;
                            next_nt_col = world_tile_col & 0x1F;
                            stream_column(next_nt_col, world_tile_col);
                        }
                    } else if (player_x < 240) player_x += get_speed();
                }

                if ((((pad & PAD_A) && !(pad_old & PAD_A)) || ((pad & PAD_UP) && !(pad_old & PAD_UP))) && is_grounded && !is_crouching) {
                    // Make sure we only jump if we aren't trying to melee (UP+B)
                    if (!(pad & PAD_B)) {
                        player_vy = JUMP_VELOCITY;
                        is_grounded = 0;
                    }
                }

                // NPC interaction check
                if ((pad & PAD_UP) && !(pad_old & PAD_UP) && !(pad & PAD_B)) {
                    for (i = 0; i < MAX_NPCS; i++) {
                        if (npc_active[i] && (npc_type[i] == 0 || npc_type[i] == 2 || npc_type[i] == 3)) {
                            unsigned int p_abs_x = camera_x + player_x;
                            int dist = (int)p_abs_x - (int)npc_x[i];
                            if (dist < 0) dist = -dist;
                            if (dist <= 16) {
                                active_dialogue = 1;
                                if (npc_type[i] == 0 || npc_type[i] == 3) { // Talker or Wosu Friend
                                    dialogue_line1 = npc_text1[i];
                                    dialogue_line2 = npc_text2[i];
                                    draw_dialogue_box(dialogue_line1, dialogue_line2);
                                } else { // Gift Giver
                                    if (add_inventory(npc_item[i])) {
                                        dialogue_line1 = npc_text1[i];
                                        dialogue_line2 = npc_text2[i];
                                        draw_dialogue_box(dialogue_line1, dialogue_line2);
                                        npc_active[i] = 0; // Friendly gift-giver disappears
                                    } else {
                                        dialogue_line1 = "INVENTORY IS FULL!";
                                        dialogue_line2 = "CANNOT TAKE THIS ITEM!";
                                        draw_dialogue_box(dialogue_line1, dialogue_line2);
                                    }
                                }
                                break;
                            }
                        }
                    }
                }

                if (gun_cooldown > 0) gun_cooldown--;

                // B button pressed
                if ((pad & PAD_B) && attack_timer == 0) {
                    if (pad & PAD_UP) {
                        // UP + B: Gun use (ranged weapon)
                        if (has_item(ITEM_BAZOOKA)) {
                            if (!(pad_old & PAD_B) && magic >= 2 && gun_cooldown == 0) {
                                magic -= 2;
                                gun_cooldown = 32; // Rocket launcher recoil/cooldown
                                for(i=0; i<MAX_BULLETS; i++) {
                                    if(!bullet_active[i]) {
                                        bullet_active[i] = 1;
                                        bullet_owner[i] = 0;
                                        bullet_type[i] = 1; // 1 = rocket
                                        bullet_x[i] = player_x + (player_dir == 0 ? 8 : -8);
                                        bullet_y[i] = player_y - (is_crouching ? 4 : 12);
                                        bullet_vx[i] = player_dir == 0 ? 8 : -8; // faster rocket speed
                                        break;
                                    }
                                }
                            }
                        } else if (has_uzi) {
                            if (gun_cooldown == 0 && uzi_burst_left == 0 && magic > 0) {
                                magic--;
                                uzi_burst_left = 3; // 3-round burst
                                uzi_burst_timer = 0;
                                gun_cooldown = 24; // burst cooldown
                            }
                        } else {
                            if (!(pad_old & PAD_B) && magic > 0) {
                                magic--;
                                for(i=0; i<MAX_BULLETS; i++) {
                                    if(!bullet_active[i]) {
                                        bullet_active[i] = 1;
                                        bullet_owner[i] = 0;
                                        bullet_type[i] = 0; // 0 = standard
                                        bullet_x[i] = player_x + (player_dir == 0 ? 8 : -8);
                                        bullet_y[i] = player_y - (is_crouching ? 4 : 12);
                                        bullet_vx[i] = player_dir == 0 ? 6 : -6;
                                        break;
                                    }
                                }
                            }
                        }
                    } else {
                        // B alone: Melee attack
                        if (!(pad_old & PAD_B)) {
                            attack_timer = 12;
                        }
                    }
                }

                if (uzi_burst_left > 0) {
                    if (uzi_burst_timer == 0) {
                        for(i=0; i<MAX_BULLETS; i++) {
                            if(!bullet_active[i]) {
                                bullet_active[i] = 1;
                                bullet_owner[i] = 0;
                                bullet_type[i] = 0; // 0 = standard
                                bullet_x[i] = player_x + (player_dir == 0 ? 8 : -8);
                                bullet_y[i] = player_y - (is_crouching ? 4 : 12);
                                bullet_vx[i] = player_dir == 0 ? 6 : -6;
                                break;
                            }
                        }
                        uzi_burst_left--;
                        uzi_burst_timer = 4;
                    } else {
                        uzi_burst_timer--;
                    }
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


                // Uzi collection
                if (uzi_active) {
                    if (player_x + 8 >= uzi_x && player_x <= uzi_x + 8) {
                        if (player_y + 8 >= uzi_y && player_y <= uzi_y + 8) {
                            uzi_active = 0;
                            has_uzi = 1;
                            magic = max_magic; // refuel ammo
                        }
                    }
                }
                
                // Bottle collection
                if (bottle_active) {
                    if (player_x + 8 >= bottle_x && player_x <= bottle_x + 8) {
                        if (player_y + 8 >= bottle_y && player_y <= bottle_y + 8) {
                            bottle_active = 0;
                            if (life < max_life) life++;
                        }
                    }
                }

                // Money bag collection
                if (money_bag_active) {
                    if (player_x + 16 >= money_bag_x && player_x <= money_bag_x + 16) {
                        if (player_y >= money_bag_y - 16 && player_y - 32 <= money_bag_y) {
                            money_bag_active = 0;
                            if (money < 99) money += 5;
                        }
                    }
                }

                // Gold Coin collection
                if (coin_active) {
                    if (player_x + 16 >= coin_x && player_x <= coin_x + 16) {
                        if (player_y >= coin_y - 16 && player_y - 32 <= coin_y) {
                            coin_active = 0;
                            if (money < 99) money += 1;
                            sfx_coin_timer = 5; // Trigger sound effect state machine!
                        }
                    }
                }

                // Bullets logic
                for(i=0; i<MAX_BULLETS; i++) {
                    if (bullet_active[i]) {
                        bullet_x[i] += bullet_vx[i];
                        if (bullet_x[i] < 4 || bullet_x[i] > 250) {
                            bullet_active[i] = 0;
                            continue;
                        }
                        
                        // Player bullet hitting enemy
                        if (bullet_owner[i] == 0 && enemy_hp > 0 && enemy_hit_flash == 0) {
                            if (bullet_x[i] >= enemy_x && bullet_x[i] <= enemy_x + 8) {
                                if (bullet_y[i] >= enemy_y - 16 && bullet_y[i] <= enemy_y + 8) {
                                    bullet_active[i] = 0;
                                    {
                                        unsigned char dmg = (bullet_type[i] == 1) ? 5 : (has_item(ITEM_BOOZE) ? 2 : 1);
                                        if (enemy_hp > dmg) enemy_hp -= dmg;
                                        else enemy_hp = 0;
                                    }
                                    enemy_hit_flash = 16;
                                }
                            }
                        }
                        
                        // Player bullet hitting hostile NPC
                        if (bullet_owner[i] == 0) {
                            unsigned char k;
                            for (k = 0; k < MAX_NPCS; k++) {
                                if (npc_active[k] && (npc_type[k] == 1 || npc_type[k] == 4) && npc_hit_flash[k] == 0) {
                                    int npc_screen_x = (int)npc_x[k] - (int)camera_x;
                                    if (bullet_x[i] >= npc_screen_x && bullet_x[i] <= npc_screen_x + 16) {
                                        if (bullet_y[i] >= FLOOR_Y - 32 && bullet_y[i] <= FLOOR_Y + 8) {
                                            bullet_active[i] = 0;
                                            {
                                                unsigned char dmg = (bullet_type[i] == 1) ? 5 : (has_item(ITEM_BOOZE) ? 2 : 1);
                                                if (npc_hp[k] > dmg) npc_hp[k] -= dmg;
                                                else npc_hp[k] = 0;
                                            }
                                            npc_hit_flash[k] = 16;
                                            if (npc_hp[k] == 0) {
                                                npc_active[k] = 0;
                                                enemies_killed++;
                                                xp += 20;
                                                if (xp >= next_xp) {
                                                    level++;
                                                    xp = xp - next_xp;
                                                    next_xp = next_xp + 50;
                                                    if (max_life < 8) max_life++;
                                                    if (max_magic < 8) max_magic++;
                                                    life = max_life;
                                                    magic = max_magic;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        
                        // Enemy bullet hitting player
                        if (bullet_owner[i] == 1 && invuln_timer == 0) {
                            if (bullet_x[i] >= player_x && bullet_x[i] <= player_x + 16) {
                                if (bullet_y[i] >= player_y - (is_crouching ? 16 : 32) && bullet_y[i] <= player_y) {
                                    // Shield block check
                                    unsigned char blocked = 0;
                                    if (attack_timer == 0) {
                                        if (bullet_vx[i] > 0 && player_dir == 1) { // coming from left, player facing left
                                            if (is_crouching && bullet_y[i] >= player_y - 8) blocked = 1;
                                            if (!is_crouching && bullet_y[i] < player_y - 8) blocked = 1;
                                        }
                                        if (bullet_vx[i] < 0 && player_dir == 0) { // coming from right, player facing right
                                            if (is_crouching && bullet_y[i] >= player_y - 8) blocked = 1;
                                            if (!is_crouching && bullet_y[i] < player_y - 8) blocked = 1;
                                        }
                                    }
                                    
                                    if (blocked) {
                                        bullet_active[i] = 0;
                                    } else {
                                        bullet_active[i] = 0;
                                        if (life > 0) {
                                            if (!has_item(ITEM_HAT) || (rand8() % 2 == 0)) {
                                                life--;
                                            }
                                        }
                                        invuln_timer = 40;
                                        player_vy = -3; is_grounded = 0;
                                    }
                                }
                            }
                        }
                    }
                }
                
                // Enemy death check
                if (enemy_hp == 0 && enemy_hit_flash == 1) {
                    enemy_respawn = 120; 
                    enemies_killed++;
                    xp += 20;
                    if (xp >= next_xp) {
                        level++;
                        xp = xp - next_xp;
                        next_xp = next_xp + 50;
                        if (max_life < 8) max_life++;
                        if (max_magic < 8) max_magic++;
                        life = max_life;
                        magic = max_magic;
                    }
                    if (enemies_killed >= 5) {
                        game_state = 1; ppu_off(); show_message_win(); ppu_on_all();
                    }
                    // Drop health potion, money bag, or coin randomly (correcting coordinates to screen-relative)
                    if (rand8() % 2 == 0) {
                        unsigned char drop_roll = rand8() % 3;
                        if (drop_roll == 0 && !bottle_active) {
                            bottle_active = 1;
                            bottle_x = enemy_x;
                            bottle_y = FLOOR_Y;
                        } else if (drop_roll == 1 && !money_bag_active) {
                            money_bag_active = 1;
                            money_bag_x = enemy_x;
                            money_bag_y = FLOOR_Y;
                        } else if (drop_roll == 2 && !coin_active) {
                            coin_active = 1;
                            coin_x = enemy_x;
                            coin_y = FLOOR_Y;
                        }
                    }
                }
                if (attack_timer > 0) {
                    attack_timer--;
                    if (enemy_hp > 0 && enemy_hit_flash == 0) {
                        unsigned char sx_min, sx_max;
                        if (player_dir == 0) { sx_min = player_x + 8; sx_max = player_x + 20; }
                        else { sx_min = player_x - 12; sx_max = player_x; }
                        
                        if (sx_max >= enemy_x && sx_min <= (enemy_x + 8)) {
                            if (player_y + 8 >= enemy_y && player_y <= (enemy_y + 8)) {
                                {
                                    unsigned char dmg = has_item(ITEM_BOOZE) ? 2 : 1;
                                    if (enemy_hp > dmg) enemy_hp -= dmg;
                                    else enemy_hp = 0;
                                }
                                enemy_hit_flash = 16;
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

                    if (enemy_shoot_timer > 0) enemy_shoot_timer--;
                    else {
                        if (rand8() % 64 == 0) {
                            enemy_shoot_timer = 60;
                            enemy_aim_high = rand8() % 2;
                            for(i=0; i<MAX_BULLETS; i++) {
                                if(!bullet_active[i]) {
                                    bullet_active[i] = 1;
                                    bullet_owner[i] = 1;
                                    bullet_type[i] = 0; // 0 = standard
                                    bullet_x[i] = enemy_x + (enemy_dir == 0 ? 8 : -8);
                                    bullet_y[i] = enemy_y - (enemy_aim_high ? 12 : 4);
                                    bullet_vx[i] = enemy_dir == 0 ? 3 : -3;
                                    break;
                                }
                            }
                        }
                    }

                    if (invuln_timer == 0) {
                        if (player_x + 16 >= enemy_x && player_x <= (enemy_x + 16)) {
                            if (player_y >= enemy_y - 32 && player_y - 32 <= enemy_y) {
                                if (life > 0) {
                                    if (!has_item(ITEM_HAT) || (rand8() % 2 == 0)) {
                                        life--;
                                    }
                                }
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
                            unsigned char base_tile, r_pal;
                            enemy_hp = 3;
                            enemy_x = (rand8() % 160) + 40; 
                            enemy_y = FLOOR_Y;
                            enemy_dir = rand8() % 2;
                            
                            // Randomize enemy appearance!
                            base_tile = (rand8() % 24) * 8; // Random 8-tile aligned block
                            if (base_tile == 0) base_tile = 0x08; // Avoid the hero's tiles
                            r_pal = (rand8() % 3) + 1; // Palette 1, 2, or 3
                            
                            meta_enemy_r[2] = base_tile;     meta_enemy_l[2] = base_tile;
                            meta_enemy_r[6] = base_tile+1;   meta_enemy_l[6] = base_tile+1;
                            meta_enemy_r[10] = base_tile+2;  meta_enemy_l[10] = base_tile+2;
                            meta_enemy_r[14] = base_tile+3;  meta_enemy_l[14] = base_tile+3;
                            meta_enemy_r[18] = base_tile+4;  meta_enemy_l[18] = base_tile+4;
                            meta_enemy_r[22] = base_tile+5;  meta_enemy_l[22] = base_tile+5;
                            meta_enemy_r[26] = base_tile+6;  meta_enemy_l[26] = base_tile+6;
                            meta_enemy_r[30] = base_tile+7;  meta_enemy_l[30] = base_tile+7;
                            
                            meta_enemy_r[3] = r_pal;         meta_enemy_l[3] = r_pal | 0x40;
                            meta_enemy_r[7] = r_pal;         meta_enemy_l[7] = r_pal | 0x40;
                            meta_enemy_r[11] = r_pal;        meta_enemy_l[11] = r_pal | 0x40;
                            meta_enemy_r[15] = r_pal;        meta_enemy_l[15] = r_pal | 0x40;
                            meta_enemy_r[19] = r_pal;        meta_enemy_l[19] = r_pal | 0x40;
                            meta_enemy_r[23] = r_pal;        meta_enemy_l[23] = r_pal | 0x40;
                            meta_enemy_r[27] = r_pal;        meta_enemy_l[27] = r_pal | 0x40;
                            meta_enemy_r[31] = r_pal;        meta_enemy_l[31] = r_pal | 0x40;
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
                    oam_meta_spr(player_x, player_y - 32, player_dir == 1 ? meta_player_l : meta_player_r);
                }

                // Uzi collection
                if (uzi_active) {
                    if (player_x + 8 >= uzi_x && player_x <= uzi_x + 8) {
                        if (player_y + 8 >= uzi_y && player_y <= uzi_y + 8) {
                            uzi_active = 0;
                            has_uzi = 1;
                            magic = max_magic; // refuel ammo
                        }
                    }
                }

                // Bullets logic
                for(i=0; i<MAX_BULLETS; i++) {
                    if (bullet_active[i]) {
                        bullet_x[i] += bullet_vx[i];
                        if (bullet_x[i] < 4 || bullet_x[i] > 250) {
                            bullet_active[i] = 0;
                            continue;
                        }
                        
                        // Player bullet hitting enemy
                        if (bullet_owner[i] == 0 && enemy_hp > 0 && enemy_hit_flash == 0) {
                            if (bullet_x[i] >= enemy_x && bullet_x[i] <= enemy_x + 16) {
                                if (bullet_y[i] >= enemy_y - 32 && bullet_y[i] <= enemy_y) {
                                    bullet_active[i] = 0;
                                    {
                                        unsigned char dmg = (bullet_type[i] == 1) ? 5 : (has_item(ITEM_BOOZE) ? 2 : 1);
                                        if (enemy_hp > dmg) enemy_hp -= dmg;
                                        else enemy_hp = 0;
                                    }
                                    enemy_hit_flash = 16;
                                }
                            }
                        }
                        
                        // Enemy bullet hitting player
                        if (bullet_owner[i] == 1 && invuln_timer == 0) {
                            if (bullet_x[i] >= player_x && bullet_x[i] <= player_x + 16) {
                                if (bullet_y[i] >= player_y - (is_crouching ? 16 : 32) && bullet_y[i] <= player_y) {
                                    // Shield block check
                                    unsigned char blocked = 0;
                                    if (attack_timer == 0) {
                                        if (bullet_vx[i] > 0 && player_dir == 1) { // coming from left, player facing left
                                            if (is_crouching && bullet_y[i] >= player_y - 8) blocked = 1;
                                            if (!is_crouching && bullet_y[i] < player_y - 8) blocked = 1;
                                        }
                                        if (bullet_vx[i] < 0 && player_dir == 0) { // coming from right, player facing right
                                            if (is_crouching && bullet_y[i] >= player_y - 8) blocked = 1;
                                            if (!is_crouching && bullet_y[i] < player_y - 8) blocked = 1;
                                        }
                                    }
                                    
                                    if (blocked) {
                                        bullet_active[i] = 0;
                                    } else {
                                        bullet_active[i] = 0;
                                        if (life > 0) life--;
                                        invuln_timer = 40;
                                        player_vy = -3; is_grounded = 0;
                                    }
                                }
                            }
                        }
                    }
                }
                
                // Enemy death check
                if (enemy_hp == 0 && enemy_hit_flash == 1) {
                    enemy_respawn = 120; 
                    enemies_killed++;
                    xp += 20;
                    if (xp >= next_xp) {
                        level++;
                        xp = xp - next_xp;
                        next_xp = next_xp + 50;
                        if (max_life < 8) max_life++;
                        if (max_magic < 8) max_magic++;
                        life = max_life;
                        magic = max_magic;
                    }
                    if (enemies_killed >= 5) {
                        game_state = 1; ppu_off(); show_message_win(); ppu_on_all();
                    }
                }
                if (attack_timer > 0) {
                    unsigned char sword_y = player_y - (is_crouching ? 8 : 16);
                    if (player_dir == 0) oam_spr(player_x + 12, sword_y, SPR_SWORD, 0x00);
                    else oam_spr(player_x - 12, sword_y, SPR_SWORD, 0x40);
                }
                if (enemy_hp > 0) {
                    if (enemy_hit_flash == 0 || (frame_cnt % 4) < 2) {
                        screen_x = enemy_x;
                        oam_meta_spr(screen_x, enemy_y - 32, enemy_dir == 1 ? meta_enemy_l : meta_enemy_r);
                    }
                }

                // Update and draw NPCs
                for (i = 0; i < MAX_NPCS; i++) {
                    if (npc_active[i]) {
                        int npc_screen_x = (int)npc_x[i] - (int)camera_x;
                        if (npc_screen_x >= -16 && npc_screen_x <= 256) {
                            if (npc_type[i] == 0) { // Talker
                                oam_spr(npc_screen_x, FLOOR_Y - 16, SPR_LOVE, 0x01);
                            } else if (npc_type[i] == 2) { // Gift Giver
                                oam_spr(npc_screen_x, FLOOR_Y - 16, SPR_BOSS, 0x00);
                            } else if (npc_type[i] == 3) { // Friendly Wosu NPC
                                oam_meta_spr(npc_screen_x, FLOOR_Y - 32, npc_dir[i] == 1 ? meta_wosu_l : meta_wosu_r);
                            } else if (npc_type[i] == 1 || npc_type[i] == 4) { // Hostile skeleton (1) or hostile Wosu (4)
                                // Patrol
                                unsigned char patrol_speed = (npc_type[i] == 4) ? 2 : 1;
                                if (npc_dir[i] == 0) {
                                    npc_x[i] += patrol_speed;
                                    if (npc_x[i] >= 900) npc_dir[i] = 1;
                                } else {
                                    npc_x[i] -= patrol_speed;
                                    if (npc_x[i] <= 16) npc_dir[i] = 0;
                                }
                                
                                // Draw sprite
                                if (npc_hit_flash[i] > 0) npc_hit_flash[i]--;
                                if (npc_hit_flash[i] == 0 || (frame_cnt % 4) < 2) {
                                    if (npc_type[i] == 4) {
                                        oam_meta_spr(npc_screen_x, FLOOR_Y - 32, npc_dir[i] == 1 ? meta_wosu_l : meta_wosu_r);
                                    } else {
                                        oam_meta_spr(npc_screen_x, FLOOR_Y - 32, npc_dir[i] == 1 ? meta_enemy_l : meta_enemy_r);
                                    }
                                }

                                // Player hitting hostile NPC check
                                if (attack_timer > 0 && npc_hit_flash[i] == 0) {
                                    unsigned char sx_min, sx_max;
                                    if (player_dir == 0) { sx_min = player_x + 8; sx_max = player_x + 20; }
                                    else { sx_min = player_x - 12; sx_max = player_x; }
                                    
                                    if (sx_max >= npc_screen_x && sx_min <= (npc_screen_x + 16)) {
                                        unsigned char dmg = has_item(ITEM_BOOZE) ? 2 : 1;
                                        if (npc_hp[i] > dmg) npc_hp[i] -= dmg;
                                        else npc_hp[i] = 0;
                                        
                                        npc_hit_flash[i] = 16;
                                        if (npc_hp[i] == 0) {
                                            npc_active[i] = 0;
                                            enemies_killed++;
                                            xp += 20;
                                            if (xp >= next_xp) {
                                                level++;
                                                xp = xp - next_xp;
                                                next_xp = next_xp + 50;
                                                if (max_life < 8) max_life++;
                                                if (max_magic < 8) max_magic++;
                                                life = max_life;
                                                magic = max_magic;
                                            }
                                            // NPC death drop (correcting coordinates to screen-relative)
                                            if (rand8() % 2 == 0) {
                                                unsigned char drop_roll = rand8() % 3;
                                                if (drop_roll == 0 && !bottle_active) {
                                                    bottle_active = 1;
                                                    bottle_x = npc_screen_x;
                                                    bottle_y = FLOOR_Y;
                                                } else if (drop_roll == 1 && !money_bag_active) {
                                                    money_bag_active = 1;
                                                    money_bag_x = npc_screen_x;
                                                    money_bag_y = FLOOR_Y;
                                                } else if (drop_roll == 2 && !coin_active) {
                                                    coin_active = 1;
                                                    coin_x = npc_screen_x;
                                                    coin_y = FLOOR_Y;
                                                }
                                            }
                                        }
                                    }
                                }

                                // Hostile NPC touching player check
                                if (invuln_timer == 0) {
                                    if (player_x + 16 >= npc_screen_x && player_x <= (npc_screen_x + 16)) {
                                        if (player_y >= FLOOR_Y - 32 && player_y - 32 <= FLOOR_Y) {
                                            if (life > 0) {
                                                if (!has_item(ITEM_HAT) || (rand8() % 2 == 0)) {
                                                    life--;
                                                }
                                            }
                                            invuln_timer = 40; 
                                            if (player_x < npc_screen_x) { if (player_x > 16) player_x -= 8; }
                                            else { if (player_x < 232) player_x += 8; }
                                            player_vy = -3; is_grounded = 0;
                                            if (life == 0) {
                                                game_state = 2; ppu_off(); show_message_lose(); ppu_on_all();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // Unified victory check & Autosave trigger at end of frame
                if (enemies_killed >= 5 && game_state == 0) {
                    game_state = 1;
                    ppu_off();
                    show_message_win();
                    ppu_on_all();
                    
                    // Autosave persistent checkpoint!
                    saved_game_exists = 1;
                    save_level = level;
                    save_life = life;
                    save_max_life = max_life;
                    save_magic = magic;
                    save_max_magic = max_magic;
                    save_xp = xp;
                    save_next_xp = next_xp;
                    save_has_uzi = has_uzi;
                    save_money = money;
                    save_inventory[0] = inventory[0];
                    save_inventory[1] = inventory[1];
                    save_inventory[2] = inventory[2];
                    save_world_screen_x = world_screen_x;
                    save_world_screen_y = world_screen_y;
                    save_player_x = player_x;
                    save_player_y = player_y;
                    just_exited_town = 1;
                }

                if (uzi_active) {
                    oam_spr(uzi_x, uzi_y, SPR_UZI, 0x01);
                }
                if (bottle_active) {
                    oam_spr(bottle_x, bottle_y - 8, SPR_BOTTLE, 0x01);
                }
                if (money_bag_active) {
                    oam_spr(money_bag_x, money_bag_y - 8, SPR_MONEY, 0x01);
                }
                if (coin_active) {
                    oam_spr(coin_x, coin_y - 8, 0x19, 0x03); // 0x19 is Coin, 0x03 selects palette 3 (Gold)
                }

                // Draw active bullets/projectiles
                for(i=0; i<MAX_BULLETS; i++) {
                    if (bullet_active[i]) {
                        oam_spr(bullet_x[i], bullet_y[i], (bullet_type[i] == 1) ? 0x18 : SPR_BULLET, 0x00);
                    }
                }

                scroll(scroll_lo, 0);
                pad_old = pad;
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
            
            if (game_state == 2) {
                // Game Over - break back to Title screen!
                break;
            }
        }
    }
}
