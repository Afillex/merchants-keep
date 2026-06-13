#include "traders.h"
#include <stdlib.h>
#include <string.h>

static const char *TRADER_NAMES[] = {
    "Aldric", "Brenna", "Cedric", "Dagny", "Edmund",
    "Freya", "Godric", "Hilda", "Ivar", "Jorunn",
    "Kael", "Lyra", "Magnus", "Nessa", "Osric",
    "Petra", "Ragnar", "Sigrid", "Theron", "Ulfric",
    "Valdis", "Wren", "Yorick", "Zelma"
};
#define NUM_NAMES (int)(sizeof(TRADER_NAMES) / sizeof(TRADER_NAMES[0]))

// Which good each node type is famous for (primary specialty)
static const GoodType NODE_SPECIALTY[NODE_TYPE_COUNT] = {
    GOOD_ARTIFACTS,  // Castle
    GOOD_POTIONS,    // Village
    GOOD_GRAIN,      // Farm
    GOOD_STEEL,      // Mine
    GOOD_WEAPONS,    // Workshop
    GOOD_FLOUR,      // Mill
    GOOD_SILK,       // Port
};

static const GoodType NODE_SECONDARY[NODE_TYPE_COUNT] = {
    GOOD_WEAPONS,    // Castle
    GOOD_SPICES,     // Village
    GOOD_SPICES,     // Farm
    GOOD_POTIONS,    // Mine
    GOOD_CLOTH,      // Workshop
    GOOD_GRAIN,      // Mill
    GOOD_SPICES,     // Port
};

void TradersInit(void) {
    int nameIdx = 0;
    for (int i = 0; i < G.nodeCount; i++) {
        MapNode *n = &G.nodes[i];
        for (int t = 0; t < n->traderCount; t++) {
            Trader *tr = &n->traders[t];
            strncpy(tr->name, TRADER_NAMES[nameIdx % NUM_NAMES], MAX_NAME_LEN - 1);
            tr->name[MAX_NAME_LEN - 1] = '\0';
            tr->iconIndex = nameIdx % 8;
            tr->specialty = (t == 0) ? NODE_SPECIALTY[n->type] : NODE_SECONDARY[n->type];
            tr->relationship = 5.0f;
            tr->nodeId = i;
            nameIdx++;
        }
    }
}

const char *TraderGetRelTierName(float relationship) {
    if (relationship >= 100) return "Sworn Ally";
    if (relationship >= 75)  return "Partner";
    if (relationship >= 50)  return "Trusted";
    if (relationship >= 25)  return "Acquaintance";
    return "Stranger";
}

float TraderGetSellBonus(float relationship) {
    if (relationship >= 100) return 0.35f;
    if (relationship >= 75)  return 0.25f;
    if (relationship >= 50)  return 0.15f;
    if (relationship >= 25)  return 0.08f;
    return 0.0f;
}

float TraderGetBuyDiscount(float relationship) {
    if (relationship >= 100) return 0.20f;
    if (relationship >= 75)  return 0.15f;
    if (relationship >= 50)  return 0.10f;
    if (relationship >= 25)  return 0.05f;
    return 0.0f;
}

void TraderAddRelationship(Trader *t, float amount) {
    t->relationship += amount;
    if (t->relationship > 100.0f) t->relationship = 100.0f;
    if (t->relationship < 0.0f) t->relationship = 0.0f;
}
