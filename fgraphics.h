#ifndef H_FGRAPHICS
#define H_FGRAPHICS

#include <SDL.h>
#include <SDL_ttf.h>

typedef void (*fgraphics_mouse_func)(void*, int, int);
typedef void (*fgraphics_mousewheel_func)(void*, int, int, int);
typedef void (*fgraphics_key_func)(void*, int);
typedef void (*fgraphics_draw_func)(void*);

#define FGRAPHICS_KEYCODE_COUNT 255
#define FGRAPHICS_DEBUG 0
#define FGRAPHICS_PADDING 10

typedef enum {
  fgraphics_color_foreground,
  fgraphics_color_background,
  fgraphics_color_highlight,
  fgraphics_color_highlight2,
  fgraphics_color_count
} fgraphics_color;

typedef struct fgraphics_s {

  int screenw, screenh;

  SDL_Window* window;
  SDL_Renderer* renderer;

  SDL_Color* foreground;
  SDL_Color* background;
  SDL_Color* highlight;
  SDL_Color* highlight2;

  TTF_Font* font;

  fgraphics_mouse_func onmousedown;
  fgraphics_mouse_func onmouseup;
  fgraphics_mouse_func onmousemove;
  fgraphics_mousewheel_func onmousewheel;
  fgraphics_key_func onkeypress;
  fgraphics_key_func onkeyrelease;
  fgraphics_draw_func ondraw;
  void *funcpdata;

  int keyspressed[FGRAPHICS_KEYCODE_COUNT];

} fgraphics;

fgraphics* fgraphics_create(void);
void fgraphics_free(fgraphics *fg);
void fgraphics_init(fgraphics *fg, int wwidth, int wheight,
		    const char* windowname, int fullscreen);
void fgraphics_shutdown(fgraphics *fg);
int fgraphics_processevents(fgraphics *fg);
void fgraphics_setonmousedown(fgraphics *fg, fgraphics_mouse_func omd);
void fgraphics_setonmouseup(fgraphics *fg, fgraphics_mouse_func omu);
void fgraphics_setonmousemove(fgraphics *fg, fgraphics_mouse_func omm);
void fgraphics_setonmousewheel(fgraphics *fg, fgraphics_mousewheel_func omw);
void fgraphics_setonkeypress(fgraphics *fg, fgraphics_key_func okp);
void fgraphics_setonkeyrelease(fgraphics *fg, fgraphics_key_func okr);
void fgraphics_setondraw(fgraphics *fg, fgraphics_draw_func od);
void fgraphics_setfuncpdata(fgraphics *fg, void *funcpdata);
void fgraphics_clear(fgraphics *fg);
void fgraphics_flush(fgraphics *fg);
void fgraphics_draw(fgraphics *fg);
void fgraphics_rectangle_draw(fgraphics *fg, fgraphics_color gc,
			      int x, int y, int width, int height);
void fgraphics_rectangle_drawfilled(fgraphics *fg, fgraphics_color gc,
				    int x, int y, int width, int height);
void fgraphics_rectangle_drawfilled_custom(fgraphics *fg, int x, int y,
					   int width, int height,
					   int r, int g, int b);
SDL_Color* fgraphics_colorfromgc(fgraphics *fg, fgraphics_color gc);
void fgraphics_text_draw(fgraphics *fg, const char *text, int x, int y, fgraphics_color gc, float angle);
void fgraphics_point_draw(fgraphics *fg, fgraphics_color gc, int x, int y);
void fgraphics_line_draw(fgraphics *fg, fgraphics_color gc, int x1, int y1, int x2, int y2);
void fgraphics_line_draw_custom(fgraphics *fg, int x1, int y1, int x2, int y2, int r, int g, int b);
void fgraphics_screenshot(fgraphics* fg);
  
#endif
