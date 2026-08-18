#ifndef H_FSLIDER
#define H_FSLIDER

#include "fgraphics.h"

typedef enum {
  fslider_orientation_vertical,
  fslider_orientation_horizontal
} fslider_orientation;

typedef struct {
  float value;
  int x, y, w, h;
  int dragging;
  int mousedowny, mousedownx;
  fslider_orientation orientation;
} fslider;

fslider* fslider_create(void);
void fslider_free(fslider* fs);
void fslider_setorientation(fslider* fs, fslider_orientation orientation);
void fslider_draw(fslider* fs, fgraphics* gui);
int fslider_isinside(fslider* fs, int x, int y);
void fslider_mousedown(fslider* fs, int x, int y);
void fslider_mouseup(fslider* fs, int x, int y);
void fslider_mousemove(fslider* fs, int x, int y);

#endif
