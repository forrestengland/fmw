#include "fknob.h"
#include <stdlib.h>

fknob* fknob_create(fgraphics* gui) {
  fknob* knob = malloc(sizeof(*knob));
  knob->texture = fdj_texture_create();
  if (!fdj_texture_loadfromfile(knob->texture, gui->renderer, "knob.png")) {
    printf("failed to load knob texture\n");
  } else {
    fdj_texture_setblendmode(knob->texture, SDL_BLENDMODE_BLEND);
    fdj_texture_setalpha(knob->texture, 255);
    fdj_texture_setcolor(knob->texture, 0,0,0);
  }
  return knob;
}

void fknob_free(fknob* fk) {
  fdj_texture_free(fk->texture);
  free(fk);
}

void fknob_draw(fknob* fk, fgraphics* gui) {
  fdj_texture_draw(fk->texture, gui->renderer, fk->x, fk->y, 0, NULL, 0, NULL, 0);
}

void fknob_mousedown(fknob* fk, int x, int y) {
}

int fknob_isinside(fknob* fk, int x, int y) {
  return 0;
}

void fknob_mouseup(fknob* fk, int x, int y) {
}

void fknob_mousemove(fknob* fk, int x, int y) {
}
