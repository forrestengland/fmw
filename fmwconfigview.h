#ifndef H_FMWCONFIGVIEW
#define H_FMWCONFIGVIEW

#include "fgraphics.h"
#include "fpixelfont.h"
#include "fmidiin.h"

typedef struct {
  int x, y;
  int w, h;
  int visible;
  int midiinputindex;
} fmwconfigview;

fmwconfigview* fmwconfigview_create(void);
void fmwconfigview_free(fmwconfigview* fmwcfgv);
void fmwconfigview_draw(fmwconfigview* fmwcfgv, fgraphics* gui, fpixelfont* font, fmidiin* midiin);
void fmwconfigview_mousedown(fmwconfigview* fmwcfgv, fmidiin* midiin, int x, int y);

#endif
