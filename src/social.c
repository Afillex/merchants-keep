#include "social.h"
#include "events.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static const char *GHOST_NAMES[] = {
    "Lady Ashwick", "Baron Flint", "The Red Merchant"
};

void SocialInit(void) {
    G.ghostCount = 3;
    for (int i = 0; i < G.ghostCount; i++) {
        GhostMerchant *gm = &G.ghosts[i];
        strncpy(gm->name, GHOST_NAMES[i], MAX_NAME_LEN - 1);
        gm->mclass = (MerchantClass)(CLASS_IRON_MERCHANT + (i * 2) % 6);
        gm->shopCount = 1 + rand() % 2;
        gm->atWar = false;
        gm->warTravelsLeft = 0;

        // Assign ghost shops to random nodes
        for (int s = 0; s < gm->shopCount; s++) {
            int node = rand() % G.nodeCount;
            gm->shopNodes[s] = node;
            G.nodes[node].ghostShopCount++;
        }
    }
}

void SocialUpdate(float dt) {
    (void)dt;
    // Trade war progress (decremented when player travels, checked in player.c)
    for (int i = 0; i < G.ghostCount; i++) {
        GhostMerchant *gm = &G.ghosts[i];
        if (gm->atWar && gm->warTravelsLeft <= 0) {
            gm->atWar = false;
            int bonus = 100 + rand() % 200;
            G.player.gold += bonus;
            char buf[64];
            snprintf(buf, sizeof(buf), "Trade war won! +%dg", bonus);
            ToastShow(buf, TOAST_SUCCESS, 3.0f);
        }
    }
}

void SocialDeclareWar(int ghostIdx) {
    if (ghostIdx < 0 || ghostIdx >= G.ghostCount) return;
    GhostMerchant *gm = &G.ghosts[ghostIdx];
    if (gm->atWar) return;
    if (G.player.gold < 200) return;

    G.player.gold -= 200;
    gm->atWar = true;
    gm->warTravelsLeft = 5;

    CinematicStart(1); // Trade war cinematic
}

// Text helpers (same as ui.c / events.c)
static void STxt(const char *text, int x, int y, int size, Color col) {
    DrawTextEx(G.font, text, (Vector2){(float)x, (float)y}, (float)size, 1, col);
}
static int STxtW(const char *text, int size) {
    Vector2 v = MeasureTextEx(G.font, text, (float)size, 1);
    return (int)v.x;
}

void SocialDraw(void) {
    int px = RENDER_W/2 - 125, py = 38;
    int pw = 250, ph = 258;

    // Modern panel with border ring
    DrawRectangleRounded((Rectangle){(float)(px-1),(float)(py-1),(float)(pw+2),(float)(ph+2)},
                         0.1f, 4, PAL_STONE);
    DrawRectangleRounded((Rectangle){(float)px,(float)py,(float)pw,(float)ph},
                         0.1f, 4, PAL_PANEL_BG);

    // Header band
    DrawRectangleRounded((Rectangle){(float)px,(float)py,(float)pw,26.0f},
                         0.1f, 4, (Color){18, 26, 55, 255});
    const char *title = "RIVAL MERCHANTS";
    STxt(title, px + pw/2 - STxtW(title, 10)/2, py + 7, 10, PAL_GOLD);
    STxt("[ESC]", px + pw - 40, py + 9, 8, PAL_TEXT_DIM);
    DrawRectangle(px + 8, py + 27, pw - 16, 1, PAL_STONE);

    for (int i = 0; i < G.ghostCount; i++) {
        GhostMerchant *gm = &G.ghosts[i];
        int gy = py + 34 + i * 72;

        // Rival card
        DrawRectangleRounded((Rectangle){(float)(px+5),(float)(gy-1),(float)(pw-10),66.0f},
                             0.12f, 4, (Color){42, 58, 98, 100});
        DrawRectangleRounded((Rectangle){(float)(px+6),(float)gy,(float)(pw-12),64.0f},
                             0.12f, 4, (Color){16, 22, 44, 200});

        STxt(gm->name, px + 14, gy + 5, 8, PAL_TEXT);
        STxt(CLASS_NAMES[gm->mclass], px + 14, gy + 17, 8, CLASS_COLORS[gm->mclass]);

        char buf[64];
        snprintf(buf, sizeof(buf), "%d shop%s", gm->shopCount, gm->shopCount != 1 ? "s" : "");
        STxt(buf, px + 14, gy + 30, 8, PAL_TEXT_DIM);

        if (gm->atWar) {
            snprintf(buf, sizeof(buf), "AT WAR  %d travels left", gm->warTravelsLeft);
            STxt(buf, px + 14, gy + 46, 8, PAL_RED_BRIGHT);
        } else {
            int bx = px + 148, bby = gy + 42, bw = 84, bh = 16;
            Vector2 mp = G.mouseWorld;
            bool hov = mp.x >= bx && mp.x < bx+bw && mp.y >= bby && mp.y < bby+bh;
            bool canAfford = G.player.gold >= 200;
            Color bdr = hov && canAfford ? PAL_RED_BRIGHT : PAL_STONE;
            Color bg  = hov && canAfford ? (Color){48, 12, 12, 255} : (Color){20, 14, 14, 255};
            DrawRectangleRounded((Rectangle){(float)(bx-1),(float)(bby-1),(float)(bw+2),(float)(bh+2)},
                                 0.3f, 4, bdr);
            DrawRectangleRounded((Rectangle){(float)bx,(float)bby,(float)bw,(float)bh},
                                 0.3f, 4, bg);
            int lw = STxtW("DECLARE WAR", 8);
            STxt("DECLARE WAR", bx + bw/2 - lw/2, bby + 4, 8,
                 canAfford ? (hov ? PAL_RED_BRIGHT : PAL_RED) : PAL_TEXT_DIM);
        }
    }
}
