#include "flabelview.h"
#include <stdlib.h>

flabelview* flabelview_create(void) {
  flabelview* flv = malloc(sizeof(*flv));
  flv->x = 0;
  flv->y = 0;
  flv->h = 8;
  flv->label = "";
  flv->w = strlen(flv->label) + 4 * 8;
  return flv;
}

void flabelview_setlabel(flabelview* flv, char* label) {
  flv->label = label;
  flv->w = (strlen(flv->label) + 4) * 8;
}
void flabelview_draw(flabelview* flv, fgraphics* gui, fpixelfont* font) {
  fpixelfont_print(font, gui, flv->x, flv->y, flv->label);
}

void flabelview_free(flabelview* flv) {
  free(flv);
}
