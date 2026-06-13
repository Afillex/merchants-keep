#include "game.h"
#include "map.h"
#include "player.h"
#include "economy.h"
#include "cards.h"
#include "traders.h"
#include "events.h"
#include "social.h"
#include "audio.h"
#include "save.h"
#include "ui.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <math.h>

// ── Global game state ───────────────────────────────────────
GameState G = {0};

#define SAVE_FILE "merchants_keep.sav"

// ── Forward declarations ────────────────────────────────────
static void GameInit(bool loadSave);
static void GameUpdate(void);
static void GameDraw(void);
static void DrawTitleScreen(void);

// ═══════════════════════════════════════════════════════════
// MAIN
// ═══════════════════════════════════════════════════════════

int main(void) {
    srand((unsigned int)time(NULL));

    // Window setup
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WINDOW_W, WINDOW_H, "Merchant's Keep");
    SetTargetFPS(60);
    SetExitKey(0); // Disable ESC=quit, we handle ESC ourselves

    // Render targets
    G.target = LoadRenderTexture(RENDER_W, RENDER_H);
    SetTextureFilter(G.target.texture, TEXTURE_FILTER_POINT); // pixelated

    // Font
    G.font = LoadFont("assets/font.ttf");
    if (G.font.texture.id == 0) {
        // Fallback to default
        G.font = GetFontDefault();
    }

    // Audio
    AudioInit();

    // Initialize star field (title screen background)
    for (int i = 0; i < 80; i++) {
        G.stars[i] = (Vector2){
            (float)(rand() % RENDER_W),
            (float)(rand() % RENDER_H)
        };
        G.starBright[i] = 0.25f + (float)(rand() % 75) / 100.0f;
    }

    // Start at title
    G.scene = SCENE_TITLE;

    // ── Main Loop ───────────────────────────────────────────
    while (!WindowShouldClose()) {
        G.dt = GetFrameTime();
        G.time += G.dt;
        AudioUpdateMusic();

        // Mouse coords (in render target space)
        Vector2 mouseScreen = GetMousePosition();
        G.mouseScreen = mouseScreen;
        G.mouseWorld = (Vector2){
            mouseScreen.x / SCALE,
            mouseScreen.y / SCALE
        };
        G.mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        G.mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);

        // Fullscreen toggle
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();
        }

        GameUpdate();

        // ── Render to target ────────────────────────────────
        BeginTextureMode(G.target);
        ClearBackground(PAL_BG);
        GameDraw();
        EndTextureMode();

        // ── Draw target to screen ───────────────────────────
        BeginDrawing();
        ClearBackground(BLACK);

        // Draw render texture flipped (raylib render textures are flipped vertically)
        Rectangle src = { 0, 0, (float)RENDER_W, -(float)RENDER_H };
        Rectangle dst = { 0, 0, (float)WINDOW_W, (float)WINDOW_H };
        DrawTexturePro(G.target.texture, src, dst, (Vector2){0, 0}, 0.0f, WHITE);

        EndDrawing();
    }

    // ── Cleanup ─────────────────────────────────────────────
    // Auto-save on exit
    if (G.scene != SCENE_TITLE) {
        SaveGame(SAVE_FILE);
    }

    UnloadRenderTexture(G.target);
    UnloadFont(G.font);
    AudioClose();
    CloseWindow();
    return 0;
}

// ═══════════════════════════════════════════════════════════
// INIT
// ═══════════════════════════════════════════════════════════

static void GameInit(bool loadSave) {
    // Initialize all systems
    MapInit();
    EconomyInit();
    PlayerInit();
    TradersInit();
    CardsInit();
    CardsBuildDeck();
    SocialInit();
    EasterEggsInit();

    G.market.open = false;
    G.market.selectedTrader = 0;
    G.pillage.active = false;
    G.routeBuilder.active = false;
    G.cinematic.active = false;
    G.customRouteCount = 0;
    G.particleCount = 0;
    G.toasts.count = 0;

    if (loadSave) {
        LoadGame(SAVE_FILE);
    }

    G.scene = SCENE_MAP;
}

// ═══════════════════════════════════════════════════════════
// UPDATE
// ═══════════════════════════════════════════════════════════

static void GameUpdate(void) {
    float dt = G.dt;

    if (G.scene == SCENE_TITLE) {
        // Title screen input
        if (G.mousePressed) {
            // Check button clicks (handled in draw, but let's check key)
        }
        if (IsKeyPressed(KEY_N)) {
            GameInit(false);
        }
        if (IsKeyPressed(KEY_C) && SaveExists(SAVE_FILE)) {
            GameInit(true);
        }
        return;
    }

    // Global ESC handler - dismiss panels
    if (IsKeyPressed(KEY_ESCAPE)) {
        switch (G.scene) {
            case SCENE_MARKET:
                G.market.open = false;
                G.scene = SCENE_MAP;
                break;
            case SCENE_CARDS:
                CardsResetSelection();
                G.market.tradeActive = false;
                G.scene = SCENE_MARKET;
                break;
            case SCENE_JOURNAL:
            case SCENE_SOCIAL:
                G.scene = SCENE_MAP;
                break;
            case SCENE_ROUTE_BUILDER:
                G.routeBuilder.active = false;
                G.routeBuilder.nodeCount = 0;
                G.scene = SCENE_MAP;
                break;
            case SCENE_CINEMATIC:
                G.cinematic.active = false;
                G.cinematic.skipped = true;
                G.scene = SCENE_MAP;
                break;
            case SCENE_MANUAL:
                G.manualScroll = 0;
                G.scene = G.prevScene;
                break;
            default:
                break;
        }
    }

    // Keyboard shortcuts
    if (G.scene == SCENE_MAP && !G.player.isTravelling) {
        if (IsKeyPressed(KEY_E)) {
            // Open market at current node
            G.market.open = true;
            G.market.nodeId = G.player.currentNode;
            G.market.tab = MARKET_TAB_BUY;
            G.market.tradeActive = false;
            G.scene = SCENE_MARKET;
        }
        if (IsKeyPressed(KEY_J)) {
            G.scene = SCENE_JOURNAL;
        }
        if (IsKeyPressed(KEY_S)) {
            G.scene = SCENE_SOCIAL;
        }
        if (IsKeyPressed(KEY_M)) {
            G.prevScene = G.scene;
            G.manualScroll = 0;
            G.scene = SCENE_MANUAL;
        }
    }

    // Tab cycling in market
    if (G.scene == SCENE_MARKET && IsKeyPressed(KEY_TAB)) {
        G.market.tab = (MarketTab)((G.market.tab + 1) % 4);
    }

    // Update systems
    MapUpdate(dt);
    PlayerUpdate(dt);
    UIUpdate(dt);
    ToastUpdate(dt);
    SocialUpdate(dt);

    if (G.cinematic.active) {
        CinematicUpdate(dt);
        if (!G.cinematic.active) {
            G.scene = SCENE_MAP;
        }
    }

    if (G.pillage.active) {
        PillageUpdate(dt);
    }

    // Empire tier check
    {
        static int lastTier = -1;
        int tier = PlayerGetEmpireTier();
        if (lastTier >= 0 && tier > lastTier) {
            char buf[64];
            snprintf(buf, sizeof(buf), "Empire tier up: %s!", EMPIRE_NAMES[tier]);
            ToastShow(buf, TOAST_SUCCESS, 3.0f);
            AudioPlayTierUp();
            G.player.bagCapacity = EMPIRE_BAG_SIZE[tier];

            if (tier == EMPIRE_KING) {
                CinematicStart(2);
                G.scene = SCENE_CINEMATIC;
            }
        }
        lastTier = tier;
    }

    // Easter egg check (after travel)
    EasterEggsCheck();

    // Auto-save every 5 days
    {
        static int lastSaveDay = 0;
        if (G.player.day > lastSaveDay + 5) {
            SaveGame(SAVE_FILE);
            lastSaveDay = G.player.day;
        }
    }

    // Handle mouse clicks per scene
    if (G.mousePressed) {
        switch (G.scene) {
            case SCENE_MAP:
                UIHandleMapClick(G.mouseWorld);
                break;
            case SCENE_PILLAGE:
                UIHandlePillageClick(G.mouseWorld);
                break;
            case SCENE_ROUTE_BUILDER:
                UIHandleRouteBuilderClick(G.mouseWorld);
                break;
            case SCENE_SOCIAL:
                UIHandleSocialClick(G.mouseWorld);
                break;
            case SCENE_CINEMATIC:
                G.cinematic.active = false;
                G.cinematic.skipped = true;
                G.scene = SCENE_MAP;
                break;
            default:
                // Market and cards clicks handled in UI draw (button returns)
                break;
        }
    }
}

// ═══════════════════════════════════════════════════════════
// DRAW
// ═══════════════════════════════════════════════════════════

static void DrawTitleScreen(void) {
    int cx = RENDER_W / 2;

    // Deep background with subtle gradient
    DrawRectangle(0, 0, RENDER_W, RENDER_H, PAL_BG);
    for (int i = 0; i < 8; i++) {
        int bandH = RENDER_H / 8;
        unsigned char a = (unsigned char)(10 - i);
        DrawRectangle(0, i * bandH, RENDER_W, bandH, (Color){20, 35, 72, a});
    }

    // Stars — properly distributed and twinkling
    for (int i = 0; i < 80; i++) {
        float twinkle = sinf(G.time * 1.4f + i * 0.73f);
        float brightness = G.starBright[i] * (0.45f + 0.55f * twinkle);
        unsigned char v = (unsigned char)(brightness * 220);
        unsigned char vb = (unsigned char)(brightness * 255);
        // Brighter stars get a small cross glow
        if (G.starBright[i] > 0.72f && twinkle > 0.3f) {
            DrawRectangle((int)G.stars[i].x - 1, (int)G.stars[i].y,
                          3, 1, (Color){vb, vb, 255, (unsigned char)(v/2)});
            DrawRectangle((int)G.stars[i].x, (int)G.stars[i].y - 1,
                          1, 3, (Color){vb, vb, 255, (unsigned char)(v/2)});
        }
        DrawPixel((int)G.stars[i].x, (int)G.stars[i].y,
                  (Color){v, v, vb, 255});
    }

    // Floating particle accents
    for (int i = 0; i < 12; i++) {
        float px = (float)(i * 53 % RENDER_W);
        float py = (float)(((int)(G.time * (8.0f + i * 0.5f) + i * 28)) % RENDER_H);
        float al = 0.3f + 0.3f * sinf(G.time * 0.8f + i * 1.1f);
        DrawCircle((int)px, (int)py, 1,
            (Color){70, 148, 255, (unsigned char)(al * 120)});
    }

    // ── Logo gem / icon ──────────────────────────────────────
    float pulse = 0.88f + 0.12f * sinf(G.time * 1.3f);
    int gemY = 115;
    int gr = (int)(16 * pulse);

    // Outer glow rings
    for (int ring = 3; ring >= 1; ring--) {
        int rr = gr + ring * 4;
        unsigned char ga = (unsigned char)(18 * (4 - ring));
        DrawCircle(cx, gemY, rr, (Color){255, 210, 72, ga});
    }
    // Diamond gem (4 triangles)
    Color gemTop    = {255, 220, 90, 255};
    Color gemBot    = {185, 148, 38, 255};
    Color gemLeft   = {230, 168, 50, 255};
    Color gemRight  = {255, 195, 60, 255};
    DrawTriangle((Vector2){cx,      gemY - gr},
                 (Vector2){cx + gr, gemY},
                 (Vector2){cx - gr, gemY},      gemTop);
    DrawTriangle((Vector2){cx - gr, gemY},
                 (Vector2){cx + gr, gemY},
                 (Vector2){cx,      gemY + gr}, gemBot);
    DrawTriangle((Vector2){cx,      gemY - gr},
                 (Vector2){cx - gr, gemY},
                 (Vector2){cx,      gemY + (int)(gr * 0.4f)}, gemLeft);
    DrawTriangle((Vector2){cx,      gemY - gr},
                 (Vector2){cx + gr, gemY},
                 (Vector2){cx,      gemY + (int)(gr * 0.4f)}, gemRight);
    // Gem highlight
    DrawTriangle((Vector2){cx,          gemY - gr + 2},
                 (Vector2){cx + gr - 3, gemY},
                 (Vector2){cx,          gemY - (int)(gr * 0.5f)},
                 (Color){255, 245, 200, 120});

    // ── Title text with glow ────────────────────────────────
    const char *line1 = "MERCHANT'S";
    const char *line2 = "KEEP";
    int ts = 18;
    int tw1 = (int)MeasureTextEx(G.font, line1, ts, 1).x;
    int tw2 = (int)MeasureTextEx(G.font, line2, ts, 1).x;
    int ty = gemY + gr + 14;

    // Glow (soft outer layers)
    for (int d = 3; d >= 1; d--) {
        unsigned char ga = (unsigned char)(20 * d);
        Color gc = {255, 210, 72, ga};
        DrawTextEx(G.font, line1, (Vector2){cx - tw1/2 - d, ty - d}, ts, 1, gc);
        DrawTextEx(G.font, line1, (Vector2){cx - tw1/2 + d, ty - d}, ts, 1, gc);
        DrawTextEx(G.font, line1, (Vector2){cx - tw1/2 - d, ty + d}, ts, 1, gc);
        DrawTextEx(G.font, line1, (Vector2){cx - tw1/2 + d, ty + d}, ts, 1, gc);
    }
    DrawTextEx(G.font, line1, (Vector2){cx - tw1/2, ty}, ts, 1, PAL_GOLD);
    DrawTextEx(G.font, line2, (Vector2){cx - tw2/2, ty + ts + 3}, ts, 1, PAL_WHITE);

    // Subtitle
    const char *sub = "A Trading Roguelike";
    int sw = (int)MeasureTextEx(G.font, sub, 8, 1).x;
    DrawTextEx(G.font, sub, (Vector2){cx - sw/2, ty + ts * 2 + 10}, 8, 1, PAL_TEXT_DIM);

    // Decorative divider
    int divY = ty + ts * 2 + 22;
    DrawRectangle(cx - 70, divY, 140, 1, PAL_STONE);
    DrawRectangle(cx - 24, divY, 48, 1, PAL_GOLD_DIM);
    DrawCircle(cx - 70, divY, 2, PAL_STONE);
    DrawCircle(cx + 70, divY, 2, PAL_STONE);

    // ── Menu buttons ─────────────────────────────────────────
    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;
    int btnY = divY + 10;
    int btnX = cx - 64, btnW = 128, btnH = 20, btnGap = 5;
    int curBtn = 0;

    // Helper macro for title buttons
    #define TBTN(label, hlcol, action) do { \
        int by = btnY + curBtn * (btnH + btnGap); \
        bool hov = m.x >= btnX && m.x < btnX + btnW && m.y >= by && m.y < by + btnH; \
        Color _bg = hov ? (Color){24, 35, 68, 240} : (Color){14, 18, 36, 210}; \
        Color _bdr = hov ? (hlcol) : PAL_STONE; \
        DrawRectangleRounded((Rectangle){(float)(btnX-1), (float)(by-1), (float)(btnW+2), (float)(btnH+2)}, 0.3f, 4, _bdr); \
        DrawRectangleRounded((Rectangle){(float)btnX, (float)by, (float)btnW, (float)btnH}, 0.3f, 4, _bg); \
        int _lw = (int)MeasureTextEx(G.font, label, 8, 1).x; \
        DrawTextEx(G.font, label, (Vector2){btnX + btnW/2 - _lw/2, by + btnH/2 - 4}, 8, 1, hov ? (hlcol) : PAL_TEXT); \
        if (hov && click) { action; } \
        curBtn++; \
    } while(0)

    TBTN("NEW GAME  [N]", PAL_GOLD,  GameInit(false));
    if (SaveExists(SAVE_FILE)) {
        TBTN("CONTINUE  [C]", PAL_GREEN, GameInit(true));
    }
    TBTN("MANUAL    [M]", PAL_TEAL,
         G.prevScene = SCENE_TITLE; G.manualScroll = 0; G.scene = SCENE_MANUAL);

    #undef TBTN

    // M key from title
    if (IsKeyPressed(KEY_M)) {
        G.prevScene = SCENE_TITLE;
        G.manualScroll = 0;
        G.scene = SCENE_MANUAL;
    }

    // Version tag
    DrawTextEx(G.font, "v0.2", (Vector2){4, RENDER_H - 12}, 8, 1, PAL_TEXT_DIM);
}

static void GameDraw(void) {
    if (G.scene == SCENE_TITLE) {
        DrawTitleScreen();
        return;
    }

    // Map is always drawn as base layer
    MapDraw();
    PlayerDraw();

    // UI overlays
    UIDraw();

    // Pillage overlay
    if (G.pillage.active) {
        PillageDraw();
    }

    // Cinematic overlay
    if (G.cinematic.active) {
        CinematicDraw();
    }

    // Toasts (always on top)
    ToastDraw();
}
