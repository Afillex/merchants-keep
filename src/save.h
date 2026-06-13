#ifndef SAVE_H
#define SAVE_H

#include "game.h"

bool SaveGame(const char *filename);
bool LoadGame(const char *filename);
bool SaveExists(const char *filename);

#endif // SAVE_H
