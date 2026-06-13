#include "cards.h"
#include "player.h"
#include <stdlib.h>
#include <string.h>

// ═══════════════════════════════════════════════════════════
// CARD DEFINITIONS — Strategic Design Philosophy:
//
// COMMONS are reliable in any situation.
// RARES are powerful but conditional — you must match them
//   to the right node type, good type, or situation.
// LEGENDARIES are game-changers with trade-offs.
//
// This creates real hand-management decisions: do I play
// the safe Haggle, or hold my Insider Info for a Castle?
// ═══════════════════════════════════════════════════════════

static const struct {
    const char *name;
    const char *desc;
    CardRarity  rarity;
    CardEffect  effect;
} CARD_DEFS[CARD_TYPE_COUNT] = {

    // ── COMMONS (4 copies each = 16 cards) ─────────────────

    [CARD_HAGGLE] = {
        "Haggle", "Reliable price bonus",
        RARITY_COMMON,
        { .name = "Haggle", .desc = "Reliable price bonus",
          .buyMod = 0.88f, .sellMod = 1.15f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_BULK_ORDER] = {
        "Bulk Order", "Trade 3 units at once",
        RARITY_COMMON,
        { .name = "Bulk Order", .desc = "Trade 3 units at once",
          .buyMod = 0.95f, .sellMod = 1.05f, .tradeQty = 3,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_SMOOTH_TALK] = {
        "Smooth Talk", "Social trade: build bonds",
        RARITY_COMMON,
        { .name = "Smooth Talk", .desc = "Social trade: build bonds",
          .buyMod = 0.95f, .sellMod = 1.10f, .relGain = 4.0f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_QUICK_FLIP] = {
        "Quick Flip", "+25% sell at Villages/Farms",
        RARITY_COMMON,
        { .name = "Quick Flip", .desc = "+25% sell at Villages/Farms",
          .sellMod = 1.25f, .restrictNode = NODE_VILLAGE,   // also NODE_FARM, handled in code
          .restrictGood = GOOD_COUNT }
    },

    // ── RARES (2 copies each = 12 cards) ────────────────────

    [CARD_INSIDER_INFO] = {
        "Insider Info", "+30% sell at Castles",
        RARITY_RARE,
        { .name = "Insider Info", .desc = "+30% sell at Castles",
          .sellMod = 1.30f, .buyMod = 0.80f,
          .restrictNode = NODE_CASTLE,
          .restrictGood = GOOD_COUNT }
    },
    [CARD_BLUFF] = {
        "Bluff", "60%: +40% sell. 40%: -20%",
        RARITY_RARE,
        { .name = "Bluff", .desc = "60%: +40% sell. 40%: -20%",
          .sellMod = 1.40f, .buyMod = 0.70f,
          .isGamble = true, .gambleWinPct = 60, .gambleFailMod = 0.80f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_CARAVAN_GUARD] = {
        "Caravan Guard", "+10% sell, pillage immune",
        RARITY_RARE,
        { .name = "Caravan Guard", .desc = "+10% sell, pillage immune",
          .sellMod = 1.10f, .protectsPillage = true,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_ARTISANS_MARK] = {
        "Artisan's Mark", "+40% sell for crafted goods",
        RARITY_RARE,
        { .name = "Artisan's Mark", .desc = "+40% sell for crafted goods",
          .sellMod = 1.40f, .requiresProcessed = true,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_FAVOR_CALLED] = {
        "Favor Called", "Massive relationship boost",
        RARITY_RARE,
        { .name = "Favor Called", .desc = "Massive relationship boost",
          .sellMod = 1.08f, .relGain = 10.0f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_NOBLE_TRIBUTE] = {
        "Noble Tribute", "Castle only: +35% sell +5 rep",
        RARITY_RARE,
        { .name = "Noble Tribute", .desc = "Castle only: +35% sell +5 rep",
          .sellMod = 1.35f, .repGain = 5.0f,
          .restrictNode = NODE_CASTLE, .restrictGood = GOOD_COUNT }
    },

    // ── LEGENDARIES (1 copy each = 2 cards) ─────────────────

    [CARD_MERCHANTS_CROWN] = {
        "Merchant's Crown", "+50% sell +5 rep +5 rel",
        RARITY_LEGENDARY,
        { .name = "Merchant's Crown", .desc = "+50% sell +5 rep +5 rel",
          .sellMod = 1.50f, .repGain = 5.0f, .relGain = 5.0f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
    [CARD_SHADOW_DEAL] = {
        "Shadow Deal", "+45% sell but -4 reputation",
        RARITY_LEGENDARY,
        { .name = "Shadow Deal", .desc = "+45% sell but -4 reputation",
          .buyMod = 0.65f, .sellMod = 1.45f, .repGain = -4.0f,
          .restrictNode = NODE_TYPE_COUNT, .restrictGood = GOOD_COUNT }
    },
};

// ═══════════════════════════════════════════════════════════
// COMBO DEFINITIONS — Synergistic card pairings
//
// Each combo rewards pairing cards that share a strategic
// theme. The combo is always stronger than either card alone,
// creating an incentive to wait for the right pairing.
// ═══════════════════════════════════════════════════════════

static const ComboDefinition COMBOS[] = {
    // Haggle + Smooth Talk = "Fair Deal" — reliable social trade
    { CARD_HAGGLE, CARD_SMOOTH_TALK, CARD_TYPE_COUNT,
      "Fair Deal", "+22% sell, strong bond",
      .sellMod = 1.22f, .relGain = 6.0f },

    // Haggle + Quick Flip = "Street Savvy" — market hustler
    { CARD_HAGGLE, CARD_QUICK_FLIP, CARD_TYPE_COUNT,
      "Street Savvy", "+30% sell at common nodes",
      .sellMod = 1.30f },

    // Bulk Order + Haggle = "Wholesale" — volume trade
    { CARD_BULK_ORDER, CARD_HAGGLE, CARD_TYPE_COUNT,
      "Wholesale", "Trade 3 units at +15%",
      .sellMod = 1.15f, .buyMod = 0.88f, .tradeQty = 3 },

    // Insider Info + Artisan's Mark = "Supply Chain Master"
    { CARD_INSIDER_INFO, CARD_ARTISANS_MARK, CARD_TYPE_COUNT,
      "Supply Chain", "+55% sell on crafted at Castles",
      .sellMod = 1.55f },

    // Bluff + Smooth Talk = "Silver Tongue" — charming gamble
    { CARD_BLUFF, CARD_SMOOTH_TALK, CARD_TYPE_COUNT,
      "Silver Tongue", "70%: +45% sell. Charming.",
      .sellMod = 1.45f, .isGamble = true, .gambleWinPct = 70,
      .gambleFailMod = 0.85f, .relGain = 4.0f },

    // Caravan Guard + Noble Tribute = "Royal Escort"
    { CARD_CARAVAN_GUARD, CARD_NOBLE_TRIBUTE, CARD_TYPE_COUNT,
      "Royal Escort", "+40% sell +8 rep, safe travel",
      .sellMod = 1.40f, .repGain = 8.0f },

    // Favor Called + Smooth Talk = "Sworn Bond"
    { CARD_FAVOR_CALLED, CARD_SMOOTH_TALK, CARD_TYPE_COUNT,
      "Sworn Bond", "+15% sell, huge relationship",
      .sellMod = 1.15f, .relGain = 15.0f },

    // Shadow Deal + Bluff = "Ghost Trade" — max risk/reward
    { CARD_SHADOW_DEAL, CARD_BLUFF, CARD_TYPE_COUNT,
      "Ghost Trade", "65%: +60% sell. Risky!",
      .sellMod = 1.60f, .isGamble = true, .gambleWinPct = 65,
      .gambleFailMod = 0.65f },
};

#define COMBO_COUNT (int)(sizeof(COMBOS) / sizeof(COMBOS[0]))

// ═══════════════════════════════════════════════════════════
// DECK BUILDING
// ═══════════════════════════════════════════════════════════

void CardsInit(void) {
    CardsResetSelection();
}

void CardsBuildDeck(void) {
    CardState *cs = &G.cards;
    cs->deckSize = 0;

    // Weighted: Commons ×4, Rares ×2, Legendaries ×1
    // Total: 4×4 + 6×2 + 2×1 = 30 cards
    for (int type = 0; type < CARD_TYPE_COUNT; type++) {
        int copies = 0;
        switch (CARD_DEFS[type].rarity) {
            case RARITY_COMMON:    copies = 4; break;
            case RARITY_RARE:      copies = 2; break;
            case RARITY_LEGENDARY: copies = 1; break;
        }
        for (int c = 0; c < copies && cs->deckSize < MAX_CARDS_DECK; c++) {
            cs->deck[cs->deckSize].type = (CardType)type;
            cs->deck[cs->deckSize].deckIndex = cs->deckSize;
            cs->deckSize++;
        }
    }

    // Fisher-Yates shuffle
    for (int i = cs->deckSize - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card tmp = cs->deck[i];
        cs->deck[i] = cs->deck[j];
        cs->deck[j] = tmp;
    }

    cs->deckTop = 0;
}

void CardsDrawHand(void) {
    CardState *cs = &G.cards;
    int handSize = EMPIRE_HAND_SIZE[PlayerGetEmpireTier()];

    if (cs->deckTop + handSize > cs->deckSize) {
        CardsBuildDeck();
    }

    cs->handSize = 0;
    for (int i = 0; i < handSize && cs->deckTop < cs->deckSize; i++) {
        cs->hand[cs->handSize++] = cs->deck[cs->deckTop++];
    }

    CardsResetSelection();
}

void CardsSelectCard(int handIdx) {
    CardState *cs = &G.cards;
    if (handIdx < 0 || handIdx >= cs->handSize) return;

    if (cs->selectedCard == handIdx) {
        // Deselect
        CardsResetSelection();
        return;
    }

    if (cs->selectedCard == -1) {
        cs->selectedCard = handIdx;
        cs->comboDetected = false;
    } else if (cs->selectedCard2 == -1 && handIdx != cs->selectedCard) {
        cs->selectedCard2 = handIdx;
        cs->comboIndex = CardsCheckCombo();
        if (cs->comboIndex >= 0) {
            cs->comboDetected = true;
            cs->showCombo = true;
            cs->comboBannerTimer = 0.0f;
        } else {
            // No combo — deselect second card
            cs->selectedCard2 = -1;
        }
    } else {
        CardsResetSelection();
    }
}

int CardsCheckCombo(void) {
    CardState *cs = &G.cards;
    if (cs->selectedCard < 0 || cs->selectedCard2 < 0) return -1;

    CardType a = cs->hand[cs->selectedCard].type;
    CardType b = cs->hand[cs->selectedCard2].type;

    for (int i = 0; i < COMBO_COUNT; i++) {
        const ComboDefinition *combo = &COMBOS[i];
        if (combo->cardC == CARD_TYPE_COUNT) {
            if ((combo->cardA == a && combo->cardB == b) ||
                (combo->cardA == b && combo->cardB == a)) {
                return i;
            }
        }
    }
    return -1;
}

// ═══════════════════════════════════════════════════════════
// CARD EFFECT APPLICATION
// ═══════════════════════════════════════════════════════════

// Check if a card can be played in the current context
bool CardCanPlay(CardType type, int nodeId, GoodType good) {
    const CardEffect *eff = &CARD_DEFS[type].effect;

    // Node restriction check
    if (eff->restrictNode < NODE_TYPE_COUNT) {
        NodeType nt = G.nodes[nodeId].type;
        // Quick Flip works at both Villages AND Farms
        if (type == CARD_QUICK_FLIP) {
            if (nt != NODE_VILLAGE && nt != NODE_FARM) return false;
        } else {
            if (nt != eff->restrictNode) return false;
        }
    }

    // Good restriction check
    if (eff->restrictGood < GOOD_COUNT && eff->restrictGood != good) return false;

    // Processed good restriction
    if (eff->requiresProcessed && good < BASE_GOOD_COUNT) return false;

    return true;
}

void CardsApplyEffect(int nodeId, GoodType good, bool isBuy,
                       float *priceMod, float *repGain, float *relGain) {
    CardState *cs = &G.cards;
    if (cs->selectedCard < 0) return;

    CardType type = cs->hand[cs->selectedCard].type;
    const CardEffect *eff = &CARD_DEFS[type].effect;

    if (!CardCanPlay(type, nodeId, good)) return;

    // Gamble resolution
    if (eff->isGamble) {
        if ((rand() % 100) < eff->gambleWinPct) {
            *priceMod *= isBuy ? eff->buyMod : eff->sellMod;
        } else {
            *priceMod *= eff->gambleFailMod;
        }
    } else {
        *priceMod *= isBuy ? eff->buyMod : eff->sellMod;
    }

    *repGain += eff->repGain;
    *relGain += eff->relGain;

    // Pillage protection
    if (eff->protectsPillage) {
        G.player.pillageImmuneTurns += 2;
    }
}

void CardsApplyCombo(int comboIdx, int nodeId, GoodType good, bool isBuy,
                      float *priceMod, float *repGain, float *relGain) {
    (void)nodeId; (void)good;
    if (comboIdx < 0 || comboIdx >= COMBO_COUNT) return;
    const ComboDefinition *combo = &COMBOS[comboIdx];

    if (combo->isGamble) {
        if ((rand() % 100) < combo->gambleWinPct) {
            *priceMod *= isBuy ? combo->buyMod : combo->sellMod;
        } else {
            *priceMod *= combo->gambleFailMod;
        }
    } else {
        if (isBuy && combo->buyMod > 0) *priceMod *= combo->buyMod;
        else if (!isBuy) *priceMod *= combo->sellMod;
    }

    *repGain += combo->repGain;
    *relGain += combo->relGain;

    // Check if either card in combo grants pillage protection
    CardType a = G.cards.hand[G.cards.selectedCard].type;
    CardType b = G.cards.hand[G.cards.selectedCard2].type;
    if (CARD_DEFS[a].effect.protectsPillage || CARD_DEFS[b].effect.protectsPillage) {
        G.player.pillageImmuneTurns += 2;
    }
}

// Get the trade quantity from current card selection
int CardsGetTradeQty(void) {
    CardState *cs = &G.cards;

    // If combo, check combo qty first
    if (cs->comboDetected && cs->comboConfirmed && cs->comboIndex >= 0) {
        int qty = COMBOS[cs->comboIndex].tradeQty;
        if (qty > 0) return qty;
    }

    // Otherwise check selected card
    if (cs->selectedCard >= 0) {
        int qty = CARD_DEFS[cs->hand[cs->selectedCard].type].effect.tradeQty;
        if (qty > 0) return qty;
    }

    return 1; // default
}

void CardsResetSelection(void) {
    CardState *cs = &G.cards;
    cs->selectedCard = -1;
    cs->selectedCard2 = -1;
    cs->comboDetected = false;
    cs->comboIndex = -1;
    cs->showCombo = false;
    cs->comboConfirmed = false;
    cs->hoveredCard = -1;
}

// ── Accessors ───────────────────────────────────────────────

const char *CardGetName(CardType type) { return CARD_DEFS[type].name; }
const char *CardGetDesc(CardType type) { return CARD_DEFS[type].desc; }
CardRarity  CardGetRarity(CardType type) { return CARD_DEFS[type].rarity; }

Color CardGetColor(CardType type) {
    switch (CARD_DEFS[type].rarity) {
        case RARITY_COMMON:    return PAL_WHITE;
        case RARITY_RARE:      return PAL_BLUE_LIGHT;
        case RARITY_LEGENDARY: return PAL_GOLD;
    }
    return PAL_WHITE;
}

const CardEffect *CardGetEffect(CardType type) { return &CARD_DEFS[type].effect; }

const ComboDefinition *ComboGet(int idx) {
    if (idx < 0 || idx >= COMBO_COUNT) return NULL;
    return &COMBOS[idx];
}

int ComboCount(void) { return COMBO_COUNT; }
