#ifndef CARDS_H
#define CARDS_H

#include "game.h"

void CardsInit(void);
void CardsBuildDeck(void);
void CardsDrawHand(void);
void CardsSelectCard(int handIdx);
int  CardsCheckCombo(void);
void CardsApplyEffect(int nodeId, GoodType good, bool isBuy, float *priceMod, float *repGain, float *relGain);
void CardsApplyCombo(int comboIdx, int nodeId, GoodType good, bool isBuy, float *priceMod, float *repGain, float *relGain);
void CardsResetSelection(void);
bool CardCanPlay(CardType type, int nodeId, GoodType good);
int  CardsGetTradeQty(void);

// Card info accessors
const char *CardGetName(CardType type);
const char *CardGetDesc(CardType type);
CardRarity  CardGetRarity(CardType type);
Color       CardGetColor(CardType type);
const CardEffect *CardGetEffect(CardType type);

// Combo info
const ComboDefinition *ComboGet(int idx);
int ComboCount(void);

#endif // CARDS_H
