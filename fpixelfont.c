#include "fpixelfont.h"
#include <SDL_image.h>
#include <stdio.h>
#include <assert.h>

fpixelfont* fpixelfont_create(void) {
  fpixelfont* fpf = malloc(sizeof(*fpf));
  fpf->texture = 0;
  fpf->width = 0;
  fpf->height = 0;
  return fpf;
}

void fpixelfont_free(fpixelfont* fpf) {
  if (fpf->texture != NULL) {
    SDL_DestroyTexture(fpf->texture);
    //    fpf->width = 0;
    //    fpf->height = 0;
  }
  free(fpf);
}

void fpixelfont_load(fpixelfont* fpf, fgraphics* gui, const char* path) {
  SDL_Surface* loadsurface = IMG_Load(path);
  if (loadsurface == NULL) {
    printf("fpixelfont: unable to load image file %s. SDL_image error %s\n", path, IMG_GetError());
  } else {
    fpf->texture = SDL_CreateTextureFromSurface(gui->renderer, loadsurface);
    if (fpf->texture == NULL) {
      printf("fpixelfont: unable to create texture from %s. SDL Error: %s\n", path, SDL_GetError());
    } else {
      fpf->width = loadsurface->w;
      fpf->height = loadsurface->h;
    }
    SDL_FreeSurface(loadsurface);
  }
}

void fpixelfont_setcolor(fpixelfont* fpf, Uint8 red, Uint8 green, Uint8 blue) {
  if (SDL_SetTextureColorMod(fpf->texture, red, green, blue) == -1) {
    printf("fpixelfont: renderer does not support color modulation\n");
  }
}

void fpixelfont_draw(fpixelfont* fpf, fgraphics* gui, int x, int y) {
  SDL_Rect renderrect = {x,y,fpf->width,fpf->height};
  SDL_Rect* dstrect = &renderrect;
  SDL_RenderCopyEx(gui->renderer, fpf->texture, 0, dstrect, 0.0, 0, SDL_FLIP_NONE);
}

void fpixelfont_print(fpixelfont* fpf, fgraphics* gui, int x, int y, const char* str) {
  int i=0;
  assert(str);
  char c = str[i];
  while (c != '\0') {
    int charoffset = c - ' ';
    int cx = charoffset * 8;
    SDL_Rect cliprect = {cx, 0, 8, 8};
    SDL_Rect dstrect = {x+(8*i), y, 8, 8};
    SDL_RenderCopyEx(gui->renderer, fpf->texture, &cliprect, &dstrect, 0.0, 0, SDL_FLIP_NONE);
    i++;
    c = str[i];
  }
}
