import os

def rewrite_overworld():
    with open("src/main.c", "r") as f:
        src = f.read()

    # 1. Add world_screen_x, world_screen_y
    src = src.replace("unsigned char game_state;", "unsigned char world_screen_x;\nunsigned char world_screen_y;\nunsigned char game_state;")

    # 2. Rewrite get_overworld_tile and overworld_loop
    new_overworld = """
unsigned char get_overworld_tile(unsigned char col, unsigned char row) {
    // 36 screens. col is 0-31, row is 0-29.
    
    // Edges
    if (row < 2) {
        if (world_screen_y > 0 && col >= 14 && col <= 17) return TILE_ROAD;
        return TILE_MOUNTAIN;
    }
    if (row > 27) {
        if (world_screen_y < 5 && col >= 14 && col <= 17) return TILE_ROAD;
        return TILE_MOUNTAIN;
    }
    if (col < 2) {
        if (world_screen_x > 0 && row >= 13 && row <= 16) return TILE_ROAD;
        return TILE_MOUNTAIN;
    }
    if (col > 29) {
        if (world_screen_x < 5 && row >= 13 && row <= 16) return TILE_ROAD;
        return TILE_MOUNTAIN;
    }
    
    // Roads (cross pattern)
    if (col >= 14 && col <= 17) return TILE_ROAD;
    if (row >= 13 && row <= 16) return TILE_ROAD;
    
    // Town
    if (col >= 22 && col <= 24 && row >= 6 && row <= 8) return TILE_PALACE;
    
    // POI
    if (col == 8 && row == 22) {
        if ((world_screen_x + world_screen_y) % 2 == 0) return TILE_CHURCH;
        else return TILE_SEWER;
    }
    
    // Buildings filling the top left corner
    if (col >= 4 && col <= 10 && row >= 4 && row <= 8) return TILE_MOUNTAIN;
    
    return TILE_BLANK;
}

unsigned char get_palette_for_tile(unsigned char tile) {
    if (tile == TILE_MOUNTAIN) return 1;
    if (tile == TILE_SEWER) return 2;
    if (tile == TILE_PALACE || tile == TILE_ROAD || tile == TILE_CHURCH) return 3;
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
    
    player_dir = 0;
    
    while(1) {
        draw_overworld();
        
        // BG Palette 0: Pavement / Concrete
        pal_col(0x00, 0x0F); // Black
        pal_col(0x01, 0x00); // Dark Gray
        pal_col(0x02, 0x10); // Medium Gray
        pal_col(0x03, 0x20); // Light Gray
        
        // BG Palette 1: Buildings / Brick
        pal_col(0x04, 0x0F); // Black
        pal_col(0x05, 0x06); // Dark Red/Brick
        pal_col(0x06, 0x16); // Red/Brick
        pal_col(0x07, 0x20); // Light Gray
        
        // BG Palette 2: Sewers / Grates
        pal_col(0x08, 0x0F); // Black
        pal_col(0x09, 0x0A); // Dark Green
        pal_col(0x0A, 0x1A); // Green
        pal_col(0x0B, 0x20); // Light Gray
        
        // BG Palette 3: Palace / Church / Road
        pal_col(0x0C, 0x0F); // Black
        pal_col(0x0D, 0x10); // Medium Gray
        pal_col(0x0E, 0x27); // Peach/Gold accent
        pal_col(0x0F, 0x30); // White
        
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
                if (tile_at_next == TILE_BLANK || tile_at_next == TILE_ROAD || tile_at_next == TILE_PALACE || tile_at_next == TILE_CHURCH || tile_at_next == TILE_SEWER) {
                    player_x = next_x;
                    player_y = next_y;
                }
            }
            
            tile_under = get_overworld_tile(player_x >> 3, player_y >> 3);
            if (tile_under == TILE_PALACE) {
                in_town = 1;
                oam_clear();
                return; // exit overworld loop
            }
            
            oam_clear();
            oam_spr(player_x, player_y - 1, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
            scroll(0, 0);
        }
    }
}
"""
    # Grab from cell_exits[36] to just before "const unsigned char flash_colors[]"
    start_idx = src.find("// 6x6 maze exits logic")
    end_idx = src.find("const unsigned char flash_colors[]")
    
    old_overworld = src[start_idx:end_idx]
    
    src = src.replace(old_overworld, new_overworld)
    
    # Also set initial player position and world_screen to 0,0 in game_init or main
    # I'll just put it in the start of main
    src = src.replace("    while (1) {\n        start_screen();", "    world_screen_x = 0;\n    world_screen_y = 0;\n    player_x = 120;\n    player_y = 120;\n    while (1) {\n        start_screen();")

    with open("src/main.c", "w") as f:
        f.write(src)

rewrite_overworld()
