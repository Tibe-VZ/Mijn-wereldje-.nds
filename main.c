// MIJN WERELDJE - een origineel DS-bouwspel (libnds)
// Wereld: 256x256 tiles (2048x2048 pixels), gegenereerd met ruis.
// Onderscherm (touch): de wereld. Bovenscherm: info.
// D-pad = lopen, stylus = bouwen, L/R of A/B = ander bouwblok kiezen.

#include <nds.h>
#include <stdio.h>

#define WORLD_W 256
#define WORLD_H 256

enum {
    T_WATER, T_GRASS, T_SAND, T_TREE, T_FLOOR,
    T_WALL, T_TABLE, T_BED, T_FLOWER, T_RUG, T_COUNT
};

static const char *NAMES[T_COUNT] = {
    "Water", "Gras", "Zand", "Boom", "Houten vloer",
    "Muur", "Tafel", "Bed", "Bloem", "Kleed"
};

static const bool SOLID[T_COUNT] = {
    true, false, false, true, false,
    true, true, true, false, false
};

static const u16 PAL[] = {
    RGB15(0, 0, 0),      // 0 transparant
    RGB15(3, 10, 22),    // 1 diep water
    RGB15(8, 16, 28),    // 2 licht water
    RGB15(8, 20, 6),     // 3 gras
    RGB15(4, 14, 4),     // 4 donkergroen
    RGB15(12, 25, 9),    // 5 lichtgroen
    RGB15(27, 24, 15),   // 6 zand
    RGB15(22, 19, 11),   // 7 donker zand
    RGB15(16, 10, 5),    // 8 bruin
    RGB15(10, 6, 3),     // 9 donkerbruin
    RGB15(18, 18, 19),   // 10 muur
    RGB15(11, 11, 13),   // 11 donkere muur
    RGB15(28, 5, 5),     // 12 rood
    RGB15(31, 31, 31),   // 13 wit
    RGB15(31, 16, 22),   // 14 roze
    RGB15(31, 28, 5),    // 15 geel
    RGB15(30, 22, 17),   // 16 huid
    RGB15(6, 12, 26),    // 17 shirt
    RGB15(8, 4, 2),      // 18 haar
    RGB15(2, 2, 3),      // 19 zwart
    RGB15(24, 17, 9),    // 20 hout
    RGB15(18, 6, 22),    // 21 kleed
};
#define PAL_COUNT (sizeof(PAL) / sizeof(PAL[0]))

// ---------------------------------------------------------------
// Wereld
// ---------------------------------------------------------------
static u8 world[WORLD_H][WORLD_W];

static u32 hash2(int x, int y) {
    u32 h = (u32)x * 374761393u + (u32)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Value noise, 0..255. s = celgrootte (1<<shift)
static int vnoise(int x, int y, int shift) {
    int s = 1 << shift;
    int gx = x >> shift, gy = y >> shift;
    int fx = x & (s - 1), fy = y & (s - 1);
    int a = hash2(gx, gy) & 255;
    int b = hash2(gx + 1, gy) & 255;
    int c = hash2(gx, gy + 1) & 255;
    int d = hash2(gx + 1, gy + 1) & 255;
    int top = a * (s - fx) + b * fx;
    int bot = c * (s - fx) + d * fx;
    return (top * (s - fy) + bot * fy) >> (2 * shift);
}

static u8 baseTile(int x, int y) {
    if (x < 3 || y < 3 || x >= WORLD_W - 3 || y >= WORLD_H - 3) return T_WATER;
    if (x > 123 && x < 133 && y > 123 && y < 133) return T_GRASS; // startplek
    int n = (vnoise(x, y, 4) * 3 + vnoise(x, y, 3)) >> 2;
    if (n < 90) return T_WATER;
    if (n < 105) return T_SAND;
    if (hash2(x + 999, y) % 9 == 0) return T_TREE;
    if (hash2(x, y + 777) % 40 == 0) return T_FLOWER;
    return T_GRASS;
}

static void generateWorld(void) {
    for (int y = 0; y < WORLD_H; y++)
        for (int x = 0; x < WORLD_W; x++)
            world[y][x] = baseTile(x, y);
}

// ---------------------------------------------------------------
// Graphics (alles in code getekend, geen losse plaatjes nodig)
// ---------------------------------------------------------------
static u8 tileGfx[T_COUNT * 64] __attribute__((aligned(4)));
static u8 spr[256] __attribute__((aligned(4)));

static u8 grassPx(int x, int y) {
    if (((x * 7 + y * 13) % 11) == 0) return 5;
    if (((x * 5 + y * 3) % 13) == 0) return 4;
    return 3;
}

static u8 floorPx(int y) { return ((y & 3) == 3) ? 8 : 20; }

static u8 tilePx(int t, int x, int y) {
    switch (t) {
    case T_WATER:
        return (((x * 3 + y * 5) & 7) == 0) ? 2 : 1;
    case T_GRASS:
        return grassPx(x, y);
    case T_SAND:
        return (((x + y * 3) % 9) == 0) ? 7 : 6;
    case T_TREE: {
        int dx = x * 2 - 7, dy = y * 2 - 6;
        if (dx * dx + dy * dy <= 36) return (dx + dy < 0) ? 5 : 4;
        if (y >= 6 && (x == 3 || x == 4)) return 8;
        return grassPx(x, y);
    }
    case T_FLOOR:
        return floorPx(y);
    case T_WALL:
        if ((y & 3) == 3) return 11;
        if (((x + (((y >> 2) & 1) * 4)) & 7) == 0) return 11;
        return 10;
    case T_TABLE:
        if (x >= 1 && x <= 6 && y >= 1 && y <= 6)
            return (x == 1 || x == 6 || y == 1 || y == 6) ? 9 : 8;
        return floorPx(y);
    case T_BED:
        if (x >= 1 && x <= 6 && y >= 1 && y <= 7) return (y <= 2) ? 13 : 12;
        return floorPx(y);
    case T_FLOWER:
        if (x >= 2 && x <= 4 && y >= 1 && y <= 3) return (x == 3 && y == 2) ? 15 : 14;
        if (x == 3 && y >= 4) return 4;
        return grassPx(x, y);
    case T_RUG:
        return (x == 0 || x == 7 || y == 0 || y == 7) ? 14 : 21;
    }
    return 0;
}

static void buildTileGfx(void) {
    for (int t = 0; t < T_COUNT; t++)
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++)
                tileGfx[t * 64 + y * 8 + x] = tilePx(t, x, y);
}

// 16x16 sprite = 4 tiles van 8x8 (1D-mapping: links-boven, rechts-boven, ...)
static void put(int x, int y, u8 c) {
    int tile = (y >> 3) * 2 + (x >> 3);
    spr[tile * 64 + (y & 7) * 8 + (x & 7)] = c;
}

static void rect(int x0, int y0, int x1, int y1, u8 c) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            put(x, y, c);
}

static void buildSprite(void) {
    rect(4, 1, 11, 3, 18);   // haar
    rect(4, 4, 11, 8, 16);   // gezicht
    put(6, 6, 19);           // ogen
    put(9, 6, 19);
    rect(4, 9, 11, 13, 17);  // shirt
    rect(3, 9, 3, 12, 16);   // armen
    rect(12, 9, 12, 12, 16);
    rect(5, 14, 6, 15, 19);  // benen
    rect(9, 14, 10, 15, 19);
}

// ---------------------------------------------------------------
// Kaart (hardware-achtergrond van 64x64 tiles, met wrap-around)
// ---------------------------------------------------------------
static u16 *map;

static void putMap(int tx, int ty) {
    u16 t = (tx < 0 || ty < 0 || tx >= WORLD_W || ty >= WORLD_H)
                ? T_WATER : world[ty][tx];
    int blk = ((ty & 32) ? 2 : 0) + ((tx & 32) ? 1 : 0);
    map[blk * 1024 + (ty & 31) * 32 + (tx & 31)] = t;
}

static void redrawView(int ctx, int cty) {
    for (int ty = cty; ty < cty + 25; ty++)
        for (int tx = ctx; tx < ctx + 33; tx++)
            putMap(tx, ty);
}

// ---------------------------------------------------------------
// Botsing
// ---------------------------------------------------------------
static bool solidAt(int x, int y) {
    if (x < 0 || y < 0 || x >= WORLD_W * 8 || y >= WORLD_H * 8) return true;
    return SOLID[world[y >> 3][x >> 3]];
}

// Poppetje heeft een 8x8 voetafdruk: (px-4..px+3, py-4..py+3)
static bool boxFree(int x, int y) {
    return !solidAt(x - 4, y - 4) && !solidAt(x + 3, y - 4) &&
           !solidAt(x - 4, y + 3) && !solidAt(x + 3, y + 3);
}

static bool overlapsPlayer(int tx, int ty, int px, int py) {
    return tx * 8 < px + 4 && tx * 8 + 8 > px - 4 &&
           ty * 8 < py + 4 && ty * 8 + 8 > py - 4;
}

static int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ---------------------------------------------------------------
int main(void) {
    lcdMainOnBottom();                       // wereld op het touchscreen
    videoSetMode(MODE_0_2D | DISPLAY_BG0_ACTIVE | DISPLAY_SPR_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankB(VRAM_B_MAIN_SPRITE);
    consoleDemoInit();                       // tekstscherm boven

    for (unsigned i = 0; i < PAL_COUNT; i++) {
        BG_PALETTE[i] = PAL[i];
        SPRITE_PALETTE[i] = PAL[i];
    }

    int bg = bgInit(0, BgType_Text8bpp, BgSize_T_512x512, 0, 1);
    map = (u16 *)bgGetMapPtr(bg);

    buildTileGfx();
    dmaCopy(tileGfx, bgGetGfxPtr(bg), sizeof(tileGfx));

    oamInit(&oamMain, SpriteMapping_1D_32, false);
    buildSprite();
    u16 *sprGfx = oamAllocateGfx(&oamMain, SpriteSize_16x16, SpriteColorFormat_256Color);
    dmaCopy(spr, sprGfx, sizeof(spr));

    generateWorld();

    int px = (WORLD_W / 2) * 8, py = (WORLD_H / 2) * 8;
    int sel = T_WALL;
    int lastCtx = -1000, lastCty = -1000;
    int lastSel = -1, lastTx = -1, lastTy = -1;
    int camX = 0, camY = 0;
    touchPosition touch;

    consoleClear();
    iprintf("\x1b[1;2H== MIJN WERELDJE ==");
    iprintf("\x1b[8;1H D-pad : lopen");
    iprintf("\x1b[9;1H Stylus: bouwen (sleep = verven)");
    iprintf("\x1b[10;1H L/R of A/B: ander blok");
    iprintf("\x1b[12;1H Tip: bouw muren + vloer = huis!");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();

        // blok kiezen
        if (down & (KEY_R | KEY_A)) sel = (sel + 1) % T_COUNT;
        if (down & (KEY_L | KEY_B)) sel = (sel + T_COUNT - 1) % T_COUNT;

        // bouwen met de stylus (positie t.o.v. wat nu op het scherm staat)
        if (held & KEY_TOUCH) {
            touchRead(&touch);
            int tx = (camX + touch.px) >> 3;
            int ty = (camY + touch.py) >> 3;
            if (tx >= 0 && ty >= 0 && tx < WORLD_W && ty < WORLD_H &&
                world[ty][tx] != sel &&
                !(SOLID[sel] && overlapsPlayer(tx, ty, px, py))) {
                world[ty][tx] = (u8)sel;
                putMap(tx, ty);
            }
        }

        // lopen
        int dx = 0, dy = 0;
        if (held & KEY_LEFT)  dx = -2;
        if (held & KEY_RIGHT) dx = 2;
        if (held & KEY_UP)    dy = -2;
        if (held & KEY_DOWN)  dy = 2;
        if (dx && boxFree(px + dx, py)) px += dx;
        if (dy && boxFree(px, py + dy)) py += dy;

        // camera
        camX = clampi(px - 128, 0, WORLD_W * 8 - 256);
        camY = clampi(py - 96, 0, WORLD_H * 8 - 192);
        int ctx = camX >> 3, cty = camY >> 3;
        if (ctx != lastCtx || cty != lastCty) {
            redrawView(ctx, cty);
            lastCtx = ctx;
            lastCty = cty;
        }
        REG_BG0HOFS = camX & 511;
        REG_BG0VOFS = camY & 511;

        // poppetje
        oamSet(&oamMain, 0, px - camX - 8, py - camY - 12, 0, 0,
               SpriteSize_16x16, SpriteColorFormat_256Color,
               sprGfx, -1, false, false, false, false, false);
        oamUpdate(&oamMain);

        // info op het bovenscherm
        int ptx = px >> 3, pty = py >> 3;
        if (sel != lastSel || ptx != lastTx || pty != lastTy) {
            iprintf("\x1b[4;1H Blok  : %-16s", NAMES[sel]);
            iprintf("\x1b[5;1H Plek  : %3d, %3d", ptx, pty);
            iprintf("\x1b[6;1H Wereld: %dx%d tiles", WORLD_W, WORLD_H);
            lastSel = sel;
            lastTx = ptx;
            lastTy = pty;
        }
    }
    return 0;
}
