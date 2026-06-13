#ifndef UI_H
#define UI_H

#include "game.h"

void UIInit(void);
void UIUpdate(float dt);
void UIDraw(void);

// Sub-draws (called from UIDraw)
void UIDrawEmpireBar(void);
void UIDrawRepBar(void);
void UIDrawHUD(void);
void UIDrawMarketPanel(void);
void UIDrawCardHand(void);
void UIDrawComboBanner(void);
void UIDrawRouteBuilder(void);
void UIDrawJournal(void);

// Interaction
void UIHandleMapClick(Vector2 worldPos);
void UIHandleMarketClick(Vector2 screenPos);
void UIHandleCardClick(Vector2 screenPos);
void UIHandlePillageClick(Vector2 screenPos);
void UIHandleRouteBuilderClick(Vector2 worldPos);
void UIHandleSocialClick(Vector2 screenPos);

#endif // UI_H
