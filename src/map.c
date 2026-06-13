#include "map.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ── Seeded random for procedural ground ─────────────────────
static unsigned int mapSeed = 42;
static unsigned int MapRand(void) {
    mapSeed = mapSeed * 1103515245 + 12345;
    return (mapSeed >> 16) & 0x7FFF;
}
static float MapRandF(void) { return (float)MapRand() / 32767.0f; }

// ── Helper: draw a filled pixel rect (shorthand) ───────────
static void PX(int x, int y, int w, int h, Color c) {
    DrawRectangle(x, y, w, h, c);
}

// ── World Initialization ────────────────────────────────────
void MapInit(void) {
    // ── Define Nodes ────────────────────────────────────────
    // Layout: roughly geographic, central castle with surrounding nodes
    //
    //  Map coords in 640x360 render space
    //  Top ~40px reserved for empire/rep bars
    //  Bottom ~40px for HUD
    //  Usable area: roughly 40-600 x, 50-310 y

    G.nodeCount = 11;

    // 0: Ironhold (central castle - main hub)
    G.nodes[0] = (MapNode){
        .name = "Ironhold", .type = NODE_CASTLE,
        .pos = {310, 170}, .traderCount = 2
    };
    // 1: Northwall (castle - military, edge)
    G.nodes[1] = (MapNode){
        .name = "Northwall", .type = NODE_CASTLE,
        .pos = {200, 60}, .traderCount = 2
    };
    // 2: Goldkeep (castle - trading, edge)
    G.nodes[2] = (MapNode){
        .name = "Goldkeep", .type = NODE_CASTLE,
        .pos = {520, 80}, .traderCount = 2
    };
    // 3: Hayfield (farm)
    G.nodes[3] = (MapNode){
        .name = "Hayfield", .type = NODE_FARM,
        .pos = {120, 160}, .traderCount = 1
    };
    // 4: Deepvein (mine)
    G.nodes[4] = (MapNode){
        .name = "Deepvein", .type = NODE_MINE,
        .pos = {80, 270}, .traderCount = 1
    };
    // 5: Cogsworth (workshop)
    G.nodes[5] = (MapNode){
        .name = "Cogsworth", .type = NODE_WORKSHOP,
        .pos = {430, 190}, .traderCount = 1
    };
    // 6: Millhaven (mill)
    G.nodes[6] = (MapNode){
        .name = "Millhaven", .type = NODE_MILL,
        .pos = {210, 240}, .traderCount = 1
    };
    // 7: Tidecross (port)
    G.nodes[7] = (MapNode){
        .name = "Tidecross", .type = NODE_PORT,
        .pos = {550, 260}, .traderCount = 1
    };
    // 8: Bramblewood (village)
    G.nodes[8] = (MapNode){
        .name = "Bramblewood", .type = NODE_VILLAGE,
        .pos = {370, 290}, .traderCount = 1
    };
    // 9: Ashford (farm - southern)
    G.nodes[9] = (MapNode){
        .name = "Ashford", .type = NODE_FARM,
        .pos = {250, 310}, .traderCount = 1
    };
    // 10: Ember Forge (workshop - eastern)
    G.nodes[10] = (MapNode){
        .name = "Ember Forge", .type = NODE_WORKSHOP,
        .pos = {480, 140}, .traderCount = 1
    };

    // ── Define Routes (connections) ─────────────────────────
    // Format: nodeA, nodeB, danger, bezier control point
    struct { int a, b, d; Vector2 ctrl; } routeDefs[] = {
        // Central hub connections
        {0, 1, 2, {240, 100}},    // Ironhold - Northwall
        {0, 2, 2, {420, 110}},    // Ironhold - Goldkeep
        {0, 3, 1, {200, 155}},    // Ironhold - Hayfield
        {0, 5, 1, {370, 175}},    // Ironhold - Cogsworth
        {0, 6, 1, {250, 195}},    // Ironhold - Millhaven
        {0, 8, 2, {340, 235}},    // Ironhold - Bramblewood

        // Northern connections
        {1, 3, 2, {150, 100}},    // Northwall - Hayfield
        {1, 2, 3, {360, 50}},     // Northwall - Goldkeep (longer, dangerous)
        {2, 10, 1, {505, 105}},   // Goldkeep - Ember Forge

        // Western connections
        {3, 4, 3, {85, 210}},     // Hayfield - Deepvein (mountain path)
        {3, 6, 1, {155, 195}},    // Hayfield - Millhaven
        {4, 6, 3, {130, 260}},    // Deepvein - Millhaven (rough terrain)
        {4, 9, 4, {140, 300}},    // Deepvein - Ashford (dangerous)

        // Eastern connections
        {5, 10, 1, {460, 160}},   // Cogsworth - Ember Forge
        {5, 7, 2, {500, 220}},    // Cogsworth - Tidecross
        {5, 8, 2, {400, 240}},    // Cogsworth - Bramblewood

        // Southern connections
        {6, 9, 1, {225, 280}},    // Millhaven - Ashford
        {8, 9, 2, {300, 305}},    // Bramblewood - Ashford
        {8, 7, 3, {470, 285}},    // Bramblewood - Tidecross
        {7, 2, 4, {560, 160}},    // Tidecross - Goldkeep (sea route, dangerous)
    };

    G.routeCount = sizeof(routeDefs) / sizeof(routeDefs[0]);
    for (int i = 0; i < G.routeCount; i++) {
        G.routes[i].nodeA = routeDefs[i].a;
        G.routes[i].nodeB = routeDefs[i].b;
        G.routes[i].danger = routeDefs[i].d;
        G.routes[i].control = routeDefs[i].ctrl;

        // Add connection to both nodes
        MapNode *na = &G.nodes[routeDefs[i].a];
        MapNode *nb = &G.nodes[routeDefs[i].b];
        if (na->connectionCount < MAX_CONNECTIONS)
            na->connections[na->connectionCount++] = routeDefs[i].b;
        if (nb->connectionCount < MAX_CONNECTIONS)
            nb->connections[nb->connectionCount++] = routeDefs[i].a;
    }

    // ── Initialize stars ────────────────────────────────────
    for (int i = 0; i < 80; i++) {
        G.stars[i] = (Vector2){ (float)(rand() % RENDER_W), (float)(rand() % 80) };
        G.starBright[i] = 0.3f + 0.7f * ((float)(rand() % 100) / 100.0f);
    }
}

// ── Update ──────────────────────────────────────────────────
void MapUpdate(float dt) {
    for (int i = 0; i < G.nodeCount; i++) {
        G.nodes[i].animTimer += dt;
    }
}

// ── Background ──────────────────────────────────────────────
void MapDrawBackground(void) {
    // Dark sky gradient
    for (int y = 0; y < 80; y++) {
        float t = (float)y / 80.0f;
        unsigned char r = (unsigned char)(8 + t * 6);
        unsigned char g = (unsigned char)(6 + t * 8);
        unsigned char b = (unsigned char)(20 + t * 4);
        DrawLine(0, y, RENDER_W, y, (Color){r, g, b, 255});
    }

    // Ground fill
    DrawRectangle(0, 80, RENDER_W, RENDER_H - 80, PAL_GRASS);

    // Procedural grass patches
    mapSeed = 42;
    for (int i = 0; i < 200; i++) {
        int x = (int)(MapRandF() * RENDER_W);
        int y = 80 + (int)(MapRandF() * (RENDER_H - 80));
        int w = 2 + (int)(MapRandF() * 4);
        int h = 1 + (int)(MapRandF() * 2);
        Color gc = MapRandF() > 0.5f ? PAL_GRASS_LIGHT :
                   (Color){30, 48, 24, 255};
        PX(x, y, w, h, gc);
    }

    // Animated starfield
    for (int i = 0; i < 80; i++) {
        float twinkle = sinf(G.time * (1.5f + i * 0.05f) + i * 0.7f);
        float brightness = G.starBright[i] * (0.6f + 0.4f * twinkle);
        unsigned char v = (unsigned char)(brightness * 255);
        DrawPixel((int)G.stars[i].x, (int)G.stars[i].y,
                  (Color){v, v, (unsigned char)(v * 0.9f), 255});
    }

    // Lake / river body (lower-right area)
    DrawEllipse(490, 320, 50, 18, PAL_WATER);
    DrawEllipse(490, 320, 48, 16, PAL_WATER_LIGHT);
    // Water shimmer
    float shimmer = sinf(G.time * 2.0f) * 0.3f + 0.7f;
    for (int i = 0; i < 6; i++) {
        float sx = 470 + i * 8.0f + sinf(G.time * 1.5f + i) * 2.0f;
        float sy = 317 + sinf(G.time * 2.0f + i * 0.8f) * 3.0f;
        unsigned char sv = (unsigned char)(shimmer * 180 + i * 8);
        PX((int)sx, (int)sy, 3, 1, (Color){sv, sv, 255, 120});
    }
}

// ── Routes ──────────────────────────────────────────────────
void MapDrawRoutes(void) {
    for (int i = 0; i < G.routeCount; i++) {
        Route *r = &G.routes[i];
        Vector2 a = G.nodes[r->nodeA].pos;
        Vector2 b = G.nodes[r->nodeB].pos;
        Vector2 c = r->control;

        Color pathColor;
        if (r->danger <= 2)      pathColor = PAL_PATH_SAFE;
        else if (r->danger == 3) pathColor = PAL_PATH_AMBER;
        else                     pathColor = PAL_PATH_DANGER;

        // Draw bezier as segmented line (pixel art style)
        int segments = 20;
        Vector2 prev = a;
        for (int s = 1; s <= segments; s++) {
            float t = (float)s / (float)segments;
            float it = 1.0f - t;
            Vector2 p = {
                it * it * a.x + 2.0f * it * t * c.x + t * t * b.x,
                it * it * a.y + 2.0f * it * t * c.y + t * t * b.y
            };

            // Dashed pattern for pixel art feel
            if (s % 3 != 0) {
                DrawLine((int)prev.x, (int)prev.y, (int)p.x, (int)p.y, pathColor);
            }
            prev = p;
        }

        // Danger warning markers on high-danger routes
        if (r->danger >= 4) {
            float mt = 0.5f;
            float mit = 0.5f;
            Vector2 mid = {
                mit * mit * a.x + 2.0f * mit * mt * c.x + mt * mt * b.x,
                mit * mit * a.y + 2.0f * mit * mt * c.y + mt * mt * b.y
            };
            // Skull-like warning
            PX((int)mid.x - 2, (int)mid.y - 2, 5, 4, PAL_RED);
            PX((int)mid.x - 1, (int)mid.y - 1, 3, 2, PAL_BG);
            PX((int)mid.x - 1, (int)mid.y - 1, 1, 1, PAL_RED_BRIGHT);
            PX((int)mid.x + 1, (int)mid.y - 1, 1, 1, PAL_RED_BRIGHT);
        }
    }

    // Draw custom routes (player-built)
    for (int i = 0; i < G.customRouteCount; i++) {
        CustomRoute *cr = &G.customRoutes[i];
        for (int j = 0; j < cr->nodeCount - 1; j++) {
            int ri = MapGetRoute(cr->nodes[j], cr->nodes[j + 1]);
            if (ri < 0) continue;
            Route *r = &G.routes[ri];
            Vector2 a = G.nodes[r->nodeA].pos;
            Vector2 b = G.nodes[r->nodeB].pos;
            Vector2 c = r->control;

            int segments = 20;
            Vector2 prev = a;
            for (int s = 1; s <= segments; s++) {
                float t = (float)s / (float)segments;
                float it = 1.0f - t;
                Vector2 p = {
                    it * it * a.x + 2.0f * it * t * c.x + t * t * b.x,
                    it * it * a.y + 2.0f * it * t * c.y + t * t * b.y
                };
                // Offset by 1 pixel so it's visible alongside base route
                if (s % 2 == 0) {
                    DrawLine((int)prev.x, (int)prev.y + 1,
                             (int)p.x, (int)p.y + 1, cr->color);
                }
                prev = p;
            }
        }

        // Runner animation along custom route
        if (cr->nodeCount >= 2) {
            cr->runnerProgress += G.dt * 0.08f;
            if (cr->runnerProgress > 1.0f) cr->runnerProgress = 0.0f;

            // Calculate position along entire chain
            float totalT = cr->runnerProgress * (cr->nodeCount - 1);
            int seg = (int)totalT;
            if (seg >= cr->nodeCount - 1) seg = cr->nodeCount - 2;
            float segT = totalT - seg;

            int ri = MapGetRoute(cr->nodes[seg], cr->nodes[seg + 1]);
            if (ri >= 0) {
                Vector2 rp = MapGetRoutePoint(ri, segT);
                // Draw runner as small cart
                PX((int)rp.x - 2, (int)rp.y - 1, 5, 3, cr->color);
                PX((int)rp.x - 1, (int)rp.y + 2, 1, 1, PAL_STONE);
                PX((int)rp.x + 1, (int)rp.y + 2, 1, 1, PAL_STONE);
            }
        }

        // Production line gear icon
        if (cr->isProductionLine && cr->nodeCount >= 2) {
            Vector2 mid = G.nodes[cr->nodes[cr->nodeCount / 2]].pos;
            // Small gear icon
            PX((int)mid.x + 10, (int)mid.y - 12, 5, 5, PAL_TEAL);
            PX((int)mid.x + 12, (int)mid.y - 14, 1, 1, PAL_TEAL);
            PX((int)mid.x + 12, (int)mid.y - 6, 1, 1, PAL_TEAL);
            PX((int)mid.x + 9, (int)mid.y - 10, 1, 1, PAL_TEAL);
            PX((int)mid.x + 16, (int)mid.y - 10, 1, 1, PAL_TEAL);
        }
    }
}

// ── Node Pixel Art ──────────────────────────────────────────

void DrawNodeCastle(Vector2 pos, float t, bool isMain) {
    int x = (int)pos.x, y = (int)pos.y;
    Color wall = isMain ? (Color){90, 80, 70, 255} : (Color){75, 68, 60, 255};
    Color wallHi = isMain ? (Color){110, 100, 85, 255} : (Color){90, 82, 72, 255};
    // wallHi used for battlements highlight

    // Main tower
    PX(x - 5, y - 16, 11, 18, wall);
    PX(x - 4, y - 16, 9, 2, wallHi);
    // Battlements
    PX(x - 6, y - 18, 3, 2, wall);
    PX(x - 1, y - 18, 3, 2, wall);
    PX(x + 4, y - 18, 3, 2, wall);
    // Side towers
    PX(x - 8, y - 12, 4, 14, wall);
    PX(x + 5, y - 12, 4, 14, wall);
    PX(x - 9, y - 14, 2, 2, wall);
    PX(x + 8, y - 14, 2, 2, wall);
    // Gate
    PX(x - 2, y - 2, 5, 4, (Color){30, 25, 20, 255});
    PX(x - 1, y - 2, 3, 3, (Color){45, 38, 30, 255});

    // Lit windows (animated flicker)
    float flicker = 0.7f + 0.3f * sinf(t * 4.0f);
    Color windowCol = (Color){
        (unsigned char)(255 * flicker),
        (unsigned char)(180 * flicker),
        (unsigned char)(50 * flicker), 255
    };
    PX(x - 3, y - 12, 2, 2, windowCol);
    PX(x + 2, y - 12, 2, 2, windowCol);
    PX(x - 3, y - 7, 2, 2, windowCol);
    PX(x + 2, y - 7, 2, 2, windowCol);

    // Animated flag on main tower
    float flagWave = sinf(t * 3.0f) * 2.0f;
    Color flagCol = isMain ? PAL_GOLD : PAL_BLUE;
    // Pole
    PX(x, y - 24, 1, 6, PAL_STONE_LIGHT);
    // Flag body
    PX(x + 1, (int)(y - 23 + flagWave), 5, 3, flagCol);
    PX(x + 2, (int)(y - 22 + flagWave), 3, 1,
       (Color){flagCol.r - 30, flagCol.g - 30, flagCol.b, 255});

    // Shop/investment indicators
    if (G.nodes[0].hasPlayerShop || isMain) { // placeholder check
        // We'll check the actual node in MapDrawNodes
    }
}

void DrawNodeVillage(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;
    (void)t;

    // House 1 (left)
    PX(x - 10, y - 6, 7, 6, (Color){80, 65, 50, 255});
    PX(x - 11, y - 8, 9, 3, (Color){120, 50, 30, 255}); // roof
    PX(x - 8, y - 3, 2, 2, PAL_AMBER); // window

    // House 2 (right)
    PX(x + 2, y - 7, 8, 7, (Color){75, 60, 48, 255});
    PX(x + 1, y - 10, 10, 3, (Color){110, 45, 28, 255}); // roof
    PX(x + 5, y - 4, 2, 2, PAL_AMBER); // window

    // Market stall (center)
    PX(x - 3, y - 2, 6, 3, (Color){100, 80, 50, 255});
    PX(x - 4, y - 4, 8, 2, PAL_RED); // awning

    // Well
    PX(x + 12, y - 3, 4, 3, PAL_STONE);
    PX(x + 13, y - 5, 2, 2, PAL_STONE_LIGHT);
    PX(x + 13, y - 1, 2, 1, PAL_WATER_LIGHT);
}

void DrawNodeFarm(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;

    // Barn
    PX(x - 6, y - 8, 10, 8, (Color){120, 55, 30, 255});
    PX(x - 7, y - 11, 12, 4, (Color){140, 60, 35, 255}); // roof
    PX(x - 3, y - 4, 4, 4, (Color){50, 30, 18, 255});     // door

    // Fenced field
    for (int i = 0; i < 5; i++) {
        PX(x + 8 + i * 4, y - 1, 1, 3, (Color){100, 80, 45, 255});
    }
    PX(x + 8, y - 1, 17, 1, (Color){100, 80, 45, 255}); // top rail
    PX(x + 8, y + 1, 17, 1, (Color){100, 80, 45, 255}); // bottom rail

    // Crop rows (animated gentle sway)
    for (int row = 0; row < 2; row++) {
        for (int col = 0; col < 4; col++) {
            float sway = sinf(t * 1.5f + col * 0.5f + row) * 0.5f;
            int cx = x + 9 + col * 4;
            int cy = y - 3 + row * 3;
            PX(cx, (int)(cy + sway), 2, 2, (Color){80, 140, 40, 255});
            PX(cx, (int)(cy + sway - 1), 1, 1, (Color){100, 160, 50, 255});
        }
    }

    // Animated windmill
    float angle = t * 1.2f;
    int wx = x - 12, wy = y - 4;
    PX(wx - 1, wy - 4, 3, 8, PAL_STONE);
    // Blades (4 arms rotating)
    for (int arm = 0; arm < 4; arm++) {
        float a = angle + arm * 1.5708f; // PI/2
        int bx = (int)(cosf(a) * 5);
        int by = (int)(sinf(a) * 5);
        DrawLine(wx, wy - 2, wx + bx, wy - 2 + by, PAL_STONE_LIGHT);
    }
}

void DrawNodeMine(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;

    // Rock face
    PX(x - 8, y - 10, 16, 10, (Color){55, 50, 48, 255});
    PX(x - 6, y - 12, 12, 3, (Color){60, 55, 52, 255});
    // Rock detail
    PX(x - 5, y - 8, 3, 2, (Color){50, 45, 42, 255});
    PX(x + 3, y - 6, 4, 3, (Color){65, 58, 55, 255});

    // A-frame entrance
    PX(x - 3, y - 2, 7, 2, (Color){90, 70, 40, 255});
    // Entrance dark
    PX(x - 2, y - 4, 5, 4, (Color){20, 15, 12, 255});
    // A-frame beams
    DrawLine(x - 3, y - 1, x, y - 6, (Color){100, 80, 45, 255});
    DrawLine(x + 4, y - 1, x + 1, y - 6, (Color){100, 80, 45, 255});

    // Ore glow (animated pulse)
    float pulse = 0.5f + 0.5f * sinf(t * 2.5f);
    Color oreGlow = (Color){
        (unsigned char)(180 * pulse),
        (unsigned char)(120 * pulse),
        (unsigned char)(40 * pulse),
        (unsigned char)(150 * pulse)
    };
    PX(x - 1, y - 3, 2, 1, oreGlow);
    PX(x + 5, y - 9, 2, 2, oreGlow);
    PX(x - 4, y - 7, 1, 2, oreGlow);

    // Pickaxe icon
    PX(x + 8, y - 5, 1, 5, (Color){120, 90, 50, 255}); // handle
    PX(x + 7, y - 6, 3, 2, PAL_STONE_LIGHT);            // head
}

void DrawNodeWorkshop(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;

    // Building
    PX(x - 7, y - 8, 14, 9, (Color){75, 65, 55, 255});
    PX(x - 8, y - 11, 16, 4, (Color){110, 50, 30, 255}); // roof

    // Window
    PX(x - 4, y - 6, 2, 2, PAL_AMBER);
    PX(x + 3, y - 6, 2, 2, PAL_AMBER);

    // Door
    PX(x - 1, y - 3, 3, 4, (Color){50, 35, 25, 255});

    // Chimney with smoke particles
    PX(x + 5, y - 14, 3, 4, PAL_STONE);
    // Smoke (animated rising particles)
    for (int s = 0; s < 3; s++) {
        float smokeY = y - 16 - s * 4 - fmodf(t * 8.0f, 4.0f);
        float smokeX = x + 6 + sinf(t * 1.5f + s * 1.2f) * 2.0f;
        unsigned char alpha = (unsigned char)(120 - s * 35);
        PX((int)smokeX, (int)smokeY, 2, 2,
           (Color){100, 95, 90, alpha});
    }

    // Animated rotating gear
    float gearAngle = t * 2.0f;
    int gx = x + 10, gy = y - 5;
    // Gear center
    PX(gx - 1, gy - 1, 3, 3, PAL_STONE_LIGHT);
    // Gear teeth (4 rotating)
    for (int tooth = 0; tooth < 4; tooth++) {
        float a = gearAngle + tooth * 1.5708f;
        int tx = (int)(cosf(a) * 3);
        int ty = (int)(sinf(a) * 3);
        PX(gx + tx, gy + ty, 2, 2, PAL_STONE);
    }
}

void DrawNodeMill(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;

    // Stone tower
    PX(x - 4, y - 12, 9, 14, PAL_STONE);
    PX(x - 3, y - 12, 7, 2, PAL_STONE_LIGHT);

    // Cone roof
    PX(x - 5, y - 14, 11, 2, (Color){90, 70, 45, 255});
    PX(x - 3, y - 16, 7, 2, (Color){100, 78, 50, 255});
    PX(x - 1, y - 17, 3, 1, (Color){110, 85, 55, 255});

    // Window
    PX(x - 1, y - 8, 2, 2, PAL_AMBER);

    // Door
    PX(x - 1, y - 2, 3, 3, (Color){50, 35, 25, 255});

    // Animated windmill arms (4 blades)
    float angle = t * 1.0f;
    int cx = x + 1, cy = y - 10;
    for (int blade = 0; blade < 4; blade++) {
        float a = angle + blade * 1.5708f;
        float len = 10.0f;
        int ex = cx + (int)(cosf(a) * len);
        int ey = cy + (int)(sinf(a) * len);
        DrawLine(cx, cy, ex, ey, (Color){110, 90, 55, 255});
        // Blade surface
        int mx = cx + (int)(cosf(a) * len * 0.6f);
        int my = cy + (int)(sinf(a) * len * 0.6f);
        float perpA = a + 1.5708f;
        int px1 = mx + (int)(cosf(perpA) * 2);
        int py1 = my + (int)(sinf(perpA) * 2);
        DrawLine(mx, my, px1, py1, (Color){100, 80, 48, 255});
    }
    // Center hub
    PX(cx - 1, cy - 1, 3, 3, PAL_STONE_LIGHT);
}

void DrawNodePort(Vector2 pos, float t) {
    int x = (int)pos.x, y = (int)pos.y;

    // Dock planks
    PX(x - 8, y - 1, 16, 3, (Color){90, 70, 40, 255});
    PX(x - 8, y - 1, 16, 1, (Color){100, 80, 50, 255});
    // Dock posts
    PX(x - 7, y + 2, 2, 3, (Color){70, 55, 35, 255});
    PX(x + 5, y + 2, 2, 3, (Color){70, 55, 35, 255});

    // Water below dock
    float waterShimmer = sinf(t * 2.0f) * 0.3f + 0.7f;
    for (int w = 0; w < 4; w++) {
        float wx2 = x - 6 + w * 5.0f + sinf(t * 1.5f + w) * 1.0f;
        PX((int)wx2, y + 3 + (w % 2), 3, 1,
           (Color){(unsigned char)(50 * waterShimmer),
                   (unsigned char)(90 * waterShimmer),
                   (unsigned char)(160 * waterShimmer), 180});
    }

    // Ship/boat
    PX(x - 4, y - 5, 10, 3, (Color){100, 70, 35, 255}); // hull
    PX(x - 3, y - 5, 8, 1, (Color){110, 80, 42, 255});   // deck
    // Mast
    PX(x, y - 14, 1, 10, (Color){90, 70, 40, 255});
    // Sail (animated billowing)
    float billowFactor = sinf(t * 1.8f) * 1.5f;
    PX(x + 1, y - 13, (int)(5 + billowFactor), 6, (Color){200, 190, 170, 255});
    PX(x + 1, y - 12, (int)(4 + billowFactor), 4, (Color){210, 200, 185, 255});

    // Anchor icon (right side)
    PX(x + 9, y - 4, 1, 4, PAL_STONE_LIGHT);
    PX(x + 8, y - 1, 3, 1, PAL_STONE_LIGHT);
    PX(x + 9, y - 5, 1, 1, PAL_STONE);
}

// ── Draw all nodes ──────────────────────────────────────────
void MapDrawNodes(void) {
    for (int i = 0; i < G.nodeCount; i++) {
        MapNode *n = &G.nodes[i];
        float t = n->animTimer;

        switch (n->type) {
            case NODE_CASTLE:
                DrawNodeCastle(n->pos, t, i == 0);
                break;
            case NODE_VILLAGE:
                DrawNodeVillage(n->pos, t);
                break;
            case NODE_FARM:
                DrawNodeFarm(n->pos, t);
                break;
            case NODE_MINE:
                DrawNodeMine(n->pos, t);
                break;
            case NODE_WORKSHOP:
                DrawNodeWorkshop(n->pos, t);
                break;
            case NODE_MILL:
                DrawNodeMill(n->pos, t);
                break;
            case NODE_PORT:
                DrawNodePort(n->pos, t);
                break;
            default:
                break;
        }

        // Shop indicator
        if (n->hasPlayerShop) {
            int sx = (int)n->pos.x + 12, sy = (int)n->pos.y - 16;
            PX(sx, sy, 5, 4, PAL_GOLD);
            PX(sx + 1, sy + 1, 3, 2, PAL_BG);
            PX(sx + 2, sy - 1, 1, 1, PAL_GOLD); // sign post
        }

        // Investment indicators (small pips)
        int investCount = 0;
        for (int g = 0; g < GOOD_COUNT; g++)
            investCount += n->investLevel[g];
        if (investCount > 0) {
            int ix = (int)n->pos.x - 8, iy = (int)n->pos.y + 4;
            for (int p = 0; p < investCount && p < 6; p++) {
                PX(ix + p * 3, iy, 2, 2, PAL_TEAL);
            }
        }

        // Ghost merchant shop indicators
        for (int gs = 0; gs < n->ghostShopCount; gs++) {
            int gx = (int)n->pos.x - 12 + gs * 5;
            int gy = (int)n->pos.y - 18;
            PX(gx, gy, 3, 3, PAL_PURPLE);
            PX(gx + 1, gy + 1, 1, 1, PAL_BG);
        }
    }
}

// ── Labels ──────────────────────────────────────────────────
void MapDrawLabels(void) {
    for (int i = 0; i < G.nodeCount; i++) {
        MapNode *n = &G.nodes[i];
        Vector2 sz = MeasureTextEx(G.font, n->name, 8, 1);
        int x = (int)n->pos.x - (int)sz.x / 2;
        int y = (int)n->pos.y + 8;

        // Background for readability
        DrawRectangle(x - 2, y - 1, (int)sz.x + 4, (int)sz.y + 2, (Color){0, 0, 0, 180});
        DrawTextEx(G.font, n->name, (Vector2){(float)x, (float)y}, 8, 1, PAL_TEXT);
    }
}

// ── Vignette ────────────────────────────────────────────────
void MapDrawVignette(void) {
    // Top and bottom dark gradients
    for (int y = 0; y < 30; y++) {
        unsigned char a = (unsigned char)(180 - y * 6);
        DrawRectangle(0, y, RENDER_W, 1, (Color){0, 0, 0, a});
    }
    for (int y = 0; y < 20; y++) {
        unsigned char a = (unsigned char)(140 - y * 7);
        DrawRectangle(0, RENDER_H - 1 - y, RENDER_W, 1, (Color){0, 0, 0, a});
    }
    // Left and right edges
    for (int x = 0; x < 20; x++) {
        unsigned char a = (unsigned char)(100 - x * 5);
        DrawRectangle(x, 0, 1, RENDER_H, (Color){0, 0, 0, a});
        DrawRectangle(RENDER_W - 1 - x, 0, 1, RENDER_H, (Color){0, 0, 0, a});
    }
}

// ── Full draw ───────────────────────────────────────────────
void MapDraw(void) {
    MapDrawBackground();
    MapDrawRoutes();
    MapDrawNodes();
    MapDrawLabels();
    MapDrawVignette();
}

// ── Utility ─────────────────────────────────────────────────

int MapGetNodeAt(Vector2 worldPos) {
    for (int i = 0; i < G.nodeCount; i++) {
        Vector2 d = { worldPos.x - G.nodes[i].pos.x,
                      worldPos.y - G.nodes[i].pos.y };
        if (d.x * d.x + d.y * d.y < 15 * 15) return i;
    }
    return -1;
}

bool MapNodesConnected(int a, int b) {
    MapNode *n = &G.nodes[a];
    for (int i = 0; i < n->connectionCount; i++) {
        if (n->connections[i] == b) return true;
    }
    return false;
}

int MapGetRoute(int a, int b) {
    for (int i = 0; i < G.routeCount; i++) {
        if ((G.routes[i].nodeA == a && G.routes[i].nodeB == b) ||
            (G.routes[i].nodeA == b && G.routes[i].nodeB == a))
            return i;
    }
    return -1;
}

Vector2 MapGetRoutePoint(int routeIdx, float t) {
    Route *r = &G.routes[routeIdx];
    Vector2 a = G.nodes[r->nodeA].pos;
    Vector2 b = G.nodes[r->nodeB].pos;
    Vector2 c = r->control;
    float it = 1.0f - t;
    return (Vector2){
        it * it * a.x + 2.0f * it * t * c.x + t * t * b.x,
        it * it * a.y + 2.0f * it * t * c.y + t * t * b.y
    };
}
