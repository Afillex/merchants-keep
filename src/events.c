#include "events.h"
#include "map.h"
#include "player.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Text helpers using loaded font
static void Txt(const char *text, int x, int y, int size, Color col) {
    DrawTextEx(G.font, text, (Vector2){(float)x, (float)y}, (float)size, 1, col);
}
static int TxtW(const char *text, int size) {
    return (int)MeasureTextEx(G.font, text, (float)size, 1).x;
}

// ═══════════════════════════════════════════════════════════
// PILLAGE
// ═══════════════════════════════════════════════════════════

float PillageCalcChance(int fromNode, int toNode) {
    int routeIdx = MapGetRoute(fromNode, toNode);
    if (routeIdx < 0) return 0.0f;

    int danger = G.routes[routeIdx].danger;
    float base = danger * 0.12f;
    float repRed = G.player.reputation * 0.001f;

    float avgRel = 0.0f;
    int cnt = 0;
    for (int i = 0; i < G.nodes[fromNode].traderCount; i++) {
        avgRel += G.nodes[fromNode].traders[i].relationship; cnt++;
    }
    for (int i = 0; i < G.nodes[toNode].traderCount; i++) {
        avgRel += G.nodes[toNode].traders[i].relationship; cnt++;
    }
    if (cnt > 0) avgRel /= cnt;
    float relRed = avgRel * 0.0025f;

    float chance = base - repRed - relRed;
    if (chance < 0.0f) chance = 0.0f;
    if (chance > 0.9f) chance = 0.9f;
    return chance;
}

void PillageTrigger(int fromNode, int toNode) {
    (void)fromNode; (void)toNode;
    PillageState *ps = &G.pillage;
    ps->active = true;
    ps->hoveredResponse = -1;
    ps->resolved = false;
    ps->animTimer = 0.0f;

    float avgRel = 0.0f; int cnt = 0;
    int cn = G.player.currentNode;
    for (int i = 0; i < G.nodes[cn].traderCount; i++) {
        avgRel += G.nodes[cn].traders[i].relationship; cnt++;
    }
    int tn = G.player.targetNode >= 0 ? G.player.targetNode : cn;
    for (int i = 0; i < G.nodes[tn].traderCount; i++) {
        avgRel += G.nodes[tn].traders[i].relationship; cnt++;
    }
    if (cnt > 0) avgRel /= cnt;
    ps->allyAvailable = (avgRel >= 65.0f);
}

void PillageResolve(PillageResponse response) {
    PillageState *ps = &G.pillage;
    ps->chosen = response;
    ps->resolved = true;
    ps->animTimer = 0.0f;

    switch (response) {
        case PILLAGE_FIGHT: {
            float sc = G.player.reputation * 0.4f + 20.0f;
            ps->fightWon = ((float)(rand() % 100)) < sc;
            if (ps->fightWon) {
                PlayerAddReputation(3.0f);
                snprintf(ps->resultText, sizeof(ps->resultText), "Won! Goods safe. +3 Rep");
            } else {
                for (int i = 0; i < GOOD_COUNT; i++)
                    G.player.bag[i] -= (int)(G.player.bag[i] * 0.3f);
                PlayerAddReputation(-2.0f);
                snprintf(ps->resultText, sizeof(ps->resultText), "Lost! -30%% goods -2 Rep");
            }
            break;
        }
        case PILLAGE_PAY: {
            int toll = (int)(G.player.gold * 0.2f);
            G.player.gold -= toll;
            snprintf(ps->resultText, sizeof(ps->resultText), "Paid %dg toll.", toll);
            break;
        }
        case PILLAGE_FLEE:
            for (int i = 0; i < GOOD_COUNT; i++)
                G.player.bag[i] -= (int)(G.player.bag[i] * 0.15f);
            snprintf(ps->resultText, sizeof(ps->resultText), "Fled! Dropped 15%% goods.");
            break;
        case PILLAGE_ALLY:
            PlayerAddReputation(3.0f);
            for (int i = 0; i < G.nodes[G.player.currentNode].traderCount; i++) {
                G.nodes[G.player.currentNode].traders[i].relationship += 5.0f;
                if (G.nodes[G.player.currentNode].traders[i].relationship > 100.0f)
                    G.nodes[G.player.currentNode].traders[i].relationship = 100.0f;
            }
            snprintf(ps->resultText, sizeof(ps->resultText), "Allies helped! +3 Rep +5 Rel");
            break;
    }
}

void PillageUpdate(float dt) {
    PillageState *ps = &G.pillage;
    if (!ps->active) return;
    ps->animTimer += dt;
    if (ps->resolved && ps->animTimer > 2.5f) ps->active = false;
}

void PillageDraw(void) {
    PillageState *ps = &G.pillage;
    if (!ps->active) return;

    // Dark overlay
    DrawRectangle(0, 0, RENDER_W, RENDER_H, (Color){0, 0, 0, 185});

    // Title with glow
    const char *title = "BANDIT AMBUSH!";
    int tw = TxtW(title, 14);
    for (int d = 2; d >= 1; d--) {
        DrawTextEx(G.font, title, (Vector2){(float)(RENDER_W/2 - tw/2 - d), (float)(24 - d)},
                   14, 1, (Color){215, 65, 70, (unsigned char)(30 * d)});
        DrawTextEx(G.font, title, (Vector2){(float)(RENDER_W/2 - tw/2 + d), (float)(24 - d)},
                   14, 1, (Color){215, 65, 70, (unsigned char)(30 * d)});
    }
    Txt(title, RENDER_W/2 - tw/2, 24, 14, PAL_RED_BRIGHT);

    if (ps->resolved) {
        // Result panel
        int rw = TxtW(ps->resultText, 10) + 28;
        int rx = RENDER_W/2 - rw/2;
        DrawRectangleRounded((Rectangle){(float)(rx-1), 144, (float)(rw+2), 22},
                             0.4f, 4, PAL_STONE);
        DrawRectangleRounded((Rectangle){(float)rx, 145, (float)rw, 20},
                             0.4f, 4, (Color){14, 18, 36, 230});
        Txt(ps->resultText, RENDER_W/2 - TxtW(ps->resultText, 10)/2, 149, 10, PAL_WHITE);
        Txt("[Click to continue]",
            RENDER_W/2 - TxtW("[Click to continue]", 8)/2, 174, 8, PAL_TEXT_DIM);
        return;
    }

    const char *names[] = {"FIGHT", "PAY TOLL", "FLEE", "CALL ALLY"};
    const char *desc1[] = {"Win: keep all", "Pay 20% gold", "Drop 15% goods", "Allies help"};
    const char *desc2[] = {"Lose: -30% goods", "Always safe", "Always safe", "No loss +Rep"};
    Color cols[] = {PAL_RED, PAL_GOLD, PAL_GREEN, PAL_BLUE};

    int cardW = 120, cardH = 108, gap = 8;
    int totalW = 4 * cardW + 3 * gap;
    int startX = RENDER_W/2 - totalW/2;

    for (int i = 0; i < 4; i++) {
        int cx = startX + i * (cardW + gap);
        int cy = 52;
        bool dis = (i == 3 && !ps->allyAvailable);
        Vector2 mp = G.mouseWorld;
        bool hov = mp.x >= cx && mp.x < cx+cardW && mp.y >= cy && mp.y < cy+cardH && !dis;

        // Card shadow
        DrawRectangleRounded((Rectangle){(float)(cx+2),(float)(cy+3),(float)cardW,(float)cardH},
                             0.12f, 4, (Color){0, 0, 0, 80});

        // Card border
        Color bdr = hov ? PAL_GOLD : (dis ? (Color){38, 44, 62, 255}
                                          : (Color){cols[i].r, cols[i].g, cols[i].b, 180});
        DrawRectangleRounded((Rectangle){(float)(cx-1),(float)(cy-1),(float)(cardW+2),(float)(cardH+2)},
                             0.12f, 4, bdr);

        // Card fill
        Color bg = dis ? (Color){16, 18, 28, 210} : (Color){14, 18, 36, 240};
        DrawRectangleRounded((Rectangle){(float)cx,(float)cy,(float)cardW,(float)cardH},
                             0.12f, 4, bg);

        // Color top strip
        DrawRectangleRounded((Rectangle){(float)(cx+1),(float)(cy+1),(float)(cardW-2),4.0f},
                             0.5f, 2,
                             dis ? (Color){cols[i].r/3, cols[i].g/3, cols[i].b/3, 255}
                                 : cols[i]);

        // Hover glow
        if (hov) {
            unsigned char ga = (unsigned char)(60 + 30 * sinf(G.time * 5.0f));
            DrawRectangleRounded((Rectangle){(float)(cx-2),(float)(cy-2),(float)(cardW+4),(float)(cardH+4)},
                                 0.12f, 4, (Color){PAL_GOLD.r, PAL_GOLD.g, PAL_GOLD.b, ga});
        }

        // Text
        Color nameCol = dis ? PAL_TEXT_DIM : cols[i];
        Color descCol = dis ? (Color){70, 74, 88, 255} : PAL_TEXT_DIM;
        Txt(names[i], cx + 8, cy + 10, 8, nameCol);
        DrawRectangle(cx + 4, cy + 22, cardW - 8, 1,
                      dis ? (Color){32, 36, 52, 255} : PAL_STONE);
        Txt(desc1[i], cx + 8, cy + 27, 8, descCol);
        Txt(desc2[i], cx + 8, cy + 39, 8, descCol);

        if (dis) {
            Txt("Need 65+ rel", cx + 8, cy + 88, 8, PAL_RED);
        }

        if (i == 0) {
            char buf[24];
            snprintf(buf, sizeof(buf), "%.0f%% win", G.player.reputation * 0.4f + 20.0f);
            Txt(buf, cx + 8, cy + 88, 8, dis ? PAL_TEXT_DIM : PAL_TEXT_DIM);
        }
    }
}

// ═══════════════════════════════════════════════════════════
// CINEMATICS
// ═══════════════════════════════════════════════════════════

void CinematicStart(int type) {
    Cinematic *c = &G.cinematic;
    memset(c, 0, sizeof(Cinematic));
    c->active = true;
    c->type = type;

    switch (type) {
        case 0:
            c->actCount = 3;
            c->acts[0] = (CinematicAct){2.0f, "A new banner rises..."};
            c->acts[1] = (CinematicAct){2.5f, "Your shop stands proud."};
            c->acts[2] = (CinematicAct){2.0f, "The gold seal marks your claim."};
            break;
        case 1:
            c->actCount = 3;
            c->acts[0] = (CinematicAct){2.0f, "Two merchants approach..."};
            c->acts[1] = (CinematicAct){2.5f, "Commerce clashes echo."};
            c->acts[2] = (CinematicAct){2.0f, "May the shrewdest prevail."};
            break;
        case 2:
            c->actCount = 4;
            c->acts[0] = (CinematicAct){2.5f, "Every node gleams gold."};
            c->acts[1] = (CinematicAct){2.5f, "From peddler to sovereign..."};
            c->acts[2] = (CinematicAct){3.0f, "The crown descends."};
            c->acts[3] = (CinematicAct){2.0f, "You are the MERCHANT KING."};
            break;
    }
}

void CinematicUpdate(float dt) {
    Cinematic *c = &G.cinematic;
    if (!c->active) return;
    c->actTimer += dt;
    c->textProgress += dt * 20.0f;
    if (c->actTimer >= c->acts[c->currentAct].duration) {
        c->currentAct++;
        c->actTimer = 0.0f;
        c->textProgress = 0.0f;
        if (c->currentAct >= c->actCount) c->active = false;
    }
}

void CinematicDraw(void) {
    Cinematic *c = &G.cinematic;
    if (!c->active) return;

    DrawRectangle(0, 0, RENDER_W, RENDER_H, (Color){5, 3, 10, 240});
    float ap = c->actTimer / c->acts[c->currentAct].duration;

    switch (c->type) {
        case 0: {
            float banY = RENDER_H * 0.5f - ap * 60.0f;
            DrawRectangle(RENDER_W/2-1, (int)banY, 2, 60, PAL_STONE_LIGHT);
            float fs = ap < 0.5f ? ap * 2.0f : 1.0f;
            DrawRectangle(RENDER_W/2+1, (int)banY, (int)(30*fs), 15, PAL_GOLD);
            if (c->currentAct >= 2) {
                DrawCircle(RENDER_W/2, RENDER_H/2-20, 12, PAL_GOLD);
                DrawCircle(RENDER_W/2, RENDER_H/2-20, 9, PAL_AMBER);
            }
            break;
        }
        case 1: {
            float appr = ap * 80.0f;
            int lx = (int)(RENDER_W*0.3f - 40 + appr);
            int rx = (int)(RENDER_W*0.7f + 40 - appr);
            int my = RENDER_H/2 - 10;
            DrawRectangle(lx-3, my-4, 6, 8, (Color){120,90,50,255});
            DrawRectangle(lx-2, my-7, 4, 3, (Color){200,170,130,255});
            DrawRectangle(rx-3, my-4, 6, 8, (Color){80,50,120,255});
            DrawRectangle(rx-2, my-7, 4, 3, (Color){200,170,130,255});
            if (c->currentAct >= 1) {
                float fl = sinf(c->actTimer * 8.0f) * 0.5f + 0.5f;
                DrawCircle(RENDER_W/2, my, (int)(15*fl),
                    (Color){255,200,50,(unsigned char)(100*fl)});
            }
            break;
        }
        case 2: {
            float gl = sinf(c->actTimer * 3.0f) * 0.3f + 0.7f;
            for (int i = 0; i < G.nodeCount; i++)
                DrawCircle((int)G.nodes[i].pos.x, (int)G.nodes[i].pos.y, (int)(8*gl),
                    (Color){255,200,50,(unsigned char)(60*gl)});
            if (c->currentAct >= 2) {
                int cx = RENDER_W/2, cy = RENDER_H/2-30;
                DrawRectangle(cx-10,cy,20,8,PAL_GOLD);
                DrawRectangle(cx-10,cy-4,4,4,PAL_GOLD);
                DrawRectangle(cx-2,cy-6,4,6,PAL_GOLD);
                DrawRectangle(cx+6,cy-4,4,4,PAL_GOLD);
            }
            break;
        }
    }

    // Typewriter caption
    if (c->currentAct < c->actCount) {
        const char *full = c->acts[c->currentAct].caption;
        int len = (int)strlen(full);
        int show = (int)c->textProgress;
        if (show > len) show = len;
        char buf[128];
        strncpy(buf, full, show); buf[show] = '\0';
        Txt(buf, RENDER_W/2 - TxtW(buf, 10)/2, RENDER_H - 40, 10, PAL_TEXT);
    }

    Txt("[CLICK TO SKIP]", RENDER_W - TxtW("[CLICK TO SKIP]", 8) - 6, RENDER_H - 14, 8, PAL_TEXT_DIM);
}

bool CinematicIsActive(void) { return G.cinematic.active; }

// ═══════════════════════════════════════════════════════════
// EASTER EGGS
// ═══════════════════════════════════════════════════════════

void EasterEggsInit(void) {
    strncpy(G.eggs[0].name, "The Wandering Fox", 31);
    strncpy(G.eggs[0].flavor, "Every trade has two faces.", 79);
    strncpy(G.eggs[1].name, "Dragon Scale", 31);
    strncpy(G.eggs[1].flavor, "Master of all wares.", 79);
    strncpy(G.eggs[2].name, "Merchant King", 31);
    strncpy(G.eggs[2].flavor, "The crown is the journey.", 79);
}

void EasterEggsCheck(void) {
    Player *p = &G.player;
    if (!p->easterEggs[0] && p->consecutiveVisits >= 5) {
        p->easterEggs[0] = true; G.eggs[0].discovered = true;
        p->gold += 500;
        ToastShow("Wandering Fox: +500g!", TOAST_EASTER_EGG, 4.0f);
    }
    if (!p->easterEggs[1]) {
        bool all = true;
        for (int i = 0; i < GOOD_COUNT; i++) if (!p->goodsTraded[i]) { all = false; break; }
        if (all) {
            p->easterEggs[1] = true; G.eggs[1].discovered = true;
            p->bag[GOOD_ARTIFACTS] += 3;
            ToastShow("Dragon Scale: +3 Artifacts!", TOAST_EASTER_EGG, 4.0f);
        }
    }
    if (!p->easterEggs[2] && p->mclass == CLASS_MERCHANT_KING) {
        p->easterEggs[2] = true; G.eggs[2].discovered = true;
        ToastShow("Merchant King achieved!", TOAST_EASTER_EGG, 4.0f);
    }
}

// ═══════════════════════════════════════════════════════════
// TOASTS
// ═══════════════════════════════════════════════════════════

void ToastShow(const char *text, ToastType type, float duration) {
    ToastSystem *ts = &G.toasts;
    if (ts->count >= MAX_TOASTS) {
        for (int i = 0; i < ts->count - 1; i++) ts->toasts[i] = ts->toasts[i+1];
        ts->count--;
    }
    Toast *t = &ts->toasts[ts->count++];
    strncpy(t->text, text, 79); t->text[79] = '\0';
    t->type = type; t->timer = 0.0f; t->duration = duration;
}

void ToastUpdate(float dt) {
    ToastSystem *ts = &G.toasts;
    for (int i = ts->count - 1; i >= 0; i--) {
        ts->toasts[i].timer += dt;
        if (ts->toasts[i].timer >= ts->toasts[i].duration) {
            for (int j = i; j < ts->count - 1; j++) ts->toasts[j] = ts->toasts[j+1];
            ts->count--;
        }
    }
}

void ToastDraw(void) {
    ToastSystem *ts = &G.toasts;
    for (int i = 0; i < ts->count; i++) {
        Toast *t = &ts->toasts[i];
        float al = 1.0f;
        if (t->timer < 0.25f) al = t->timer / 0.25f;
        else if (t->timer > t->duration - 0.4f) al = (t->duration - t->timer) / 0.4f;
        if (al < 0) al = 0;

        Color bdr, fg;
        Color bgBase;
        switch (t->type) {
            case TOAST_SUCCESS:    bdr = PAL_GREEN;  fg = PAL_GREEN;  bgBase = (Color){12, 36, 20, 255}; break;
            case TOAST_WARNING:    bdr = PAL_AMBER;  fg = PAL_AMBER;  bgBase = (Color){36, 24, 8, 255};  break;
            case TOAST_EASTER_EGG: bdr = PAL_PURPLE; fg = PAL_GOLD;   bgBase = (Color){30, 14, 40, 255}; break;
            default:               bdr = PAL_STONE_LIGHT; fg = PAL_TEXT; bgBase = (Color){12, 16, 32, 255}; break;
        }

        int tw = TxtW(t->text, 8);
        int bw = tw + 22, bh = 14;
        int bx = RENDER_W/2 - bw/2;
        int by = 38 + i * 18;

        unsigned char ba = (unsigned char)(al * 220);
        unsigned char fa = (unsigned char)(al * 255);
        unsigned char ga = (unsigned char)(al * 70);

        // Glow border
        DrawRectangleRounded((Rectangle){(float)(bx-1),(float)(by-1),(float)(bw+2),(float)(bh+2)},
                             0.4f, 4, (Color){bdr.r, bdr.g, bdr.b, ga});
        // Panel fill
        DrawRectangleRounded((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},
                             0.4f, 4, (Color){bgBase.r, bgBase.g, bgBase.b, ba});
        // Text
        Txt(t->text, bx + 11, by + 3, 8, (Color){fg.r, fg.g, fg.b, fa});
    }
}
