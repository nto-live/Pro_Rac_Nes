# Protection Racket - Game Design Document (GDD)

This document serves as the living design document for **Protection Racket**. Update this file as new mechanics, story elements, or features are added to the game.

---

## 1. Overview
- **Title**: Protection Racket
- **Platform**: Nintendo Entertainment System (NES)
- **Genre**: Action-Adventure / Side-Scroller
- **Theme**: Mobster / Organized Crime in a City Setting
- **Visual Style**: Top-down overworld map mixed with 2D side-scrolling action (similar to Zelda II).

---

## 2. Boot & Menu Flow
When the game is turned on, the player goes through a two-screen sequence:
1. **Start Screen**: A black screen displaying the words "PRESS START" in white. Pressing the Start button (or any standard action button like A, B, or SELECT) transitions the player to the Main Menu.
2. **Main Menu**: Upon transitioning from the Start Screen, the game displays a menu screen with two options in the lower-left corner: **START** and **LOAD**. The player must use the **UP** and **DOWN** arrow keys on the D-Pad to move the selection arrow between these options, and then press the **START** button to confirm the selection. This prevents any carryover input or auto-selection from the Start Screen.
   - **START**: Drops the player directly into a fresh Overworld Map.
   - **LOAD**: Instantly restores the player's active session state from their last **Autosave Checkpoint** (triggered automatically upon successfully clearing any side-scrolling town level). If no autosave checkpoint exists yet, it loads a preloaded Level 3 upgraded debug profile to avoid blocking.

---

## 3. Core Gameplay Loop
1. **Explore the City**: The player traverses a massive 36-screen city mapped on a 6x6 grid. Walking off the edge of one screen transitions the player to the adjacent screen.
2. **Path Navigation & Hostile Patrols**: The player navigates paved overworld paths to travel safely between sectors and reach Points of Interest. However, hostile patrol sprites guard segments of these paths, risking random ambushes.
3. **Discover Points of Interest (POIs)**: Every screen contains a Town (businesses to shake down) and one Point of Interest (either a locked Sewer gate or a barred Church door). Walking over any Point of Interest (Town, Church, or Sewer) transitions the player to a corresponding side-scrolling mission.
4. **Engage in Side-Scrolling Combat**: Entering/walking over any Point of Interest (Town, Church, or Sewer) or colliding with an overworld hostile patrol transitions the game into a side-scrolling combat action sequence.
5. **Defeat Rivals & Earn XP**: The player must defeat rival gang members in the side-scrolling sections to earn XP and cash, leveling up their stats.
6. **Quest Progression**: Acquire key items (like the key to open POIs or the Bag of Flour to bake a cake with a special contact) to unlock advanced weapons, permanent upgrades, and progress further.
7. **Win Condition & Victory**: Defeat a set number of rival gang members (the town bosses). Upon victory, the screen will display the message: *"the town people are happy with your"* and the side-scrolling level ends, autosaving progress. Alternatively, the player can progress to the far right end of the level, bypass the **Extra Big Boss** guarding the exit, and walk off the right edge to exit the level and return to the overworld map where they entered.

---

## 4. Characters & NPCs

### 4.1. The Player: The Boss (Charlie)
- **Appearance**: A sharp-dressed mobster boss. In the overworld, represented by a small 8x8 sprite. In the side-scrolling levels, the sprite is much larger (16x32 pixels), highly detailed, and proportioned like Link in Zelda II.
- **Hitboxes**: Hitboxes are sized up to 16x32 in combat segments to correctly match the enlarged sprite.
- **Abilities**: 
  - **Move**: D-Pad (4-way in overworld, left/right in sidescroller).
  - **Jump**: 'A' button to vault over obstacles or dodge attacks.
  - **Attack**: 'B' button to perform a standing, crouching, or aerial melee strike (brass knuckles/blackjack).
  - **Shoot**: **UP + B** to fire the active ranged weapon (pistol, rapid-fire Uzi burst, or rocket-firing Bazooka) at the cost of AMMO/Magic.
- **Progression & Leveling Up**: The player gains XP by defeating rival gangsters in the side-scrolling areas. Upon leveling up:
  - Current level increments by 1 (`level++`).
  - Maximum health capacity (`max_life`) increases by 1 (capped at 8).
  - Maximum AMMO/Magic capacity (`max_magic`) increases by 1 (capped at 8).
  - Current health (`life`) and AMMO (`magic`) are fully restored/refueled to their new maximum caps, providing a critical tactical reward.

### 4.2. Enemies: Random Gangsters
- **Appearance**: Due to the massive integration of Zelda II's reference graphics, the enemy gang members are randomly generated using tiles and sprite banks from the original game. You will encounter visually chaotic representations of iconic Zelda II enemies (such as Bots, Aches, Moblins, Goriyas, Iron Knuckles, Stalfos, Dairas, Doomknockers, Lowders, Megmats, Moas, and Wizzrobes).
- **Behavior**: Patrol back and forth in side-scrolling areas and deal contact damage. AI mimics Zelda II patterns. (See **Section 11** for a full sprite catalog and dimensions).

### 4.3. NPCs: The Love Interest / Woman NPC
- **Appearance**: Dark hair and glasses. Uses an 8x8 sprite in the overworld.
- **Encounter & Healing**: Randomly spawns on walkable tiles in the overworld map. If the player collides with her under normal conditions, she restores the player's health to max, or if already maxed, grants 50 XP.
- **Cake-Baking Quest**: If the player collides with her while carrying the **Bag of Flour**, it triggers a custom cake-baking sequence (detailed in **Section 6**).

---

## 5. World & Environment

### 5.1. The City Overworld (Top-Down)
- **Highways (Main Roads)**: Each of the 36 screens features a central cross-highway layout (`col >= 14 && col <= 17` and `row >= 13 && row <= 16`) serving as the primary transport system connecting adjacent sectors.
- **Dynamic POI Grid System**: Instead of static layouts, each screen in the 6x6 overworld grid (36 screens in total) dynamically hosts exactly **one** Point of Interest (POI)—either a Town (`TILE_PALACE`), a Church (`TILE_CHURCH`), or a Sewer (`TILE_SEWER`)—ensuring clean, premium exploration variety.
  - **Quadrant Placement**: The main cross-highways naturally divide each screen into four quadrants. The active POI is dynamically placed in a quadrant based on the screen's coordinates:
    - `spot_index = (world_screen_x + world_screen_y) % 4`
    - `0` (Top-Left): Coordinates `(col = 6, row = 6)`
    - `1` (Top-Right): Coordinates `(col = 25, row = 6)`
    - `2` (Bottom-Left): Coordinates `(col = 6, row = 23)`
    - `3` (Bottom-Right): Coordinates `(col = 25, row = 23)`
  - **POI Type Allocation**: The specific POI type for the screen is selected dynamically:
    - `poi_type = (world_screen_x * 2 + world_screen_y) % 3`
    - `0` (Town / Palace): Represented by a 3x3 castle metatile centered at the quadrant center.
    - `1` (Church): Represented by a 1x1 gilded sanctuary cross tile.
    - `2` (Sewer): Represented by a 1x1 gridded iron manhole/pipe tile.
- **Paved Branch Roads**: Each POI quadrant center is directly connected to the main horizontal highway via a 3-tile wide paved branch road (`TILE_ROAD`). This allows the player (Charlie) to walk directly from the highways onto the POI coordinates, triggering lock checks and immediately transitioning the player into the corresponding side-scrolling mission.
- **Mirrored Mountain Obstacles**: To add environmental density, a 5x5 cluster of impassable mountain/building walls (`TILE_MOUNTAIN`) is dynamically generated in the opposite quadrant relative to the POI (`obstacle_spot = (spot_index + 2) % 4`). All other quadrant areas remain clear concrete grass (`0x00`), leaving ample space for exploration and spawning NPCs.

### 5.2. The Streets (Side-Scroller)
- The side-scrolling action functions exactly like **Zelda II: The Adventure of Link**.
- **Movement & Platforming**: The camera scrolls left and right as the player moves. The player can jump and crouch, navigating platforms (buildings, roofs, and obstacles). Physics (jump arcs, gravity, and acceleration) perfectly match Zelda II's heavy but precise feel.
- **Combat Mechanics**:
  - **Melee Attack**: A close-range attack (brass knuckles/blackjack) functioning like Link's sword stab. Uses a custom horizontal melee strike tile (`SWORD_TILE` at `$17`) to display a realistic blackjack swing at `player_y - 16` standing or `player_y - 8` crouching.
  - **Shielding**: The player can passively block certain enemy projectiles by standing still or crouching, similar to the shield mechanic in Zelda II.
- **Item Drops**:
  - **Health Potions**: Enemies have a random chance to drop a health potion (rendered as a classic bottle sprite). Picking it up restores HP.
  - **Money Bags**: Defeated gangsters have a random chance to drop a bag of cash (rendered as a classic green money bag sprite). Collecting it awards the player cash.
  - **Single Dollar Coin**: Defeated rivals have a random chance to drop a shiny single dollar coin (rendered as a gold circular coin sprite). Collecting it awards $1 cash and plays a distinctive, metallic pickup sound effect ("plickl").
- **Level Exit & Extra Big Boss**:
  - At the far right end of each side-scrolling street/section, an **Extra Big Boss** (a massive rival boss sprite) stands guard, blocking the path.
  - **Exit Condition**: The player is not strictly forced to defeat this boss. Instead, if the player successfully walks, jumps, or maneuvers past the Extra Big Boss and walks off the right edge of the screen, the side-scrolling level ends.
  - **Return to Overworld**: Upon exiting the level, the game transitions back to the top-down Overworld Map, placing the player exactly on the Point of Interest (POI) tile where they originally entered the side-scrolling stage.

### 5.3. Overworld Paths & Enemy Patrols
- **Paved Paths (Roads)**: To guide the player through the massive 36-screen city overworld, a system of paved roads/paths (`$2D` road tiles) directly connects street grids to the Points of Interest (POIs, i.e., Churches and Sewers). 
- **Bad Guy Sprite Patrols**: Path sections are patrolled by active "bad guy" sprites (`$09` enemy metasprites) moving along specified segments.
- **Transition Mechanics**: Colliding with a patrolling bad guy sprite on the path triggers a side-scrolling **Road Ambush** combat scene.
  - The level scrolls dynamically and is populated by aggressive road gangsters.
  - Clear condition: The player must fight their way to the opposite side of the screen and walk off the edge to escape, or defeat all combatants.
  - Upon returning to the overworld, the player receives 3 seconds of invulnerability (flickering state) to move past the path blocker.

---

## 6. Inventory, Items & Quest System
To enrich the adventure and progression elements, a dedicated inventory system tracks weapons and key items collected throughout the city.

### 6.1. Heavy Weapons
- **The Bazooka**:
  - **Type**: Heavy Ranged Weapon.
  - **Sprite**: Mapped to Pattern Table 1 at slot `$18`.
  - **Execution**: Pressing **UP + B** (when Bazooka is equipped) fires a high-velocity rocket projectile.
  - **Resource Cost**: Consumes **2 units of AMMO (Magic)** per shot (handgun/Uzi bursts consume only 1 unit).
  - **Impact**: Rockets deal massive explosive splash damage, instantly breaching steel door barricades or defeating high-health gangsters in a single shot.

### 6.2. Progression Items
- **The Key**:
  - **Type**: Progression / Gate Key.
  - **Usage**: Automatically checked when the PC attempts to enter locked POIs on the overworld.
  - **Function**: Unlocks barred Sewer gates and chained Church doors.
  - **Acquisition**: Earned by defeating the Elite Gangster Boss in the deepest part of Town 3 or Town 5.

### 6.3. The Cake-Baking Quest
- **Bag of Flour (Flour/"Flower")**:
  - **Type**: Special High-Value Quest Item.
  - **Acquisition**: Discovered hidden in the bakery storage room of Town 2 or inside a cache in the Sewers.
  - **Quest Flow**:
    1. **Carrying the Flour**: Once collected, the Bag of Flour occupies an inventory slot on the HUD.
    2. **Finding the Woman**: The player must locate and collide with the woman NPC (the Love Interest) on the overworld map.
    3. **Baking Cutscene**: Colliding with her while carrying the Bag of Flour triggers an exclusive, interactive sequence where the standard healing prompt is replaced with a custom event: **"Charlie Bakes a Cake"**.
    4. **The Interaction**: Charlie gives her the flour, and they bake a custom celebration cake together.
    5. **Quest Reward**: Baking the cake successfully completes their alliance, awarding Charlie:
       - A permanent, maximum capacity enhancement: **+1 Max Life** and **+1 Max Magic** (allowing the bars to exceed their standard caps).
       - Full restoration of current Life and Magic.
       - A massive bonus of **200 XP** and a unique custom title in the status menu.

### 6.4. Economy & Pickups
- **Single Dollar Coin**:
  - **Type**: Minor Currency Pickup.
  - **Sprite**: Registered in Pattern Table 1 at slot `$19` (renders as a shiny 8x8 gold coin).
  - **Audio Feedback**: Triggers a unique, metallic sound effect ("plickl") synthesized dynamically on the NES APU Pulse 1 and Noise channels.
  - **Impact**: Adds $1 to the player's cash reserves (HUD Money bar).

---

## 7. UI & HUD
- **HP (Life)**: Visualized as a red bar. Depletes when hit by an enemy. If it reaches zero, it's Game Over.
- **AMMO (Magic)**: Visualized as a green bar. Consumed by ranged weapons (1 unit for pistol/Uzi, 2 units for Bazooka).
- **XP**: Displays current experience points.
- **NEXT**: Displays XP required for the next level up.
- **MONEY**: Displays the total cash collected from rival gangster drops.
- **Text Rendering**: Uses a custom `draw_text` helper function to render dynamic ASCII text strings onto the nametable cleanly.
- **Inventory Bar**: A top-HUD strip showing acquired items: `[UZI]` `[BAZOOKA]` `[KEY]` `[FLOUR]`.

### 7.1. In-Game Inventory Screen (SELECT Button)
- **Activation**: Pressing the **SELECT** button during gameplay (both in the top-down Overworld map and in 2D side-scrolling level screens) instantly pauses all gameplay action, hides active sprites (OAM), and transitions the player to a dedicated **Inventory Screen**.
- **Layout & Visual Design**:
  - **Frame**: A stylized 28x25 block frame drawn with `TILE_BRICK` borders on a pitch-black background, matching the Zelda II mobster atmosphere.
  - **Header**: Displays "INVENTORY" in bold centered characters.
  - **RPG Stats Display**:
    - **LEVEL**: Shows player's active progression level.
    - **LIFE**: Displays current health out of maximum health capacity (e.g. `5 OF 6`).
    - **MAGIC**: Displays current AMMO/Magic out of maximum capacity (e.g. `5 OF 6`).
    - **XP / NEXT**: Lists current earned experience points alongside the threshold needed to reach the next level.
    - **CASH**: Displays collected cash in dollars (e.g. `$12`).
  - **Held Items Grid**: Inspects the active three-slot inventory (`inventory[3]`) and prints their full names sequentially:
    - `ITEM_HAT` -> `FEDORA HAT`
    - `ITEM_BOOZE` -> `BOOZE BOTTLE`
    - `ITEM_MAG` -> `MAGAZINE`
    - `ITEM_BAZOOKA` -> `BAZOOKA`
    - `ITEM_KEY` -> `GOLDEN KEY`
    - `ITEM_FLOUR` -> `FLOUR BAG`
    - `ITEM_NONE` -> `EMPTY`
  - **Weapons State**: Displays active weapons capability (`has_uzi` state):
    - `has_uzi = 1` -> `UZI SUBMACHINE GUN`
    - `has_uzi = 0` -> `NO WEAPON`
- **Exiting**: Pressing the **SELECT** button again closes the inventory screen, restores all OAM sprites, automatically rebuilds the visual nametable background exactly as it was prior to pausing, and seamlessly resumes gameplay.
  - **Dungeon Level Restore**: Dynamically recalculates and redraws the 32 visible columns of the level matching the scrolling screen viewport, along with the HUD.
  - **Overworld Map Restore**: Instantly triggers a complete redraw of the 36-screen overworld grid.

---

## 8. Future Expansion Ideas
- [x] Implement ranged weapons (guns) that consume AMMO.
- [ ] Add unique enemy types (e.g., fast runners, shooters).
- [x] Create indoor side-scrolling levels for the Church and Sewers.
- [ ] Add a final boss fight.
- [x] Implement overworld path patrols and random road encounters.
- [x] Add secondary heavy weapons (Bazooka) and progression keys.
- [x] Integrate quest items (Bag of Flour) and custom NPC quest sequences.

---

## 9. Audio & Soundtrack
The game will feature the following music tracks converted from MIDI files:
- **Title Theme**: `C:\Users\WitmyJ01\Downloads\Mozart _ Symphony No. 41 _jupiter_, Movement 1.mid`
- **Overworld Theme**: `C:\Users\WitmyJ01\Downloads\beatles-across_the_universe-1970.mid`
- **Town/Combat Theme**: `C:\Users\WitmyJ01\Downloads\Beeth_9_2B_100.mid`

---

## 10. Tile & Sprite Graphics Analysis
This section analyzes the tile and sprite design of the reference game (**Zelda II: The Adventure of Link**) and compares it with **Protection Racket**'s optimized Mapper 0 (NROM) implementation.

### 10.1. Hardware & Memory Constraints
- **Zelda II (Reference)**: Uses **Mapper 1 (MMC1)** with a massive **128 KB CHR ROM** (16 banks of 8 KB). This allows the reference game to hot-swap pattern tables dynamically, dedicating distinct graphics banks for the top-down overworld, multiple town templates, dungeons, palaces, and distinct combat screens.
- **Protection Racket**: Built on **Mapper 0 (NROM)** with a single, static **8 KB CHR ROM**. This 8 KB is split strictly into two 4 KB Pattern Tables:
  - **Pattern Table 0 ($0000–$0FFF)**: Reserved for background tiles, tilesets, and HUD characters.
  - **Pattern Table 1 ($1000–$1FFF)**: Reserved for sprite graphics (actors, items, and projectiles).

### 10.2. Background Tile Design (Pattern Table 0)
Background tiles are strictly 8x8 pixels. In the NES, each tile uses **16 bytes**—composed of two 8-byte bitplanes (plane 0 and plane 1)—yielding a 2-bit color index (0 to 3) for each pixel. 

The reference design heavily leverages **2-color plane shading** to create depth and texture, which has been recreated for Protection Racket:
1. **The Overworld Grid (Top-Down)**:
   - **Grass/Pavement ($00)**: Uses a stippled pixel layout in plane 0 to create a concrete/pavement texture while keeping plane 1 blank, allowing secondary colors to come from the palette.
   - **Buildings/Walls ($2B)**: Shaded to represent high-density structures. A solid plane 0 combined with an alternating grid on plane 1 creates dark window offsets and brick silhouettes.
   - **Palaces/Towns ($2C)**: Recreates the combat battlement silhouette of Zelda II towns, using peak-tower details in plane 1 and arch doorways in plane 0.
   - **Roads ($2D)**: Recreates the classic dirt road pebble texture with stippled accents in plane 1 and plane 0.
   - **Churches & Sewers ($2A & $2E)**: Specially designed to reflect organized crime and city points of interest (cross tops, detailed stained windows, manholes, and pipe grates).
2. **Town/Sidescroller Tiles ($2F–$32)**:
   - **Town Roof ($2F)**: Uses alternating shingles.
   - **Town Wall ($30)**: Leverages a horizontal wood-beam line in plane 0 and a stucco-like texture in plane 1 for organic building interiors.
   - **Door & Window ($31 & $32)**: Designed with highlight bitplanes for door knobs and window glass shines.
3. **Advanced Side-Scroller Backdrop & Cathedral Tiles ($33–$3B)**:
   - **Town Backdrop Tiles ($33–$35)**:
     - *Town Back Left ($33)*: Left-sloping roof silhouette styled after Zelda II's distant skylines, with a diagonal bitplane edge in plane 0 and subtle stipple highlights in plane 1 to convey depth.
     - *Town Back Right ($34)*: Right-sloping roof silhouette to complete buildings.
     - *Town Back Mid ($35)*: Solid backdrop building wall with small rectangular windows stippled in plane 1 to suggest cozy structures.
   - **Gilded Church Sanctuary Tiles ($36–$3B)**:
     - *Pillar Capital ($36)*: Classical ionic-style capital with curved scrolls on plane 0 and reflective gold highlights on plane 1.
     - *Pillar Body ($37)*: Repeating vertical flutes (grooves) shaded to create structural columns.
     - *Pillar Base ($38)*: Solid double-tiered pedestal supporting structural pillars.
     - *Statue Top ($39)*: The head, halo, and upper torso silhouette of a gilded saint/mobster statue.
     - *Statue Bottom ($3A)*: Flowing robe folds and stone pedestal base.
     - *Cathedral Gothic Wall ($3B)*: High-relief brick walls featuring elegant diamond gothic traceries on plane 0 and arched stone outlines on plane 1.


### 10.3. Sprite & Actor Design (Pattern Table 1)
To represent characters with enough detail, the reference game combines multiple 8x8 tiles into larger **metasprites**. 
1. **The Player Boss ($00–$07)**:
   - Recreates the classic **16x32 pixel** Zelda II side-scrolling player proportions.
   - Composed of **8 individual 8x8 tiles** arranged in a 2x4 grid (Head, Head back, Chest/Shield, Sword arm, Upper legs, Upper legs back, Foot, Foot back).
   - Shading is split between the suit (darker shade in plane 0) and highlights/skin (bright shade in plane 1).
2. **Gangster Skeletons ($09–$10)**:
   - Designed as a 16x32 skeleton warrior metasprite (8 tiles, 2x4 grid).
   - Incorporates bone structures in plane 0, highlighted shields, and a raised sword/ blackjack in plane 1 to allow clear telegraphing of enemy attacks.
3. **Single-Tile Sprites ($08, $12–$16, $19)**:
   - **Items/Projectiles**: Money bags ($08), potion bottles ($16), standard bullets ($12), the Uzi ($13), and the Single Dollar Coin ($19) are packed into single 8x8 tiles to save memory.
   - **Overworld Player ($15)** and **Love Interest ($14)**: Placed in 8x8 sprites to fit the top-down map grids.

### 10.4. Palette & Attribute Mapping
Both games utilize the NES attribute table to map groups of 16x16 pixels to four distinct background sub-palettes:
- **Palette 0 (Pavement)**: Grays (`$0F`, `$00`, `$10`, `$20`) representing urban concrete.
- **Palette 1 (Brick Buildings)**: Red/Brick tones (`$0F`, `$06`, `$16`, `$20`) for standard structures.
- **Palette 2 (Sewers/Hazards)**: Sewer Greens (`$0F`, `$0A`, `$1A`, `$20`).
- **Palette 3 (Palace/Church/Roads)**: Golden accents (`$0F`, `$10`, `$27`, `$30`).
- **Sprite Palettes**: Player sprite maps to a classy suit palette (Peach/Green/White/Black) while enemies map to aggressive gangster colors (Dark Red/Bright Red/White/Black).
- **Cathedral Gilded Mapping**: In Church levels (`level_type == 1`), the background attribute tables are dynamically written with `0xFF` (Palette 3). This overrides standard building palettes, rendering the entire vertical cathedral interior (pillars, statues, walls, and sanctuary windows) in solid, gleaming gold.

### 10.5. Side-Scrolling Level Graphic & Layout Overhauls
To elevate the visual fidelity and deliver a state-of-the-art NROM aesthetic, the background generators have been overhauled with specialized side-scrolling graphic systems:

1. **The Layered Town Backdrop**:
   - **Skyline Silhouette**: The sky in Town levels (`level_type == 0`) is no longer a blank void. In sections between the local foreground houses, the game engine draws a distant, layered skyline silhouette.
   - **Organic Repeating Pattern**: Formed dynamically by cycling through backdrop tiles (`$33`–`$35`). Every 4-column block is rendered as a distinct 3-tile wide distant cottage with sloped roofs (`TOWN_BACK_L`, `TOWN_BACK_MID`, `TOWN_BACK_R` on row 18, and `TOWN_BACK_MID` on rows 19–24) followed by a 1-tile gap to let the blue sky show through, suggesting organic depth.

2. **The Gilded Cathedral Sanctuary**:
   - **Continuous Indoor Environment**: The Church level (`level_type == 1`) is transformed into a continuous indoor cathedral sanctuary. The sky is eliminated, replacing the background from top-to-bottom with sacred gilded geometry.
   - **Structural Pillars**: Grand columns (`$36`–`$38`) stretch from the floor (row 24) to the ceiling (row 2) at every 8th column, establishing scale and partition.
   - **Holy Statues**: Ornate statues (`$39`–`$3A`) of saints/guardians stand on the floor at every 8th column, offset by 4 (e.g., column 4, 12, 20...).
   - **Cathedral Windows**: Glowing stained-glass gold crosses (`TILE_CHURCH`) are interspersed on the walls.
   - **Gilded relief walls**: All empty cells are filled with the diamond gothic brick texture (`CHURCH_WALL_TILE`), bathed in Palette 3 gold attributes (`0xFF`).


---

## 11. Reference Enemy Sprite Catalog
Due to the integration of Zelda II reference graphics, the enemy sprites in **Protection Racket** are composed of dynamic metasprites assembled from 8x8 or 8x16 pixel building blocks inside Pattern Table 1. Below is the catalog of standard enemy sprites, their dimensions, and structural composition.

| Enemy Name | Pixel Dimensions (W x H) | NES Sprite Configuration | Tile Count (8x8 Units) | Visual & Behavioral Description |
| :--- | :---: | :---: | :---: | :--- |
| **Bot** | 16x16 px | Two 8x16 sprites (side-by-side) or 2x2 grid | 4 tiles | Small gelatinous jelly that hops in random directions; deals minor contact damage. |
| **Ache** | 16x16 px | Two 8x16 sprites (side-by-side) or 2x2 grid | 4 tiles | Red bat-like creature that hangs from ceilings and drops down when the player is near. |
| **Lowder** | 16x16 px | Two 8x16 sprites (side-by-side) or 2x2 grid | 4 tiles | A crawling beetle-like bug that walks along floors and platforms; difficult to hit standing. |
| **Megmat** | 16x16 px | Two 8x16 sprites (side-by-side) or 2x2 grid | 4 tiles | Small grasshopper-like insect that makes large vertical bounds to intercept the player. |
| **Moa** | 16x16 px | Two 8x16 sprites (side-by-side) or 2x2 grid | 4 tiles | Floating winged eyeball that travels in sinusoidal wave patterns across the screen. |
| **Moblin** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Bulldog-faced goblin warrior wielding clubs or spears; patrols side-scrolling paths. |
| **Goriya** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Canine-faced bipedal monster that throws high-velocity boomerangs that return. |
| **Iron Knuckle** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Armored skeletal knight wielding a sword and shield; blocks attacks at high/low levels. |
| **Stalfos** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Skeletal warrior that aggressively jumps and swings a melee blackjack/sword. |
| **Daira** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Bipedal alligator-like executioner that throws throwing-axes that penetrate standard shielding. |
| **Doomknocker** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Heavily armored warrior that throws boomerangs/axes that circle back from behind. |
| **Wizzrobe** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Robed sorcerer that teleports dynamically, casting high-damage magic projectiles. |
| **Wosu (Horsehead)** | 16x32 px | Four 8x16 sprites or 2x4 grid | 8 tiles | Iconic horse-headed warrior. Appears as a friendly, tall guide at level starts, and as a fast-moving, high-HP hostile miniboss at level ends. |


## 12. Town Background System

To create a lush, immersive visual experience, the side-scrolling **Town levels (level_type == 0)** utilize a custom 4-palette background tiling system. This system allows the reuse of common tile blueprints while rendering distinct environmental assets and houses.

### Background Tiles (Pattern Table 0, $3C-$48)

| Tile ID | Constant Name | Description |
| :---: | :--- | :--- |
| **$3C** | `TILE_TOWN_GRASS` | Lush, patterned grass floor texture replacing the flat street road. |
| **$3D** | `TILE_TREE_CANOPY_ED` | Curved bottom silhouette of the dense green tree foliage. |
| **$3E** | `TILE_TREE_CANOPY_DN` | Dithered green leaves forming a dense, thick forest canopy. |
| **$3F** | `TILE_TREE_TRUNK` | Textured vertical tree bark running from the canopy to the grass. |
| **$40** | `TILE_ROOF_SHINGLE_MD` | Center shingles forming diagonal/diamond-patterned roof tiling. |
| **$41** | `TILE_ROOF_SHINGLE_LF` | Left slanted edge shingles for angled roofs. |
| **$42** | `TILE_ROOF_SHINGLE_RT` | Right slanted edge shingles for angled roofs. |
| **$43** | `TILE_BRICK_WALL` | Crisp, running-bond brick pattern for building structures. |
| **$44** | `TILE_WINDOW_ARCH` | Arched top frame of elegant windows. |
| **$45** | `TILE_WINDOW_LATTICE` | Grid lattice body of the tall, bitemporal arched windows. |
| **$46** | `TILE_DOOR_ARCH_TOP` | Top arch frame of doorways. |
| **$47** | `TILE_DOOR_BODY` | Vertical wooden door paneling with handle highlight. |
| **$48** | `TILE_BUSH` | Foreground round green bush/shrub sitting on top of the grass. |

### The 4-Palette System
* **BG Palette 0 (Sky & Trees)**: Sky Blue (`$2C`), Dark Green (`$0A`), Bright Green (`$1A`), Red-Brown (`$16`). Colors the canopy and sky.
* **BG Palette 1 (Orange Brick Building)**: Sky Blue (`$2C`), Dark Red (`$06`), Peach/Orange (`$27`), Black (`$0F`). Applies to the warm central brick house.
* **BG Palette 2 (White Stucco Building & HUD)**: Sky Blue (`$2C`), Medium Grey (`$10`), White (`$30`), Black (`$0F`). Colors the white brick houses and HUD text.
* **BG Palette 3 (Grass Floor)**: Sky Blue (`$2C`), Dark Green (`$0A`), Bright Green (`$1A`), Red-Brown (`$16`). Colors the ground grass and shrubs.

---

## 13. GTA 1-Inspired Coastal Island Overworld

To perform a complete graphic overhaul, the top-down overworld map is structured as a massive, unified coastal island spanning the entire 6x6 grid of screens (192 columns x 180 rows in global coordinates). The layout replicates the high-end coastal grid feel of GTA 1.

### 13.1. Overworld Tiles (Pattern Table 0)

| Tile ID | Constant Name | Description | Palette Index |
| :---: | :--- | :--- | :--- |
| **$00** | `0x00` (Blank) | Smooth concrete pavement and sidewalks. | Palette 0 (Pavement Grays) |
| **$2B** | `TILE_MOUNTAIN` | High-rise skyscraper facade with multi-row glowing windows. | Palette 1 (Skyscrapers) |
| **$2D** | `TILE_ROAD` | City highway with double yellow dashed lanes and edge lines. | Palette 3 (Highways) |
| **$2F** | `TILE_OW_WATER` | Sparkling deep ocean water with tiled ripple waves. | Palette 2 (Ocean Waves) |
| **$30** | `TILE_OW_SAND` | Stippled fine sandy beach texture for island shores. | Palette 1 (Beach Sand) |
| **$31** | `TILE_OW_GRASS` | Lush city park grass lawns with tiny blade details. | Palette 2 (Park Grass) |

### 13.2. Shared Dual-Purpose Palettes

To maximize NES's limit of 4 background palettes, the overworld utilizes a specialized shared color palette system:
1. **BG Palette 0 (Sidewalks & Pavement)**: Black (`$0F`), Dark Grey (`$00`), Light Grey (`$10`), White (`$30`). Renders sleek concrete streets.
2. **BG Palette 1 (Beach Sand & Skyscrapers)**: Black (`$0F`), Dark Orange (`$06`), Peach/Sand (`$27`), White (`$30`). Colors beach shorelines and skyscraper structures.
3. **BG Palette 2 (Lush Parks & Blue Ocean)**: Black (`$0F`), Dark Green (`$0A`), Ocean Blue (`$2C`), Bright Green (`$1A`). Renders green park lawns and blue ocean waves.
4. **BG Palette 3 (Highways & POIs)**: Black (`$0F`), Medium Grey (`$10`), Gold/Yellow (`$28`), White (`$30`). Highlights paved highways and active Points of Interest.

### 13.3. Global Layout Generation

Rather than generating independent screens, the overworld coordinates are computed globally as `global_col = world_screen_x * 32 + col` and `global_row = world_screen_y * 30 + row`.
- **Blue Ocean Boundary**: Global columns `< 10` or `> 181`, and global rows `< 8` or `> 171` are filled with deep sea ocean (`TILE_OW_WATER`).
- **Sandy Beach Transition**: A beautiful sandy shoreline (`TILE_OW_SAND`) frames the island perimeter directly inside the ocean borders (global columns 10–13, 178–181, and rows 8–11, 168–171).
- **Urban Grid Network**: The core island is subdivided by the main highways. City spaces are detailed with:
  - **Skyscraper Districts**: 5x5 blocks of towering high-rises (`TILE_MOUNTAIN`).
  - **Lush Parks**: Dotted lawns of green park grass (`TILE_OW_GRASS`) in empty blocks.
  - **Concrete Sidewalks**: Smooth pavement tiles (`0x00`) connecting building facades and streets.

### 13.4. Overworld Collision Traversal Rules

To provide a premium exploration experience, traversal restrictions are completely overhauled:
- **Walkable Areas (Free Movement)**: Charlie can traverse concrete pavement/sidewalks (`0x00`), sandy beaches (`TILE_OW_SAND`), green parks (`TILE_OW_GRASS`), highways (`TILE_ROAD`), and enter Points of Interest (`TILE_PALACE`, `TILE_CHURCH`, `TILE_SEWER`).
- **Impassable Obstacles (Blocked)**: Charlie is blocked by solid concrete skyscraper walls (`TILE_MOUNTAIN`) and deep ocean water (`TILE_OW_WATER`).
