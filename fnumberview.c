#include "fnumberview.h"
#include <stdlib.h>

fnumberview* fnumberview_create(void) {
  fnumberview* fnv = malloc(sizeof(*fnv));
  fnv->value = 0;
  fnv->x = 0;
  fnv->y = 0;
  fnv->h = 8;
  fnv->label = "";
  fnv->w = strlen(fnv->label) + 4 * 8;
  fnv->max = 1;
  fnv->min = 0;
  fnv->hasfocus = 0;
  return fnv;
}

void fnumberview_setlabel(fnumberview* fnv, char* label) {
  fnv->label = label;
  fnv->w = (strlen(fnv->label) + 4) * 8;
}

int fnumberview_isinside(fnumberview* fnv, int x, int y) {
  if (x >= fnv->x && x <= fnv->x + fnv->w && y >= fnv->y && y <= fnv->y + fnv->h) {
    return 1;
  } else {
    return 0;
  }
}

void fnumberview_mousedown(fnumberview* fnv, int x, int y) {
  fnv->hasfocus = 1;
}

void fnumberview_mousewheel(fnumberview* fnv, int wheel) {
  fnv->value += wheel;
  if (fnv->value > fnv->max) fnv->value = fnv->max;
  else if (fnv->value < fnv->min) fnv->value = fnv->min;
  printf("fnumberview mousewheel: %d, setting value to %d\n", wheel, fnv->value);
}

void fnumberview_draw(fnumberview* fnv, fgraphics* gui, fpixelfont* font) {
  if (fnv->hasfocus) {
    fpixelfont_setcolor(font, 200, 10, 10);
    fpixelfont_print(font, gui, fnv->x, fnv->y, fnv->label);
    char c[5];
    snprintf(c, 5, ":%03d", fnv->value);
    fpixelfont_print(font, gui, fnv->x+(strlen(fnv->label)*8), fnv->y, c);
    fpixelfont_setcolor(font, 10, 10, 10);
  } else {
    fpixelfont_print(font, gui, fnv->x, fnv->y, fnv->label);
    char c[5];
    snprintf(c, 5, ":%03d", fnv->value);
    fpixelfont_print(font, gui, fnv->x+(strlen(fnv->label)*8), fnv->y, c);
  }
}

void fnumberview_free(fnumberview* fnv) {
  free(fnv);
}
