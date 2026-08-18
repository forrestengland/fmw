#include "fbuttonview.h"
#include <stdlib.h>

fbuttonview* fbuttonview_create(void) {
  fbuttonview* fbv = malloc(sizeof(*fbv));
  fbv->value = 0;
  fbv->x = 0;
  fbv->y = 0;
  fbv->h = 8;
  fbv->label = "";
  fbv->w = strlen(fbv->label) * 8;
  return fbv;
}

void fbuttonview_setlabel(fbuttonview* fbv, char* label) {
  fbv->label = label;
  fbv->w = strlen(fbv->label) * 8;
}

int fbuttonview_isinside(fbuttonview* fbv, int x, int y) {
  if (x >= fbv->x && x <= fbv->x + fbv->w && y >= fbv->y && y <= fbv->y + fbv->h) {
    return 1;
  } else {
    return 0;
  }
}

void fbuttonview_mousedown(fbuttonview* fbv, int x, int y) {
  fbv->value = !fbv->value;
}

void fbuttonview_draw(fbuttonview* fbv, fgraphics* gui, fpixelfont* font) {
  if (fbv->value) {
    fpixelfont_setcolor(font, 200, 10, 10);
    fpixelfont_print(font, gui, fbv->x, fbv->y, fbv->label);
    fpixelfont_setcolor(font, 10, 10, 10);
  } else {
    fpixelfont_print(font, gui, fbv->x, fbv->y, fbv->label);
  }
}

void fbuttonview_free(fbuttonview* fbv) {
  free(fbv);
}
