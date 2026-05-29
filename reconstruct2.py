import os

def build_main():
    with open("src/main.c", "r") as f:
        src = f.read()

    # 1. Add SPR_BULLET and SPR_UZI
    src = src.replace("#define SPR_BOSS        0x03   /* Japanese Boss sprite in PT1 */",
                      "#define SPR_BOSS        0x03   /* Japanese Boss sprite in PT1 */\n"
                      "#define SPR_BULLET      0x04   /* Bullet sprite in PT1 */\n"
                      "#define SPR_UZI         0x05   /* Uzi powerup sprite in PT1 */\n")

    # 2. Add bullet and uzi state variables
    state_vars = """
/* ---- New Game State ---- */
unsigned char is_crouching;
unsigned char has_uzi;
unsigned char uzi_x, uzi_y, uzi_active;

#define MAX_BULLETS 8
unsigned char bullet_x[MAX_BULLETS];
unsigned char bullet_y[MAX_BULLETS];
signed char   bullet_vx[MAX_BULLETS];
unsigned char bullet_active[MAX_BULLETS];
unsigned char bullet_owner[MAX_BULLETS]; // 0 = Player, 1 = Enemy
unsigned char enemy_shoot_timer;
unsigned char enemy_aim_high;
unsigned char gun_cooldown;

/* ---- Global state variables ---- */
"""
    src = src.replace("/* ---- Global state variables ---- */", state_vars)

    # 3. Game Init
    init_vars = """
    invuln_timer = 0;
    
    is_crouching = 0;
    has_uzi = 0;
    uzi_active = 0;
    gun_cooldown = 0;
    for(frame_cnt = 0; frame_cnt < MAX_BULLETS; frame_cnt++) {
        bullet_active[frame_cnt] = 0;
    }
    frame_cnt = 0;
"""
    src = src.replace("    invuln_timer = 0;\n", init_vars)

    # 4. Spawning Uzi
    spawn_uzi = """
    if (!has_uzi) {
        uzi_active = 1;
        uzi_x = 120;
        uzi_y = FLOOR_Y;
    }
"""
    src = src.replace("draw_dungeon();", "draw_dungeon();\n" + spawn_uzi)

    # 5. Main loop variables
    main_vars = """
            while (game_state == 0) {
                unsigned char scroll_lo, world_tile_col, next_nt_col, screen_x, i;
"""
    src = src.replace("            while (game_state == 0) {\n                unsigned char scroll_lo, world_tile_col, next_nt_col, screen_x;", main_vars)

    # 6. Controls (Crouch, Melee, Gun)
    controls = """
                is_crouching = 0;
                if (pad & PAD_DOWN) {
                    if (is_grounded) {
                        is_crouching = 1;
                    }
                }

                if (!(pad & PAD_DOWN) && (pad & PAD_LEFT)) {
                    player_dir = 1;
                    if (camera_x > 0) camera_x -= SPEED;
                    else if (player_x > 8) player_x -= SPEED;
                } else if (!(pad & PAD_DOWN) && (pad & PAD_RIGHT)) {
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

                if ((((pad & PAD_A) && !(pad_old & PAD_A)) || ((pad & PAD_UP) && !(pad_old & PAD_UP))) && is_grounded && !is_crouching) {
                    // Make sure we only jump if we aren't trying to melee (UP+B)
                    if (!(pad & PAD_B)) {
                        player_vy = JUMP_VELOCITY;
                        is_grounded = 0;
                    }
                }

                if (gun_cooldown > 0) gun_cooldown--;

                if (has_uzi) {
                    if ((pad & PAD_B) && gun_cooldown == 0 && attack_timer == 0 && magic > 0) {
                        if (!(pad & PAD_UP)) { // Shoot
                            magic--;
                            gun_cooldown = 8; // Rapid fire
                            for(i=0; i<MAX_BULLETS; i++) {
                                if(!bullet_active[i]) {
                                    bullet_active[i] = 1;
                                    bullet_owner[i] = 0;
                                    bullet_x[i] = player_x + (player_dir == 0 ? 8 : -8);
                                    bullet_y[i] = player_y - (is_crouching ? 4 : 12);
                                    bullet_vx[i] = player_dir == 0 ? 6 : -6;
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    if ((pad & PAD_B) && !(pad_old & PAD_B) && attack_timer == 0) {
                        if (pad & PAD_UP) {
                            // Melee
                            attack_timer = 12;
                        } else {
                            if (magic > 0) {
                                // Shoot
                                magic--;
                                for(i=0; i<MAX_BULLETS; i++) {
                                    if(!bullet_active[i]) {
                                        bullet_active[i] = 1;
                                        bullet_owner[i] = 0;
                                        bullet_x[i] = player_x + (player_dir == 0 ? 8 : -8);
                                        bullet_y[i] = player_y - (is_crouching ? 4 : 12);
                                        bullet_vx[i] = player_dir == 0 ? 6 : -6;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
"""
    # Replace the old control block (from "if (pad & PAD_LEFT)" down to "pad_old = pad;")
    old_controls = """                if (pad & PAD_LEFT) {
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
                }"""
    src = src.replace(old_controls, controls)

    # 7. Update Enemy / Bullets
    enemy_ai = """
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
                            if (bullet_x[i] >= enemy_x && bullet_x[i] <= enemy_x + 8) {
                                if (bullet_y[i] >= enemy_y - 16 && bullet_y[i] <= enemy_y + 8) {
                                    bullet_active[i] = 0;
                                    enemy_hp--;
                                    enemy_hit_flash = 16;
                                }
                            }
                        }
                        
                        // Enemy bullet hitting player
                        if (bullet_owner[i] == 1 && invuln_timer == 0) {
                            if (bullet_x[i] >= player_x && bullet_x[i] <= player_x + 8) {
                                if (bullet_y[i] >= player_y - (is_crouching ? 8 : 16) && bullet_y[i] <= player_y + 8) {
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
                        level++; xp = xp - next_xp; next_xp = next_xp + 50;
                        if (life < max_life) life++;
                    }
                    if (enemies_killed >= 5) {
                        game_state = 1; ppu_off(); show_message_win(); ppu_on_all();
                    }
                }
"""
    src = src.replace("                if (attack_timer > 0) {", enemy_ai + "                if (attack_timer > 0) {")

    # 8. Enemy Shooting logic
    enemy_shoot = """
                    if (enemy_shoot_timer > 0) enemy_shoot_timer--;
                    else {
                        if (rand8() % 64 == 0) {
                            enemy_shoot_timer = 60;
                            enemy_aim_high = rand8() % 2;
                            for(i=0; i<MAX_BULLETS; i++) {
                                if(!bullet_active[i]) {
                                    bullet_active[i] = 1;
                                    bullet_owner[i] = 1;
                                    bullet_x[i] = enemy_x + (enemy_dir == 0 ? 8 : -8);
                                    bullet_y[i] = enemy_y - (enemy_aim_high ? 12 : 4);
                                    bullet_vx[i] = enemy_dir == 0 ? 3 : -3;
                                    break;
                                }
                            }
                        }
                    }
"""
    src = src.replace("                    if (enemy_hit_flash > 0) enemy_hit_flash--;", "                    if (enemy_hit_flash > 0) enemy_hit_flash--;\n" + enemy_shoot)

    # 9. OAM drawing (Crouch sprite + bullets + Uzi)
    oam_draw = """
                if (invuln_timer == 0 || (frame_cnt % 4) < 2) {
                    if (is_crouching) {
                        oam_spr(player_x, player_y + 3, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
                    } else {
                        oam_spr(player_x, player_y - 1, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
                    }
                }
                if (attack_timer > 0) {
                    if (player_dir == 0) oam_spr(player_x + 8, player_y - 1 + (is_crouching?4:0), SPR_SWORD, 0x00);
                    else oam_spr(player_x - 8, player_y - 1 + (is_crouching?4:0), SPR_SWORD, 0x40);
                }
                if (uzi_active) {
                    oam_spr(uzi_x, uzi_y - 1, SPR_UZI, 0x00);
                }
                for(i=0; i<MAX_BULLETS; i++) {
                    if(bullet_active[i]) {
                        oam_spr(bullet_x[i], bullet_y[i], SPR_BULLET, 0x01); // use palette 1 for bullets
                    }
                }
"""
    old_oam = """                if (invuln_timer == 0 || (frame_cnt % 4) < 2) {
                    oam_spr(player_x, player_y - 1, SPR_PLAYER, player_dir == 1 ? 0x40 : 0x00);
                }
                if (attack_timer > 0) {
                    if (player_dir == 0) oam_spr(player_x + 8, player_y - 1, SPR_SWORD, 0x00);
                    else oam_spr(player_x - 8, player_y - 1, SPR_SWORD, 0x40);
                }"""
    src = src.replace(old_oam, oam_draw)

    # 10. Update the check for enemy death (remove the redundant one inside attack_timer)
    # Inside attack_timer > 0 block, it has:
    # if (enemy_hp == 0) {
    #     enemy_respawn = 120;
    #     ...
    # }
    # Let's remove the extra XP addition because we moved it to Enemy death check
    old_death = """                                if (enemy_hp == 0) {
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
                                }"""
    src = src.replace(old_death, "")

    with open("src/main.c", "w") as f:
        f.write(src)

build_main()
