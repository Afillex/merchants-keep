#include "save.h"
#include <stdio.h>
#include <string.h>

// Simple binary save format (no JSON dependency needed)
// Header: "MKEEP" + version byte
#define SAVE_MAGIC "MKEEP"
#define SAVE_VERSION 1

bool SaveGame(const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) return false;

    // Header
    fwrite(SAVE_MAGIC, 1, 5, f);
    unsigned char ver = SAVE_VERSION;
    fwrite(&ver, 1, 1, f);

    // Player
    fwrite(&G.player, sizeof(Player), 1, f);

    // Node state (investment levels, stock, shops, trader relationships)
    for (int i = 0; i < G.nodeCount; i++) {
        fwrite(G.nodes[i].investLevel, sizeof(int), GOOD_COUNT, f);
        fwrite(G.nodes[i].stock, sizeof(int), GOOD_COUNT, f);
        fwrite(&G.nodes[i].hasPlayerShop, sizeof(bool), 1, f);
        for (int t = 0; t < G.nodes[i].traderCount; t++) {
            fwrite(&G.nodes[i].traders[t].relationship, sizeof(float), 1, f);
        }
    }

    // Custom routes
    fwrite(&G.customRouteCount, sizeof(int), 1, f);
    fwrite(G.customRoutes, sizeof(CustomRoute), G.customRouteCount, f);

    // Easter eggs
    fwrite(G.eggs, sizeof(EasterEgg), MAX_EASTER_EGGS, f);

    // Ghost merchants war state
    for (int i = 0; i < G.ghostCount; i++) {
        fwrite(&G.ghosts[i].atWar, sizeof(bool), 1, f);
        fwrite(&G.ghosts[i].warTravelsLeft, sizeof(int), 1, f);
    }

    fclose(f);
    return true;
}

bool LoadGame(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return false;

    // Verify header
    char magic[6] = {0};
    fread(magic, 1, 5, f);
    if (strncmp(magic, SAVE_MAGIC, 5) != 0) {
        fclose(f);
        return false;
    }
    unsigned char ver;
    fread(&ver, 1, 1, f);
    if (ver != SAVE_VERSION) {
        fclose(f);
        return false;
    }

    // Player
    fread(&G.player, sizeof(Player), 1, f);

    // Node state
    for (int i = 0; i < G.nodeCount; i++) {
        fread(G.nodes[i].investLevel, sizeof(int), GOOD_COUNT, f);
        fread(G.nodes[i].stock, sizeof(int), GOOD_COUNT, f);
        fread(&G.nodes[i].hasPlayerShop, sizeof(bool), 1, f);
        for (int t = 0; t < G.nodes[i].traderCount; t++) {
            fread(&G.nodes[i].traders[t].relationship, sizeof(float), 1, f);
        }
    }

    // Custom routes
    fread(&G.customRouteCount, sizeof(int), 1, f);
    fread(G.customRoutes, sizeof(CustomRoute), G.customRouteCount, f);

    // Easter eggs
    fread(G.eggs, sizeof(EasterEgg), MAX_EASTER_EGGS, f);

    // Ghost merchants
    for (int i = 0; i < G.ghostCount; i++) {
        fread(&G.ghosts[i].atWar, sizeof(bool), 1, f);
        fread(&G.ghosts[i].warTravelsLeft, sizeof(int), 1, f);
    }

    fclose(f);
    return true;
}

bool SaveExists(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}
