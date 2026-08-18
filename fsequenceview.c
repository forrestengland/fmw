#include "fsequenceview.h"
#include <stdlib.h>
#include <assert.h>

fsequenceview* fsequenceview_create(void) {

  fsequenceview* sv = malloc(sizeof(*sv));

  sv->metro = 0;
  sv->selectednote = -1;
  sv->seq = 0;
  sv->drag = 0;
  sv->enddrag = 0;

  for (int i=0; i<127; i++) {
    sv->keysdown[i] = 0;
  }

  return sv;
}

void fsequenceview_setmetro(fsequenceview* sv, fmwmetro* m) {
  sv->metro = m;
}

void fsequenceview_setsequence(fsequenceview* sv, fsequence* seq) {
  sv->seq = seq;
}

void fsequenceview_draw(fsequenceview* sv, fgraphics* gui, int x, int y, int w, int h) {

  /* key width */
  int kw = w / FSEQUENCEVIEW_KEYCOUNT;
  w = kw * FSEQUENCEVIEW_KEYCOUNT;

  sv->w = w;
  sv->h = h;
  sv->x = x;
  sv->y = y;

  /* background */
  fgraphics_rectangle_draw(gui, fgraphics_color_foreground, x, y, w, h);

  assert(sv->metro);
  assert(sv->seq);

  /* beat height */
  int bh = h / sv->metro->timesignum;

  /* beat grid lines */
  for (int i=0; i<sv->metro->timesignum; i++) {
    fgraphics_line_draw_custom(gui, x, y+i*bh, x+w, y+i*bh, 100,100,100);
    /* 16th note lines */
    fgraphics_line_draw_custom(gui, x, y+i*bh + bh / 4, x+w, y+i*bh + bh / 4, 200, 200, 200);
    fgraphics_line_draw_custom(gui, x, y+i*bh + bh / 4 * 2, x+w, y+i*bh + bh / 4 * 2, 200, 200, 200);
    fgraphics_line_draw_custom(gui, x, y+i*bh + bh / 4 * 3, x+w, y+i*bh + bh / 4 * 3, 200, 200, 200);
    if (i == sv->metro->beat) { /* play head */
      float howfar = (float)sv->metro->tick / (float)FMWMETRO_TICKPERBEAT;
      int th = bh * howfar;
      fgraphics_line_draw(gui, fgraphics_color_highlight2, x, y+i*bh+th, x+w, y+i*bh+th);
    }
  }

  /* key separator lines */
  for (int i=0; i<FSEQUENCEVIEW_KEYCOUNT; i++) {
    /* show if the key is pressed by changing the background color */
    if (sv->keysdown[i])
      fgraphics_rectangle_drawfilled_custom(gui, x+i*kw, y, kw, h, 200, 200, 200);
    fgraphics_line_draw(gui, fgraphics_color_foreground, x+i*kw, y, x+i*kw, y+h);
  }

  /* note events */
  for (int i=0; i<sv->seq->eventcount; i++) {

    int nx, ny, nw, nh;
    fsequenceview_geteventcoords(sv, &sv->seq->events[i], &nx, &ny, &nw, &nh);
    //    if (nh < 1) printf("got negative height: %d\n", nh);
    fgraphics_rectangle_drawfilled_custom(gui, nx, ny, nw, nh, 50, 50, sv->seq->events[i].vel);

    if (i == sv->selectednote) {
      fgraphics_rectangle_draw(gui,fgraphics_color_highlight, nx, ny, nw, nh);
    } else {
      fgraphics_rectangle_draw(gui,fgraphics_color_foreground, nx, ny, nw, nh);
    }
  }
}

void fsequenceview_geteventcoords(fsequenceview* sv, fsequenceevent* ev, int* x, int* y, int *w, int *h) {

  /* beat hight - pixel height of a beat on the timeline */
  int bh = sv->h / sv->metro->timesignum;

  /* key width in pixels */
  int kw = sv->w / FSEQUENCEVIEW_KEYCOUNT;

  /* howfar into the beat the start tick is - 0.0 - 1.0 */
  float howfar = (float)ev->tick / (float)FMWMETRO_TICKPERBEAT;

  /* tickheight - y offset based on start tick */
  int th = bh * howfar;

  /* note x position */
  int nx = sv->x + (ev->note * kw);

  /* note y position */
  int ny = sv->y + (ev->beat * bh) + th;
  int nw = kw;

  int nh = 10;

  if (ev->endbeat != -1) {
    /* note length - height */
    float endhowfar = (float)ev->endtick / (float)FMWMETRO_TICKPERBEAT;
    int endth = bh * endhowfar;
    nh = sv->y + ((ev->endbeat * bh) + endth) - ny;
  }

  *x = nx;
  *y = ny;
  *w = nw;
  *h = nh;
}

void fsequenceview_mousedown(fsequenceview* sv, int mx, int my, int x, int y, int w, int h) {

  /* if the mouse is out of bounds do nothing */
  if (mx < x || mx > x + w || my < y || my > y + h) return;

  int kw = w / FSEQUENCEVIEW_KEYCOUNT;
  w = kw * FSEQUENCEVIEW_KEYCOUNT;

  /* beathight */
  int bh = h / sv->metro->timesignum;
  int newbeat = (my - y) / bh;
  int newtick = (float)((my - y) % bh) / (float)bh * FMWMETRO_TICKPERBEAT;
  int newnote = (mx - x) / kw;

  /* save selected note so we can see if we selected a different note */
  //  int osn = sv->selectednote;
  sv->selectednote = -1;

  /* go through the note events checking if the mouse clicked each note */
  for (int i=0; i<sv->seq->eventcount; i++) {

    int nx, ny, nw, nh;
    fsequenceview_geteventcoords(sv, &sv->seq->events[i], &nx, &ny, &nw, &nh);

    //    printf("checking if note %d was clicked: %d, %d, %d, %d, %d, %d\n", i, mx, my, nx, ny, nw, nh);

    /* want to check if the mouse is near the end of a note so we can change the length */
    //    printf("checking if mouse clicked near end of note %d : %d, %d, %d, %d, %d, %d\n", i, mx, my, nx, ny, nw, nh);
    if (mx >= nx && mx <= nx + nw && my >= ny + nh - 1 && my <= ny + nh + 1) {
      //      printf("able to change note length %d\n", i);
      sv->selectednote = i;
      sv->enddrag = 1;
    }

    if (mx >= nx && mx <= nx + nw && my >= ny && my <= ny + nh) {
      //      printf("selected note %d\n", i);
      sv->selectednote = i;
      sv->drag = 1;
    }
  }

  // find out if we made a note selection otherwise add a note
  int drawmode = 1;

  //  if (sv->selectednote == osn) {
  if (sv->selectednote < 0) {

    //    printf("no note selected\n");
    //    sv->selectednote = -1;

    if (drawmode) {
      /* no selection made, add a note where they clicked */
      sv->seq->eventcount++;
      sv->seq->events[sv->seq->eventcount-1].note = newnote;
      sv->seq->events[sv->seq->eventcount-1].vel = 127;
      sv->seq->events[sv->seq->eventcount-1].beat = newbeat;
      sv->seq->events[sv->seq->eventcount-1].tick = newtick;

      sv->seq->events[sv->seq->eventcount-1].endbeat = newbeat;
      int endtick = newtick + FMWMETRO_TICKPERBEAT / 4;
      if (endtick > FMWMETRO_TICKPERBEAT) {
	sv->seq->events[sv->seq->eventcount-1].endbeat += endtick / FMWMETRO_TICKPERBEAT;
	sv->seq->events[sv->seq->eventcount-1].endtick = endtick % FMWMETRO_TICKPERBEAT;
      } else {
	sv->seq->events[sv->seq->eventcount-1].endtick = endtick;
      }

      sv->selectednote = sv->seq->eventcount - 1;
      //      printf("seqview added note %d %d %d %d\n", newnote, 127, newbeat, newtick);
      sv->drag = 1;
    }
  }
}

void fsequenceview_mouseup(fsequenceview* sv, int mx, int my, int x, int y, int w, int h) {
  if (mx < x || mx > x + w || my < y || my > y + h) return;
  sv->drag = 0;
  sv->enddrag = 0;
}

void fsequenceview_mousemove(fsequenceview* sv, int mx, int my, int x, int y, int w, int h) {

  /* if the mouse isn't inside our view ignore it */
  if (mx < x || mx > x + w || my < y || my > y + h) return;

  if (sv->enddrag) {
    
    /* note end time dragging */

    assert(sv->metro);

    /* find out new note time position */
    int bh = h / sv->metro->timesignum;
    int newendbeat = (my - y) / bh;
    int newendtick = (float)((my - y) % bh) / (float)bh * FMWMETRO_TICKPERBEAT;

    if (sv->selectednote != -1) {

      sv->seq->events[sv->selectednote].endbeat = newendbeat;
      sv->seq->events[sv->selectednote].endtick = newendtick;
    }

  } else if (sv->drag) {

    /* note dragging */

    int kw = w / FSEQUENCEVIEW_KEYCOUNT;
    w = kw * FSEQUENCEVIEW_KEYCOUNT;

    assert(sv->metro);

    /* find out new note time position */
    int bh = h / sv->metro->timesignum;
    int newbeat = (my - y) / bh;
    int newtick = (float)((my - y) % bh) / (float)bh * FMWMETRO_TICKPERBEAT;
    int newnote = (mx - x) / kw;

    if (sv->selectednote != -1) {

      /* need to preserve the note length while moving - calculate note length in ticks */
      int startabstick = sv->seq->events[sv->selectednote].beat * FMWMETRO_TICKPERBEAT;
      startabstick += sv->seq->events[sv->selectednote].tick;

      int endabstick = sv->seq->events[sv->selectednote].endbeat * FMWMETRO_TICKPERBEAT;
      endabstick += sv->seq->events[sv->selectednote].endtick;

      int absticklength = endabstick - startabstick;
      int newendbeat = newbeat + absticklength / FMWMETRO_TICKPERBEAT;
      int newendtick = newtick + absticklength % FMWMETRO_TICKPERBEAT;

      sv->seq->events[sv->selectednote].note = newnote;
      sv->seq->events[sv->selectednote].vel = 127;
      sv->seq->events[sv->selectednote].beat = newbeat;
      sv->seq->events[sv->selectednote].tick = newtick;
      sv->seq->events[sv->selectednote].endbeat = newendbeat;
      sv->seq->events[sv->selectednote].endtick = newendtick;
    }

  } else {

    /* find out if we can change a note length and report to user */
    for (int i=0; i<sv->seq->eventcount; i++) {

      int nx, ny, nw, nh;
      fsequenceview_geteventcoords(sv, &sv->seq->events[i], &nx, &ny, &nw, &nh);

      /* want to check if the mouse is near the end of a note so we can change the length */
      //      printf("checking if mouse is near end of note %d : %d, %d, %d, %d, %d, %d\n", i, mx, my, nx, ny, nw, nh);
      if (mx >= nx && mx <= nx + nw && my >= ny + nh - 1 && my <= ny + nh + 1) {
	//	printf("able to change note length %d\n", i);
	//	sv->selectednote = i;
	//	sv->enddrag = 1;
      } else if (mx >= nx && mx <= nx + nw && my >= ny && my <= ny + nh) {
	//	printf("able to selected note %d\n", i);
	//	sv->selectednote = i;
	//	sv->drag = 1;
      }
    }

  }
}

void fsequenceview_deleteselectednote(fsequenceview* sv) {
  if (sv->selectednote != -1) {
    for (int i=sv->selectednote; i<sv->seq->eventcount; i++) {
      sv->seq->events[i].note = sv->seq->events[i+1].note;
      sv->seq->events[i].vel = sv->seq->events[i+1].vel;
      sv->seq->events[i].beat = sv->seq->events[i+1].beat;
      sv->seq->events[i].tick = sv->seq->events[i+1].tick;
      sv->seq->events[i].endbeat = sv->seq->events[i+1].endbeat;
      sv->seq->events[i].endtick = sv->seq->events[i+1].endtick;
    }
    sv->seq->eventcount--;
    sv->selectednote = -1;
  }
}

void fsequenceview_mousewheel(fsequenceview* sv, int wheel) {
  //  printf("fsequenceview mousewheel %d\n", wheel);
  if (sv->selectednote != -1) {
    int vel = sv->seq->events[sv->selectednote].vel;
    vel += wheel;
    if (vel < 0) vel = 0;
    else if (vel > 127) vel = 127;
    sv->seq->events[sv->selectednote].vel = vel;
    //    printf("set note %d vel to %d\n", sv->selectednote, vel);
  }
}

void fsequenceview_free(fsequenceview* sv) {
  free(sv);
}

int fsequenceview_isinside(fsequenceview* sv, int mx, int my) {
  if (mx >= sv->x && mx <= sv->x + sv->w && my >= sv->y && my <= sv->y + sv->h) {
    return 1;
  } else {
    return 0;
  }
}
