#ifndef SCREENS_H
#define SCREENS_H

#include "App.h"

// Colors, spacing and the font. 'scale' is the Windows display scale
// (1.25 on a screen set to 125%).
void setupStyle(float scale);

// Draws the whole window for one frame
void drawApp(App& app);

#endif
