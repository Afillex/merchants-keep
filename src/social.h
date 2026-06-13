#ifndef SOCIAL_H
#define SOCIAL_H

#include "game.h"

void SocialInit(void);
void SocialUpdate(float dt);
void SocialDeclareWar(int ghostIdx);
void SocialDraw(void);  // social panel overlay

#endif // SOCIAL_H
