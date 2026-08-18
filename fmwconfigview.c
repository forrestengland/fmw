#include "fmwconfigview.h"
#include <stdlib.h>

fmwconfigview* fmwconfigview_create(void) {
  fmwconfigview* fmwcfgv = malloc(sizeof(*fmwcfgv));
  fmwcfgv->x = 0;
  fmwcfgv->y = 0;
  fmwcfgv->w = 100;
  fmwcfgv->h = 100;
  fmwcfgv->visible = 1;
  fmwcfgv->midiinputindex = 0;
  return fmwcfgv;
}

void fmwconfigview_free(fmwconfigview* fmwcfgv) {
  free(fmwcfgv);
}

void fmwconfigview_midiindeviceclicked(fmwconfigview* fmwcfgv, fmidiin* midiin, int mindex) {
  fmidiin_setinputdevice(midiin, mindex);
  fmwcfgv->midiinputindex = mindex;
}

void fmwconfigview_mousedown(fmwconfigview* fmwcfgv, fmidiin* midiin, int x, int y) {

  int padding = 10;
  int fonth = 8;

  int midic = fmidiin_getinputdevicecount(midiin);
  int midix = fmwcfgv->x + padding;
  int midiy = fmwcfgv->y + padding * 2 + fonth * 2;
  int midiw = fonth * 40;
  int midih = fonth;
  for (int midi=0; midi < midic; midi++) {
    if (x >= midix && x < midix + midiw && y >= midiy && y < midiy + midih) {
      fmwconfigview_midiindeviceclicked(fmwcfgv, midiin, midi);
    }
    midiy += fonth;
  }
}

void fmwconfigview_draw(fmwconfigview* fmwcfgv, fgraphics* gui, fpixelfont* font, fmidiin* midiin) {
  fpixelfont_print(font, gui, fmwcfgv->x, fmwcfgv->y, "configuration");

  /* here we allow the user to choose the midi input device */
  int padding = 10;
  int fonth = 8;
  fpixelfont_print(font, gui, fmwcfgv->x + padding, fmwcfgv->y + padding * 2 + fonth, "midi input:");

  int mididevicecount = fmidiin_getdevicecount(midiin);
  int inputdc = 0;
  const char* name = 0;
  int isinput;
  /* find out how many midi input devices there are */
  for (int id=0; id<mididevicecount; id++) {
    name = fmidiin_getdeviceinfo(midiin, id, &isinput);
    //    printf("checking midi device %s\n", name);
    if (isinput) inputdc++;
  }

  //  printf("%d midi inputs detected\n", inputdc);

  /* show a box with enough height to hold all the midi input names */
  int namelenmax = 40;
  int mx = padding;
  int my = padding * 2 + fonth * 2;
  int mw = namelenmax + fonth;
  int mh = fonth * inputdc;
  fgraphics_rectangle_draw(gui, fgraphics_color_highlight2, fmwcfgv->x + mx, fmwcfgv->y + my, mw, mh);

  /* highlight the selected midi input device */
  int nmx = mx;
  int nmy = my + (fmwcfgv->midiinputindex * fonth);
  int nmw = mw;
  int nmh = fonth;
  fgraphics_rectangle_drawfilled(gui, fgraphics_color_highlight, fmwcfgv->x + nmx, fmwcfgv->y + nmy, nmw, nmh);

  /* draw the midi input device names */
  int inputindex = 0;
  for (int id=0; id<mididevicecount; id++) {
    name = fmidiin_getdeviceinfo(midiin, id, &isinput);
    if (!isinput) continue;
    fpixelfont_print(font, gui, fmwcfgv->x + padding, fmwcfgv->y + (padding * 2) + (fonth * 2) + (inputindex * fonth), name);
    inputindex++;
  }

  /* allow selection of audio input device */
  //  fpixelfont_print(font, gui, PA
}
