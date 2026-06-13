#include "player.h"
#include "map.h"
#include "economy.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static float EaseInOutCubic(float t) {
    return t < 0.5f ? 4.0f * t * t * t
                    : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
}

static void SpawnDust(Vector2 pos) {
    if (G.particleCount >= MAX_PARTICLES) return;
    Particle *p = &G.particles[G.particleCount++];
    p->pos = pos;
    p->vel = (Vector2){
        ((float)(rand() % 100) / 100.0f - 0.5f) * 15.0f,
        -((float)(rand() % 100) / 100.0f) * 10.0f - 5.0f
    };
    p->life = p->maxLife = 0.4f + (float)(rand() % 30) / 100.0f;
    p->color = (Color){140, 130, 100, 180};
    p->size = 1.0f;
}

void PlayerInit(void) {
    Player *p = &G.player;
    memset(p, 0, sizeof(Player));
    p->gold = 120;           // slightly more starting gold for strategic buys
    p->bagCapacity = EMPIRE_BAG_SIZE[0];
    p->mclass = CLASS_WANDERER;
    p->reputation = 0;
    p->currentNode = 0;
    p->targetNode = -1;
    p->day = 1;
    p->lastVisitedNode = -1;
    p->pillageImmuneTurns = 0;
}

void PlayerUpdate(float dt) {
    Player *p = &G.player;
    p->bobTimer += dt;

    if (p->isTravelling && p->targetNode >= 0) {
        p->travelProgress += dt * 0.5f;

        p->dustTimer += dt;
        if (p->dustTimer > 0.08f) {
            p->dustTimer = 0.0f;
            int routeIdx = MapGetRoute(p->currentNode, p->targetNode);
            if (routeIdx >= 0) {
                Vector2 pos = MapGetRoutePoint(routeIdx,
                    EaseInOutCubic(p->travelProgress));
                SpawnDust((Vector2){pos.x, pos.y + 3});
            }
        }

        if (p->travelProgress >= 1.0f) {
            p->travelProgress = 0.0f;
            p->isTravelling = false;
            p->currentNode = p->targetNode;
            p->targetNode = -1;
            p->day++;

            PlayerAddReputation(0.5f);

            // Pillage immunity countdown
            if (p->pillageImmuneTurns > 0) p->pillageImmuneTurns--;

            // Easter egg: consecutive visits
            if (p->lastVisitedNode == p->currentNode) {
                p->consecutiveVisits++;
            } else {
                p->consecutiveVisits = 1;
            }
            p->lastVisitedNode = p->currentNode;

            // Passive income from shops
            for (int i = 0; i < G.nodeCount; i++) {
                if (G.nodes[i].hasPlayerShop) {
                    p->gold += 10 + rand() % 10;
                }
            }

            // Passive income from custom routes
            for (int i = 0; i < G.customRouteCount; i++) {
                CustomRoute *cr = &G.customRoutes[i];
                float income = cr->passiveIncome;
                if (cr->isProductionLine) income *= 1.5f;
                p->gold += (int)income;
            }

            // Economy day tick — restocking and price events
            EconomyDayTick();
        }
    }

    // Update particles
    for (int i = G.particleCount - 1; i >= 0; i--) {
        Particle *part = &G.particles[i];
        part->life -= dt;
        if (part->life <= 0) {
            G.particles[i] = G.particles[--G.particleCount];
            continue;
        }
        part->pos.x += part->vel.x * dt;
        part->pos.y += part->vel.y * dt;
        part->vel.y += 20.0f * dt;
    }
}

void PlayerDraw(void) {
    Player *p = &G.player;
    Vector2 pos;

    if (p->isTravelling && p->targetNode >= 0) {
        int routeIdx = MapGetRoute(p->currentNode, p->targetNode);
        if (routeIdx >= 0) {
            pos = MapGetRoutePoint(routeIdx, EaseInOutCubic(p->travelProgress));
        } else {
            pos = G.nodes[p->currentNode].pos;
        }
    } else {
        pos = G.nodes[p->currentNode].pos;
    }

    float bob = sinf(p->bobTimer * 3.0f) * 1.5f;
    int x = (int)pos.x, y = (int)pos.y + (int)bob;

    // Shadow
    DrawEllipse(x, y + 5, 4, 2, (Color){0, 0, 0, 80});

    // Boots
    DrawRectangle(x - 3, y + 2, 2, 2, (Color){60, 40, 25, 255});
    DrawRectangle(x + 1, y + 2, 2, 2, (Color){60, 40, 25, 255});
    // Legs
    DrawRectangle(x - 2, y, 2, 2, (Color){80, 60, 40, 255});
    DrawRectangle(x + 1, y, 2, 2, (Color){80, 60, 40, 255});
    // Torso
    DrawRectangle(x - 3, y - 4, 6, 4, (Color){120, 90, 50, 255});
    DrawRectangle(x - 2, y - 3, 4, 2, (Color){140, 105, 60, 255});
    // Head
    DrawRectangle(x - 2, y - 7, 4, 3, (Color){200, 170, 130, 255});
    // Eyes
    DrawRectangle(x - 1, y - 6, 1, 1, (Color){40, 30, 20, 255});
    DrawRectangle(x + 1, y - 6, 1, 1, (Color){40, 30, 20, 255});
    // Hat
    DrawRectangle(x - 3, y - 9, 6, 2, (Color){100, 40, 30, 255});
    DrawRectangle(x - 2, y - 10, 4, 1, (Color){110, 45, 32, 255});

    // Backpack
    if (PlayerBagTotal() > 0) {
        DrawRectangle(x + 3, y - 5, 3, 4, (Color){90, 70, 40, 255});
        DrawRectangle(x + 4, y - 5, 1, 1, (Color){110, 85, 50, 255});
    }

    // Particles
    for (int i = 0; i < G.particleCount; i++) {
        Particle *part = &G.particles[i];
        float alpha = part->life / part->maxLife;
        Color c = part->color;
        c.a = (unsigned char)(c.a * alpha);
        DrawRectangle((int)part->pos.x, (int)part->pos.y,
                      (int)part->size, (int)part->size, c);
    }
}

void PlayerStartTravel(int targetNode) {
    Player *p = &G.player;
    if (p->isTravelling) return;
    if (targetNode == p->currentNode) return;
    if (!MapNodesConnected(p->currentNode, targetNode)) return;

    p->targetNode = targetNode;
    p->travelProgress = 0.0f;
    p->isTravelling = true;
    p->dustTimer = 0.0f;
}

int PlayerBagTotal(void) {
    int total = 0;
    for (int i = 0; i < GOOD_COUNT; i++)
        total += G.player.bag[i];
    return total;
}

bool PlayerCanCarry(int amount) {
    return PlayerBagTotal() + amount <= G.player.bagCapacity;
}

void PlayerAddReputation(float amount) {
    G.player.reputation += amount;
    if (G.player.reputation > 100.0f) G.player.reputation = 100.0f;
    if (G.player.reputation < 0.0f) G.player.reputation = 0.0f;
}

int PlayerGetRepTier(void) {
    float rep = G.player.reputation;
    if (rep >= 90) return REP_LEGENDARY;
    if (rep >= 70) return REP_RENOWNED;
    if (rep >= 45) return REP_RESPECTED;
    if (rep >= 20) return REP_KNOWN;
    return REP_UNKNOWN;
}

int PlayerGetEmpireScore(void) {
    Player *p = &G.player;
    return p->gold
         + p->shopCount * 450
         + p->routeCount * 300
         + p->totalTrades * 8
         + p->totalInvestLevels * 200;
}

int PlayerGetEmpireTier(void) {
    int score = PlayerGetEmpireScore();
    for (int i = EMPIRE_TIER_COUNT - 1; i >= 0; i--) {
        if (score >= EMPIRE_THRESHOLDS[i]) return i;
    }
    return 0;
}

void PlayerUpdateClass(void) {
    Player *p = &G.player;
    if (p->totalTrades == 0) { p->mclass = CLASS_WANDERER; return; }

    bool allTraded = true;
    for (int i = 0; i < GOOD_COUNT; i++) {
        if (p->sellCountPerGood[i] == 0) { allTraded = false; break; }
    }
    if (allTraded && p->totalTrades >= 24) {
        p->mclass = CLASS_MERCHANT_KING;
        return;
    }

    int goodsTraded = 0;
    int processedCount = 0;
    for (int i = 0; i < GOOD_COUNT; i++) {
        if (p->sellCountPerGood[i] > 0) goodsTraded++;
    }
    for (int i = BASE_GOOD_COUNT; i < GOOD_COUNT; i++) {
        processedCount += p->sellCountPerGood[i];
    }
    if (goodsTraded >= 5 && processedCount >= 5) {
        p->mclass = CLASS_CHAIN_MASTER;
        return;
    }

    // Specialist classes — matches new good order
    for (int i = 0; i < BASE_GOOD_COUNT; i++) {
        if (p->sellCountPerGood[i] >= 4 &&
            (float)p->sellCountPerGood[i] / p->totalTrades > 0.4f) {
            // Map: GRAIN=0→GRAIN_BARON, STEEL=1→IRON_MERCHANT, etc
            MerchantClass cls;
            switch ((GoodType)i) {
                case GOOD_GRAIN:     cls = CLASS_GRAIN_BARON; break;
                case GOOD_STEEL:     cls = CLASS_IRON_MERCHANT; break;
                case GOOD_SILK:      cls = CLASS_SILK_ROAD; break;
                case GOOD_SPICES:    cls = CLASS_SPICE_LORD; break;
                case GOOD_POTIONS:   cls = CLASS_ALCHEMIST; break;
                case GOOD_ARTIFACTS: cls = CLASS_RELIC_HUNTER; break;
                default:             cls = CLASS_WANDERER; break;
            }
            p->mclass = cls;
            return;
        }
    }

    p->mclass = CLASS_WANDERER;
}
