#ifndef MAP_H
#define MAP_H

#include "game.h"

void MapInit(void);
void MapUpdate(float dt);
void MapDraw(void);
void MapDrawBackground(void);
void MapDrawRoutes(void);
void MapDrawNodes(void);
void MapDrawLabels(void);
void MapDrawVignette(void);

// Node pixel art drawing functions
void DrawNodeCastle(Vector2 pos, float t, bool isMain);
void DrawNodeVillage(Vector2 pos, float t);
void DrawNodeFarm(Vector2 pos, float t);
void DrawNodeMine(Vector2 pos, float t);
void DrawNodeWorkshop(Vector2 pos, float t);
void DrawNodeMill(Vector2 pos, float t);
void DrawNodePort(Vector2 pos, float t);

// Utility
int  MapGetNodeAt(Vector2 worldPos);
bool MapNodesConnected(int a, int b);
int  MapGetRoute(int a, int b);
Vector2 MapGetRoutePoint(int routeIdx, float t);

#endif // MAP_H
