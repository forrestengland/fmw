#include "fgui_waveview.h"
#include "fgui_util.h"
#include <stdio.h>
#include <stdlib.h>

fgui_waveview* fgui_waveview_create(int debug) {

  fgui_waveview *wv = malloc(sizeof(*wv));

  wv->debug = debug;

  wv->x = 250;
  wv->y = 150;
  wv->width = 300;
  wv->height = 50;
  wv->buffer = 0;
  wv->pbufferlength = 0;
  wv->pplayindex = 0;

  wv->ldpbl = 0;
  wv->ldppi = 0.0;

  wv->needrefresh = 1;

  return wv;
}

void fgui_waveview_setx(fgui_waveview *wv, int x) {
  wv->x = x;
}

void fgui_waveview_sety(fgui_waveview *wv, int y) {
  wv->y = y;
}

void fgui_waveview_setwidth(fgui_waveview *wv, int width) {
  if (wv->debug) printf("waveview: setting width to %d\n", width);
  wv->width = width;
}

void fgui_waveview_setheight(fgui_waveview *wv, int height) {
  wv->height = height;
}

void fgui_waveview_setbuffer(fgui_waveview *wv, float *buffer, unsigned long *plength) {
  wv->buffer = buffer;
  wv->pbufferlength = plength;
}

void fgui_waveview_setplayindex(fgui_waveview *wv, float *pplayindex) {
  wv->pplayindex = pplayindex;
}

/* draw the samples in the buffer here */
void fgui_waveview_draw(fgui_waveview *wv, fgraphics *fg) {

  /* erase - we have to draw over the old stuff */
  //  fgraphics_rectangle_drawfilled(fg, fgraphics_color_background, wv->x, wv->y, wv->width, wv->height);

  /* draw border */
  fgraphics_rectangle_draw(fg, fgraphics_color_highlight2, wv->x, wv->y, wv->width, wv->height);

  if (!wv->buffer) return;
  
  /* find out where the centerline (0.0) lies in our graph */
  int halfheight = wv->height / 2;
  int pxoffsetmax = 0, pxoffsetmin=0;
  int x=0;

  /* get the current length of the recorded buffer from the passed in pointer */
  unsigned long bufferlength = *wv->pbufferlength;
  unsigned long playindexval = 0;
  if (wv->pplayindex) playindexval = *wv->pplayindex;

  for (int i=0; i<wv->width; i++) {

    /* if there isn't anymore data in the buffer to draw, stop looping
       this is also the case if we haven't recorded anything yet */
    /*    if (i >= bufferlength) {
      break;
      } */

    /* in most cases except those handled by the break statement above
       there will be at least one sample per pixel we wish to represent
       by a vertical line showing the range of values for the samples represented
       in the visual time slice.
       we need to find out what that range is and calculate the maximum and
       minimum so we can draw the appropriate vertical line in the graph.
       we need a ratio indicating the percentage of the visual width one pixel is */
    float pxratio = 1.0 / (float)wv->width;

    /* we can then multiply this ratio by the number of samples we're trying to draw to
       get the number of samples to represent in a single horizontal pixel; */
    int samplesperpx = pxratio * bufferlength;

    /* now we can get the max and min sample for the given pixel we're drawing */
    int firstsampleindex = i * samplesperpx;
    int lastsampleindex = firstsampleindex + samplesperpx;

    /* make sure the samples we're asking for to draw
       are within the bounds of the record buffer */
    if (firstsampleindex >= bufferlength || lastsampleindex >= bufferlength) {
      break;
    }

    float max = 0.0, min = 0.0;
    int isplayindex = 0;

    for (int s = firstsampleindex; s<lastsampleindex; s++) {
      if (s == playindexval) isplayindex = 1;
      float sample = wv->buffer[s];
      if (sample > max) max = sample;
      if (sample < min) min = sample;
    }

    /* clip out of bounds samples visually */
    if (max > 1.0) max = 1.0;
    if (min < -1.0) min = -1.0;

    pxoffsetmax = halfheight * max;
    pxoffsetmin = halfheight * min;

    x = wv->x + i;
    int ymax = wv->y + halfheight + pxoffsetmax;
    int ymin = wv->y + halfheight + pxoffsetmin;

    if (ymax == ymin) {
      fgraphics_point_draw(fg, fgraphics_color_highlight2, x, ymin);
    } else {
      fgraphics_line_draw(fg, fgraphics_color_highlight2, x, ymax, x, ymin);
    }

    if (isplayindex) {
      fgraphics_line_draw(fg, fgraphics_color_highlight, x, wv->y, x, wv->y + wv->height);
    }
  }

  //  fgraphics_flush(fg);

  wv->ldpbl = *wv->pbufferlength;
  if (wv->pplayindex) wv->ldppi = *wv->pplayindex;

  wv->needrefresh = 0;
}

void fgui_waveview_free(fgui_waveview *wv) {
  free(wv);
}

int fgui_waveview_needrefresh(fgui_waveview *wv) {
  if (wv->ldpbl != *wv->pbufferlength || wv->ldppi != *wv->pplayindex) {
    return 1;
  }
  return 0;
}

void fgui_waveview_setneedrefresh(fgui_waveview *wv) {
  wv->needrefresh = 1;
}

int fgui_waveview_mouseisinside(fgui_waveview *wv, int x, int y) {
  return fgui_is_inside(x, y, wv->x, wv->y, wv->width, wv->height);
}

void fgui_waveview_mousedown(fgui_waveview *wv, int x, int y) {

  if (FGUI_WAVEVIEW_DEBUG) printf("fgui_waveview: mouse down at %d, %d\n", x, y);

  /* get the current length of the recorded buffer from the passed in pointer */
  unsigned long bufferlength = *wv->pbufferlength;

  float pxratio = 1.0 / (float)wv->width;
  int samplesperpx = pxratio * bufferlength;
  
  /* we need to find out the first sample index where the mouse was clicked
     and set the playindex to that corresponding sample number and request a redraw */
  int rx = x - wv->x;

  /* check if there's any recorded data. if not do nothing */
  if (bufferlength < wv->width) return;

  int npi = rx * samplesperpx;
  *wv->pplayindex = npi;
  wv->needrefresh = 1;
}
