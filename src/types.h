#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include <stdbool.h>

// ── Resolution ──────────────────────────────────────────────
#define RENDER_W 640
#define RENDER_H 360
#define WINDOW_W 1280
#define WINDOW_H 720
#define SCALE    2

// ── Limits ──────────────────────────────────────────────────
#define MAX_NODES        12
#define MAX_ROUTES       24
#define MAX_CONNECTIONS  6   // per node
#define MAX_TRADERS      2   // per node
#define MAX_CARDS_HAND   8
#define MAX_CARDS_DECK   40
#define MAX_COMBOS       10
#define MAX_CUSTOM_ROUTES 6
#define MAX_ROUTE_NODES  8   // nodes in a custom route chain
#define MAX_PARTICLES    128
#define MAX_SHOPS        12
#define MAX_GHOSTS       3
#define MAX_TOASTS       4
#define MAX_EASTER_EGGS  3
#define MAX_NAME_LEN     24
#define MAX_INVEST_LEVEL 3
#define MAX_PRICE_EVENTS 3

// ── Enums ───────────────────────────────────────────────────

typedef enum {
    SCENE_TITLE,
    SCENE_MAP,
    SCENE_MARKET,
    SCENE_CARDS,
    SCENE_PILLAGE,
    SCENE_CINEMATIC,
    SCENE_JOURNAL,
    SCENE_ROUTE_BUILDER,
    SCENE_SOCIAL,
    SCENE_MANUAL
} Scene;

typedef enum {
    NODE_CASTLE,
    NODE_VILLAGE,
    NODE_FARM,
    NODE_MINE,
    NODE_WORKSHOP,
    NODE_MILL,
    NODE_PORT,
    NODE_TYPE_COUNT
} NodeType;

typedef enum {
    // Base goods (raw materials — sourced from producers)
    GOOD_GRAIN,       // Farms — cheap, abundant, foundation
    GOOD_STEEL,       // Mines — moderate, industrial
    GOOD_SILK,        // Ports — expensive import
    GOOD_SPICES,      // Ports/Farms — moderate exotic
    GOOD_POTIONS,     // Villages — moderate, universal demand
    GOOD_ARTIFACTS,   // Castles — rare, high value
    // Processed goods (crafted from raw — higher margins)
    GOOD_FLOUR,       // Grain → Mill
    GOOD_WEAPONS,     // Steel → Workshop
    GOOD_CLOTH,       // Silk → Workshop
    GOOD_COUNT
} GoodType;

#define BASE_GOOD_COUNT   6
#define PROC_GOOD_COUNT   3

// ── Card Types ─────────────────────────────────────────────
// Redesigned for strategic depth: each card has a distinct role.
// Cards fall into categories: TRADE, INFORMATION, MANIPULATION,
// PROTECTION, RELATIONSHIP, and POWER plays.

typedef enum {
    // COMMONS — reliable bread-and-butter plays
    CARD_HAGGLE,        // Straightforward price bonus
    CARD_BULK_ORDER,    // Trade multiple units at once
    CARD_SMOOTH_TALK,   // Social trade — relationship focused
    CARD_QUICK_FLIP,    // Bonus at common nodes (villages/farms)

    // RARES — situational, powerful when matched to context
    CARD_INSIDER_INFO,  // Location-dependent: castles sell high, producers buy cheap
    CARD_BLUFF,         // High risk / high reward gamble (better odds than before)
    CARD_CARAVAN_GUARD, // Pillage immunity + small trade bonus
    CARD_ARTISANS_MARK, // Processed goods specialist
    CARD_FAVOR_CALLED,  // Massive relationship investment
    CARD_NOBLE_TRIBUTE, // Castle-only power sell + reputation

    // LEGENDARIES — game-changing plays
    CARD_MERCHANTS_CROWN, // Ultimate trade card
    CARD_SHADOW_DEAL,     // Huge bonus but costs reputation

    CARD_TYPE_COUNT
} CardType;

typedef enum {
    RARITY_COMMON,
    RARITY_RARE,
    RARITY_LEGENDARY
} CardRarity;

typedef enum {
    CLASS_WANDERER,
    CLASS_IRON_MERCHANT,
    CLASS_GRAIN_BARON,
    CLASS_ALCHEMIST,
    CLASS_SILK_ROAD,
    CLASS_SPICE_LORD,
    CLASS_RELIC_HUNTER,
    CLASS_CHAIN_MASTER,
    CLASS_MERCHANT_KING,
    CLASS_COUNT
} MerchantClass;

typedef enum {
    REP_UNKNOWN,    // 0
    REP_KNOWN,      // 20
    REP_RESPECTED,  // 45
    REP_RENOWNED,   // 70
    REP_LEGENDARY   // 90
} RepTier;

typedef enum {
    EMPIRE_PEDDLER,     // 0
    EMPIRE_MERCHANT,    // 700
    EMPIRE_TRADER,      // 2200
    EMPIRE_BARON,       // 5500
    EMPIRE_MAGNATE,     // 10000
    EMPIRE_KING,        // 18000
    EMPIRE_TIER_COUNT
} EmpireTier;

typedef enum {
    MARKET_TAB_BUY,
    MARKET_TAB_SELL,
    MARKET_TAB_INVEST,
    MARKET_TAB_MAKE
} MarketTab;

typedef enum {
    PILLAGE_FIGHT,
    PILLAGE_PAY,
    PILLAGE_FLEE,
    PILLAGE_ALLY
} PillageResponse;

typedef enum {
    REL_STRANGER,    // 0-24
    REL_ACQUAINTANCE,// 25-49
    REL_TRUSTED,     // 50-74
    REL_PARTNER,     // 75-99
    REL_SWORN_ALLY   // 100
} RelationTier;

typedef enum {
    TOAST_INFO,
    TOAST_SUCCESS,
    TOAST_WARNING,
    TOAST_EASTER_EGG
} ToastType;

// ── Structs ─────────────────────────────────────────────────

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float   life;
    float   maxLife;
    Color   color;
    float   size;
} Particle;

typedef struct {
    char     name[MAX_NAME_LEN];
    int      iconIndex;
    GoodType specialty;
    float    relationship;   // 0-100
    int      nodeId;
} Trader;

typedef struct {
    char     name[MAX_NAME_LEN];
    NodeType type;
    Vector2  pos;
    int      connections[MAX_CONNECTIONS];
    int      connectionCount;
    // Economy per good
    float    supply[GOOD_COUNT];    // >1 = abundant (cheaper to buy)
    float    demand[GOOD_COUNT];    // >1 = scarce (sells for more)
    int      stock[GOOD_COUNT];
    int      maxStock[GOOD_COUNT];
    int      restockTimer[GOOD_COUNT]; // days until next restock
    // Investment
    int      investLevel[GOOD_COUNT]; // 0-3 per good
    // Traders
    Trader   traders[MAX_TRADERS];
    int      traderCount;
    // Shops
    bool     hasPlayerShop;
    int      ghostShopCount;
    // Animation state
    float    animTimer;
} MapNode;

typedef struct {
    int   nodeA;
    int   nodeB;
    int   danger;      // 1-5
    Vector2 control;   // Bezier control point
} Route;

typedef struct {
    CardType type;
    int      deckIndex;
} Card;

// ── Card Effect ─────────────────────────────────────────────
// Each card produces a specific effect on the current trade.
// Strategic depth comes from CONDITIONS: cards are powerful
// only in the right context (node type, good type, risk).

typedef struct {
    char  name[32];
    char  desc[64];
    // Price modifiers
    float buyMod;           // multiplier on buy price (< 1 = discount)
    float sellMod;          // multiplier on sell price (> 1 = bonus)
    // Side effects
    float repGain;          // reputation gained (can be negative!)
    float relGain;          // relationship gain multiplier
    // Quantity
    int   tradeQty;         // 0 = default (1 unit). >1 = multi-unit trade.
    // Conditions — card only works when these match
    NodeType restrictNode;  // NODE_TYPE_COUNT = any node
    GoodType restrictGood;  // GOOD_COUNT = any good
    bool  requiresProcessed;// only works on Flour/Weapons/Cloth
    // Special mechanics
    bool  isGamble;         // random outcome (win/lose)
    int   gambleWinPct;     // % chance to win (0-100)
    float gambleFailMod;    // price multiplier on fail
    bool  protectsPillage;  // immune to next pillage
} CardEffect;

typedef struct {
    CardType cardA;
    CardType cardB;
    CardType cardC;       // CARD_TYPE_COUNT = no third card
    char     name[32];
    char     desc[64];
    float    buyMod;
    float    sellMod;
    float    repGain;
    float    relGain;
    int      tradeQty;
    bool     isGamble;
    int      gambleWinPct;
    float    gambleFailMod;
} ComboDefinition;

typedef struct {
    int   nodes[MAX_ROUTE_NODES];
    int   nodeCount;
    bool  isProductionLine;
    Color color;
    float runnerProgress;
    float passiveIncome;
} CustomRoute;

typedef struct {
    char text[80];
    ToastType type;
    float timer;
    float duration;
} Toast;

typedef struct {
    bool discovered;
    char name[32];
    char flavor[80];
} EasterEgg;

// ── Processing Recipe ───────────────────────────────────────

typedef struct {
    GoodType output;
    GoodType input;
    int      inputQty;
    NodeType requiredNode;
} Recipe;

// ── Price Event (dynamic economy) ───────────────────────────
// Events shift demand at specific nodes, creating opportunities.

typedef struct {
    char     desc[48];      // "Famine in Ironhold"
    int      nodeId;        // affected node (-1 = global)
    GoodType good;          // affected good
    float    demandShift;   // added to demand multiplier
    int      daysLeft;      // countdown
} PriceEvent;

// ── Ghost Merchant ──────────────────────────────────────────

typedef struct {
    char          name[MAX_NAME_LEN];
    MerchantClass mclass;
    int           shopCount;
    int           shopNodes[4];
    bool          atWar;
    int           warTravelsLeft;
} GhostMerchant;

// ── Cinematic ───────────────────────────────────────────────

typedef struct {
    float    duration;
    char     caption[120];
} CinematicAct;

#define MAX_CINEMATIC_ACTS 6

typedef struct {
    CinematicAct acts[MAX_CINEMATIC_ACTS];
    int          actCount;
    int          currentAct;
    float        actTimer;
    float        textProgress;
    bool         active;
    bool         skipped;
    int          type;
} Cinematic;

// ── Color Palette ───────────────────────────────────────────
// Modern dark navy theme with vivid accents.

#define PAL_BG           (Color){8,  12, 22, 255}
#define PAL_BG_LIGHT     (Color){16, 22, 40, 255}
#define PAL_STONE        (Color){52, 68, 100, 255}
#define PAL_STONE_LIGHT  (Color){88, 108, 148, 255}
#define PAL_AMBER        (Color){230, 168, 50, 255}
#define PAL_GOLD         (Color){255, 210, 72, 255}
#define PAL_GOLD_DIM     (Color){185, 148, 38, 255}
#define PAL_RED          (Color){215, 65, 70, 255}
#define PAL_RED_BRIGHT   (Color){245, 90, 85, 255}
#define PAL_GREEN        (Color){58, 208, 118, 255}
#define PAL_GREEN_DIM    (Color){36, 135, 72, 255}
#define PAL_BLUE         (Color){70, 148, 255, 255}
#define PAL_BLUE_LIGHT   (Color){120, 182, 255, 255}
#define PAL_TEAL         (Color){48, 200, 178, 255}
#define PAL_PURPLE       (Color){165, 90, 235, 255}
#define PAL_WHITE        (Color){235, 240, 250, 255}
#define PAL_TEXT         (Color){210, 218, 235, 255}
#define PAL_TEXT_DIM     (Color){120, 132, 160, 255}
#define PAL_PANEL_BG     (Color){12, 16, 32, 245}
#define PAL_PANEL_BORDER (Color){42, 58, 98, 255}
#define PAL_WATER        (Color){18, 45, 105, 255}
#define PAL_WATER_LIGHT  (Color){32, 70, 150, 255}
#define PAL_GRASS        (Color){14, 32, 18, 255}
#define PAL_GRASS_LIGHT  (Color){24, 48, 28, 255}
#define PAL_PATH_SAFE    (Color){72, 92, 65, 255}
#define PAL_PATH_AMBER   (Color){152, 115, 45, 255}
#define PAL_PATH_DANGER  (Color){152, 45, 45, 255}

// ── Good colors & info ─────────────────────────────────────

static const Color GOOD_COLORS[GOOD_COUNT] = {
    {210, 190, 90, 255},  // Grain - golden wheat
    {170, 178, 195, 255}, // Steel - silver
    {210, 140, 210, 255}, // Silk - purple-pink
    {210, 128, 65, 255},  // Spices - warm orange
    {100, 210, 120, 255}, // Potions - vivid green
    {90, 180, 230, 255},  // Artifacts - bright cyan
    {240, 220, 170, 255}, // Flour - warm cream
    {195, 195, 210, 255}, // Weapons - bright silver
    {180, 130, 195, 255}, // Cloth - lavender
};

static const char *GOOD_NAMES[GOOD_COUNT] = {
    "Grain", "Steel", "Silk", "Spices", "Potions", "Artifacts",
    "Flour", "Weapons", "Cloth"
};

// Short names for HUD display
static const char *GOOD_SHORT[GOOD_COUNT] = {
    "GRN", "STL", "SLK", "SPC", "POT", "ART",
    "FLR", "WPN", "CLT"
};

// Base prices — wide spread creates clear trade routes
// Cheap at source, expensive at demand
static const int GOOD_BASE_PRICE[GOOD_COUNT] = {
    8, 22, 40, 18, 28, 65,   // base goods
    24, 52, 48                 // processed goods (higher margin)
};

// ── Class info ──────────────────────────────────────────────

static const char *CLASS_NAMES[CLASS_COUNT] = {
    "Wanderer", "Iron Merchant", "Grain Baron", "Alchemist",
    "Silk Road", "Spice Lord", "Relic Hunter", "Chain Master", "Merchant King"
};

static const Color CLASS_COLORS[CLASS_COUNT] = {
    {140, 135, 125, 255},
    {170, 178, 195, 255},
    {210, 190, 90, 255},
    {100, 210, 120, 255},
    {210, 140, 210, 255},
    {210, 128, 65, 255},
    {90, 180, 230, 255},
    {55, 190, 175, 255},
    {255, 204, 60, 255},
};

// Maps specialist class to its bonus good (-1 for none/all)
static const int CLASS_BONUS_GOOD[CLASS_COUNT] = {
    -1,              // Wanderer
    GOOD_STEEL,      // Iron Merchant
    GOOD_GRAIN,      // Grain Baron
    GOOD_POTIONS,    // Alchemist
    GOOD_SILK,       // Silk Road
    GOOD_SPICES,     // Spice Lord
    GOOD_ARTIFACTS,  // Relic Hunter
    -2,              // Chain Master (processed)
    -3               // Merchant King (all)
};

// ── Empire tier thresholds ──────────────────────────────────

static const int EMPIRE_THRESHOLDS[EMPIRE_TIER_COUNT] = {
    0, 700, 2200, 5500, 10000, 18000
};

static const char *EMPIRE_NAMES[EMPIRE_TIER_COUNT] = {
    "Peddler", "Merchant", "Trader", "Baron", "Magnate", "Merchant King"
};

static const int EMPIRE_HAND_SIZE[EMPIRE_TIER_COUNT] = {
    5, 5, 6, 6, 7, 8
};

static const int EMPIRE_BAG_SIZE[EMPIRE_TIER_COUNT] = {
    12, 16, 20, 24, 28, 36
};

// ── Reputation tier thresholds ──────────────────────────────

static const float REP_THRESHOLDS[] = { 0, 20, 45, 70, 90 };
static const char *REP_NAMES[] = {
    "Unknown", "Known", "Respected", "Renowned", "Legendary"
};
static const float REP_SELL_BONUS[] = { 0.0f, 0.05f, 0.12f, 0.18f, 0.25f };
static const float REP_GROWTH_MULT[] = { 1.0f, 0.8f, 1.2f, 1.8f, 2.5f };

// ── Node type names ─────────────────────────────────────────

static const char *NODE_TYPE_NAMES[NODE_TYPE_COUNT] = {
    "Castle", "Village", "Farm", "Mine", "Workshop", "Mill", "Port"
};

#endif // TYPES_H
