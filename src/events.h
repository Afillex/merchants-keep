#ifndef EVENTS_H
#define EVENTS_H

#include "game.h"

// Pillage
float  PillageCalcChance(int fromNode, int toNode);
void   PillageTrigger(int fromNode, int toNode);
void   PillageResolve(PillageResponse response);
void   PillageUpdate(float dt);
void   PillageDraw(void);

// Cinematics
void   CinematicStart(int type); // 0=shop, 1=tradewar, 2=merchantking
void   CinematicUpdate(float dt);
void   CinematicDraw(void);
bool   CinematicIsActive(void);

// Easter Eggs
void   EasterEggsInit(void);
void   EasterEggsCheck(void);

// Toast
void   ToastShow(const char *text, ToastType type, float duration);
void   ToastUpdate(float dt);
void   ToastDraw(void);

#endif // EVENTS_H
