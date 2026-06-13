#ifndef TRADERS_H
#define TRADERS_H

#include "game.h"

void TradersInit(void);
const char *TraderGetRelTierName(float relationship);
float TraderGetSellBonus(float relationship);
float TraderGetBuyDiscount(float relationship);
void  TraderAddRelationship(Trader *t, float amount);

#endif // TRADERS_H
