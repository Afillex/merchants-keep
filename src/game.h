#ifndef GAME_H
#define GAME_H

#include "types.h"

// ── Player State ────────────────────────────────────────────

typedef struct {
    int           gold;
    int           bag[GOOD_COUNT];
    int           bagCapacity;
    MerchantClass mclass;
    float         reputation;         // 0-100
    int           currentNode;
    int           targetNode;         // -1 if not travelling
    float         travelProgress;     // 0-1 during travel
    bool          isTravelling;
    int           day;
    int           totalTrades;
    int           sellCountPerGood[GOOD_COUNT];
    int           buyCountPerGood[GOOD_COUNT];
    int           shopCount;
    int           routeCount;
    int           totalInvestLevels;
    int           consecutiveVisits;
    int           lastVisitedNode;
    bool          goodsTraded[GOOD_COUNT];
    bool          easterEggs[MAX_EASTER_EGGS];
    // Pillage immunity (from Caravan Guard card)
    int           pillageImmuneTurns; // >0 = immune to pillage
    // Animation
    float         bobTimer;
    float         dustTimer;
} Player;

// ── Market State ────────────────────────────────────────────

typedef struct {
    bool       open;
    int        nodeId;
    MarketTab  tab;
    int        selectedTrader;
    int        selectedGood;
    int        scrollOffset;
    // Trade in progress
    bool       tradeActive;
    bool       isBuying;
    GoodType   tradeGood;
    int        tradeQty;        // how many units to trade (can be >1 with cards)
} MarketState;

// ── Card State ──────────────────────────────────────────────

typedef struct {
    Card  hand[MAX_CARDS_HAND];
    int   handSize;
    int   selectedCard;
    int   selectedCard2;
    int   hoveredCard;
    bool  comboDetected;
    int   comboIndex;
    bool  comboConfirmed;
    bool  showCombo;
    float comboBannerTimer;
    // Deck
    Card  deck[MAX_CARDS_DECK];
    int   deckSize;
    int   deckTop;
} CardState;

// ── Pillage State ───────────────────────────────────────────

typedef struct {
    bool  active;
    int   hoveredResponse;
    bool  allyAvailable;
    bool  resolved;
    PillageResponse chosen;
    bool  fightWon;
    float animTimer;
    char  resultText[80];
} PillageState;

// ── Route Builder State ─────────────────────────────────────

typedef struct {
    bool  active;
    int   nodes[MAX_ROUTE_NODES];
    int   nodeCount;
    bool  isProductionLine;
} RouteBuilderState;

// ── Toast System ────────────────────────────────────────────

typedef struct {
    Toast toasts[MAX_TOASTS];
    int   count;
} ToastSystem;

// ── Game State ──────────────────────────────────────────────

typedef struct {
    Scene             scene;
    Scene             prevScene;
    float             time;
    float             dt;

    // World
    MapNode           nodes[MAX_NODES];
    int               nodeCount;
    Route             routes[MAX_ROUTES];
    int               routeCount;

    // Dynamic economy events
    PriceEvent        priceEvents[MAX_PRICE_EVENTS];
    int               priceEventCount;

    // Player
    Player            player;

    // Systems
    MarketState       market;
    CardState         cards;
    PillageState      pillage;
    RouteBuilderState routeBuilder;
    ToastSystem       toasts;
    Cinematic         cinematic;

    // Custom routes
    CustomRoute       customRoutes[MAX_CUSTOM_ROUTES];
    int               customRouteCount;

    // Ghost merchants
    GhostMerchant     ghosts[MAX_GHOSTS];
    int               ghostCount;

    // Easter eggs
    EasterEgg         eggs[MAX_EASTER_EGGS];

    // Particles
    Particle          particles[MAX_PARTICLES];
    int               particleCount;

    // Rendering
    Font              font;
    RenderTexture2D   target;
    RenderTexture2D   uiTarget;

    // Stars (background)
    Vector2           stars[80];
    float             starBright[80];

    // Input
    Vector2           mouseWorld;
    Vector2           mouseScreen;
    bool              mousePressed;
    bool              mouseDown;

    // Map hover (for tooltips)
    int               hoveredNode;  // -1 = none

    // Audio
    bool              audioEnabled;

    // Manual scroll
    int               manualScroll;
} GameState;

// ── Global game state (extern, defined in main.c) ──────────

extern GameState G;

// ── Processing Recipes ──────────────────────────────────────

#define RECIPE_COUNT 3
static const Recipe RECIPES[RECIPE_COUNT] = {
    { GOOD_FLOUR,   GOOD_GRAIN, 2, NODE_MILL },
    { GOOD_WEAPONS, GOOD_STEEL, 2, NODE_WORKSHOP },
    { GOOD_CLOTH,   GOOD_SILK,  2, NODE_WORKSHOP },
};

#endif // GAME_H
