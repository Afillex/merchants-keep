#ifndef PLAYER_H
#define PLAYER_H

#include "game.h"

void PlayerInit(void);
void PlayerUpdate(float dt);
void PlayerDraw(void);
void PlayerStartTravel(int targetNode);
int  PlayerBagTotal(void);
bool PlayerCanCarry(int amount);
void PlayerAddReputation(float amount);
int  PlayerGetRepTier(void);
int  PlayerGetEmpireTier(void);
int  PlayerGetEmpireScore(void);
void PlayerUpdateClass(void);

#endif // PLAYER_H
