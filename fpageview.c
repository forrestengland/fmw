#include "fpageview.h"
#include <stdlib.h>

fpageview* fpageview_create(void) {
  fpageview* fpv = malloc(sizeof(*fpv));
  fpv->count = 0;
  fpv->active = 0;
  return fpv;
}

void fpageview_free(fpageview* fpv) {
  free(fpv);
}

void fpageview_add(fpageview* fpv, char* name) {
  fpv->pages[fpv->count].name = name;
  fpv->count++;
}

void fpageview_draw(fpageview* fpv, fgraphics* gui, fpixelfont* font) {
  fpv->x = 25;
  fpv->y = 10;
  fpv->w = FPAGEVIEW_WIDTH * fpv->count;
  fpv->h = FPAGEVIEW_HEIGHT;
  for (int p=0; p<fpv->count; p++) {
    if (fpv->active == p) fpixelfont_setcolor(font, 200, 10, 10);
    fgraphics_rectangle_draw(gui, fgraphics_color_highlight2, fpv->x + FPAGEVIEW_WIDTH * p, fpv->y, 
			     FPAGEVIEW_WIDTH, FPAGEVIEW_HEIGHT);
    if (fpv->active == p) fgraphics_rectangle_drawfilled(gui, fgraphics_color_highlight2, 
							 fpv->x + FPAGEVIEW_WIDTH * p, fpv->y, 
							 FPAGEVIEW_WIDTH, FPAGEVIEW_HEIGHT);
    fpixelfont_print(font, gui, fpv->x + FPAGEVIEW_WIDTH * p, fpv->y, fpv->pages[p].name);
    if (fpv->active == p) fpixelfont_setcolor(font, 10, 10, 10);
  }
}

int fpageview_isinside(fpageview* fpv, int x, int y) {
  if (x >= fpv->x && x <= fpv->x + fpv->w && y >= fpv->y && y <= fpv->y + fpv->h) return 1;
  else return 0;
}

void fpageview_mousedown(fpageview* fpv, int x, int y) {
  int dx = fpv->x;
  for (int p=0; p<fpv->count; p++) {
    if (x >= dx && x <= dx + FPAGEVIEW_WIDTH && y >= fpv->y && y <= fpv->y + FPAGEVIEW_HEIGHT) {
      fpv->active = p;
      break;
    }
    dx += FPAGEVIEW_WIDTH;
  }
}
