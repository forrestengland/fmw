#include "ffloatview.h"
#include <stdlib.h>

ffloatview* ffloatview_create(void) {
  ffloatview* ffv = malloc(sizeof(*ffv));
  ffv->value = 0;
  ffv->x = 0;
  ffv->y = 0;
  ffv->h = 8;
  ffv->label = "";
  ffv->w = strlen(ffv->label) + 4 * 8;
  ffv->max = 1;
  ffv->min = 0;
  ffv->hasfocus = 0;
  return ffv;
}

void ffloatview_setlabel(ffloatview* ffv, char* label) {
  ffv->label = label;
  ffv->w = (strlen(ffv->label) + 4) * 8;
}

int ffloatview_isinside(ffloatview* ffv, int x, int y) {
  if (x >= ffv->x && x <= ffv->x + ffv->w && y >= ffv->y && y <= ffv->y + ffv->h) {
    return 1;
  } else {
    return 0;
  }
}

void ffloatview_mousedown(ffloatview* ffv, int x, int y) {
  ffv->hasfocus = 1;
}

void ffloatview_mousewheel(ffloatview* ffv, int wheel) {
  ffv->value += wheel * 0.1;
  if (ffv->value > ffv->max) ffv->value = ffv->max;
  else if (ffv->value < ffv->min) ffv->value = ffv->min;
  printf("ffloatview mousewheel: %d, setting value to %f\n", wheel, ffv->value);
}

void ffloatview_draw(ffloatview* ffv, fgraphics* gui, fpixelfont* font) {
  if (ffv->hasfocus) {
    fpixelfont_setcolor(font, 200, 10, 10);
    fpixelfont_print(font, gui, ffv->x, ffv->y, ffv->label);
    char c[7];
    snprintf(c, 7, ":%01.3f", ffv->value);
    fpixelfont_print(font, gui, ffv->x+(strlen(ffv->label)*8), ffv->y, c);
    fpixelfont_setcolor(font, 10, 10, 10);
  } else {
    fpixelfont_print(font, gui, ffv->x, ffv->y, ffv->label);
    char c[7];
    snprintf(c, 7, ":%01.3f", ffv->value);
    fpixelfont_print(font, gui, ffv->x+(strlen(ffv->label)*8), ffv->y, c);
  }
}

void ffloatview_free(ffloatview* ffv) {
  free(ffv);
}
