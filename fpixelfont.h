#ifndef H_FPIXELFONT
#define H_FPIXELFONT

#include "fgraphics.h"

typedef struct {
  SDL_Texture* texture;
  int width;
  int height;  
} fpixelfont;

fpixelfont* fpixelfont_create(void);
void fpixelfont_free(fpixelfont* fpf);
void fpixelfont_load(fpixelfont* fpf, fgraphics* gui, const char* path);
void fpixelfont_setcolor(fpixelfont* fpf, Uint8 red, Uint8 green, Uint8 blue);
void fpixelfont_draw(fpixelfont* fpf, fgraphics* gui, int x, int y);
void fpixelfont_print(fpixelfont* fpf, fgraphics* gui, int x, int y,
		      const char* str);

#endif
