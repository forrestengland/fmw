#include "fslider.h"
#include <stdlib.h>

/* create a slider */
fslider* fslider_create(void) {

  fslider* fs = malloc(sizeof(*fs));
  fs->value = 0.0;
  fs->x = 0;
  fs->y = 0;
  fs->dragging = 0;
  fs->orientation = fslider_orientation_vertical;
  fs->w = 22;
  fs->h = 75;
  return fs;
}

/* set the visual orientation - horizontal or vertical */
void fslider_setorientation(fslider* fs, fslider_orientation orientation) {
  if (fs->orientation != orientation) {
    fs->orientation = orientation;
    int w = fs->w;
    fs->w = fs->h;
    fs->h = w;
  }
}

/* free the slider */
void fslider_free(fslider* fs) {
  free(fs);
}

/* get the coordinates of the slider handle in the window */
void fslider_handlecoords(fslider* fs, int* x, int* y, int* w, int* h) {
  if (fs->orientation == fslider_orientation_vertical) {
    /* handle coordinates */
    *x = fs->x;
    *y = fs->y + ((fs->h - fs->w) * fs->value);
    *w = fs->w;
    *h = fs->w;
  } else if (fs->orientation == fslider_orientation_horizontal) {
    *x = fs->x + ((fs->w - fs->h) * fs->value);
    *y = fs->y;
    *w = fs->h;
    *h = fs->h;
  }
}

/* draw the slider */
void fslider_draw(fslider* fs, fgraphics* gui) {
  /* outline */
  fgraphics_rectangle_draw(gui, fgraphics_color_foreground, fs->x, fs->y, fs->w, fs->h);
  /* handle */
  int hx;
  int hy;
  int hw;
  int hh;
  fslider_handlecoords(fs, &hx, &hy, &hw, &hh);
  fgraphics_rectangle_draw(gui, fgraphics_color_foreground, hx, hy, hw, hh);
}

/* check if a point is inside a slider in the window */
int fslider_isinside(fslider* fs, int x, int y) {
  if (x >= fs->x && x <= fs->x + fs->w && y >= fs->y && y <= fs->y + fs->h) {
    return 1;
  } else {
    return 0;
  }
}

/* tell the slider a mouse button was pressed at a point.
   it should be within the slider's visible boundary */
void fslider_mousedown(fslider* fs, int x, int y) {
  printf("fslider: mousedown %d %d\n", x, y);
  /* if we're clicking on the slider, start dragging */
  int hx, hy, hw, hh;
  fslider_handlecoords(fs, &hx, &hy, &hw, &hh);
  if (x >= hx && x <= hx + hw && y >= hy && y <= hy + hh) {
    fs->dragging = 1;
    fs->mousedowny = y;
    fs->mousedownx = x;
  }
}

/* tell the slider a mouse button was released and at what x,y coordinate */
void fslider_mouseup(fslider* fs, int x, int y) {
  if (fs->dragging) fs->dragging = 0;
  printf("fslider: mouseup %d %d\n", x, y);
}

/* tell the slider the mouse moved to a new location */
void fslider_mousemove(fslider* fs, int x, int y) {

  /* change the value based on the mouse movement */
  printf("fslider: mousemove %d %d\n", x, y);

  /* get the current handle coordingates */
  int hx, hy, hw, hh;
  fslider_handlecoords(fs, &hx, &hy, &hw, &hh);

  if (fs->orientation == fslider_orientation_vertical) {
    /* vertical orientation */
    /* get the difference between the current mouse vertical position and the
     vertical position the mouse was at when the mouse button was pressed
     this doesn't work right.
     what do we want to do?
    */
    //    int handleoffsety = fs->mousedowny - hy;
    int diffy = y - fs->mousedowny;
    printf("diffy: %d\n", diffy);
    /* find out the ratio of that difference to the total pixel travel length */
    float raty = (float)diffy / (float)(fs->h - fs->w);
    float oldraty = (float)hy / (float)(fs->h - fs->w);
    printf("raty: %f\n", raty);
    fs->value = raty;
    //    fs->value = oldraty + raty;
    /* this works for the first handle drag, then it resets to the offset from the beginning */
  } else if (fs->orientation == fslider_orientation_horizontal) {
    /* horizontal orientation */
    /* get the difference between the current mouse horizontal position
     and the horizontal position the mouse was at when the mouse button was pressed */
    int diffx = x - fs->mousedownx;
    /* find out the ratio of that difference to the total pixel travel length */
    float ratx = (float)diffx / (float)(fs->w - fs->h);
    float oldratx = (float)hx / (float)(fs->w - fs->h);
    fs->value = ratx;
    //    fs->value += ratx;
    //    fs->value = oldratx + ratx;
  }
  /* keep the value in range */
  if (fs->value < 0.0) fs->value = 0.0;
  else if (fs->value > 1.0) fs->value = 1.0;
}
