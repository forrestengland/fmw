#ifndef H_FKNOB
#define H_FKNOB

#include "fdj_texture.h"
#include "fgraphics.h"

typedef struct {
  fdj_texture* texture;
  float value;
  int x, y, w, h;
  int dragging;
} fknob;

fknob* fknob_create(fgraphics* gui);
void fknob_free(fknob* fk);
void fknob_draw(fknob* fk, fgraphics* gui);
void fknob_mousedown(fknob* fk, int x, int y);
int fknob_isinside(fknob* fk, int x, int y);
void fknob_mouseup(fknob* fk, int x, int y);
void fknob_mousemove(fknob* fk, int x, int y);

#endif
