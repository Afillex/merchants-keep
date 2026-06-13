#ifndef ECONOMY_H
#define ECONOMY_H

#include "game.h"

void EconomyInit(void);
int  EconomyGetBuyPrice(int nodeId, GoodType good);
int  EconomyGetSellPrice(int nodeId, GoodType good);
int  EconomyGetPublicPrice(int nodeId, GoodType good, bool isBuy);
int  EconomyGetInvestCost(int nodeId, GoodType good);
float EconomyGetInvestDiscount(int nodeId, GoodType good);
bool EconomyCanProcess(int nodeId, int recipeIdx);
void EconomyProcessGood(int recipeIdx);
void EconomyInvest(int nodeId, GoodType good);
void EconomyBuyGood(int nodeId, GoodType good, int qty);
void EconomySellGood(int nodeId, GoodType good, int qty);
void EconomyDayTick(void);

#endif // ECONOMY_H
