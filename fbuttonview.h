#ifndef H_FBUTTONVIEW
#define H_FBUTTONVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

typedef struct {
  int value;
  int x;
  int y;
  int w;
  int h;
  char* label;
} fbuttonview;

fbuttonview* fbuttonview_create(void);
void fbuttonview_setlabel(fbuttonview* fbv, char* label);
int fbuttonview_isinside(fbuttonview* fbv, int x, int y);
void fbuttonview_mousedown(fbuttonview* fbv, int x, int y);
void fbuttonview_draw(fbuttonview* fbv, fgraphics* gui, fpixelfont* font);
void fbuttonview_free(fbuttonview* fbv);

#endif
