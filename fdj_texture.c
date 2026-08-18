#include "fdj_texture.h"
#include <SDL_image.h>
#include <stdlib.h>
#include <stdio.h>

fdj_texture* fdj_texture_create(void) {
  fdj_texture* ft = malloc(sizeof(*ft));
  ft->texture = NULL;
  ft->width = 0;
  ft->height = 0;
  return ft;
}

void fdj_texture_free(fdj_texture *ft) {
  if (ft->texture != NULL) {
    SDL_DestroyTexture(ft->texture);
    ft->width = 0;
    ft->height = 0;
  }
  free(ft);
}

int fdj_texture_loadfromfile(fdj_texture *ft, SDL_Renderer *renderer, const char* path) {
  SDL_Surface *loadsurface = IMG_Load(path);
  if (loadsurface == NULL) {
    printf("unable to load image %s. SDL_image error %s\n", path, IMG_GetError());
  } else {
    SDL_SetColorKey(loadsurface, SDL_TRUE, SDL_MapRGB(loadsurface->format, 0x00, 0x00, 0x00));
    ft->texture = SDL_CreateTextureFromSurface(renderer, loadsurface);
    if (ft->texture == NULL) {
      printf("unable to create texture from %s. SDL Error: %s\n", path, SDL_GetError());
    } else {
      ft->width = loadsurface->w;
      ft->height = loadsurface->h;
    }
    SDL_FreeSurface(loadsurface);
  }
  return ft->texture != NULL;
}

int fdj_texture_loadfromrenderedtext(fdj_texture *ft, SDL_Renderer *renderer,
				     const char* text, TTF_Font *font, SDL_Color color) {
  SDL_Surface* textsurface = TTF_RenderText_Blended(font, text, color);
  if (textsurface == NULL) {
    printf("unable to render text surface. SDL_ttf error: %s\n", TTF_GetError());
  } else {
    ft->texture = SDL_CreateTextureFromSurface(renderer, textsurface);
    if (ft->texture == NULL) {
      printf("unable to create texture from rendered text. SDL error: %s\n", SDL_GetError());
    } else {
      ft->width = textsurface->w;
      ft->height = textsurface->h;
    }

    SDL_FreeSurface(textsurface);
  }

  return ft->texture != NULL;
}

void fdj_texture_setcolor(fdj_texture *ft, Uint8 red, Uint8 green, Uint8 blue) {
  SDL_SetTextureColorMod(ft->texture, red, green, blue);
}

void fdj_texture_setblendmode(fdj_texture *ft, SDL_BlendMode blending) {
  SDL_SetTextureBlendMode(ft->texture, blending);
}

void fdj_texture_setalpha(fdj_texture *ft, Uint8 alpha) {
  SDL_SetTextureAlphaMod(ft->texture, alpha);
}

void fdj_texture_draw(fdj_texture *ft, SDL_Renderer *renderer, int x, int y, int stretch, SDL_Rect* clip,
		      double angle, SDL_Point* center, SDL_RendererFlip flip) {

  SDL_Rect renderrect = {x, y, ft->width, ft->height};
  SDL_Rect* dstrect = NULL;
  if (!stretch) {
    dstrect = &renderrect;
  }
  if (clip != NULL) {
    renderrect.w = clip->w;
    renderrect.h = clip->h;
  }
  SDL_RenderCopyEx(renderer, ft->texture, clip, dstrect, angle, center, flip);
}
