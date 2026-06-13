#include "economy.h"
#include "player.h"
#include "events.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ═══════════════════════════════════════════════════════════
// SUPPLY/DEMAND PROFILES
// ═══════════════════════════════════════════════════════════
//
// The economy is built on asymmetric supply/demand:
//   - Producers (Farm, Mine, Port) have HIGH supply of their
//     goods → low buy prices. They NEED other goods → high demand.
//   - Consumers (Castle, Village) have HIGH demand → sell for
//     more. They don't produce much.
//   - Processors (Mill, Workshop) transform cheap raw goods
//     into expensive processed ones.
//
// The wider the spread, the more profitable the route.
// Players must learn which routes yield the best margins.

static void SetNodeEconomy(MapNode *n) {
    for (int i = 0; i < GOOD_COUNT; i++) {
        n->supply[i] = 1.0f;
        n->demand[i] = 1.0f;
        n->maxStock[i] = 5;
        n->restockTimer[i] = 0;
    }

    switch (n->type) {
        case NODE_CASTLE:
            // Castles: rich consumers. HIGH demand for everything.
            // Especially food, weapons, and luxury goods.
            n->demand[GOOD_GRAIN]     = 1.8f;
            n->demand[GOOD_SPICES]    = 1.6f;
            n->demand[GOOD_POTIONS]   = 1.5f;
            n->demand[GOOD_FLOUR]     = 2.2f;  // nobles love bread
            n->demand[GOOD_WEAPONS]   = 2.0f;  // armies need arms
            n->demand[GOOD_CLOTH]     = 1.8f;  // courtly fashion
            n->demand[GOOD_SILK]      = 1.3f;
            n->supply[GOOD_ARTIFACTS] = 1.4f;  // some artifacts available
            // Large stocks — wealthy
            for (int i = 0; i < GOOD_COUNT; i++) n->maxStock[i] = 6;
            n->maxStock[GOOD_ARTIFACTS] = 3;
            break;

        case NODE_VILLAGE:
            // Villages: moderate, general-purpose. Good for common goods.
            n->demand[GOOD_STEEL]   = 1.5f;
            n->demand[GOOD_POTIONS] = 1.6f;
            n->demand[GOOD_CLOTH]   = 1.4f;
            n->supply[GOOD_GRAIN]   = 1.3f;
            n->supply[GOOD_SPICES]  = 1.2f;
            for (int i = 0; i < GOOD_COUNT; i++) n->maxStock[i] = 5;
            break;

        case NODE_FARM:
            // Farms: MASSIVE grain/spice production. Cheap to buy here.
            n->supply[GOOD_GRAIN]  = 2.8f;   // very cheap grain
            n->supply[GOOD_SPICES] = 2.0f;   // cheap spices
            n->demand[GOOD_STEEL]  = 1.7f;   // need tools
            n->demand[GOOD_POTIONS]= 1.6f;   // need medicine
            n->demand[GOOD_CLOTH]  = 1.5f;   // need clothes
            n->demand[GOOD_WEAPONS]= 1.4f;   // need protection
            n->maxStock[GOOD_GRAIN]  = 18;
            n->maxStock[GOOD_SPICES] = 12;
            break;

        case NODE_MINE:
            // Mines: MASSIVE steel production. Cheap steel.
            n->supply[GOOD_STEEL]    = 3.0f;  // very cheap steel
            n->demand[GOOD_GRAIN]    = 1.8f;  // miners need food
            n->demand[GOOD_POTIONS]  = 1.8f;  // dangerous work
            n->demand[GOOD_SPICES]   = 1.5f;
            n->demand[GOOD_FLOUR]    = 1.6f;
            n->maxStock[GOOD_STEEL]  = 20;
            break;

        case NODE_WORKSHOP:
            // Workshops: produce weapons/cloth from raw materials.
            // They BUY steel and silk (high demand), SELL weapons/cloth.
            n->supply[GOOD_WEAPONS] = 1.8f;
            n->supply[GOOD_CLOTH]   = 1.8f;
            n->demand[GOOD_STEEL]   = 2.0f;   // need raw steel
            n->demand[GOOD_SILK]    = 2.0f;   // need raw silk
            n->demand[GOOD_GRAIN]   = 1.3f;
            n->maxStock[GOOD_WEAPONS] = 8;
            n->maxStock[GOOD_CLOTH]   = 8;
            break;

        case NODE_MILL:
            // Mills: produce flour from grain.
            n->supply[GOOD_FLOUR]   = 2.0f;
            n->demand[GOOD_GRAIN]   = 2.2f;   // need raw grain
            n->demand[GOOD_STEEL]   = 1.3f;
            n->demand[GOOD_SPICES]  = 1.2f;
            n->maxStock[GOOD_FLOUR] = 12;
            break;

        case NODE_PORT:
            // Ports: exotic imports. Cheap silk, spices, artifacts.
            n->supply[GOOD_SILK]      = 2.6f;   // cheap silk
            n->supply[GOOD_SPICES]    = 2.2f;   // cheap spices
            n->supply[GOOD_ARTIFACTS] = 1.6f;   // some artifacts
            n->demand[GOOD_STEEL]     = 1.5f;
            n->demand[GOOD_GRAIN]     = 1.5f;
            n->demand[GOOD_WEAPONS]   = 1.6f;   // ship defense
            n->demand[GOOD_FLOUR]     = 1.4f;
            n->maxStock[GOOD_SILK]      = 15;
            n->maxStock[GOOD_SPICES]    = 12;
            n->maxStock[GOOD_ARTIFACTS] = 5;
            break;

        default:
            break;
    }

    // Initialize stock to ~70% of max (not full — creates initial scarcity)
    for (int i = 0; i < GOOD_COUNT; i++) {
        n->stock[i] = (n->maxStock[i] * 7) / 10;
        if (n->stock[i] < 1 && n->maxStock[i] > 0) n->stock[i] = 1;
    }
}

void EconomyInit(void) {
    for (int i = 0; i < G.nodeCount; i++) {
        SetNodeEconomy(&G.nodes[i]);
    }
    G.priceEventCount = 0;
}

// ═══════════════════════════════════════════════════════════
// PRICE CALCULATION
// ═══════════════════════════════════════════════════════════
//
// Buy:  base_price / supply × modifiers  (high supply = cheap)
// Sell: base_price × demand × modifiers  (high demand = expensive)
//
// The wide supply/demand spreads mean:
//   Grain at Farm:  8 / 2.8 = ~3g to buy
//   Grain at Castle: 8 × 1.8 = ~14g to sell
//   Margin: 11g per unit — a clear, profitable route.

// Scarcity bonus: when stock is low, prices go up
static float ScarcityMod(int stock, int maxStock) {
    if (maxStock <= 0) return 1.0f;
    float ratio = (float)stock / maxStock;
    if (ratio < 0.2f) return 1.3f;      // very scarce — 30% markup
    if (ratio < 0.5f) return 1.1f;      // somewhat scarce — 10% markup
    return 1.0f;
}

// Price events add temporary demand shifts
static float EventDemandMod(int nodeId, GoodType good) {
    float mod = 0.0f;
    for (int i = 0; i < G.priceEventCount; i++) {
        PriceEvent *ev = &G.priceEvents[i];
        if (ev->daysLeft <= 0) continue;
        if ((ev->nodeId == nodeId || ev->nodeId == -1) && ev->good == good) {
            mod += ev->demandShift;
        }
    }
    return mod;
}

int EconomyGetPublicPrice(int nodeId, GoodType good, bool isBuy) {
    MapNode *n = &G.nodes[nodeId];
    float base = (float)GOOD_BASE_PRICE[good];
    float price;

    float eventMod = EventDemandMod(nodeId, good);

    if (isBuy) {
        price = base / n->supply[good];
        price *= ScarcityMod(n->stock[good], n->maxStock[good]);
    } else {
        float effectiveDemand = n->demand[good] + eventMod;
        if (effectiveDemand < 0.5f) effectiveDemand = 0.5f;
        price = base * effectiveDemand;
    }

    // Mild day inflation (+0.1% per day, capped)
    float inflation = 1.0f + G.player.day * 0.001f;
    if (inflation > 1.5f) inflation = 1.5f;
    price *= inflation;

    int result = (int)(price + 0.5f);
    if (result < 1) result = 1;
    return result;
}

int EconomyGetBuyPrice(int nodeId, GoodType good) {
    int publicPrice = EconomyGetPublicPrice(nodeId, good, true);
    float price = (float)publicPrice;

    // Investment discount
    float investDiscount = EconomyGetInvestDiscount(nodeId, good);
    price *= (1.0f - investDiscount);

    // Trader relationship discount (buy)
    if (G.market.selectedTrader >= 0 && G.market.selectedTrader < G.nodes[nodeId].traderCount) {
        Trader *tr = &G.nodes[nodeId].traders[G.market.selectedTrader];
        if (tr->relationship >= 75) price *= 0.85f;
        else if (tr->relationship >= 50) price *= 0.90f;
        else if (tr->relationship >= 25) price *= 0.95f;
    }

    int result = (int)(price + 0.5f);
    if (result < 1) result = 1;
    return result;
}

int EconomyGetSellPrice(int nodeId, GoodType good) {
    int publicPrice = EconomyGetPublicPrice(nodeId, good, false);
    float price = (float)publicPrice;

    // Reputation sell bonus
    int repTier = PlayerGetRepTier();
    price *= (1.0f + REP_SELL_BONUS[repTier]);

    // Merchant class bonus (+25% for specialist goods)
    Player *p = &G.player;
    int classGood = CLASS_BONUS_GOOD[p->mclass];
    if (classGood == (int)good ||
        classGood == -3 ||
        (classGood == -2 && good >= BASE_GOOD_COUNT)) {
        price *= 1.25f;
    }

    // Trader relationship bonus (sell)
    if (G.market.selectedTrader >= 0 && G.market.selectedTrader < G.nodes[nodeId].traderCount) {
        Trader *tr = &G.nodes[nodeId].traders[G.market.selectedTrader];
        if (tr->relationship >= 100) price *= 1.30f;
        else if (tr->relationship >= 75) price *= 1.20f;
        else if (tr->relationship >= 50) price *= 1.12f;
        else if (tr->relationship >= 25) price *= 1.06f;
    }

    int result = (int)(price + 0.5f);
    if (result < 1) result = 1;
    return result;
}

// ═══════════════════════════════════════════════════════════
// INVESTMENT
// ═══════════════════════════════════════════════════════════

int EconomyGetInvestCost(int nodeId, GoodType good) {
    int level = G.nodes[nodeId].investLevel[good];
    if (level >= MAX_INVEST_LEVEL) return -1;
    int costs[] = {150, 400, 700};
    return costs[level];
}

float EconomyGetInvestDiscount(int nodeId, GoodType good) {
    int level = G.nodes[nodeId].investLevel[good];
    return level * 0.12f; // 12% per level, max 36%
}

void EconomyInvest(int nodeId, GoodType good) {
    MapNode *n = &G.nodes[nodeId];
    int cost = EconomyGetInvestCost(nodeId, good);
    if (cost < 0) return;
    if (G.player.gold < cost) return;

    G.player.gold -= cost;
    n->investLevel[good]++;
    G.player.totalInvestLevels++;

    // Investment increases max stock + adds immediate stock
    n->maxStock[good] += 3;
    n->stock[good] += 3;
}

// ═══════════════════════════════════════════════════════════
// PROCESSING
// ═══════════════════════════════════════════════════════════

bool EconomyCanProcess(int nodeId, int recipeIdx) {
    if (recipeIdx < 0 || recipeIdx >= RECIPE_COUNT) return false;
    const Recipe *r = &RECIPES[recipeIdx];

    if (G.nodes[nodeId].type != r->requiredNode) return false;
    if (G.nodes[nodeId].investLevel[r->output] < 1) return false;
    if (G.player.bag[r->input] < r->inputQty) return false;
    if (!PlayerCanCarry(1 - r->inputQty)) return false;

    return true;
}

void EconomyProcessGood(int recipeIdx) {
    const Recipe *r = &RECIPES[recipeIdx];
    G.player.bag[r->input] -= r->inputQty;
    G.player.bag[r->output] += 1;
}

// ═══════════════════════════════════════════════════════════
// BUY/SELL
// ═══════════════════════════════════════════════════════════

void EconomyBuyGood(int nodeId, GoodType good, int qty) {
    MapNode *n = &G.nodes[nodeId];
    if (n->stock[good] < qty) return;
    if (!PlayerCanCarry(qty)) return;

    int price = EconomyGetBuyPrice(nodeId, good) * qty;
    if (G.player.gold < price) return;

    G.player.gold -= price;
    G.player.bag[good] += qty;
    n->stock[good] -= qty;
    G.player.buyCountPerGood[good] += qty;
}

void EconomySellGood(int nodeId, GoodType good, int qty) {
    if (G.player.bag[good] < qty) return;

    int price = EconomyGetSellPrice(nodeId, good) * qty;
    G.player.gold += price;
    G.player.bag[good] -= qty;

    G.player.sellCountPerGood[good] += qty;
    G.player.totalTrades += qty;
    G.player.goodsTraded[good] = true;

    PlayerAddReputation(1.5f);

    if (G.market.selectedTrader >= 0 && G.market.selectedTrader < G.nodes[nodeId].traderCount) {
        Trader *tr = &G.nodes[nodeId].traders[G.market.selectedTrader];
        float repMult = REP_GROWTH_MULT[PlayerGetRepTier()];
        tr->relationship += 3.0f * repMult;
        if (tr->relationship > 100.0f) tr->relationship = 100.0f;
    }

    // Selling adds partial stock back (supply chain)
    G.nodes[nodeId].stock[good] += qty / 3;

    PlayerUpdateClass();
}

// ═══════════════════════════════════════════════════════════
// DYNAMIC ECONOMY — Price Events & Restocking
// ═══════════════════════════════════════════════════════════

// Called when player travels (once per day)
void EconomyDayTick(void) {
    // Tick down price events
    for (int i = G.priceEventCount - 1; i >= 0; i--) {
        G.priceEvents[i].daysLeft--;
        if (G.priceEvents[i].daysLeft <= 0) {
            // Remove expired event
            for (int j = i; j < G.priceEventCount - 1; j++)
                G.priceEvents[j] = G.priceEvents[j + 1];
            G.priceEventCount--;
        }
    }

    // Slow restock at ALL nodes (not just visited one)
    for (int n = 0; n < G.nodeCount; n++) {
        MapNode *node = &G.nodes[n];
        for (int g = 0; g < GOOD_COUNT; g++) {
            if (node->stock[g] < node->maxStock[g]) {
                node->restockTimer[g]++;
                // Restock every 2-3 days depending on supply
                int restockRate = (node->supply[g] > 1.5f) ? 1 : 2;
                if (node->restockTimer[g] >= restockRate) {
                    int add = 1 + (node->supply[g] > 2.0f ? 1 : 0);
                    node->stock[g] += add;
                    if (node->stock[g] > node->maxStock[g])
                        node->stock[g] = node->maxStock[g];
                    node->restockTimer[g] = 0;
                }
            }
        }
    }

    // Random price event (10% chance per day, max 3 active)
    if (G.priceEventCount < MAX_PRICE_EVENTS && (rand() % 100) < 10) {
        static const char *eventDescs[] = {
            "Famine! %s demand soars",
            "Surplus of %s floods in",
            "War drives %s prices up",
            "Festival boosts %s trade",
            "Shortage of %s reported",
        };

        int nodeId = rand() % G.nodeCount;
        GoodType good = (GoodType)(rand() % GOOD_COUNT);
        int eventType = rand() % 5;
        float shift;

        switch (eventType) {
            case 0: shift = 0.8f;  break;  // Famine — big demand spike
            case 1: shift = -0.4f; break;  // Surplus — demand drops
            case 2: shift = 0.6f;  break;  // War — demand up
            case 3: shift = 0.5f;  break;  // Festival — demand up
            case 4: shift = 0.7f;  break;  // Shortage — demand up
            default: shift = 0.5f; break;
        }

        PriceEvent *ev = &G.priceEvents[G.priceEventCount++];
        snprintf(ev->desc, sizeof(ev->desc), eventDescs[eventType], GOOD_NAMES[good]);
        ev->nodeId = nodeId;
        ev->good = good;
        ev->demandShift = shift;
        ev->daysLeft = 3 + rand() % 4; // lasts 3-6 days

        // Notify player
        char buf[80];
        snprintf(buf, sizeof(buf), "%s at %s!", ev->desc, G.nodes[nodeId].name);
        ToastShow(buf, TOAST_INFO, 3.0f);
    }
}
