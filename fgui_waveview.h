#ifndef H_FGUI_WAVEVIEW
#define H_FGUI_WAVEVIEW

#include "fgraphics.h"

#define FGUI_WAVEVIEW_DEBUG 1

typedef struct fgui_waveview_s {

  int debug;

  int x;
  int y;
  int width;
  int height;

  float *buffer;
  unsigned long *pbufferlength;
  float *pplayindex;

  unsigned long ldpbl;
  float ldppi;

  int needrefresh;

} fgui_waveview;

fgui_waveview* fgui_waveview_create(int debug);
void fgui_waveview_setx(fgui_waveview *wv, int x);
void fgui_waveview_sety(fgui_waveview *wv, int y);
void fgui_waveview_setwidth(fgui_waveview *wv, int width);
void fgui_waveview_setheight(fgui_waveview *wv, int height);
void fgui_waveview_setbuffer(fgui_waveview *wv, float *buffer, unsigned long *plength);
void fgui_waveview_setplayindex(fgui_waveview *wv, float *pplayindex);
void fgui_waveview_draw(fgui_waveview *wv, fgraphics *fg);
int fgui_waveview_needrefresh(fgui_waveview *wv);
void fgui_waveview_setneedrefresh(fgui_waveview *wv);
void fgui_waveview_free(fgui_waveview *wv);
int fgui_waveview_mouseisinside(fgui_waveview *wv, int x, int y);
void fgui_waveview_mousedown(fgui_waveview *wv, int x, int y);

#endif
