#include "ui.h"
#include "player.h"
#include "economy.h"
#include "cards.h"
#include "traders.h"
#include "events.h"
#include "social.h"
#include "audio.h"
#include "save.h"
#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

// ═══════════════════════════════════════════════════════════
// TEXT HELPERS
// ═══════════════════════════════════════════════════════════

static void Txt(const char *text, int x, int y, int size, Color col) {
    DrawTextEx(G.font, text, (Vector2){(float)x, (float)y}, (float)size, 1, col);
}

static int TxtW(const char *text, int size) {
    return (int)MeasureTextEx(G.font, text, (float)size, 1).x;
}

static const char *TxtFit(const char *text, int size, int maxW) {
    static char buf[64];
    int len = (int)strlen(text);
    if (len > 60) len = 60;
    strncpy(buf, text, len);
    buf[len] = '\0';
    while (len > 0 && TxtW(buf, size) > maxW) {
        buf[--len] = '\0';
    }
    return buf;
}

static void TxtC(const char *text, int y, int size, Color col) {
    int w = TxtW(text, size);
    Txt(text, RENDER_W / 2 - w / 2, y, size, col);
}

// ═══════════════════════════════════════════════════════════
// UI HELPERS
// ═══════════════════════════════════════════════════════════

static bool BtnHit(int x, int y, int w, int h, Vector2 mouse) {
    return mouse.x >= x && mouse.x < x + w && mouse.y >= y && mouse.y < y + h;
}

static int ClampI(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Modern rounded panel: draws border ring then fill
static void DrawPanel(int x, int y, int w, int h, Color fill, Color border) {
    DrawRectangleRounded((Rectangle){(float)(x-1), (float)(y-1), (float)(w+2), (float)(h+2)},
                         0.12f, 4, border);
    DrawRectangleRounded((Rectangle){(float)x, (float)y, (float)w, (float)h},
                         0.12f, 4, fill);
}

// Modern rounded button
static bool DrawBtn(int x, int y, int w, int h, const char *text,
                    Color bg, Color fg, Vector2 mouse, bool click) {
    bool hov = BtnHit(x, y, w, h, mouse);
    Color bdr = hov ? PAL_GOLD : PAL_STONE;
    Color bgc = hov ? (Color){
        (unsigned char)ClampI(bg.r + 22, 0, 255),
        (unsigned char)ClampI(bg.g + 22, 0, 255),
        (unsigned char)ClampI(bg.b + 22, 0, 255),
        bg.a
    } : bg;
    DrawRectangleRounded((Rectangle){(float)(x-1),(float)(y-1),(float)(w+2),(float)(h+2)},
                         0.35f, 4, bdr);
    DrawRectangleRounded((Rectangle){(float)x,(float)y,(float)w,(float)h},
                         0.35f, 4, bgc);
    int tw = TxtW(text, 8);
    Txt(text, x + w/2 - tw/2, y + h/2 - 4, 8, fg);
    return hov && click;
}

// Good icon with subtle highlight
static void DrawGoodIcon(int x, int y, GoodType good) {
    Color c = GOOD_COLORS[good];
    DrawRectangleRounded((Rectangle){(float)x, (float)y, 8, 8}, 0.3f, 4, c);
    DrawRectangle(x+1, y+1, 3, 1, (Color){255, 255, 255, 70});
}

void UIInit(void) {}

// Legacy stubs kept for header compatibility
void UIDrawEmpireBar(void) {}
void UIDrawRepBar(void) {}

void UIUpdate(float dt) {
    if (G.cards.showCombo) G.cards.comboBannerTimer += dt;

    G.hoveredNode = -1;
    if (G.scene == SCENE_MAP && !G.player.isTravelling) {
        G.hoveredNode = MapGetNodeAt(G.mouseWorld);
    }
}

// ═══════════════════════════════════════════════════════════
// TOP BAR — Empire + Reputation
// ═══════════════════════════════════════════════════════════

static void UIDrawTopBar(void) {
    int barH = 18;
    DrawRectangle(0, 0, RENDER_W, barH, (Color){8, 12, 22, 248});
    // Bottom border + accent line
    DrawRectangle(0, barH,     RENDER_W, 1, PAL_STONE);
    DrawRectangle(0, barH - 1, RENDER_W, 1, (Color){42, 58, 98, 100});

    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;

    // Empire tier (left)
    int score = PlayerGetEmpireScore();
    int tier  = PlayerGetEmpireTier();
    int nextT = (tier < EMPIRE_TIER_COUNT - 1) ? EMPIRE_THRESHOLDS[tier+1] : EMPIRE_THRESHOLDS[tier];
    int prevT = EMPIRE_THRESHOLDS[tier];
    float prog = (nextT > prevT) ? (float)(score - prevT) / (nextT - prevT) : 1.0f;
    if (prog > 1.0f) prog = 1.0f;

    Txt(EMPIRE_NAMES[tier], 5, 4, 8, PAL_GOLD);
    int empNameW = TxtW(EMPIRE_NAMES[tier], 8);

    int barX = empNameW + 10, barW = 70;
    DrawRectangleRounded((Rectangle){(float)barX, 5.0f, (float)barW, 7.0f}, 0.5f, 4,
                         (Color){20, 26, 48, 255});
    if (prog > 0.01f)
        DrawRectangleRounded((Rectangle){(float)barX, 5.0f, (float)(int)(barW * prog), 7.0f},
                             0.5f, 4, PAL_AMBER);

    // Divider
    DrawRectangle(barX + barW + 10, 3, 1, barH - 6, PAL_STONE);

    // Reputation (center-left)
    int repTier = PlayerGetRepTier();
    Color repCols[5] = {PAL_RED, PAL_AMBER, PAL_GREEN, PAL_BLUE, PAL_PURPLE};
    Color rc = repCols[repTier];

    int repX = barX + barW + 20;
    Txt(REP_NAMES[repTier], repX, 4, 8, rc);
    int repNameW = TxtW(REP_NAMES[repTier], 8);
    int repBarX = repX + repNameW + 6;
    int repBarW = 50;

    DrawRectangleRounded((Rectangle){(float)repBarX, 5.0f, (float)repBarW, 7.0f}, 0.5f, 4,
                         (Color){20, 26, 48, 255});
    float repFrac = G.player.reputation / 100.0f;
    if (repFrac > 0.01f)
        DrawRectangleRounded((Rectangle){(float)repBarX, 5.0f,
                             (float)(int)(repBarW * repFrac), 7.0f}, 0.5f, 4, rc);

    // Divider
    DrawRectangle(repBarX + repBarW + 10, 3, 1, barH - 6, PAL_STONE);

    // Day counter
    char buf[20];
    int dayX = repBarX + repBarW + 20;
    snprintf(buf, sizeof(buf), "Day %d", G.player.day);
    Txt(buf, dayX, 4, 8, PAL_TEXT_DIM);

    // Price events (pulsing)
    if (G.priceEventCount > 0) {
        float pulse = 0.5f + 0.5f * sinf(G.time * 5.0f);
        char evBuf[20];
        snprintf(evBuf, sizeof(evBuf), "%d event%s!", G.priceEventCount,
                 G.priceEventCount > 1 ? "s" : "");
        int evX = dayX + TxtW(buf, 8) + 14;
        Txt(evBuf, evX, 4, 8,
            (Color){(unsigned char)(255*pulse), (unsigned char)(165*pulse), 40, 255});
    }

    // Music toggle (far right)
    const char *mLabel = G.audioEnabled ? "SND" : "MUT";
    Color mCol = G.audioEnabled ? PAL_TEAL : PAL_RED;
    if (DrawBtn(RENDER_W - 38, 2, 34, barH - 4, mLabel,
                (Color){16, 22, 44, 255}, mCol, m, click)) {
        G.audioEnabled = !G.audioEnabled;
        AudioToggleMusic(!G.audioEnabled);
    }
}

// ═══════════════════════════════════════════════════════════
// HUD — Bottom bar
// ═══════════════════════════════════════════════════════════

void UIDrawHUD(void) {
    int hudH = 32;
    int y = RENDER_H - hudH;

    DrawRectangle(0, y, RENDER_W, hudH, (Color){8, 12, 22, 250});
    DrawRectangle(0, y, RENDER_W, 1, PAL_STONE);

    char buf[32];
    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;

    // Gold badge (left)
    DrawRectangleRounded((Rectangle){4, (float)(y+5), 60, 14}, 0.5f, 4,
                         (Color){35, 26, 8, 200});
    DrawCircle(13, y + 12, 4, PAL_AMBER);
    DrawCircle(13, y + 12, 3, PAL_GOLD);
    snprintf(buf, sizeof(buf), "%dg", G.player.gold);
    Txt(buf, 22, y + 8, 8, PAL_GOLD);

    // Class name
    Txt(TxtFit(CLASS_NAMES[G.player.mclass], 8, 62), 4, y + 21, 8,
        CLASS_COLORS[G.player.mclass]);

    // Separator
    DrawRectangle(70, y + 4, 1, hudH - 8, PAL_STONE);

    // Goods row
    int slotX = 76;
    for (int i = 0; i < GOOD_COUNT; i++) {
        int qty = G.player.bag[i];
        if (qty == 0 && i >= BASE_GOOD_COUNT) continue;

        DrawGoodIcon(slotX, y + 4, (GoodType)i);
        snprintf(buf, sizeof(buf), "%d", qty);
        Txt(buf, slotX + 10, y + 4, 8,
            qty > 0 ? PAL_TEXT : PAL_TEXT_DIM);
        Txt(GOOD_SHORT[i], slotX, y + 20, 8,
            qty > 0 ? PAL_TEXT_DIM : (Color){70, 78, 98, 255});
        slotX += 30;
    }

    // Separator before bag
    DrawRectangle(slotX + 2, y + 4, 1, hudH - 8, PAL_STONE);

    // Bag capacity
    int bagTotal = PlayerBagTotal();
    int capX = slotX + 8;
    float bagPct = (float)bagTotal / G.player.bagCapacity;
    Color bagCol = bagPct >= 1.0f ? PAL_RED : (bagPct >= 0.8f ? PAL_AMBER : PAL_TEXT_DIM);
    snprintf(buf, sizeof(buf), "%d/%d", bagTotal, G.player.bagCapacity);
    Txt("BAG", capX, y + 4, 8, PAL_TEXT_DIM);
    Txt(buf, capX, y + 17, 8, bagCol);
    DrawRectangleRounded((Rectangle){(float)(capX + 26), (float)(y + 18), 36, 5},
                         0.5f, 4, (Color){20, 26, 48, 255});
    if (bagPct > 0.01f)
        DrawRectangleRounded((Rectangle){(float)(capX + 26), (float)(y + 18),
                             (float)(int)(36 * bagPct), 5}, 0.5f, 4, bagCol);

    // Action buttons (row above HUD, map only)
    if (G.scene == SCENE_MAP && !G.player.isTravelling) {
        int btnH = 14, btnY = y - 17;

        if (DrawBtn(RENDER_W - 52, btnY, 50, btnH, "JOURNAL",
                    (Color){12, 16, 32, 210}, PAL_BLUE_LIGHT, m, click))
            G.scene = SCENE_JOURNAL;

        if (DrawBtn(RENDER_W - 106, btnY, 50, btnH, "SOCIAL",
                    (Color){12, 16, 32, 210}, PAL_TEAL, m, click))
            G.scene = SCENE_SOCIAL;

        if (DrawBtn(RENDER_W - 160, btnY, 50, btnH, "ROUTES",
                    (Color){12, 16, 32, 210}, PAL_PURPLE, m, click)) {
            if (G.scene == SCENE_ROUTE_BUILDER) {
                G.scene = SCENE_MAP;
                G.routeBuilder.active = false;
            } else {
                G.scene = SCENE_ROUTE_BUILDER;
                G.routeBuilder.active = true;
                G.routeBuilder.nodeCount = 0;
            }
        }

        if (DrawBtn(RENDER_W - 214, btnY, 50, btnH, "MANUAL",
                    (Color){12, 16, 32, 210}, PAL_TEXT_DIM, m, click)) {
            G.prevScene = G.scene;   // BUG FIX: was not setting prevScene
            G.scene = SCENE_MANUAL;
            G.manualScroll = 0;
        }
    }
}

// ═══════════════════════════════════════════════════════════
// NODE TOOLTIP
// ═══════════════════════════════════════════════════════════

static void UIDrawNodeTooltip(void) {
    if (G.hoveredNode < 0 || G.scene != SCENE_MAP) return;
    if (G.player.isTravelling) return;

    MapNode *n = &G.nodes[G.hoveredNode];
    int mx = (int)G.mouseWorld.x + 14;
    int my = (int)G.mouseWorld.y - 48;
    int tw = 148, th = 56;

    if (mx + tw > RENDER_W - 4) mx = RENDER_W - tw - 4;
    if (my < 20) my = 20;
    if (my + th > RENDER_H - 36) my = RENDER_H - th - 36;

    DrawPanel(mx, my, tw, th, (Color){10, 14, 28, 248}, PAL_STONE);

    // Node name + type
    Txt(TxtFit(n->name, 8, tw - 12), mx + 6, my + 4, 8, PAL_GOLD);
    Txt(NODE_TYPE_NAMES[n->type], mx + 6, my + 16, 8, PAL_TEXT_DIM);

    // Divider
    DrawRectangle(mx + 4, my + 27, tw - 8, 1, PAL_STONE);

    // Best sell opportunity
    int bestGood = -1, bestPrice = 0;
    for (int g = 0; g < GOOD_COUNT; g++) {
        if (G.player.bag[g] > 0) {
            int p = EconomyGetPublicPrice(G.hoveredNode, (GoodType)g, false);
            if (p > bestPrice) { bestPrice = p; bestGood = g; }
        }
    }
    if (bestGood >= 0) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Sell %s: %dg", GOOD_NAMES[bestGood], bestPrice);
        Txt(buf, mx + 6, my + 31, 8, PAL_GREEN);
    }

    // Route danger / action hint
    if (G.hoveredNode != G.player.currentNode) {
        bool connected = MapNodesConnected(G.player.currentNode, G.hoveredNode);
        if (connected) {
            int ri = MapGetRoute(G.player.currentNode, G.hoveredNode);
            if (ri >= 0) {
                int danger = G.routes[ri].danger;
                const char *dl = danger <= 2 ? "Route: Safe"
                               : danger <= 3 ? "Route: Risky"
                                             : "Route: Dangerous!";
                Color dc = danger <= 2 ? PAL_GREEN : danger <= 3 ? PAL_AMBER : PAL_RED;
                Txt(dl, mx + 6, my + 43, 8, dc);
            }
        } else {
            Txt("Not connected", mx + 6, my + 43, 8, PAL_RED);
        }
    } else {
        Txt("[E] Open Market", mx + 6, my + 43, 8, PAL_TEAL);
    }
}

// ═══════════════════════════════════════════════════════════
// MARKET PANEL
// ═══════════════════════════════════════════════════════════

void UIDrawMarketPanel(void) {
    if (!G.market.open) return;

    int nodeId = G.market.nodeId;
    MapNode *n = &G.nodes[nodeId];

    int pw = 222, ph = RENDER_H - 54;
    int px = RENDER_W - pw - 2, py = 20;

    DrawPanel(px, py, pw, ph, PAL_PANEL_BG, PAL_STONE);

    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;

    // Header band
    DrawRectangleRounded((Rectangle){(float)px, (float)py, (float)pw, 30.0f},
                         0.1f, 4, (Color){18, 26, 55, 255});
    Txt(TxtFit(n->name, 10, pw - 48), px + 8, py + 4, 10, PAL_GOLD);
    Txt(NODE_TYPE_NAMES[n->type], px + 8, py + 17, 8, PAL_TEXT_DIM);
    Txt("[ESC]", px + pw - 40, py + 10, 8, PAL_STONE_LIGHT);

    // Shop owned indicator
    if (n->hasPlayerShop) {
        Txt("YOUR SHOP", px + pw - 75, py + 21, 8, PAL_TEAL);
    }

    // Tab bar
    const char *tabs[] = {"BUY", "SELL", "INV", "CRAFT"};
    int tabW = pw / 4;
    for (int t = 0; t < 4; t++) {
        int tx = px + t * tabW;
        bool active = ((int)G.market.tab == t);
        Color tbg = active ? (Color){28, 42, 82, 255} : (Color){14, 18, 36, 255};
        Color tfg = active ? PAL_GOLD : PAL_TEXT_DIM;
        DrawRectangle(tx, py + 32, tabW, 15, tbg);
        // Active tab underline
        if (active) DrawRectangle(tx + 2, py + 45, tabW - 4, 2, PAL_GOLD);
        int tlw = TxtW(tabs[t], 8);
        Txt(tabs[t], tx + tabW/2 - tlw/2, py + 35, 8, tfg);
        // Tab click
        if (m.x >= tx && m.x < tx + tabW && m.y >= py + 32 && m.y < py + 47 && click)
            G.market.tab = (MarketTab)t;
    }
    // Tab separator line
    DrawRectangle(px, py + 47, pw, 1, PAL_STONE);

    int listY = py + 52;
    int listBottom = py + ph - 58;

    // ── BUY / SELL tabs ────────────────────────────────────
    if (G.market.tab == MARKET_TAB_BUY || G.market.tab == MARKET_TAB_SELL) {
        bool isBuy = (G.market.tab == MARKET_TAB_BUY);

        for (int g = 0; g < GOOD_COUNT; g++) {
            int gy = listY + g * 18;
            if (gy + 16 > listBottom) break;

            int price = isBuy ? EconomyGetBuyPrice(nodeId, (GoodType)g)
                              : EconomyGetSellPrice(nodeId, (GoodType)g);
            int stock = isBuy ? n->stock[g] : G.player.bag[g];

            // Row hover highlight
            bool hov = BtnHit(px + 3, gy, pw - 6, 16, m);
            if (hov) DrawRectangle(px + 3, gy, pw - 6, 16, (Color){28, 35, 62, 180});

            DrawGoodIcon(px + 6, gy + 4, (GoodType)g);

            // Good name
            Color nameCol = stock > 0 ? PAL_TEXT : PAL_TEXT_DIM;
            Txt(TxtFit(GOOD_NAMES[g], 8, 52), px + 17, gy + 4, 8, nameCol);

            // Investment discount tag
            if (n->investLevel[g] > 0 && isBuy) {
                char tag[8];
                snprintf(tag, sizeof(tag), "-%d%%",
                         (int)(EconomyGetInvestDiscount(nodeId, (GoodType)g) * 100));
                Txt(tag, px + 70, gy + 4, 8, PAL_TEAL);
            }

            // Price
            char buf[12];
            snprintf(buf, sizeof(buf), "%dg", price);
            Txt(buf, px + 108, gy + 4, 8, PAL_GOLD);

            // Stock
            snprintf(buf, sizeof(buf), "x%d", stock);
            Color stockCol = stock <= 2 ? PAL_RED : (stock >= 8 ? PAL_GREEN : PAL_TEXT_DIM);
            Txt(buf, px + 148, gy + 4, 8, stockCol);

            // Action button — BUY or SELL
            if (stock > 0) {
                bool canDo = isBuy ? (G.player.gold >= price && PlayerCanCarry(1))
                                   : (G.player.bag[g] > 0);
                if (canDo) {
                    const char *act = isBuy ? "BUY" : "SELL";
                    Color actBg = isBuy ? (Color){16, 36, 16, 255}
                                        : (Color){36, 16, 16, 255};
                    Color actFg = isBuy ? PAL_GREEN : PAL_RED;
                    if (DrawBtn(px + pw - 38, gy + 1, 36, 14, act, actBg, actFg, m, click)) {
                        G.market.tradeActive = true;
                        G.market.isBuying = isBuy;
                        G.market.tradeGood = (GoodType)g;
                        G.market.tradeQty = 1;
                        CardsDrawHand();
                        G.scene = SCENE_CARDS;
                    }
                }
            }
        }
    }

    // ── INVEST tab ─────────────────────────────────────────
    if (G.market.tab == MARKET_TAB_INVEST) {
        for (int g = 0; g < GOOD_COUNT; g++) {
            int gy = listY + g * 20;
            if (gy + 18 > listBottom) break;

            int level = n->investLevel[g];
            int cost  = EconomyGetInvestCost(nodeId, (GoodType)g);
            float disc = EconomyGetInvestDiscount(nodeId, (GoodType)g);

            DrawGoodIcon(px + 6, gy + 5, (GoodType)g);
            Txt(TxtFit(GOOD_NAMES[g], 8, 48), px + 17, gy + 4, 8, PAL_TEXT);

            // Investment pip indicators
            for (int p = 0; p < MAX_INVEST_LEVEL; p++) {
                Color pip = (p < level) ? PAL_TEAL : (Color){20, 26, 48, 255};
                Color pipBdr = (p < level) ? (Color){0, 160, 140, 255} : PAL_STONE;
                DrawRectangleRounded((Rectangle){(float)(px + 70 + p * 10), (float)(gy + 5),
                                                  8, 8}, 0.4f, 4, pip);
                DrawRectangleRounded((Rectangle){(float)(px + 70 + p * 10 - 1), (float)(gy + 4),
                                                  10, 10}, 0.4f, 4,
                                    (Color){pipBdr.r, pipBdr.g, pipBdr.b, 120});
            }

            if (level > 0) {
                char buf[10];
                snprintf(buf, sizeof(buf), "-%.0f%%", disc * 100);
                Txt(buf, px + 104, gy + 4, 8, PAL_TEAL);
            }

            if (cost >= 0) {
                char buf[14];
                snprintf(buf, sizeof(buf), "%dg", cost);
                Color costCol = G.player.gold >= cost ? PAL_TEXT : PAL_RED;
                Txt(buf, px + 134, gy + 4, 8, costCol);
                if (G.player.gold >= cost) {
                    if (DrawBtn(px + pw - 36, gy + 2, 34, 14, "INV",
                                (Color){14, 30, 30, 255}, PAL_TEAL, m, click))
                        EconomyInvest(nodeId, (GoodType)g);
                }
            } else {
                Txt("MAX", px + 134, gy + 4, 8, PAL_GOLD);
            }
        }
    }

    // ── CRAFT tab ──────────────────────────────────────────
    if (G.market.tab == MARKET_TAB_MAKE) {
        int row = 0;
        for (int r = 0; r < RECIPE_COUNT; r++) {
            const Recipe *rec = &RECIPES[r];
            if (n->type != rec->requiredNode) continue;

            int gy = listY + row * 34;
            char buf[32];

            // Recipe row background
            DrawRectangleRounded((Rectangle){(float)(px+4), (float)gy,
                                             (float)(pw-8), 30.0f},
                                 0.15f, 4, (Color){16, 22, 44, 180});

            DrawGoodIcon(px + 8, gy + 6, rec->input);
            snprintf(buf, sizeof(buf), "x%d", rec->inputQty);
            Txt(buf, px + 18, gy + 6, 8, PAL_TEXT);
            Txt("->", px + 36, gy + 6, 8, PAL_TEXT_DIM);
            DrawGoodIcon(px + 52, gy + 6, rec->output);
            Txt(TxtFit(GOOD_NAMES[rec->output], 8, 58), px + 63, gy + 6, 8, PAL_GOLD);

            snprintf(buf, sizeof(buf), "Have: %d", G.player.bag[rec->input]);
            Txt(buf, px + 8, gy + 18, 8, PAL_TEXT_DIM);

            int invLvl = n->investLevel[rec->output];
            Txt(invLvl > 0 ? "Ready" : "Need INV",
                px + 80, gy + 18, 8, invLvl > 0 ? PAL_TEAL : PAL_RED);

            if (EconomyCanProcess(nodeId, r)) {
                if (DrawBtn(px + pw - 46, gy + 7, 42, 15, "CRAFT",
                            (Color){14, 30, 30, 255}, PAL_TEAL, m, click)) {
                    EconomyProcessGood(r);
                    ToastShow("Crafted!", TOAST_SUCCESS, 1.5f);
                }
            }
            row++;
        }
        if (row == 0) {
            Txt("No recipes available", px + 8, listY + 10, 8, PAL_TEXT_DIM);
            Txt("here.", px + 8, listY + 22, 8, PAL_TEXT_DIM);
        }
    }

    // ── Trader section ─────────────────────────────────────
    int trY = py + ph - 56;
    DrawRectangle(px + 4, trY, pw - 8, 1, PAL_STONE);
    Txt("TRADERS", px + 8, trY + 5, 8, PAL_AMBER);

    for (int t = 0; t < n->traderCount; t++) {
        Trader *tr = &n->traders[t];
        int ty = trY + 17 + t * 18;
        bool sel = (G.market.selectedTrader == t);
        bool hov = BtnHit(px + 3, ty, pw - 6, 15, m);

        if (sel)      DrawRectangle(px + 3, ty, pw - 6, 15, (Color){35, 28, 10, 200});
        else if (hov) DrawRectangle(px + 3, ty, pw - 6, 15, (Color){20, 26, 50, 200});

        Txt(TxtFit(tr->name, 8, 62), px + 8, ty + 3, 8,
            sel ? PAL_GOLD : PAL_TEXT);

        int barX = px + 76, barW = 46;
        DrawRectangleRounded((Rectangle){(float)barX, (float)(ty + 5), (float)barW, 5},
                             0.5f, 4, (Color){20, 26, 48, 255});
        float relFrac = tr->relationship / 100.0f;
        Color relc = tr->relationship >= 75 ? PAL_GREEN  :
                     tr->relationship >= 50 ? PAL_BLUE   :
                     tr->relationship >= 25 ? PAL_AMBER  : PAL_RED;
        if (relFrac > 0.01f)
            DrawRectangleRounded((Rectangle){(float)barX, (float)(ty + 5),
                                 (float)(int)(barW * relFrac), 5}, 0.5f, 4, relc);

        char buf[12];
        snprintf(buf, sizeof(buf), "+%.0f%%",
                 TraderGetSellBonus(tr->relationship) * 100);
        Txt(buf, px + 128, ty + 3, 8, relc);

        if (hov && click) G.market.selectedTrader = t;
    }

    // ── Shop button ────────────────────────────────────────
    if (!n->hasPlayerShop) {
        int shopCost = 300 + 200 * G.player.shopCount;
        char buf[32];
        snprintf(buf, sizeof(buf), "OPEN SHOP  %dg", shopCost);
        Color shopFg = G.player.gold >= shopCost ? PAL_GOLD : PAL_TEXT_DIM;
        if (G.player.gold >= shopCost) {
            if (DrawBtn(px + 4, py + ph - 16, pw - 8, 14, buf,
                        (Color){28, 22, 8, 255}, shopFg, m, click)) {
                G.player.gold -= shopCost;
                n->hasPlayerShop = true;
                G.player.shopCount++;
                ToastShow("Shop opened!", TOAST_SUCCESS, 2.0f);
                if (G.player.shopCount == 1) {
                    CinematicStart(0);
                    G.scene = SCENE_CINEMATIC;
                }
            }
        } else {
            // Disabled shop button
            DrawRectangleRounded((Rectangle){(float)(px+4), (float)(py+ph-16),
                                             (float)(pw-8), 14}, 0.25f, 4,
                                 (Color){20, 18, 14, 180});
            int lw = TxtW(buf, 8);
            Txt(buf, px + pw/2 - lw/2, py + ph - 12, 8, shopFg);
        }
    }
}

// ═══════════════════════════════════════════════════════════
// CARD HAND
// ═══════════════════════════════════════════════════════════

void UIDrawCardHand(void) {
    if (G.scene != SCENE_CARDS) return;

    CardState *cs = &G.cards;
    int cardW = 62, cardH = 82;
    int gap = 6;
    int totalW = cs->handSize * (cardW + gap) - gap;
    int startX = RENDER_W / 2 - totalW / 2;
    int baseY = RENDER_H - cardH - 10;

    // Dim backdrop with vignette feel
    DrawRectangle(0, 0, RENDER_W, RENDER_H, (Color){0, 0, 0, 155});

    // Trade context banner
    {
        const char *action = G.market.isBuying ? "BUYING" : "SELLING";
        const char *goodName = GOOD_NAMES[G.market.tradeGood];
        int price = G.market.isBuying
            ? EconomyGetBuyPrice(G.market.nodeId, G.market.tradeGood)
            : EconomyGetSellPrice(G.market.nodeId, G.market.tradeGood);
        char info[64];
        snprintf(info, sizeof(info), "%s  %s  @  %dg", action, goodName, price);

        int iw = TxtW(info, 10);
        int bx = RENDER_W/2 - iw/2 - 10, bw = iw + 20;
        DrawRectangleRounded((Rectangle){(float)bx, 8, (float)bw, 18},
                             0.4f, 4, (Color){14, 18, 36, 230});
        Txt(info, RENDER_W/2 - iw/2, 12, 10,
            G.market.isBuying ? PAL_TEAL : PAL_GOLD);
    }

    // Instruction line
    const char *instr;
    if (cs->selectedCard >= 0 && cs->comboDetected && cs->showCombo)
        instr = "COMBO detected! Confirm or skip.";
    else if (cs->selectedCard >= 0)
        instr = "Pick 2nd card for combo, or confirm";
    else
        instr = "Select a card to play";
    TxtC(instr, 30, 8, PAL_TEXT_DIM);

    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;

    for (int i = 0; i < cs->handSize; i++) {
        CardType type = cs->hand[i].type;
        CardRarity rar = CardGetRarity(type);
        Color cc = CardGetColor(type);

        int cx = startX + i * (cardW + gap);
        int cy = baseY;

        bool hov = BtnHit(cx, cy - 12, cardW, cardH + 12, m);
        bool sel = (cs->selectedCard == i || cs->selectedCard2 == i);
        if (hov) cy -= 8;
        if (sel) cy -= 14;

        bool canPlay = CardCanPlay(type, G.market.nodeId, G.market.tradeGood);
        bool dim = !canPlay;

        // Dim unrelated cards when one is selected
        if (!dim && cs->selectedCard >= 0 && cs->selectedCard2 < 0 && !sel && !hov) {
            CardType selT = cs->hand[cs->selectedCard].type;
            bool canCombo = false;
            for (int c = 0; c < ComboCount(); c++) {
                const ComboDefinition *co = ComboGet(c);
                if ((co->cardA == selT && co->cardB == type) ||
                    (co->cardA == type && co->cardB == selT)) {
                    canCombo = true; break;
                }
            }
            if (!canCombo) dim = true;
        }

        // Card shadow
        DrawRectangleRounded((Rectangle){(float)(cx+2), (float)(cy+3), (float)cardW, (float)cardH},
                             0.12f, 4, (Color){0, 0, 0, 100});

        // Card body
        Color bg = dim ? (Color){16, 18, 28, 210} : (Color){14, 18, 36, 245};
        DrawRectangleRounded((Rectangle){(float)cx, (float)cy, (float)cardW, (float)cardH},
                             0.12f, 4, bg);

        // Card border
        Color bdr = sel ? PAL_GOLD : (dim ? (Color){38, 44, 62, 255} : cc);
        DrawRectangleRounded((Rectangle){(float)(cx-1), (float)(cy-1),
                                          (float)(cardW+2), (float)(cardH+2)},
                             0.12f, 4, (Color){bdr.r, bdr.g, bdr.b, dim ? 80 : 200});

        // Selected glow pulse
        if (sel) {
            unsigned char ga = (unsigned char)(80 + 60 * sinf(G.time * 5.0f));
            DrawRectangleRounded((Rectangle){(float)(cx-2), (float)(cy-2),
                                              (float)(cardW+4), (float)(cardH+4)},
                                 0.12f, 4, (Color){PAL_GOLD.r, PAL_GOLD.g, PAL_GOLD.b, ga});
        }

        // Rarity color strip at top
        Color stripCol = dim ? (Color){cc.r/3, cc.g/3, cc.b/3, 255} : cc;
        DrawRectangleRounded((Rectangle){(float)(cx+1), (float)(cy+1), (float)(cardW-2), 3},
                             0.5f, 2, stripCol);

        // Card name
        Color textCol = dim ? (Color){100, 105, 118, 255} : PAL_TEXT;
        Txt(TxtFit(CardGetName(type), 8, cardW - 6), cx + 3, cy + 8, 8, textCol);

        // Separator line
        DrawRectangle(cx + 3, cy + 19, cardW - 6, 1,
                      dim ? (Color){32, 36, 52, 255} : PAL_STONE);

        // Description
        Txt(TxtFit(CardGetDesc(type), 8, cardW - 6), cx + 3, cy + 22, 8,
            dim ? (Color){70, 74, 88, 255} : PAL_TEXT_DIM);

        // Effect stats
        const CardEffect *eff = CardGetEffect(type);
        int ey = cy + 38;
        if (eff->sellMod > 1.0f) {
            char buf[16];
            snprintf(buf, sizeof(buf), "+%.0f%% sell", (eff->sellMod - 1.0f) * 100);
            Txt(buf, cx + 3, ey, 8, dim ? (Color){40, 90, 50, 255} : PAL_GREEN);
            ey += 10;
        }
        if (eff->buyMod < 1.0f && eff->buyMod > 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "-%.0f%% buy", (1.0f - eff->buyMod) * 100);
            Txt(buf, cx + 3, ey, 8, dim ? (Color){30, 80, 90, 255} : PAL_TEAL);
            ey += 10;
        }
        if (eff->tradeQty > 1) {
            char buf[16];
            snprintf(buf, sizeof(buf), "x%d units", eff->tradeQty);
            Txt(buf, cx + 3, ey, 8, dim ? (Color){80, 70, 30, 255} : PAL_AMBER);
            ey += 10;
        }
        if (eff->isGamble) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%% odds", eff->gambleWinPct);
            Txt(buf, cx + 3, ey, 8, dim ? (Color){70, 40, 90, 255} : PAL_PURPLE);
            ey += 10;
        }
        if (eff->protectsPillage) {
            Txt("Shield", cx + 3, ey, 8,
                dim ? (Color){40, 60, 90, 255} : PAL_BLUE_LIGHT);
            ey += 10;
        }
        if (eff->repGain < 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%.0f rep", eff->repGain);
            Txt(buf, cx + 3, ey, 8, dim ? (Color){80, 40, 40, 255} : PAL_RED);
        }

        // Rarity label at bottom
        const char *rStr = (rar == RARITY_LEGENDARY) ? "LEGEND"
                         : (rar == RARITY_RARE)      ? "RARE"
                                                      : "COMMON";
        Txt(rStr, cx + 3, cy + cardH - 11, 8,
            dim ? (Color){50, 52, 62, 255} : (Color){cc.r, cc.g, cc.b, 180});

        if (hov && click && canPlay) CardsSelectCard(i);
    }

    // Confirm / Back buttons
    if (cs->selectedCard >= 0) {
        bool combo = cs->comboDetected && cs->comboConfirmed;
        const char *btnLbl = combo ? "COMBO TRADE" : "CONFIRM";
        Color bc = combo ? PAL_GOLD : PAL_GREEN;
        Color bbg = combo ? (Color){32, 28, 8, 255} : (Color){14, 32, 14, 255};

        if (DrawBtn(RENDER_W/2 - 44, baseY - 22, 84, 18, btnLbl, bbg, bc, m, click)) {
            float priceMod = 1.0f, repG = 0.0f, relG = 0.0f;
            int tradeQty = CardsGetTradeQty();

            if (combo)
                CardsApplyCombo(cs->comboIndex, G.market.nodeId, G.market.tradeGood,
                    G.market.isBuying, &priceMod, &repG, &relG);
            else
                CardsApplyEffect(G.market.nodeId, G.market.tradeGood,
                    G.market.isBuying, &priceMod, &repG, &relG);

            if (combo) AudioPlayCombo();

            if (G.market.isBuying) {
                int bp = (int)(EconomyGetBuyPrice(G.market.nodeId, G.market.tradeGood)
                               * priceMod + 0.5f);
                int maxCanBuy  = G.player.gold / (bp > 0 ? bp : 1);
                int maxStock   = G.nodes[G.market.nodeId].stock[G.market.tradeGood];
                int maxCarry   = G.player.bagCapacity - PlayerBagTotal();
                int actualQty  = tradeQty;
                if (actualQty > maxCanBuy)  actualQty = maxCanBuy;
                if (actualQty > maxStock)   actualQty = maxStock;
                if (actualQty > maxCarry)   actualQty = maxCarry;

                if (actualQty > 0) {
                    G.player.gold -= bp * actualQty;
                    G.player.bag[G.market.tradeGood] += actualQty;
                    G.nodes[G.market.nodeId].stock[G.market.tradeGood] -= actualQty;
                    G.player.buyCountPerGood[G.market.tradeGood] += actualQty;
                    AudioPlayTrade();
                    char buf[32];
                    snprintf(buf, sizeof(buf), "Bought %d for %dg!", actualQty, bp * actualQty);
                    ToastShow(buf, TOAST_SUCCESS, 1.5f);
                }
            } else {
                int sp = (int)(EconomyGetSellPrice(G.market.nodeId, G.market.tradeGood)
                               * priceMod + 0.5f);
                int maxCanSell = G.player.bag[G.market.tradeGood];
                int actualQty  = tradeQty;
                if (actualQty > maxCanSell) actualQty = maxCanSell;

                if (actualQty > 0) {
                    int total = sp * actualQty;
                    G.player.gold += total;
                    G.player.bag[G.market.tradeGood] -= actualQty;
                    G.player.sellCountPerGood[G.market.tradeGood] += actualQty;
                    G.player.totalTrades += actualQty;
                    G.player.goodsTraded[G.market.tradeGood] = true;
                    PlayerAddReputation((1.5f + repG) * actualQty);
                    PlayerUpdateClass();
                    if (G.market.selectedTrader >= 0) {
                        Trader *tr = &G.nodes[G.market.nodeId]
                                          .traders[G.market.selectedTrader];
                        TraderAddRelationship(tr,
                            (3.0f + relG) * REP_GROWTH_MULT[PlayerGetRepTier()]);
                    }
                    AudioPlayTrade();
                    char buf[32];
                    snprintf(buf, sizeof(buf), "Sold %d for %dg!", actualQty, total);
                    ToastShow(buf, TOAST_SUCCESS, 1.5f);
                }
            }
            CardsResetSelection();
            G.market.tradeActive = false;
            G.scene = SCENE_MARKET;
            EasterEggsCheck();
        }
    }

    // Back button
    {
        int bx = cs->selectedCard >= 0 ? RENDER_W/2 + 44 : RENDER_W/2 - 28;
        if (DrawBtn(bx, baseY - 22, 54, 18, "BACK",
                    (Color){28, 14, 14, 255}, PAL_RED, m, click)) {
            CardsResetSelection();
            G.market.tradeActive = false;
            G.scene = SCENE_MARKET;
        }
    }
}

// ═══════════════════════════════════════════════════════════
// COMBO BANNER
// ═══════════════════════════════════════════════════════════

void UIDrawComboBanner(void) {
    CardState *cs = &G.cards;
    if (!cs->showCombo || !cs->comboDetected) return;
    const ComboDefinition *combo = ComboGet(cs->comboIndex);
    if (!combo) return;

    float t = cs->comboBannerTimer;
    float sc = (t < 0.25f) ? t / 0.25f : 1.0f;
    float al = sc;

    int bw = (int)(210 * sc), bh = (int)(48 * sc);
    int bx = RENDER_W/2 - bw/2;
    int by = RENDER_H/2 - 110;

    // Outer glow
    float gp = 0.65f + 0.35f * sinf(t * 6.0f);
    DrawRectangleRounded((Rectangle){(float)(bx-4),(float)(by-4),(float)(bw+8),(float)(bh+8)},
                         0.25f, 4,
                         (Color){255, 200, 50, (unsigned char)(50 * gp * al)});
    // Panel
    DrawRectangleRounded((Rectangle){(float)(bx-1),(float)(by-1),(float)(bw+2),(float)(bh+2)},
                         0.25f, 4,
                         (Color){PAL_GOLD.r, PAL_GOLD.g, PAL_GOLD.b, (unsigned char)(200 * al)});
    DrawRectangleRounded((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},
                         0.25f, 4,
                         (Color){16, 12, 28, (unsigned char)(245 * al)});

    int nw = TxtW(combo->name, 10);
    Txt(combo->name, RENDER_W/2 - nw/2, by + 7, 10,
        (Color){PAL_GOLD.r, PAL_GOLD.g, PAL_GOLD.b, (unsigned char)(255 * al)});
    int dw = TxtW(combo->desc, 8);
    Txt(combo->desc, RENDER_W/2 - dw/2, by + 22, 8,
        (Color){PAL_TEXT.r, PAL_TEXT.g, PAL_TEXT.b, (unsigned char)(255 * al)});

    Vector2 mv = G.mouseWorld;
    bool clk = G.mousePressed;
    if (DrawBtn(RENDER_W/2 - 44, by + bh + 5, 40, 14, "USE",
                (Color){14, 32, 14, 255}, PAL_GREEN, mv, clk)) {
        cs->comboConfirmed = true;
        cs->showCombo = false;
    }
    if (DrawBtn(RENDER_W/2 + 4, by + bh + 5, 40, 14, "SKIP",
                (Color){28, 14, 14, 255}, PAL_RED, mv, clk)) {
        cs->comboDetected = false;
        cs->comboConfirmed = false;
        cs->showCombo = false;
        cs->selectedCard2 = -1;
    }
}

// ═══════════════════════════════════════════════════════════
// ROUTE BUILDER
// ═══════════════════════════════════════════════════════════

void UIDrawRouteBuilder(void) {
    if (!G.routeBuilder.active) return;

    // Bottom instruction bar
    int by = RENDER_H - 46;
    DrawRectangle(0, by, RENDER_W, 18, (Color){8, 12, 22, 225});
    DrawRectangle(0, by, RENDER_W, 1, PAL_STONE);

    char chain[256] = "";
    for (int i = 0; i < G.routeBuilder.nodeCount; i++) {
        if (i > 0) strcat(chain, " > ");
        strcat(chain, G.nodes[G.routeBuilder.nodes[i]].name);
    }
    Txt(TxtFit(chain, 8, RENDER_W - 170), 6, by + 4, 8,
        G.routeBuilder.nodeCount > 0 ? PAL_TEXT : PAL_TEXT_DIM);

    if (G.routeBuilder.isProductionLine) {
        Txt("PROD LINE!", RENDER_W - 88, by + 4, 8, PAL_TEAL);
    }

    Vector2 m = G.mouseWorld;
    bool click = G.mousePressed;

    if (G.routeBuilder.nodeCount >= 2) {
        if (DrawBtn(RENDER_W - 58, by - 16, 54, 13, "CONFIRM",
                    (Color){14, 30, 14, 255}, PAL_GREEN, m, click)) {
            if (G.customRouteCount < MAX_CUSTOM_ROUTES) {
                CustomRoute *cr = &G.customRoutes[G.customRouteCount++];
                memcpy(cr->nodes, G.routeBuilder.nodes,
                       G.routeBuilder.nodeCount * sizeof(int));
                cr->nodeCount = G.routeBuilder.nodeCount;
                cr->isProductionLine = G.routeBuilder.isProductionLine;
                cr->runnerProgress = 0.0f;
                cr->passiveIncome = 5.0f + G.routeBuilder.nodeCount * 3.0f;
                Color rcols[] = {PAL_BLUE_LIGHT, PAL_GREEN, PAL_PURPLE,
                                 PAL_TEAL, PAL_AMBER, PAL_RED_BRIGHT};
                cr->color = rcols[G.customRouteCount % 6];
                G.player.routeCount++;
                ToastShow("Route created!", TOAST_SUCCESS, 2.0f);
            }
            G.routeBuilder.active = false;
            G.routeBuilder.nodeCount = 0;
            G.scene = SCENE_MAP;
        }
    }

    if (DrawBtn(RENDER_W - 116, by - 16, 54, 13, "CANCEL",
                (Color){28, 14, 14, 255}, PAL_RED, m, click)) {
        G.routeBuilder.active = false;
        G.routeBuilder.nodeCount = 0;
        G.scene = SCENE_MAP;
    }

    // Node selection indicators
    for (int i = 0; i < G.nodeCount; i++)
        DrawCircleLines((int)G.nodes[i].pos.x, (int)G.nodes[i].pos.y, 14,
                        (Color){255, 255, 255, 35});

    // Route preview line (dashed)
    for (int i = 0; i < G.routeBuilder.nodeCount - 1; i++) {
        Vector2 a = G.nodes[G.routeBuilder.nodes[i]].pos;
        Vector2 b = G.nodes[G.routeBuilder.nodes[i+1]].pos;
        for (int s = 0; s < 14; s += 2) {
            float t0 = (float)s / 14, t1 = (float)(s + 1) / 14;
            DrawLine((int)(a.x + (b.x-a.x)*t0), (int)(a.y + (b.y-a.y)*t0),
                     (int)(a.x + (b.x-a.x)*t1), (int)(a.y + (b.y-a.y)*t1),
                     PAL_GOLD);
        }
    }
}

// ═══════════════════════════════════════════════════════════
// JOURNAL
// ═══════════════════════════════════════════════════════════

void UIDrawJournal(void) {
    if (G.scene != SCENE_JOURNAL) return;

    int pw = 290, ph = 278;
    int px = RENDER_W/2 - pw/2, py = 22;

    DrawPanel(px, py, pw, ph, PAL_PANEL_BG, PAL_STONE);

    // Header
    DrawRectangleRounded((Rectangle){(float)px, (float)py, (float)pw, 24.0f},
                         0.1f, 4, (Color){18, 26, 55, 255});
    int hw = TxtW("JOURNAL", 10);
    Txt("JOURNAL", px + pw/2 - hw/2, py + 6, 10, PAL_GOLD);
    Txt("[ESC]", px + pw - 42, py + 8, 8, PAL_TEXT_DIM);
    DrawRectangle(px + 6, py + 26, pw - 12, 1, PAL_STONE);

    int ly = py + 32;
    char buf[80];
    int lx = px + 10;

    // Stats row 1
    snprintf(buf, sizeof(buf), "Gold: %dg", G.player.gold);
    Txt(buf, lx, ly, 8, PAL_GOLD); ly += 12;

    snprintf(buf, sizeof(buf), "Day %d  |  %s", G.player.day,
             CLASS_NAMES[G.player.mclass]);
    Txt(buf, lx, ly, 8, PAL_TEXT); ly += 12;

    snprintf(buf, sizeof(buf), "Trades: %d  Shops: %d  Routes: %d",
             G.player.totalTrades, G.player.shopCount, G.player.routeCount);
    Txt(buf, lx, ly, 8, PAL_TEXT_DIM); ly += 16;

    DrawRectangle(px + 6, ly, pw - 12, 1, PAL_STONE);
    ly += 6;

    // Active price events
    if (G.priceEventCount > 0) {
        Txt("MARKET EVENTS", lx, ly, 8, PAL_AMBER); ly += 12;
        for (int e = 0; e < G.priceEventCount; e++) {
            PriceEvent *ev = &G.priceEvents[e];
            snprintf(buf, sizeof(buf), "  %s  (%dd)", ev->desc, ev->daysLeft);
            Txt(TxtFit(buf, 8, pw - 20), lx, ly, 8, PAL_TEXT_DIM); ly += 10;
        }
        ly += 4;
        DrawRectangle(px + 6, ly, pw - 12, 1, PAL_STONE);
        ly += 6;
    }

    // Sales by good
    bool hasSales = false;
    for (int g = 0; g < GOOD_COUNT; g++)
        if (G.player.sellCountPerGood[g] > 0) { hasSales = true; break; }

    if (hasSales) {
        Txt("SALES", lx, ly, 8, PAL_AMBER); ly += 12;
        for (int g = 0; g < GOOD_COUNT; g++) {
            if (G.player.sellCountPerGood[g] > 0 && ly < py + ph - 40) {
                // Row with color dot
                DrawCircle(lx + 3, ly + 5, 3, GOOD_COLORS[g]);
                snprintf(buf, sizeof(buf), "  %s: %d sold",
                         GOOD_NAMES[g], G.player.sellCountPerGood[g]);
                Txt(buf, lx, ly, 8, PAL_TEXT_DIM); ly += 10;
            }
        }
        ly += 4;
    }

    // Easter eggs discovered
    if (ly < py + ph - 28) {
        bool hasEgg = false;
        for (int e = 0; e < MAX_EASTER_EGGS; e++)
            if (G.eggs[e].discovered) { hasEgg = true; break; }

        if (hasEgg) {
            DrawRectangle(px + 6, ly, pw - 12, 1, PAL_STONE);
            ly += 6;
            Txt("DISCOVERIES", lx, ly, 8, PAL_PURPLE); ly += 12;
            for (int e = 0; e < MAX_EASTER_EGGS; e++) {
                if (G.eggs[e].discovered && ly < py + ph - 16) {
                    Txt(G.eggs[e].name, lx + 4, ly, 8, PAL_GOLD); ly += 10;
                }
            }
        }
    }
}

// ═══════════════════════════════════════════════════════════
// GAME MANUAL
// ═══════════════════════════════════════════════════════════

static void UIDrawManual(void) {
    if (G.scene != SCENE_MANUAL) return;

    int pw = 420, ph = 304;
    int px = RENDER_W/2 - pw/2, py = 16;

    DrawPanel(px, py, pw, ph, PAL_PANEL_BG, PAL_STONE);

    // Header
    DrawRectangleRounded((Rectangle){(float)px, (float)py, (float)pw, 24.0f},
                         0.1f, 4, (Color){18, 26, 55, 255});
    const char *ttl = "MERCHANT'S MANUAL";
    Txt(ttl, px + pw/2 - TxtW(ttl, 10)/2, py + 6, 10, PAL_GOLD);
    Txt("[ESC]", px + pw - 42, py + 8, 8, PAL_TEXT_DIM);
    DrawRectangle(px + 8, py + 26, pw - 16, 1, PAL_STONE);

    // Scrollable content
    int ly = py + 30 - G.manualScroll;
    int lx = px + 14;
    int rEdge = px + pw - 14;
    (void)rEdge;

    #define ML(text, col) \
        if (ly > py + 26 && ly < py + ph - 12) Txt(text, lx, ly, 8, col); ly += 11;
    #define MH(text) \
        if (ly > py + 26 && ly < py + ph - 12) { \
            DrawRectangle(lx, ly, pw - 28, 1, PAL_STONE); ly += 4; \
            Txt(text, lx, ly, 9, PAL_GOLD); \
        } ly += 14;
    #define MSP ly += 5;

    MH("GOAL")
    ML("Buy goods cheap, sell them expensive.", PAL_TEXT)
    ML("Build your empire from Peddler to King.", PAL_TEXT)
    MSP

    MH("TRADING")
    ML("Click a map node to travel there.", PAL_TEXT)
    ML("Click your node or press [E] to open", PAL_TEXT)
    ML("the market. Castles pay the most.", PAL_TEXT)
    MSP

    MH("ECONOMY")
    ML("Farms:     cheap Grain & Spices", PAL_GREEN)
    ML("Mines:     cheap Steel", PAL_GREEN)
    ML("Ports:     cheap Silk, Spices & Artifacts", PAL_GREEN)
    ML("Castles:   top prices for everything", PAL_GOLD)
    ML("Mills:     Grain x2 -> Flour (needs INV)", PAL_TEAL)
    ML("Workshops: Steel/Silk -> Weapons/Cloth", PAL_TEAL)
    MSP
    ML("Prices shift from events. Low stock = higher", PAL_AMBER)
    ML("prices. Watch the event indicator!", PAL_AMBER)
    MSP

    MH("CARDS")
    ML("Each trade draws a hand of cards.", PAL_TEXT)
    ML("  COMMON:    reliable anywhere", PAL_WHITE)
    ML("  RARE:      powerful in right context", PAL_BLUE_LIGHT)
    ML("  LEGENDARY: game-changers with trade-offs", PAL_GOLD)
    MSP
    ML("Select two cards to trigger a COMBO.", PAL_TEXT)
    MSP

    MH("INVESTMENT")
    ML("Invest at nodes for buy discounts (up to", PAL_TEXT)
    ML("-36%). Unlocks crafting at Mills/Workshops.", PAL_TEXT)
    MSP

    MH("ROUTES")
    ML("Build supply chains between nodes.", PAL_TEXT)
    ML("Longer routes earn passive gold per travel.", PAL_TEXT)
    ML("Producer->Processor->Seller = 1.5x income!", PAL_TEAL)
    MSP

    MH("TRADERS & REPUTATION")
    ML("Build trader relationships for sell bonuses.", PAL_TEXT)
    ML("Higher reputation = better prices everywhere.", PAL_TEXT)
    MSP

    MH("PILLAGE")
    ML("Dangerous routes risk bandit encounters.", PAL_TEXT)
    ML("Fight / Pay toll / Flee / Call Ally.", PAL_TEXT)
    ML("Caravan Guard card grants immunity!", PAL_BLUE_LIGHT)
    MSP

    MH("SHORTCUTS")
    ML("[E] Market  [J] Journal  [S] Social", PAL_TEXT_DIM)
    ML("[Tab] Cycle tabs  [ESC] Close  [F11] Full", PAL_TEXT_DIM)

    #undef ML
    #undef MH
    #undef MSP

    // Scroll hint arrows
    if (G.manualScroll > 0)
        TxtC("^ scroll up ^", py + 28, 8, PAL_TEXT_DIM);
    int maxScroll = 310;
    if (G.manualScroll < maxScroll)
        TxtC("v scroll down v", py + ph - 12, 8, PAL_TEXT_DIM);

    // Mouse wheel scroll
    float wheel = GetMouseWheelMove();
    if (wheel != 0) {
        G.manualScroll -= (int)(wheel * 20);
        if (G.manualScroll < 0) G.manualScroll = 0;
        if (G.manualScroll > maxScroll) G.manualScroll = maxScroll;
    }
}

// ═══════════════════════════════════════════════════════════
// INTERACTION HANDLERS
// ═══════════════════════════════════════════════════════════

void UIHandleMapClick(Vector2 worldPos) {
    if (G.player.isTravelling) return;
    int clicked = MapGetNodeAt(worldPos);
    if (clicked < 0) return;

    if (clicked == G.player.currentNode) {
        G.market.open = true;
        G.market.nodeId = clicked;
        G.market.tab = MARKET_TAB_BUY;
        G.market.selectedGood = -1;
        G.market.tradeActive = false;
        G.scene = SCENE_MARKET;
    } else if (MapNodesConnected(G.player.currentNode, clicked)) {
        if (G.player.pillageImmuneTurns <= 0) {
            int ri = MapGetRoute(G.player.currentNode, clicked);
            if (ri >= 0 && G.routes[ri].danger >= 3) {
                float chance = PillageCalcChance(G.player.currentNode, clicked);
                if ((float)(rand() % 100) / 100.0f < chance) {
                    PillageTrigger(G.player.currentNode, clicked);
                    G.scene = SCENE_PILLAGE;
                    AudioPlayPillage();
                    G.player.targetNode = clicked;
                    return;
                }
            }
        }
        PlayerStartTravel(clicked);
        for (int i = 0; i < G.ghostCount; i++) {
            if (G.ghosts[i].atWar && G.ghosts[i].warTravelsLeft > 0)
                G.ghosts[i].warTravelsLeft--;
        }
    } else {
        ToastShow("Not connected!", TOAST_WARNING, 1.5f);
    }
}

void UIHandleRouteBuilderClick(Vector2 worldPos) {
    int clicked = MapGetNodeAt(worldPos);
    if (clicked < 0) return;
    RouteBuilderState *rb = &G.routeBuilder;

    if (rb->nodeCount == 0) {
        rb->nodes[rb->nodeCount++] = clicked;
    } else {
        int last = rb->nodes[rb->nodeCount - 1];
        if (clicked == last) return;
        if (!MapNodesConnected(last, clicked)) {
            ToastShow("Not adjacent!", TOAST_WARNING, 1.5f);
            return;
        }
        if (rb->nodeCount >= MAX_ROUTE_NODES) {
            ToastShow("Route full!", TOAST_WARNING, 1.5f);
            return;
        }
        rb->nodes[rb->nodeCount++] = clicked;

        rb->isProductionLine = false;
        if (rb->nodeCount >= 3) {
            for (int i = 0; i < rb->nodeCount - 2; i++) {
                NodeType t0 = G.nodes[rb->nodes[i]].type;
                NodeType t1 = G.nodes[rb->nodes[i+1]].type;
                NodeType t2 = G.nodes[rb->nodes[i+2]].type;
                if ((t0 == NODE_FARM || t0 == NODE_MINE || t0 == NODE_PORT) &&
                    (t1 == NODE_MILL || t1 == NODE_WORKSHOP) &&
                    (t2 == NODE_CASTLE || t2 == NODE_VILLAGE)) {
                    rb->isProductionLine = true;
                    break;
                }
            }
        }
    }
}

void UIHandlePillageClick(Vector2 pos) {
    PillageState *ps = &G.pillage;
    if (!ps->active) return;
    if (ps->resolved) {
        ps->active = false;
        if (G.player.targetNode >= 0) PlayerStartTravel(G.player.targetNode);
        G.scene = SCENE_MAP;
        return;
    }
    // Card positions match PillageDraw layout
    int cardW = 120, cardH = 100, gap = 10;
    int totalW = 4 * cardW + 3 * gap;
    int startX = RENDER_W/2 - totalW/2;
    for (int i = 0; i < 4; i++) {
        int cx = startX + i * (cardW + gap), cy = 60;
        if (pos.x >= cx && pos.x < cx + cardW && pos.y >= cy && pos.y < cy + cardH) {
            if (i == 3 && !ps->allyAvailable) continue;
            PillageResolve((PillageResponse)i);
            break;
        }
    }
}

void UIHandleSocialClick(Vector2 pos) {
    int px2 = RENDER_W/2 - 120, py2 = 40;
    for (int i = 0; i < G.ghostCount; i++) {
        if (G.ghosts[i].atWar) continue;
        int gy = py2 + 28 + i * 68;
        if (pos.x >= px2 + 140 && pos.x < px2 + 220 &&
            pos.y >= gy + 38 && pos.y < gy + 54) {
            SocialDeclareWar(i);
            break;
        }
    }
}

// Stubs kept for ABI compatibility
void UIHandleMapClick2(Vector2 sp)    { (void)sp; }
void UIHandleMarketClick(Vector2 sp)  { (void)sp; }
void UIHandleCardClick(Vector2 sp)    { (void)sp; }

// ═══════════════════════════════════════════════════════════
// MASTER DRAW
// ═══════════════════════════════════════════════════════════

void UIDraw(void) {
    UIDrawTopBar();
    UIDrawHUD();
    UIDrawNodeTooltip();

    if (G.scene == SCENE_MARKET || G.market.open) UIDrawMarketPanel();
    if (G.scene == SCENE_CARDS)     UIDrawCardHand();
    if (G.cards.showCombo)          UIDrawComboBanner();
    if (G.routeBuilder.active)      UIDrawRouteBuilder();
    if (G.scene == SCENE_JOURNAL)   UIDrawJournal();
    if (G.scene == SCENE_SOCIAL)    SocialDraw();
    if (G.scene == SCENE_MANUAL)    UIDrawManual();
}
