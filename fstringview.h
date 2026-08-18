#ifndef H_FSTRINGVIEW
#define H_FSTRINGVIEW

#include "fgraphics.h"
#include "fpixelfont.h"

#define FSTRINGVIEW_MAXLENGTH 255

typedef struct {
  int x, y, w, h;
  char* label;
  char value[FSTRINGVIEW_MAXLENGTH];
  int length;
  int hasfocus;
} fstringview;

fstringview* fstringview_create();
void fstringview_setlabel(fstringview* fsv, char* label);
void fstringview_keydown(fstringview* fsv, int key);
void fstringview_draw(fstringview* fsv, fgraphics* gui, fpixelfont* font);
int fstringview_isinside(fstringview* fsv, int x, int y);
void fstringview_mousedown(fstringview* fsv, int x, int y);
void fstringview_free(fstringview* fsv);

#endif
