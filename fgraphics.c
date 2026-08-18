#include "fgraphics.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

fgraphics* fgraphics_create(void) {
  
  fgraphics *fg = malloc(sizeof(*fg));

  fg->window = NULL;
  fg->renderer = NULL;

  fg->font = NULL;

  fg->onmousedown = 0;
  fg->onmouseup = 0;
  fg->onmousemove = 0;
  fg->onmousewheel = 0;
  fg->onkeypress = 0;
  fg->onkeyrelease = 0;
  fg->ondraw = 0;

  for (int i=0; i<FGRAPHICS_KEYCODE_COUNT; i++) {
    fg->keyspressed[i] = 0;
  }

  return fg;
}

void fgraphics_clear(fgraphics *fg) {
  /* clear the screen */
  SDL_SetRenderDrawColor(fg->renderer, 
			 fg->background->r, fg->background->g, fg->background->b, 
			 fg->background->a);
  SDL_RenderClear(fg->renderer);
}

void fgraphics_free(fgraphics *fg) {
  free(fg);
}

void fgraphics_init(fgraphics *fg, int wwidth, int wheight, const char* windowname, int fullscreen) {

  fg->screenw = wwidth;
  fg->screenh = wheight;

  /* initialize SDL */
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
  } else {
    /* create window */
    fg->window = SDL_CreateWindow(windowname, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
				  fg->screenw, fg->screenh, SDL_WINDOW_SHOWN);
    if (fg->window == NULL) {
      printf("window could not be created. SDL_Error: %s\n", SDL_GetError());
    } else {
      /* create renderer */
      fg->renderer = SDL_CreateRenderer(fg->window, -1, 
					SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
      if (fg->renderer == NULL) {
	printf("renderer could not be created. SDL_Error %s\n", SDL_GetError());
      } else {
	/* initialize true type font rendering */
	if (TTF_Init() == -1) {
	  printf("SDL_ttf could not initialize. SDL_ttf error: %s\n", TTF_GetError());
	}
      }
    }
  }

  /* setup colors */
  /* black foreground */
  fg->foreground = malloc(sizeof(*fg->foreground));
  fg->foreground->r = 0x00;
  fg->foreground->g = 0x00;
  fg->foreground->b = 0x00;
  fg->foreground->a = 0xFF;

  /* white background */
  fg->background = malloc(sizeof(*fg->background));
  fg->background->r = 0xFF;
  fg->background->g = 0xFF;
  fg->background->b = 0xFF;
  fg->background->a = 0xFF;

  /* red highlight */
  fg->highlight = malloc(sizeof(*fg->highlight));
  fg->highlight->r = 0xFF;
  fg->highlight->g = 0x00;
  fg->highlight->b = 0x00;
  fg->highlight->a = 0xFF;

  /* green highlight 2 */
  fg->highlight2 = malloc(sizeof(*fg->highlight2));
  fg->highlight2->r = 0x00;
  fg->highlight2->g = 0xFF;
  fg->highlight2->b = 0x00;
  fg->highlight2->a = 0xFF;

  /* load font */
  fg->font = TTF_OpenFont("futura.ttf", 10);
  if (fg->font == NULL) {
    printf("failed to load font. SDL_ttf error: %s\n", TTF_GetError());
  }

  if (fullscreen) {
    SDL_SetWindowFullscreen(fg->window, SDL_WINDOW_FULLSCREEN);
  }
}

void fgraphics_shutdown(fgraphics *fg) {

  free(fg->foreground);
  fg->foreground = NULL;
  free(fg->background);
  fg->background = NULL;
  free(fg->highlight);
  fg->highlight = NULL;
  free(fg->highlight2);
  fg->highlight2 = NULL;

  TTF_CloseFont(fg->font);
  fg->font = NULL;

  SDL_DestroyRenderer(fg->renderer);
  fg->renderer = NULL;

  /* destroy window */
  SDL_DestroyWindow(fg->window);
  fg->window = NULL;

  /* quit SDL subsystems */
  TTF_Quit();
  SDL_Quit();
}

void fgraphics_setonmousedown(fgraphics *fg, fgraphics_mouse_func omd) {
  fg->onmousedown = omd;
}

void fgraphics_setonmouseup(fgraphics *fg, fgraphics_mouse_func omu) {
  fg->onmouseup = omu;
}

void fgraphics_setonmousemove(fgraphics *fg, fgraphics_mouse_func omm) {
  fg->onmousemove = omm;
}

void fgraphics_setonmousewheel(fgraphics *fg, fgraphics_mousewheel_func omw) {
  //  printf("fgraphics: setting mouse wheel callback\n");
  fg->onmousewheel = omw;
}

void fgraphics_setonkeypress(fgraphics *fg, fgraphics_key_func okp) {
  fg->onkeypress = okp;
}

void fgraphics_setonkeyrelease(fgraphics *fg, fgraphics_key_func okr) {
  fg->onkeyrelease = okr;
}

void fgraphics_setondraw(fgraphics *fg, fgraphics_draw_func od) {
  //  printf("fgraphics 0x%08x: setting user ondraw function 0x%08x\n", (unsigned int)fg, (unsigned int)od);
  fg->ondraw = od;
}

void fgraphics_setfuncpdata(fgraphics *fg, void *funcpdata) {
  fg->funcpdata = funcpdata;
}

void fgraphics_rectangle_draw(fgraphics *fg, fgraphics_color gc, 
			      int x, int y, int width, int height) {

  SDL_Color* color = fgraphics_colorfromgc(fg, gc);
  SDL_Rect rect = {x, y, width, height};
  
  SDL_SetRenderDrawColor(fg->renderer, color->r, color->g, color->b, color->a);
  SDL_RenderDrawRect(fg->renderer, &rect);
}

SDL_Color* fgraphics_colorfromgc(fgraphics *fg, fgraphics_color gc) {

  SDL_Color *color;

  switch(gc) {
  case fgraphics_color_foreground:
    color = fg->foreground;
    break;
  case fgraphics_color_background:
    color = fg->background;
    break;
  case fgraphics_color_highlight:
    color = fg->highlight;
    break;
  case fgraphics_color_highlight2:
    color = fg->highlight2;
    break;
  case fgraphics_color_count:
  default:
    color = fg->foreground;
    break;
  }

  return color;
}

void fgraphics_rectangle_drawfilled(fgraphics *fg, fgraphics_color gc,
				    int x, int y, int width, int height) {


  SDL_Color* color = fgraphics_colorfromgc(fg, gc);
  SDL_Rect rect = {x, y, width, height};
  
  SDL_SetRenderDrawColor(fg->renderer, color->r, color->g, color->b, color->a);
  SDL_RenderFillRect(fg->renderer, &rect);
}

void fgraphics_rectangle_drawfilled_custom(fgraphics *fg, int x, int y, int width, int height,
					   int r, int g, int b) {

  SDL_Rect rect = {x, y, width, height};
  
  SDL_SetRenderDrawColor(fg->renderer, r, g, b, 0xFF);
  SDL_RenderFillRect(fg->renderer, &rect);
}


void fgraphics_text_draw(fgraphics *fg, const char *text, int x, int y, fgraphics_color gc, float angle) {

  SDL_Color* color = fgraphics_colorfromgc(fg, gc);

  //  printf("fgraphics: font 0x%08x\n", (unsigned int)fg->font);
  SDL_Surface* textsurface = TTF_RenderText_Blended(fg->font, text, *color);
  if (textsurface == NULL) {
    printf("fgraphics: unable to render text surface. SDL_ttf error: %s\n", TTF_GetError());
    return;
  }

  SDL_Texture* texture = SDL_CreateTextureFromSurface(fg->renderer, textsurface);
  if (textsurface == NULL) {
    printf("fgraphics: unable to create texture from rendered text. SDL error: %s\n", SDL_GetError());
    return;
  }

  int width = textsurface->w;
  int height = textsurface->h;

  SDL_FreeSurface(textsurface);

  /* draw the rendered text texture */
  SDL_Rect renderrect = {x, y, width, height};
  SDL_RenderCopyEx(fg->renderer, texture, NULL, &renderrect, angle, NULL, SDL_FLIP_NONE);

  SDL_DestroyTexture(texture);
}

void fgraphics_draw(fgraphics *fg) {

  //  printf("fgraphics_draw\n");

  fgraphics_rectangle_drawfilled(fg, fgraphics_color_background, 
				 0, 0, fg->screenw, fg->screenh);

  /* if an ondraw function pointer is set, call it so the calling program
     can draw */
  if (fg->ondraw != 0) {
    //    printf("fgraphics: calling ondraw user function\n");
    fg->ondraw(fg->funcpdata);
  } else {
    //    printf("fgraphics 0x%08x: no user draw function set\n", (unsigned int)fg);
  }

  fgraphics_flush(fg);
}

void fgraphics_screenshot(fgraphics* fg) {
  SDL_Surface *sshot = SDL_CreateRGBSurface(0, fg->screenw, fg->screenh, 32,
					    0x00ff0000, 0x0000ff00, 0x000000ff, 0xff000000);
  SDL_RenderReadPixels(fg->renderer, NULL, SDL_PIXELFORMAT_ARGB8888, sshot->pixels, sshot->pitch);
  SDL_SaveBMP(sshot, "screenshot.bmp");
  SDL_FreeSurface(sshot);
}

void fgraphics_flush(fgraphics *fg) {
  SDL_RenderPresent(fg->renderer);
}

int fgraphics_processevents(fgraphics *fg) {

  int r = 0;

  SDL_Event e;

  while (SDL_PollEvent(&e)) {
    switch (e.type) {
    case SDL_QUIT:
      if (FGRAPHICS_DEBUG) {
	printf("fgraphics: SDL_QUIT event received, quitting\n");
      }
      r = 1;
      break;

    case SDL_KEYDOWN:
      if (e.key.repeat) {
	break;
      }
      switch(e.key.keysym.sym) {
      case SDLK_ESCAPE:
	if (FGRAPHICS_DEBUG) {
	  printf("fgraphics: esc key pressed, quitting\n");
	}
	r = 1;
	break;
      default:
	if (fg->onkeypress) {
	  if (FGRAPHICS_DEBUG) {
	    //	    printf("fgraphics: onkeypress callback set, calling\n");
	  }
	  fg->onkeypress(fg->funcpdata, e.key.keysym.sym);
	}
	break;
      }
      break;
    case SDL_KEYUP:
	if (fg->onkeyrelease) {
	  if (FGRAPHICS_DEBUG) {
	    //	    printf("fgraphics: onkeyrelease callback set, calling\n");
	  }
	  fg->onkeyrelease(fg->funcpdata, e.key.keysym.sym);
	}
      break;
    case SDL_MOUSEMOTION: {
      int mousex, mousey;
      SDL_GetMouseState(&mousex, &mousey);
      if (fg->onmousemove) {
	if (FGRAPHICS_DEBUG) printf("fgraphics: onmousemove set, calling callback\n");
	fg->onmousemove(fg->funcpdata, mousex, mousey);
      }
      break;
    }
    case SDL_MOUSEBUTTONDOWN: {
      int mousex, mousey;
      SDL_GetMouseState(&mousex, &mousey);
      if (fg->onmousedown) {
	if (FGRAPHICS_DEBUG) printf("fgraphics: onmousedown set, calling callback\n");
	fg->onmousedown(fg->funcpdata, mousex, mousey);
      }
      break;
    }
    case SDL_MOUSEBUTTONUP: {
      int mousex, mousey;
      SDL_GetMouseState(&mousex, &mousey);
      if (fg->onmouseup) {
	if (FGRAPHICS_DEBUG) printf("fgraphics: onmouseup set, calling callback\n");
	fg->onmouseup(fg->funcpdata, mousex, mousey);
      }
      break;
    }
    case SDL_MOUSEWHEEL: {
      int mousex, mousey;
      SDL_GetMouseState(&mousex, &mousey);
      //      printf("wheel event y: %d\n", e.wheel.y);
      if (fg->onmousewheel) {
	//	printf("fgraphics: calling mousewheel callback\n");
	fg->onmousewheel(fg->funcpdata, mousex, mousey, e.wheel.y);
      }
      break;
    }
    default:
      break;
    }
  }

  return r;
}

void fgraphics_point_draw(fgraphics *fg, fgraphics_color gc, int x, int y) {

  SDL_Color* color = fgraphics_colorfromgc(fg, gc);

  SDL_SetRenderDrawColor(fg->renderer, color->r, color->g, color->b, color->a);
  SDL_RenderDrawPoint(fg->renderer, x, y);
}

void fgraphics_line_draw(fgraphics *fg, fgraphics_color gc, int x1, int y1, int x2, int y2) {

  SDL_Color* color = fgraphics_colorfromgc(fg, gc);
  
  SDL_SetRenderDrawColor(fg->renderer, color->r, color->g, color->b, color->a);
  SDL_RenderDrawLine(fg->renderer, x1, y1, x2, y2);
}

void fgraphics_line_draw_custom(fgraphics *fg, int x1, int y1, int x2, int y2, int r, int g, int b) {

 SDL_SetRenderDrawColor(fg->renderer, r, g, b, 255);
 SDL_RenderDrawLine(fg->renderer, x1, y1, x2, y2);
}
