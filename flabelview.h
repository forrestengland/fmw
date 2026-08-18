#ifndef H_FLABELVIEW
#define H_FLABELVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

typedef struct {
  int x;
  int y;
  int w;
  int h;
  char* label;
} flabelview;

flabelview* flabelview_create(void);
void flabelview_setlabel(flabelview* flv, char* label);
void flabelview_draw(flabelview* flv, fgraphics* gui, fpixelfont* font);
void flabelview_free(flabelview* flv);

#endif
