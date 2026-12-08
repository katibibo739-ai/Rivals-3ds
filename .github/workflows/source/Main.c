// source/main.c  (devkitPro 3DS template, citro2d)
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

#define TOP_W 400
#define GROUND_Y 200
#define PW 14
#define PH 20
#define MAX_BULLETS 16
#define MAX_BOTS 4

typedef struct { u8 r, g, b; } RGB;
typedef struct { float x, y, vx, vy; bool onGround; int facing; } Player;
typedef struct { float x, y, vx; bool alive; int respawn; } Bot;
typedef struct { float x, y, vx; bool active; } Bullet;
typedef struct { float x, y, w, h; } Rect;

// Presets (top color, horizon color)
static const char *skyNames[4] = { "Day", "Sunset", "Night", "Neon" };
static const RGB skyTop[4] = { {80,160,255}, {255,110,60}, {10,10,40}, {120,0,180} };
static const RGB skyBot[4] = { {200,230,255}, {255,200,120}, {40,40,90}, {255,60,200} };

static const char *colNames[5] = { "Base", "Red", "Blue", "Green", "Purp" };
static const RGB arenaCols[5] = { {90,90,100}, {200,50,50}, {50,100,220}, {60,180,90}, {140,70,200} };

static const char *modNames[4] = { "Fast", "Super Jump", "Low Gravity", "Rapid Fire" };
static bool mods[4] = { false, false, false, false };

static const Rect platforms[2] = { {60, 150, 100, 8}, {240, 120, 100, 8} };

static Player player = { 190, GROUND_Y - PH, 0, 0, true, 1 };
static Bot bots[MAX_BOTS];
static Bullet bullets[MAX_BULLETS];
static int skyIdx = 0, colIdx = 0, score = 0, cooldown = 0;
static C2D_TextBuf textBuf;

static u32 col(RGB c) { return C2D_Color32(c.r, c.g, c.b, 255); }

static void drawText(const char *str, float x, float y, float scale, u32 color) {
    C2D_Text t;
    C2D_TextParse(&t, textBuf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, scale, scale, color);
}

static void drawButton(float x, float y, float w, float h, const char *label, bool selected) {
    u32 bg = selected ? C2D_Color32(255, 200, 0, 255) : C2D_Color32(60, 60, 90, 255);
    u32 fg = selected ? C2D_Color32(0, 0, 0, 255) : C2D_Color32(255, 255, 255, 255);
    C2D_DrawRectSolid(x, y, 0, w, h, bg);
    drawText(label, x + 6, y + 8, 0.5f, fg);
}

static bool hit(int tx, int ty, float x, float y, float w, float h) {
    return tx >= x && tx <= x + w && ty >= y && ty <= y + h;
}

// Button layout on the bottom screen (320x240)
static Rect skyBtn(int i) { return (Rect){ 8 + i * 77, 30, 72, 30 }; }
static Rect colBtn(int i) { return (Rect){ 8 + i * 61, 88, 58, 30 }; }
static Rect modBtn(int i) { return (Rect){ 8 + (i % 2) * 155, 146 + (i / 2) * 38, 150, 30 }; }

static void resetBots(void) {
    for (int i = 0; i < MAX_BOTS; i++) {
        bots[i] = (Bot){ 40 + i * 90, GROUND_Y - PH, (i % 2 ? 1.0f : -1.0f), true, 0 };
    }
}

static void updateGame(u32 down, u32 held) {
    circlePosition cp;
    hidCircleRead(&cp);
    float ax = cp.dx / 156.0f;
    if (fabsf(ax) < 0.15f) ax = 0;
    if (ax > 0.2f) player.facing = 1;
    if (ax < -0.2f) player.facing = -1;

    float speed = mods[0] ? 4.0f : 2.0f;
    float jump  = mods[1] ? 11.0f : 7.5f;
    float grav  = mods[2] ? 0.15f : 0.4f;
    int fireDelay = mods[3] ? 5 : 15;

    float prevFeet = player.y + PH;
    player.vy += grav;
    player.y += player.vy;
    player.x += ax * speed;
    if (player.x < 0) player.x = 0;
    if (player.x > TOP_W - PW) player.x = TOP_W - PW;

    player.onGround = false;
    float feet = player.y + PH;
    if (feet >= GROUND_Y) {
        player.y = GROUND_Y - PH; player.vy = 0; player.onGround = true;
    } else {
        for (int i = 0; i < 2; i++) {
            Rect p = platforms[i];
            if (player.vy >= 0 && prevFeet <= p.y && feet >= p.y &&
                player.x + PW > p.x && player.x < p.x + p.w) {
                player.y = p.y - PH; player.vy = 0; player.onGround = true;
            }
        }
    }

    if ((down & KEY_A) && player.onGround) player.vy = -jump;

    if (cooldown > 0) cooldown--;
    if ((held & KEY_B) && cooldown == 0) {
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (!bullets[i].active) {
                bullets[i] = (Bullet){ player.x + PW / 2, player.y + 8, player.facing * 6.0f, true };
                cooldown = fireDelay;
                break;
            }
        }
    }

    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) continue;
        bullets[i].x += bullets[i].vx;
        if (bullets[i].x < 0 || bullets[i].x > TOP_W) bullets[i].active = false;
    }

    for (int i = 0; i < MAX_BOTS; i++) {
        Bot *b = &bots[i];
        if (!b->alive) {
            if (--b->respawn <= 0) { b->alive = true; b->x = (i % 2) ? 20 : TOP_W - 40; }
            continue;
        }
        b->x += b->vx;
        if (b->x < 0 || b->x > TOP_W - PW) b->vx = -b->vx;
        for (int j = 0; j < MAX_BULLETS; j++) {
            if (bullets[j].active && bullets[j].x > b->x && bullets[j].x < b->x + PW &&
                bullets[j].y > GROUND_Y - PH && bullets[j].y < GROUND_Y) {
                bullets[j].active = false;
                b->alive = false; b->respawn = 90; score++;
            }
        }
    }
}

static void drawGame(void) {
    // Sky gradient (12 bands)
    const int bands = 12;
    for (int i = 0; i < bands; i++) {
        float t = (float)i / (bands - 1);
        RGB a = skyTop[skyIdx], b = skyBot[skyIdx];
        u32 c = C2D_Color32(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 255);
        C2D_DrawRectSolid(0, i * (GROUND_Y / (float)bands), 0, TOP_W, GROUND_Y / (float)bands + 1, c);
    }

    // Arena: floor + platforms
    u32 ac = col(arenaCols[colIdx]);
    C2D_DrawRectSolid(0, GROUND_Y, 0, TOP_W, 40, ac);
    for (int i = 0; i < 2; i++)
        C2D_DrawRectSolid(platforms[i].x, platforms[i].y, 0, platforms[i].w, platforms[i].h, ac);

    for (int i = 0; i < MAX_BOTS; i++)
        if (bots[i].alive)
            C2D_DrawRectSolid(bots[i].x, bots[i].y, 0, PW, PH, C2D_Color32(230, 60, 60, 255));

    C2D_DrawRectSolid(player.x, player.y, 0, PW, PH, C2D_Color32(255, 200, 0, 255));

    for (int i = 0; i < MAX_BULLETS; i++)
        if (bullets[i].active)
            C2D_DrawRectSolid(bullets[i].x, bullets[i].y, 0, 5, 3, C2D_Color32(255, 255, 255, 255));

    char buf[32];
    snprintf(buf, sizeof(buf), "Score: %d", score);
    drawText(buf, 8, 6, 0.6f, C2D_Color32(255, 255, 255, 255));
}

static void drawMenu(void) {
    u32 white = C2D_Color32(255, 255, 255, 255);
    u32 gold  = C2D_Color32(255, 200, 0, 255);

    drawText("MOD MENU", 110, 4, 0.7f, gold);
    drawText("Sky", 8, 14, 0.45f, gold);
    for (int i = 0; i < 4; i++) {
        Rect r = skyBtn(i);
        drawButton(r.x, r.y, r.w, r.h, skyNames[i], i == skyIdx);
    }
    drawText("Arena color", 8, 72, 0.45f, gold);
    for (int i = 0; i < 5; i++) {
        Rect r = colBtn(i);
        drawButton(r.x, r.y, r.w, r.h, colNames[i], i == colIdx);
    }
    drawText("Mods", 8, 130, 0.45f, gold);
    for (int i = 0; i < 4; i++) {
        Rect r = modBtn(i);
        drawButton(r.x, r.y, r.w, r.h, modNames[i], mods[i]);
    }
    drawText("A: jump   B: shoot   START: exit", 30, 224, 0.4f, white);
}

static void handleTouch(int tx, int ty) {
    for (int i = 0; i < 4; i++) { Rect r = skyBtn(i); if (hit(tx, ty, r.x, r.y, r.w, r.h)) skyIdx = i; }
    for (int i = 0; i < 5; i++) { Rect r = colBtn(i); if (hit(tx, ty, r.x, r.y, r.w, r.h)) colIdx = i; }
    for (int i = 0; i < 4; i++) { Rect r = modBtn(i); if (hit(tx, ty, r.x, r.y, r.w, r.h)) mods[i] = !mods[i]; }
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(4096);
    resetBots();

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & KEY_START) break;

        if (down & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            handleTouch(tp.px, tp.py);
        }
        updateGame(down, held);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(textBuf);

        C2D_TargetClear(top, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(top);
        drawGame();

        C2D_TargetClear(bot, C2D_Color32(25, 25, 35, 255));
        C2D_SceneBegin(bot);
        drawMenu();

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuf);
    C2D_Fini(); C3D_Fini(); gfxExit();
    return 0;
}
