#ifndef H_FPAGEVIEW
#define H_FPAGEVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

#define FPAGEVIEW_MAX 8
#define FPAGEVIEW_WIDTH 100
#define FPAGEVIEW_HEIGHT 8

typedef struct {
  char* name;
} fpage;

typedef struct {
  fpage pages[FPAGEVIEW_MAX];
  int count;
  int active;
  int x, y, w, h;
} fpageview;

fpageview* fpageview_create(void);
void fpageview_draw(fpageview* fpv, fgraphics* gui, fpixelfont* font);
void fpageview_free(fpageview* fpv);
void fpageview_add(fpageview* fpv, char* name);
int fpageview_isinside(fpageview* fpv, int x, int y);
void fpageview_mousedown(fpageview* fpv, int x, int y);

#endif
