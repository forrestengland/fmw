#ifndef H_FSEQUENCEVIEW
#define H_FSEQUENCEVIEW

#include "fmwmetro.h"
#include "fgraphics.h"
#include "fsequence.h"

#define FSEQUENCEVIEW_KEYCOUNT 88

typedef struct {
  fmwmetro* metro;
  fsequence* seq;
  int selectednote;
  int drag;
  int enddrag;
  int x, y, w, h;
  int keysdown[128];
} fsequenceview;

fsequenceview* fsequenceview_create(void);
void fsequenceview_setmetro(fsequenceview* sv, fmwmetro* m);
void fsequenceview_setsequence(fsequenceview* sv, fsequence* seq);
void fsequenceview_geteventcoords(fsequenceview* sv, fsequenceevent* ev, int* x, int* y, int *w, int *h);
void fsequenceview_draw(fsequenceview* sv, fgraphics* gui, int x, int y, int w, int h);
void fsequenceview_mousedown(fsequenceview* sv, int mx, int my, int x, int y, int w, int h);
void fsequenceview_mouseup(fsequenceview* sv, int mx, int my, int x, int y, int w, int h);
void fsequenceview_mousemove(fsequenceview* sv, int mx, int my, int x, int y, int w, int h);
void fsequenceview_mousewheel(fsequenceview* sv, int wheel);
void fsequenceview_deleteselectednote(fsequenceview* sv);
int fsequenceview_isinside(fsequenceview* sv, int mx, int my);
void fsequenceview_free(fsequenceview* sv);

#endif
