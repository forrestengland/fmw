#ifndef H_FDJ_TEXTURE
#define H_FDJ_TEXTURE

#include <SDL.h>
#include <SDL_ttf.h>

typedef struct fdj_texture_s {
  SDL_Texture* texture;
  int width;
  int height;  
} fdj_texture;

fdj_texture* fdj_texture_create(void);
void fdj_texture_free(fdj_texture *ft);
int fdj_texture_loadfromfile(fdj_texture *ft, SDL_Renderer *renderer, const char* path);
int fdj_texture_loadfromrenderedtext(fdj_texture *ft, SDL_Renderer *renderer, 
				     const char* text, TTF_Font *font, SDL_Color color);
void fdj_texture_setcolor(fdj_texture *ft, Uint8 red, Uint8 green, Uint8 blue);
void fdj_texture_setblendmode(fdj_texture *ft, SDL_BlendMode blending);
void fdj_texture_setalpha(fdj_texture *ft, Uint8 alpha);
void fdj_texture_draw(fdj_texture *ft, SDL_Renderer *renderer, int x, int y, int stretch, SDL_Rect* clip,
		      double angle, SDL_Point* center, SDL_RendererFlip flip);

#endif
