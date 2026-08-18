#ifndef H_FFLOATVIEW
#define H_FFLOATVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

typedef struct {
  float value;
  int x;
  int y;
  int w;
  int h;
  char* label;
  int max;
  int min;
  int hasfocus;
} ffloatview;

ffloatview* ffloatview_create(void);
void ffloatview_setlabel(ffloatview* fnv, char* label);
int ffloatview_isinside(ffloatview* fnv, int x, int y);
void ffloatview_mousedown(ffloatview* fnv, int x, int y);
void ffloatview_mousewheel(ffloatview* fnv, int wheel);
void ffloatview_draw(ffloatview* fnv, fgraphics* gui, fpixelfont* font);
void ffloatview_free(ffloatview* fbv);

#endif
