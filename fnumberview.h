#ifndef H_FNUMBERVIEW
#define H_FNUMBERVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

typedef struct {
  int value;
  int x;
  int y;
  int w;
  int h;
  char* label;
  int max;
  int min;
  int hasfocus;
} fnumberview;

fnumberview* fnumberview_create(void);
void fnumberview_setlabel(fnumberview* fnv, char* label);
int fnumberview_isinside(fnumberview* fnv, int x, int y);
void fnumberview_mousedown(fnumberview* fnv, int x, int y);
void fnumberview_mousewheel(fnumberview* fnv, int wheel);
void fnumberview_draw(fnumberview* fnv, fgraphics* gui, fpixelfont* font);
void fnumberview_free(fnumberview* fbv);

#endif
