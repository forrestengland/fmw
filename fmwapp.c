#include "fmwapp.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <signal.h>
#include <sndfile.h>
#include <assert.h>
#include <libconfig.h>

/* maximum delay effect time */
#define DELAY_MAXSECONDS 1

/* global app struct so we can quit on signal */
fmwapp* Fmwapp = 0;

/* unix signal handler */
void fmwapp_catchsignal(int sig_num) {
  signal(SIGINT, fmwapp_catchsignal);
  printf("fmwapp caught interrupt, quitting\n");
  fflush(stdout);
  Fmwapp->quit = 1;
}

/* midi input handler */
void fmwapp_onmidiin(void* appdata, int status, int data1, int data2) {

  printf("fmwapp midi in: %d, %d, %d\n", status, data1, data2);

  fmwapp* app = appdata;
  int note = -1;
  int vel = -1;
  int gate = 0;

  if (status == 144) { /* note on */
    note = data1;
    vel = data2;
    gate = 1;
  } else if (status == 128) { /* note off */
    note = data1;
  } else if (status == 153) { /* minicontrol drum pads - track select / 'drum' note play */
    int track = data1 - 30;
    app->currenttrack = track;
    fsequenceview_setsequence(app->seqview, &app->sequences[app->currentsequence][app->currenttrack]);
    app->currentinstrument = app->sequences[app->currentsequence][app->currenttrack].instrument;
    fmwsynth_noteon(app->synth[app->currentinstrument][app->currentlayer], 60, 100);
    gate = 1;
    note = 60;
  } else if (status == 137) { /* pad note off */
    fmwsynth_noteoff(app->synth[app->currentinstrument][app->currentlayer], 60);
    gate = 0;
    note = 60;
  } else if (status == 176) { /* control change */
    if (data1 == 1) { /* modulation wheel */
      fmwsynth_setmodulation(app->synth[app->currentinstrument][app->currentlayer], data2);
    } if (data1 == 7) { /* track volume */
      app->tracklevel[app->currenttrack] = data2 / 127.0;
    } else if (data1 == 12) { /* minicontrol encoder 1 */
      float cv = (float)data2 / 127.0;
      app->cutoffview->value = cv * 99;
      fmwsynth_setcutoff(app->synth[app->currentinstrument][app->currentlayer], cv);
    } else if (data1 == 13) { /* minicontrol encoder 2 */
      app->delayfeedback = (float)data2 / 127.0;
    } else if (data1 == 14) { /* minicontrol encoder 3 */
      app->delaytime = (float)data2 / 127.0;
    } else if (data1 == 15) { /* minicontrol encoder 4 */
      float res = (float)data2 / 127.0;
      app->resonanceview->value = res * 99;
      fmwsynth_setresonance(app->synth[app->currentinstrument][app->currentlayer], res);
    }
  } else if (status == 224) { /* pitch bend */
    int bend = (data2 << 7) + data1;
    printf("pitch bend: %d\n", bend);
    fmwsynth_setpitchbend(app->synth[app->currentinstrument][app->currentlayer], bend);
  }

  if (note > -1) {
    if (gate == 1) { /* turn note on */
      if (app->mode == fmwapp_mode_sequence) {
	int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
	fmwsynth_noteon(app->synth[inst][app->currentlayer], note, vel);
      } else if (app->mode == fmwapp_mode_instrument) {
	fmwsynth_noteon(app->synth[app->currentinstrument][app->currentlayer], note, vel);
      }

      /* add note to sequence if it's playing and recording */
      if (!app->seqplaying || !app->srec) return;
      fsequence* seq = &app->sequences[app->currentsequence][app->currenttrack];
      seq->eventcount++;
      seq->events[seq->eventcount - 1].note = note;
      seq->events[seq->eventcount - 1].vel = vel;
      seq->events[seq->eventcount - 1].beat = app->metro->beat;
      seq->events[seq->eventcount - 1].tick = app->metro->tick;
      seq->events[seq->eventcount - 1].endbeat = -1;
      seq->events[seq->eventcount - 1].endtick = -1;

    } else { /* turn note off */
      /* synth note off */
      if (app->mode == fmwapp_mode_sequence) {
	int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
	fmwsynth_noteoff(app->synth[inst][app->currentlayer], note);
      } else if (app->mode == fmwapp_mode_instrument) {
	fmwsynth_noteoff(app->synth[app->currentinstrument][app->currentlayer], note);
      }
 
      /* set note length if sequence is playing */
      if (!app->seqplaying || !app->srec) return;
      fsequence* seq = &app->sequences[app->currentsequence][app->currenttrack];
      for (int i=seq->eventcount - 1; i >=0; i--) {
	if (seq->events[i].note == note && seq->events[i].endbeat == -1) {
	  seq->events[i].endbeat = app->metro->beat;
	  seq->events[i].endtick = app->metro->tick;
	  /* have a problem drawing if note off is after note on. fix this */
	  if (seq->events[i].endbeat < seq->events[i].beat) {
	    /* set note off to last beat */
	    seq->events[i].endbeat = app->metro->timesignum - 1;
	    seq->events[i].endtick = FMWMETRO_TICKPERBEAT - 1;
	  }
	  printf("setting note off time: startbeat = %d, starttick = %d, endbeat = %d, endtick = %d\n",
		 seq->events[i].beat, seq->events[i].tick, seq->events[i].endbeat, seq->events[i].endtick);
	}
      }
    }
  }
}

/* control synths based on current play position on sequencer */
void fmwapp_updatesequencer(fmwapp* app) {

  /* we do nothing if the sequencer isn't playing */
  if (!app->seqplaying) return;

  /* update only once per metronome tick (this function is called for every audio sample,
     do nothing if it's not the first sample of the current metronome tick) */
  if (app->lasttick != app->metro->tick) {

    int seqnum = -1;
    /* handle playing whole song */
    if (app->playsong) {
      app->cursongstep = app->metro->measure;
      seqnum = app->song[app->cursongstep];
      /* set the current sequence based on the song settings */
      fsequenceview_setsequence(app->seqview, &app->sequences[seqnum][app->currenttrack]);	
      if (seqnum < 0) { /* if we got to the end of the song */
	if (app->songloopview->value) { /* check if the song is set to loop */
	  app->metro->measure = 0; /* reset the metronome and song step */
	  app->metro->samplecount = 0;
	  app->cursongstep = 0;
	  seqnum = app->song[app->cursongstep];
	} else {
	  /* no sequence for song step and we're not looping, stop playing */
	  app->seqplaying = 0;
	  /* turn all notes off */
	  for (int i=0; i<8; i++) {
	    for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {
	      fmwsynth_allnotesoff(app->synth[i][l]);
	    }
	  }
	  return;
	}
      }
    }

    /* play all 8 tracks in parallel */
    for (int s=0; s<8; s++) {

      /* sequence to check for note on / off events in */
      fsequence* seq = 0;
      if (app->playsong) {
	seq = &app->sequences[seqnum][s];
      } else {
	seq = &app->sequences[app->currentsequence][s];
      }
      assert(seq);

      /* skip this sequence as long as it's muted */
      if (seq->mute) continue;

      /* check each event if the start and end times match the current metronome position */
      for (int i=0; i<seq->eventcount; i++) {

	int startbeat = seq->events[i].beat;
	int starttick = seq->events[i].tick;

	/* turn the synth note on since our start beat and tick match */
	if (startbeat == app->metro->beat && 
	    starttick == app->metro->tick) {
	  for (int l=0; l<FMWAPP_LAYERCOUNT; l++)
	    fmwsynth_noteon(app->synth[seq->instrument][l], seq->events[i].note, seq->events[i].vel);
	}

	/* find the end beat and tick for comparison to the metronome */
	if (seq->events[i].endbeat == app->metro->beat &&
	    seq->events[i].endtick == app->metro->tick) {
	  for (int l=0; l<FMWAPP_LAYERCOUNT; l++)
	    fmwsynth_noteoff(app->synth[seq->instrument][l], seq->events[i].note);
	}
      }
    }

    app->lasttick = app->metro->tick;
  }
}

/* generate audio output */
void fmwapp_processaudio(void* appdata, float* in, float* out) {

  fmwapp* app = appdata;

  for (int s=0; s<FAUDIO_SAMPLESPERBUFFER; s++) {
    
    float o = 0.0;

    /* update and play the metronome */
    if (app->seqplaying) {
      fmwmetro_process(app->metro);
    }

    /* update the sequencer */
    fmwapp_updatesequencer(app);

    /* calculate and mix track audio */
    for (int i=0; i<FMWAPP_TRACKCOUNT; i++) {
      //      for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {
      fmwsynth_process(app->synth[i][0]);
      o += app->synth[i][0]->value * app->tracklevel[i];
	//      }
    }
      /* delay effect */
    if (app->delayreadi > -1) {
      o += app->delaybuffer[app->delayreadi] * app->delayfeedback;
      app->delayreadi++;
    }
    app->delaybuffer[app->delaywritei] = o;
    app->delaywritei++;

    if (app->delaywritei >= FAUDIO_SAMPLERATE * DELAY_MAXSECONDS * app->delaytime) {
      app->delaywritei = 0;
      app->delayreadi = 0;
    }
    o += app->metro->audiovalue;
    out[s] = o;
  }
}

/* draw the gui */
void fmwapp_draw(void* appdata) {

  fmwapp* app = appdata;

  /* erase background */
  fgraphics_rectangle_drawfilled_custom(app->gui, 0, 0, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT, 
					FMWA_BG_R, FMWA_BG_G, FMWA_BG_B);

  /* page view */
  fpageview_draw(app->pageview, app->gui, app->font);

  /* octave view */
  app->octaveview->value = app->octave;
  fnumberview_draw(app->octaveview, app->gui, app->font);

  /* tempo view */
  app->tempoview->value = app->metro->tempo;
  fnumberview_draw(app->tempoview, app->gui, app->font);

  /* metro */
  fpixelfont_print(app->font, app->gui, 125, 35, "metro:");
  char s[10];
  snprintf(s, 10, "%d", app->metro->on);
  fpixelfont_print(app->font, app->gui, 125+6*8, 35, s);

  /* mode */
  if (app->mode == fmwapp_mode_sequence) {

    /* sequence */
    fpixelfont_setcolor(app->font, 10, 10, 10);

    /* record button */
    fbuttonview_draw(app->recbutton, app->gui, app->font);

    /* mute control */
    app->muteview->value = app->sequences[app->currentsequence][app->currenttrack].mute;
    fnumberview_draw(app->muteview, app->gui, app->font);

    /* sequence number */
    if (app->playsong) {
      app->cursongstep = app->metro->measure;      
      app->curseqview->value = app->song[app->cursongstep];
    } else {
      app->curseqview->value = app->currentsequence;
    }
    fnumberview_draw(app->curseqview, app->gui, app->font);

    /* copy sequence button */
    fbuttonview_draw(app->copyseqbutton, app->gui, app->font);

    /* instrument selection */
    char is[2];
    snprintf(is, 2, "%d", app->sequences[app->currentsequence][app->currenttrack].instrument);
    if (app->selectedfield == fmwapp_field_instrument) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 10+8*40, 18, is);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 10+8*40, 18, is);
    }

    fsequenceview_draw(app->seqview, app->gui, 25, 60, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT - 160);

  } else if (app->mode == fmwapp_mode_instrument) {

    /* mode */
    fpixelfont_setcolor(app->font, 10, 10, 10);

    app->decayview->value = app->synth[app->currentinstrument][app->currentlayer]->oscenv->decay;
    ffloatview_draw(app->decayview, app->gui, app->font);

    /* osc level */
    if (app->selectedfield == fmwapp_field_osclevel) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 150, 50, "osclevel:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->osclevel);
      fpixelfont_print(app->font, app->gui, 150 + strlen("osclevel:") * 8, 50, s);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 150, 50, "osclevel:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->osclevel);
      fpixelfont_print(app->font, app->gui, 150 + strlen("osclevel:") * 8, 50, s);
    }

    /* sample level */
    if (app->selectedfield == fmwapp_field_samplelevel) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 290, 50, "samplelevel:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->samplelevel);
      fpixelfont_print(app->font, app->gui, 290 + strlen("samplelevel:") * 8, 50, s);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 290, 50, "samplelevel:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->samplelevel);
      fpixelfont_print(app->font, app->gui, 290 + strlen("samplelevel:") * 8, 50, s);
    }

    /* sample loop */
    app->loopview->value = app->synth[app->currentinstrument][app->currentlayer]->sampleloop;
    fnumberview_draw(app->loopview, app->gui, app->font);

    /* layer control */
    app->layerview->value = app->currentlayer;
    fnumberview_draw(app->layerview, app->gui, app->font);

    /* attack */
    if (app->selectedfield == fmwapp_field_attack) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 430, 50, "attack:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->attack);
      fpixelfont_print(app->font, app->gui, 430 + strlen("attack:") * 8, 50, s);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 430, 50, "attack:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->attack);
      fpixelfont_print(app->font, app->gui, 430 + strlen("attack:") * 8, 50, s);
    }

    /* sustain */
    if (app->selectedfield == fmwapp_field_sustain) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 570, 50, "sustain:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->sustain);
      fpixelfont_print(app->font, app->gui, 570 + strlen("sustain:") * 8, 50, s);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 570, 50, "sustain:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->sustain);
      fpixelfont_print(app->font, app->gui, 570 + strlen("sustain:") * 8, 50, s);
    }

    /* release */
    if (app->selectedfield == fmwapp_field_release) {
      fpixelfont_setcolor(app->font, 200, 10, 10);
      fpixelfont_print(app->font, app->gui, 710, 50, "release:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->release);
      fpixelfont_print(app->font, app->gui, 710 + strlen("release:") * 8, 50, s);
      fpixelfont_setcolor(app->font, 10, 10, 10);
    } else {
      fpixelfont_print(app->font, app->gui, 710, 50, "release:");
      snprintf(s, 10, "%01.3f", app->synth[app->currentinstrument][app->currentlayer]->oscenv->release);
      fpixelfont_print(app->font, app->gui, 710 + strlen("release:") * 8, 50, s);
    }

    fnumberview_draw(app->cutoffview, app->gui, app->font);
    fnumberview_draw(app->resonanceview, app->gui, app->font);
    fnumberview_draw(app->filterlfomodview, app->gui, app->font);
    fnumberview_draw(app->lforateview, app->gui, app->font);
    fnumberview_draw(app->filterenvmodview, app->gui, app->font);

    /* sample load */
    fpixelfont_print(app->font, app->gui, 10, 75, "load");

    /* wave view */
    /* set the waveview buffer */
    fgui_waveview_setbuffer(app->waveview, app->synth[app->currentinstrument][app->currentlayer]->sample, 
			    &app->synth[app->currentinstrument][app->currentlayer]->samplecount);
    fgui_waveview_draw(app->waveview, app->gui);

    /* sample list */
    for (int i=0; i<app->samplelist->songcount; i++) {
      if (i == app->samplelist->currentsong) {
	fpixelfont_setcolor(app->font, 200, 10, 10);
	fpixelfont_print(app->font, app->gui, 10, 100+i*8, app->samplelist->songpaths[i]);
	fpixelfont_setcolor(app->font, 10, 10, 10);
      } else {
	fpixelfont_print(app->font, app->gui, 10, 100+i*8, app->samplelist->songpaths[i]);
      }
    }

  } else if (app->mode == fmwapp_mode_project) {

    /* project name */
    fstringview_draw(app->projectnameview, app->gui, app->font);

    /* project save */
    fbuttonview_draw(app->saveprojectbutton, app->gui, app->font);

    /* project load */
    fbuttonview_draw(app->loadprojectbutton, app->gui, app->font);

    /* project list */
    for (int i=0; i<app->projectlist->songcount; i++) {
      if (i == app->projectlist->currentsong) {
	fpixelfont_setcolor(app->font, 200, 10, 10);
	fpixelfont_print(app->font, app->gui, 10, 100+i*8, app->projectlist->songpaths[i]);
	fpixelfont_setcolor(app->font, 10, 10, 10);
      } else {
	fpixelfont_print(app->font, app->gui, 10, 100+i*8, app->projectlist->songpaths[i]);
      }
    }
  } else if (app->mode == fmwapp_mode_song) {

    /* song view */
    for (int s=0; s<FMWAPP_SONGLENGTH; s++) {

      /* song loop */
      fnumberview_draw(app->songloopview, app->gui, app->font);

      if (app->cursongstep == s) fpixelfont_setcolor(app->font, 200, 10, 10);
      char c[3];
      snprintf(c, 3, "%02d", s);
      fpixelfont_print(app->font, app->gui, 10, 100+s*8, c);
      if (app->song[s] == -1) {
	fpixelfont_print(app->font, app->gui, 50, 100+s*8, "--");
      } else {
	snprintf(c, 3, "%02d", app->song[s]);
	fpixelfont_print(app->font, app->gui, 50, 100+s*8, c);
      }
      if (app->cursongstep == s) fpixelfont_setcolor(app->font, 10, 10, 10);
    }
  } else if (app->mode == fmwapp_mode_effects) {
    app->delayfbslider->value = app->delayfeedback;
    fslider_draw(app->delayfbslider, app->gui);
    app->delaytimeslider->value = app->delaytime;
    fslider_draw(app->delaytimeslider, app->gui);
    flabelview_draw(app->delaytimelabel, app->gui, app->font);
    flabelview_draw(app->delayfblabel, app->gui, app->font);
  } else if (app->mode == fmwapp_mode_config) {
    fmwconfigview_draw(app->configview, app->gui, app->font, app->midiin);
  }

  /* track selection */
  for (int i=0; i<FMWAPP_TRACKCOUNT; i++) {
    int ssw = 100;
    int sx = 25 + i * (ssw + 21);
    int sy = 667;
    int sw = ssw;
    int sh = 75;
    if (i == app->currenttrack) {
      fgraphics_rectangle_drawfilled_custom(app->gui, sx, sy, sw, sh, 10, 10, 100);
    } else {
      fgraphics_rectangle_drawfilled_custom(app->gui, sx, sy, sw, sh, 10, 10, 10);
    }
    for (int j=0; j<FMWSYNTH_VBUFLEN; j++) {
      int hh = sh / 2;
      int x = sx + j;
      int y = sy + hh + app->synth[i][app->currentlayer]->values[j] * hh;
      fgraphics_point_draw(app->gui, fgraphics_color_highlight2, x, y);
    }
  }

  /* track volume sliders */
  for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
    app->trackvolslider[t]->value = 1.0 - app->tracklevel[t];
    fslider_draw(app->trackvolslider[t], app->gui);
  }

}

/* mousewheel event handler - modify focused parameter */
void fmwapp_mousewheel(void* appdata, int x, int y, int wheel) {

  fmwapp* app = appdata;

  if (app->selectedfield == fmwapp_field_tempo) {

    float tempo = app->metro->tempo + wheel;
    if (tempo < 0.0) tempo = 0.0;
    if (tempo > 999.0) tempo = 999.0;
    fmwmetro_settempo(app->metro, tempo);

  } else if (app->selectedfield == fmwapp_field_octave) {

    int octave = app->octave + wheel;
    if (octave < 0) octave = 0;
    if (octave > 8) octave = 8;
    app->octave = octave;
  } else if (app->selectedfield == fmwapp_field_decay) {
    float decay = app->synth[app->currentinstrument][app->currentlayer]->oscenv->decay + wheel * 0.1;
    if (decay < 0.0) decay = 0.0;
    if (decay > 1.0) decay = 1.0;
    printf("setting decay to %f\n", decay);
    fmwsynth_setdecay(app->synth[app->currentinstrument][app->currentlayer], decay);
  } else if (app->selectedfield == fmwapp_field_cutoff) {
    int cutoff = app->cutoffview->value + wheel;
    if (cutoff < 0) cutoff = 0;
    if (cutoff > 99) cutoff = 99;
    app->cutoffview->value = cutoff;
    fmwsynth_setcutoff(app->synth[app->currentinstrument][app->currentlayer], (float)cutoff / 99.0);
  } else if (app->selectedfield == fmwapp_field_resonance) {
    int resonance = app->resonanceview->value + wheel;
    if (resonance < 0) resonance = 0;
    if (resonance > 90) resonance = 90;
    app->resonanceview->value = resonance;
    fmwsynth_setresonance(app->synth[app->currentinstrument][app->currentlayer], (float)resonance / 99.0);
  } else if (app->selectedfield == fmwapp_field_filterlfomod) {
    int mod = app->filterlfomodview->value + wheel;
    if (mod < 0) mod = 0;
    if (mod > 99) mod = 99;
    app->filterlfomodview->value = mod;
    fmwsynth_setfilterlfomod(app->synth[app->currentinstrument][app->currentlayer], (float)mod / 99.0);
  } else if (app->selectedfield == fmwapp_field_lforate) {
    int rate = app->lforateview->value + wheel;
    if (rate < 0) rate = 0;
    if (rate > 99) rate = 99;
    app->lforateview->value = rate;
    fmwsynth_setlforate(app->synth[app->currentinstrument][app->currentlayer], (float)rate / 99.0 * 100);
  } else if (app->selectedfield == fmwapp_field_filterenvmod) {
    int mod = app->filterenvmodview->value + wheel;
    if (mod < 0) mod = 0;
    if (mod > 99) mod = 99;
    app->filterenvmodview->value = mod;
    fmwsynth_setfilterenvmod(app->synth[app->currentinstrument][app->currentlayer], (float)mod / 99.0);
  } else if (app->selectedfield == fmwapp_field_release) {
    float release = app->synth[app->currentinstrument][app->currentlayer]->oscenv->release + wheel * 0.1;
    if (release < 0.0) release = 0.0;
    if (release > 1.0) release = 1.0;
    printf("setting release to %f\n", release);
    fmwsynth_setrelease(app->synth[app->currentinstrument][app->currentlayer], release);
  } else if (app->selectedfield == fmwapp_field_attack) {
    float attack = app->synth[app->currentinstrument][app->currentlayer]->oscenv->attack + wheel * 0.1;
    if (attack < 0.0) attack = 0.0;
    if (attack > 1.0) attack = 1.0;
    printf("setting attack to %f\n", attack);
    fmwsynth_setattack(app->synth[app->currentinstrument][app->currentlayer], attack);
  } else if (app->selectedfield == fmwapp_field_sustain) {
    float sustain = app->synth[app->currentinstrument][app->currentlayer]->oscenv->sustain + wheel * 0.1;
    if (sustain < 0.0) sustain = 0.0;
    if (sustain > 1.0) sustain = 1.0;
    printf("setting sustain to %f\n", sustain);
    fmwsynth_setsustain(app->synth[app->currentinstrument][app->currentlayer], sustain);
  } else if (app->selectedfield == fmwapp_field_osclevel) {
    float osclevel = app->synth[app->currentinstrument][app->currentlayer]->osclevel + wheel * 0.1;
    if (osclevel < 0.0) osclevel = 0.0;
    if (osclevel > 1.0) osclevel = 1.0;
    app->synth[app->currentinstrument][app->currentlayer]->osclevel = osclevel;
  } else if (app->selectedfield == fmwapp_field_samplelevel) {
    float samplelevel = app->synth[app->currentinstrument][app->currentlayer]->samplelevel + wheel * 0.1;
    if (samplelevel < 0.0) samplelevel = 0.0;
    if (samplelevel > 1.0) samplelevel = 1.0;
    app->synth[app->currentinstrument][app->currentlayer]->samplelevel = samplelevel;
  } else if (app->selectedfield == fmwapp_field_loop) {
    fnumberview_mousewheel(app->loopview, wheel);
    /* set new loop setting */
    app->synth[app->currentinstrument][app->currentlayer]->sampleloop = app->loopview->value;
  } else if (app->selectedfield == fmwapp_field_songloop) {
    fnumberview_mousewheel(app->songloopview, wheel);
  } else if (app->selectedfield == fmwapp_field_mute) {
    fnumberview_mousewheel(app->muteview, wheel);
    app->sequences[app->currentsequence][app->currenttrack].mute = app->muteview->value;
    int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
    fmwsynth_allnotesoff(app->synth[inst][app->currentlayer]);
  } else if (app->selectedfield == fmwapp_field_curseq) {
    fnumberview_mousewheel(app->curseqview, wheel);
    app->currentsequence = app->curseqview->value;
    fsequenceview_setsequence(app->seqview, &app->sequences[app->currentsequence][app->currenttrack]);
    int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
    fmwsynth_allnotesoff(app->synth[inst][app->currentlayer]);
  } else if (app->selectedfield == fmwapp_field_instrument) {
    if (app->mode == fmwapp_mode_sequence) {

      int inst = app->sequences[app->currentsequence][app->currenttrack].instrument + wheel;
      if (inst < 0) inst = 0;
      if (inst > 7) inst = 7;
      app->sequences[app->currentsequence][app->currenttrack].instrument = inst;
      
    } else if (app->mode == fmwapp_mode_instrument) {
      int inst = app->currentinstrument + wheel;
      if (inst < 0) inst = 0;
      if (inst > 7) inst = 7;
      app->currentinstrument = inst;
      /* set the waveview buffer */
      fgui_waveview_setbuffer(app->waveview, app->synth[app->currentinstrument][app->currentlayer]->sample, 
			      &app->synth[app->currentinstrument][app->currentlayer]->samplecount);
    }
  } else if (app->selectedfield == fmwapp_field_layer) {
    int layer = app->currentlayer + wheel;
    if (layer < 0) layer = 0;
    if (layer > 7) layer = 7;
    app->currentlayer = layer;
  } else if (app->mode == fmwapp_mode_song) {
    /* need to change the current song sequence */
    int seq = app->song[app->cursongstep];
    seq += wheel;
    if (seq < -1) seq = -1;
    else if (seq >= FMWAPP_SEQUENCECOUNT) seq = FMWAPP_SEQUENCECOUNT - 1;
    app->song[app->cursongstep] = seq;
  } else if (app->mode == fmwapp_mode_sequence) {
    fsequenceview_mousewheel(app->seqview, wheel);
  }
}

  /* save a project using libconfig */
void fmwapp_saveproject_config(fmwapp* app, char* filename) {

  /* create the config object */
  config_t config;
  config_init(&config);

  /* get the root setting to add our settings to */
  config_setting_t* rootsetting = config_root_setting(&config);
  assert(rootsetting);

  /* save the tempo */
  config_setting_t* temposetting = config_setting_add(rootsetting, "tempo", CONFIG_TYPE_INT);
  assert(temposetting);
  config_setting_set_int(temposetting, app->metro->tempo);

  /* save the song steps */
  config_setting_t* songsetting = config_setting_add(rootsetting, "song", CONFIG_TYPE_ARRAY);
  assert(songsetting);
  for (int s=0; s<FMWAPP_SONGLENGTH; s++) {
    config_setting_t* songstepsetting = config_setting_add(songsetting, "step", CONFIG_TYPE_INT);
    assert(songstepsetting);
    config_setting_set_int(songstepsetting, app->song[s]);
  }

  /* save the effect settings */
  config_setting_t* effectsetting = config_setting_add(rootsetting, "effects", CONFIG_TYPE_GROUP);
  assert(effectsetting);
  
  config_setting_t* delaytimesetting = config_setting_add(effectsetting, "delaytime", CONFIG_TYPE_FLOAT);
  assert(delaytimesetting);
  config_setting_set_float(delaytimesetting, app->delaytime);

  config_setting_t* delayfbsetting = config_setting_add(effectsetting, "delayfb", CONFIG_TYPE_FLOAT);
  assert(delayfbsetting);
  config_setting_set_float(delayfbsetting, app->delayfeedback);

  /* save the instrument settings */
  for (int i=0; i<FMWAPP_INSTRUMENTCOUNT; i++) { 

    char name[255];
    snprintf(name, 255, "instrument%d", i);
    config_setting_t* instrumentsetting = config_setting_add(rootsetting, name, CONFIG_TYPE_GROUP);
    assert(instrumentsetting);

    /* save the track volume */
    config_setting_t* tracklevelsetting = config_setting_add(instrumentsetting, "tracklevel", CONFIG_TYPE_FLOAT);
    assert(tracklevelsetting);
    float tracklevel = app->tracklevel[i];
    config_setting_set_float(tracklevelsetting, tracklevel);

    for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {

      snprintf(name, 255, "layer%d", l);
      config_setting_t* layersetting = config_setting_add(instrumentsetting, name, CONFIG_TYPE_GROUP);

      /* save the oscillator level */
      config_setting_t* osclevelsetting = config_setting_add(layersetting, "osclevel", CONFIG_TYPE_FLOAT);
      assert(osclevelsetting);
      float osclevel = app->synth[i][l]->osclevel;
      config_setting_set_float(osclevelsetting, osclevel);

      /* save the sample level */
      config_setting_t* samplelevelsetting = config_setting_add(layersetting, "samplelevel", CONFIG_TYPE_FLOAT);
      assert(samplelevelsetting);
      float samplelevel = app->synth[i][l]->samplelevel;
      config_setting_set_float(samplelevelsetting, samplelevel);

      /* save the sample path */
      config_setting_t* samplepathsetting = config_setting_add(layersetting, "samplepath", CONFIG_TYPE_STRING);
      assert(samplepathsetting);
      if (!config_setting_set_string(samplepathsetting, app->synth[i][l]->samplepath)) printf("error setting sample path setting\n");

      /* save the sample loop setting */
      config_setting_t* sampleloopsetting = config_setting_add(layersetting, "sampleloop", CONFIG_TYPE_INT);
      int sampleloop = app->synth[i][l]->sampleloop;
      config_setting_set_int(sampleloopsetting, sampleloop);

      /* save the filter cutoff */
      config_setting_t* cutoffsetting = config_setting_add(layersetting, "cutoff", CONFIG_TYPE_FLOAT);
      float cutoff = app->synth[i][l]->voices[0].filter->cutoff;
      config_setting_set_float(cutoffsetting, cutoff);

      /* save the filter resonance */
      config_setting_t* resonancesetting = config_setting_add(layersetting, "resonance", CONFIG_TYPE_FLOAT);
      float resonance = app->synth[i][l]->voices[0].filter->resonance;
      config_setting_set_float(resonancesetting, resonance);

      /* save the filter lfo mod amount */
      config_setting_t* filterlfosetting = config_setting_add(layersetting, "filterlfo", CONFIG_TYPE_FLOAT);
      float filterlfo = app->synth[i][l]->voices[0].filter->lfomodamt;
      config_setting_set_float(filterlfosetting, filterlfo);

      /* save the lfo rate */
      config_setting_t* lforatesetting = config_setting_add(layersetting, "lforate", CONFIG_TYPE_FLOAT);
      float lforate = app->synth[i][l]->voices[0].lfo->rate;
      config_setting_set_float(lforatesetting, lforate);

      /* save the envelope mod amount */
      config_setting_t* filterenvsetting = config_setting_add(layersetting, "filterenv", CONFIG_TYPE_FLOAT);
      float filterenv = app->synth[i][l]->voices[0].filter->envmodamt;
      config_setting_set_float(filterenvsetting, filterenv);
    }
  }

  /* save the sequences */
  for (int s=0; s<FMWAPP_SEQUENCECOUNT; s++) {

    char name[255];
    snprintf(name, 255, "sequence%d", s);
    config_setting_t* sequencesetting = config_setting_add(rootsetting, name, CONFIG_TYPE_GROUP);
    assert(sequencesetting);

    for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
      snprintf(name, 255, "track%d", t);
      config_setting_t* tracksetting = config_setting_add(sequencesetting, name, CONFIG_TYPE_GROUP);
      assert(tracksetting);
      config_setting_t* instrumentsetting = config_setting_add(tracksetting, "instrument", CONFIG_TYPE_INT);
      assert(instrumentsetting);
      if (!config_setting_set_int(instrumentsetting, app->sequences[s][t].instrument)) printf("error setting track instrument\n");

      config_setting_t* eventcountsetting = config_setting_add(tracksetting, "eventcount", CONFIG_TYPE_INT);
      assert(eventcountsetting);
      if (!config_setting_set_int(eventcountsetting, app->sequences[s][t].eventcount)) printf("error setting track eventcount\n");

      config_setting_t* eventssetting = config_setting_add(tracksetting, "events", CONFIG_TYPE_GROUP);
      for (int e=0; e<app->sequences[s][t].eventcount; e++) {
	snprintf(name, 255, "event%d", e);	
	config_setting_t* eventsetting = config_setting_add(eventssetting, name, CONFIG_TYPE_GROUP);
	assert(eventsetting);

	config_setting_t* notesetting = config_setting_add(eventsetting, "note", CONFIG_TYPE_INT);	
	if (!config_setting_set_int(notesetting, app->sequences[s][t].events[e].note)) printf("error setting event note\n");

	config_setting_t* velsetting = config_setting_add(eventsetting, "vel", CONFIG_TYPE_INT);
	config_setting_set_int(velsetting, app->sequences[s][t].events[e].vel);

	config_setting_t* beatsetting = config_setting_add(eventsetting, "beat", CONFIG_TYPE_INT);
	config_setting_set_int(beatsetting, app->sequences[s][t].events[e].beat);

	config_setting_t* ticksetting = config_setting_add(eventsetting, "tick", CONFIG_TYPE_INT);
	config_setting_set_int(ticksetting, app->sequences[s][t].events[e].tick);

	config_setting_t* endbeatsetting = config_setting_add(eventsetting, "endbeat", CONFIG_TYPE_INT);
	config_setting_set_int(endbeatsetting, app->sequences[s][t].events[e].endbeat);

	config_setting_t* endticksetting = config_setting_add(eventsetting, "endtick", CONFIG_TYPE_INT);
	config_setting_set_int(endticksetting, app->sequences[s][t].events[e].endtick);
      }
    }
  }

  /* write the project file */
  config_write_file(&config, filename);

  /* cleanup the config object */
  config_destroy(&config);

  /* reread the projects directory to display the saved file */
  fdj_songlist_readmusicdir(app->projectlist);
}

/* load a project file using libconfig */
void fmwapp_loadproject_config(fmwapp* app, char* filename) {

  /* create the config */
  config_t config;
  config_init(&config);

  /* parse the project file */
  config_read_file(&config, filename);

  /* read the loaded settings */
  int tempo;
  config_lookup_int(&config, "/tempo", &tempo);
  printf("got tempo %d\n", tempo);
  fmwmetro_settempo(app->metro, tempo);

  config_setting_t* songsetting = config_lookup(&config, "/song");
  for (int s=0; s<FMWAPP_SONGLENGTH; s++) {
    int step;
    step = config_setting_get_int_elem(songsetting, s);
    printf("got song step %d %d\n", s, step);
    app->song[s] = step;
  }

  /* load the effect settings */
  config_setting_t* delaytimesetting = config_lookup(&config, "/effects/delaytime");
  assert(delaytimesetting);
  double delaytime = config_setting_get_float(delaytimesetting);
  app->delaytime = delaytime;

  config_setting_t* delayfbsetting = config_lookup(&config, "/effects/delayfb");
  assert(delayfbsetting);
  double delayfb = config_setting_get_float(delayfbsetting);
  app->delayfeedback = delayfb;

  for (int i=0; i<FMWAPP_INSTRUMENTCOUNT; i++) {

    char name[255];
    snprintf(name, 255, "/instrument%d", i);
    config_setting_t* instrumentsetting = config_lookup(&config, name);
    assert(instrumentsetting);

    config_setting_t* tracklevelsetting = config_setting_get_member(instrumentsetting, "tracklevel");
    double tracklevel = config_setting_get_float(tracklevelsetting);
    printf("got tracklevel %f\n", tracklevel);
    app->tracklevel[i] = tracklevel;

    for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {

      snprintf(name, 255, "/instrument%d/layer%d", i, l);
      config_setting_t* layersetting = config_lookup(&config, name);
      assert(layersetting);

      config_setting_t* osclevelsetting = config_setting_get_member(layersetting, "osclevel");
      double osclevel = config_setting_get_float(osclevelsetting);
      printf("got osclevel %f\n", osclevel);
      app->synth[i][l]->osclevel = osclevel;

      config_setting_t* samplelevelsetting = config_setting_get_member(layersetting, "samplelevel");
      double samplelevel = config_setting_get_float(samplelevelsetting);
      printf("got samplelevel %f\n", samplelevel);
      app->synth[i][l]->samplelevel = samplelevel;

      config_setting_t* samplepathsetting = config_setting_get_member(layersetting, "samplepath");
      assert(samplepathsetting);
      const char* samplepath = config_setting_get_string(samplepathsetting);
      printf("got sample path %s\n", samplepath);
      strncpy(app->synth[i][l]->samplepath, samplepath, 255);

      /* load the sample loop setting */
      config_setting_t* sampleloopsetting = config_setting_get_member(layersetting, "sampleloop");
      int sampleloop = config_setting_get_int(sampleloopsetting);
      app->synth[i][l]->sampleloop = sampleloop;

      /* load filter cutoffs */
      config_setting_t* cutoffsetting = config_setting_get_member(layersetting, "cutoff");
      double cutoff = config_setting_get_float(cutoffsetting);
      fmwsynth_setcutoff(app->synth[i][l], cutoff);

      /* load filter resonances */
      config_setting_t* resonancesetting = config_setting_get_member(layersetting, "resonance");
      double resonance = config_setting_get_float(resonancesetting);
      fmwsynth_setresonance(app->synth[i][l], resonance);

      /* load filter lfo mod amounts */
      config_setting_t* filterlfosetting = config_setting_get_member(layersetting, "filterlfo");
      double filterlfo = config_setting_get_float(filterlfosetting);
      fmwsynth_setfilterlfomod(app->synth[i][l], filterlfo);

      /* load lfo rates */
      config_setting_t* lforatesetting = config_setting_get_member(layersetting, "lforate");
      double lforate = config_setting_get_float(lforatesetting);
      fmwsynth_setlforate(app->synth[i][l], lforate);

      /* load filter envelope modulation amounts */
      config_setting_t* filterenvsetting = config_setting_get_member(layersetting, "filterenv");
      double filterenv = config_setting_get_float(filterenvsetting);
      fmwsynth_setfilterenvmod(app->synth[i][l], filterenv);

      if (strlen(app->synth[i][l]->samplepath) > 0) {

	fmwsynth* synth = app->synth[i][l];

	SF_INFO info = {0,0,0,0,0,0};
	SNDFILE* file = sf_open(synth->samplepath, SFM_READ, &info);

	if (file == 0) {
	  printf("sound file %s could not be opened\n", synth->samplepath);
	  return;
	}

	printf("opened sample %s\n", synth->samplepath);
	printf("frames: %ld\n", (long)info.frames);
	printf("samplerate: %d\n", info.samplerate);
	printf("channels: %d\n", info.channels);
	printf("format: 0x%08x\n", info.format);
	printf("sections: %d\n", info.sections);
	printf("seekable: %d\n", info.seekable); 

	/* free previously loaded sample */
	if (synth->sample != 0) {
	  free(synth->sample);
	}
	/* allocate memory to hold sample data */
	synth->sample = malloc(sizeof(float) * info.frames);
	int count = 0;
	for (int i=0; i<info.frames; i++) {
	  float f;
	  int read = sf_read_float(file, &f, 1);
	  synth->sample[count] = f;
	  count += read;
	}
	printf("%d samples (frames) read\n", count);
	synth->samplecount = count;

	sf_close(file);
      
      }
    }
  }
  for (int s=0; s<FMWAPP_SEQUENCECOUNT; s++) {

    char name[255];

    for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {

      int instrument;
      snprintf(name, 255, "/sequence%d/track%d/instrument", s, t);
      config_lookup_int(&config, name, &instrument);
      printf("got instrument %d\n", instrument);
      app->sequences[s][t].instrument = instrument;

      int eventcount;
      snprintf(name, 255, "/sequence%d/track%d/eventcount", s, t);
      config_lookup_int(&config, name, &eventcount);
      printf("got eventcount %d\n", eventcount);
      app->sequences[s][t].eventcount = eventcount;

      for (int e=0; e<eventcount; e++) {

	int note, vel, beat, tick, endbeat, endtick;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/note", s, t, e);
	config_lookup_int(&config, name, &note);
	printf("got note %d\n", note);
	app->sequences[s][t].events[e].note = note;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/vel", s, t, e);
	config_lookup_int(&config, name, &vel);
	printf("got vel %d\n", vel);
	app->sequences[s][t].events[e].vel = vel;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/beat", s, t, e);
	config_lookup_int(&config, name, &beat);
	printf("got beat %d\n", beat);
	app->sequences[s][t].events[e].beat = beat;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/tick", s, t, e);
	config_lookup_int(&config, name, &tick);
	printf("got tick %d\n", tick);
	app->sequences[s][t].events[e].tick = tick;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/endbeat", s, t, e);
	config_lookup_int(&config, name, &endbeat);
	printf("got endbeat %d\n", endbeat);
	app->sequences[s][t].events[e].endbeat = endbeat;

	snprintf(name, 255, "/sequence%d/track%d/events/event%d/endtick", s, t, e);
	config_lookup_int(&config, name, &endtick);
	printf("got note %d\n", endtick);
	app->sequences[s][t].events[e].endtick = endtick;

      }
    }
  }

  config_destroy(&config);
}

void fmwapp_saveproject(fmwapp* app) {

  printf("save project clicked\n");

  char path[255];
  snprintf(path, 255, "%s%s", FMWAPP_PROJECTDIR, app->projectnameview->value);

  fmwapp_saveproject_config(app, path);
}

void fmwapp_loadproject(fmwapp* app) {

  printf("load project clicked\n");

  /* prepend the project directory to the filename to get the full path */
  char path[255];
  snprintf(path, 255, "%s%s", FMWAPP_PROJECTDIR,
	   app->projectlist->songpaths[app->projectlist->currentsong]);

  fmwapp_loadproject_config(app, path);
}

void fmwapp_loadsample(fmwapp* app) {

  char loadpath[255];
  snprintf(loadpath, 255, "%s%s", FMWAPP_SAMPLEDIR,
	   app->samplelist->songpaths[app->samplelist->currentsong]);

  SF_INFO info = {0,0,0,0,0,0};
  SNDFILE* file = sf_open(loadpath, SFM_READ, &info);

  if (file == 0) {
    printf("sound file %s could not be opened\n", loadpath);
    return;
  }

  printf("opened sample %s\n", loadpath);
  printf("frames: %ld\n", (long)info.frames);
  printf("samplerate: %d\n", info.samplerate);
  printf("channels: %d\n", info.channels);
  printf("format: 0x%08x\n", info.format);
  printf("sections: %d\n", info.sections);
  printf("seekable: %d\n", info.seekable);

  /* free previously loaded sample */
  if (app->synth[app->currentinstrument][app->currentlayer]->sample != 0) {
    free(app->synth[app->currentinstrument][app->currentlayer]->sample);
  }
  /* allocate memory to hold sample data */
  app->synth[app->currentinstrument][app->currentlayer]->sample = malloc(sizeof(float) * info.frames);
  int count = 0;
  for (int i=0; i<info.frames; i++) {
    float f;
    int read = sf_read_float(file, &f, 1);
    app->synth[app->currentinstrument][app->currentlayer]->sample[count] = f;
    count += read;
  }
  printf("%d samples (frames) read\n", count);
  app->synth[app->currentinstrument][app->currentlayer]->samplecount = count;
  strncpy(app->synth[app->currentinstrument][app->currentlayer]->samplepath, loadpath, 255);
  
  sf_close(file);    

  fgui_waveview_setbuffer(app->waveview, app->synth[app->currentinstrument][app->currentlayer]->sample, 
			  &app->synth[app->currentinstrument][app->currentlayer]->samplecount);
}

void fmwapp_copysequence(fmwapp* app) {
  /* copy the current sequence to the next empty sequence
     and switch the current sequence to the new sequence */
  /* find the next empty sequence */
  int newsequence = -1;
  for (int s=app->currentsequence; s<FMWAPP_SEQUENCECOUNT; s++) {
    int empty = 1;
    /* check each track if it's empty */
    for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
      if (app->sequences[s][t].eventcount > 0) {
	empty = 0;
      }
    }
    if (empty == 1) {
      newsequence = s;
      break;
    }
  }

  if (newsequence == -1) {
    printf("no empty sequences found to copy into\n");
    return;
  } else {
    /* copy the current sequence into the new sequence */
    for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
      /* copy the events */
      for (int e=0; e<FSEQUENCE_MAXEVENT; e++) {
	app->sequences[newsequence][t].events[e].note = app->sequences[app->currentsequence][t].events[e].note;
	app->sequences[newsequence][t].events[e].vel = app->sequences[app->currentsequence][t].events[e].vel;
	app->sequences[newsequence][t].events[e].beat = app->sequences[app->currentsequence][t].events[e].beat;
	app->sequences[newsequence][t].events[e].tick = app->sequences[app->currentsequence][t].events[e].tick;
	app->sequences[newsequence][t].events[e].endbeat = app->sequences[app->currentsequence][t].events[e].endbeat;
	app->sequences[newsequence][t].events[e].endtick = app->sequences[app->currentsequence][t].events[e].endtick;
      }
      app->sequences[newsequence][t].eventcount = app->sequences[app->currentsequence][t].eventcount;
      app->sequences[newsequence][t].instrument = app->sequences[app->currentsequence][t].instrument;
      app->sequences[newsequence][t].mute = app->sequences[app->currentsequence][t].mute;
    }
    app->currentsequence = newsequence;
    fsequenceview_setsequence(app->seqview, &app->sequences[app->currentsequence][app->currenttrack]);
  }
}

/* make sure no fields are recieving input */
void fmwapp_clearfocus(fmwapp* app) {
  app->curseqview->hasfocus = 0;
  app->muteview->hasfocus = 0;
  app->tempoview->hasfocus = 0;
  app->layerview->hasfocus = 0;
  app->decayview->hasfocus = 0;
}

/* mouse button down event handler */
void fmwapp_mousedown(void* appdata, int x, int y) {

  fmwapp* app = appdata;

  /* pageview - choose page to view */
  if (fpageview_isinside(app->pageview, x, y)) {
    fpageview_mousedown(app->pageview, x, y);
    app->mode = (fmwapp_mode)app->pageview->active;
    return;
  }

  /* tempo */
  int tx = 10;
  int ty = 10;
  int tw = strlen("tempo: 000") * 8;
  int th = 8;

  if (fnumberview_isinside(app->tempoview, x, y)) {
    fmwapp_clearfocus(app);
    fnumberview_mousedown(app->tempoview, x, y);
    app->selectedfield = fmwapp_field_tempo;
  } else if (fnumberview_isinside(app->octaveview, x, y)) {
    fmwapp_clearfocus(app);
    fnumberview_mousedown(app->octaveview, x, y);
    app->selectedfield = fmwapp_field_octave;
  } else if (fnumberview_isinside(app->layerview, x, y)) { 
    fmwapp_clearfocus(app);
    fnumberview_mousedown(app->layerview, x, y);
    app->selectedfield = fmwapp_field_layer;
  } else if (x > tx && x < tx + tw && y > ty && y< ty + th) {    

    fmwapp_clearfocus(app);
    printf("setting selected field to tempo\n");
    app->selectedfield = fmwapp_field_tempo;

  } else if (app->mode == fmwapp_mode_sequence) {

    int ix = 10+8*40;
    int iy = 18;
    int iw = 8;
    int ih = 8;
    if (x > ix && x < ix + iw && y > iy && y < iy + ih) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_instrument;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* record button */
    if (fbuttonview_isinside(app->recbutton, x, y)) {
      fbuttonview_mousedown(app->recbutton, x, y);
      app->srec = !app->srec;
    } else if (fnumberview_isinside(app->muteview, x, y)) {
      fnumberview_mousedown(app->muteview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_mute;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    } else if (fnumberview_isinside(app->curseqview, x, y)) {
      fnumberview_mousedown(app->curseqview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_curseq;
      app->muteview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    } else if (fbuttonview_isinside(app->copyseqbutton, x, y)) {
      fbuttonview_mousedown(app->copyseqbutton, x, y);
      fmwapp_copysequence(app);
      app->copyseqbutton->value = 0;
    } else {

      if (fsequenceview_isinside(app->seqview, x, y)) {
	fsequenceview_mousedown(app->seqview, x, y, 25, 60, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT - 160);
	fmwapp_clearfocus(app);
	app->selectedfield = fmwapp_field_none;
	app->tempoview->hasfocus = 0;
	app->loopview->hasfocus = 0;
	app->songloopview->hasfocus = 0;
	app->muteview->hasfocus = 0;
	app->curseqview->hasfocus = 0;
	app->projectnameview->hasfocus = 0;
	app->cutoffview->hasfocus = 0;
	app->resonanceview->hasfocus = 0;
	app->lforateview->hasfocus = 0;
	app->octaveview->hasfocus = 0;
      }
    }

  } else if (app->mode == fmwapp_mode_instrument) { /* instrument mode */

    int ix = 10+8*40;
    int iy = 18;
    int iw = 8;
    int ih = 8;
    if (x > ix && x < ix + iw && y > iy && y < iy + ih) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_instrument;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* decay */
    /*    int dx = 20;
    int dy = 50;
    int dw = strlen("decay:0.000") * 8;
    int dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      app->selectedfield = fmwapp_field_decay;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
      } */
    if (ffloatview_isinside(app->decayview, x, y)) {
      fmwapp_clearfocus(app);
      ffloatview_mousedown(app->decayview, x, y);
      app->selectedfield = fmwapp_field_decay;
    }

    /* osc level */
    int dx = 150;
    int dy = 50;
    int dw = strlen("osclevel:0.000") * 8;
    int dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_osclevel;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* sample level */
    dx = 290;
    dy = 50;
    dw = strlen("samplelevel:0.000") * 8;
    dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_samplelevel;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* sample loop */
    if (fnumberview_isinside(app->loopview, x, y)) {
      fmwapp_clearfocus(app);
      app->songloopview->hasfocus = 0;
      fnumberview_mousedown(app->loopview, x, y);
      app->selectedfield = fmwapp_field_loop;
    }

    /* attack */
    dx = 430;
    dy = 50;
    dw = strlen("attack:0.000") * 8;
    dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_attack;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* sustain */
    dx = 570;
    dy = 50;
    dw = strlen("sustain:0.000") * 8;
    dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_sustain;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* release */
    dx = 710;
    dy = 50;
    dw = strlen("release:0.000") * 8;
    dh = 8;
    if (x > dx && x < dx + dw && y > dy && y < dy + dh) {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_release;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    if (fnumberview_isinside(app->cutoffview, x, y)) {
      fnumberview_mousedown(app->cutoffview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_cutoff;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->resonanceview->hasfocus = 0;
      app->filterlfomodview->hasfocus = 0;
      app->lforateview->hasfocus = 0;
      app->filterenvmodview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    if (fnumberview_isinside(app->resonanceview, x, y)) {
      fnumberview_mousedown(app->resonanceview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_resonance;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->cutoffview->hasfocus = 0;
      app->filterlfomodview->hasfocus = 0;
      app->lforateview->hasfocus = 0;
      app->filterenvmodview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    if (fnumberview_isinside(app->filterlfomodview, x, y)) {
      fnumberview_mousedown(app->filterlfomodview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_filterlfomod;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->resonanceview->hasfocus = 0;
      app->cutoffview->hasfocus = 0;
      app->lforateview->hasfocus = 0;
      app->filterenvmodview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    if (fnumberview_isinside(app->lforateview, x, y)) {
      fnumberview_mousedown(app->lforateview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_lforate;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->cutoffview->hasfocus = 0;
      app->resonanceview->hasfocus = 0;
      app->filterlfomodview->hasfocus = 0;
      app->filterenvmodview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    if (fnumberview_isinside(app->filterenvmodview, x, y)) {
      fnumberview_mousedown(app->filterenvmodview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_filterenvmod;
      app->loopview->hasfocus = 0;
      app->songloopview->hasfocus = 0;
      app->muteview->hasfocus = 0;
      app->curseqview->hasfocus = 0;
      app->resonanceview->hasfocus = 0;
      app->filterlfomodview->hasfocus = 0;
      app->lforateview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
    }

    /* sample load */
    int slx = 10;
    int sly = 75;
    int slw = strlen("load") * 8;
    int slh = 8;
    if (x > slx && x < slx + slw && y > sly && y < sly + slh) {
      printf("sample load clicked\n");
      fmwapp_loadsample(app);
    }

    /* sample list */
    for (int i=0; i<app->samplelist->songcount; i++) {
      int sx = 10;
      int sy = 100+i*8;
      int sw = strlen(app->samplelist->songpaths[i]) *8;
      int sh = 8;
      if (x > sx && x < sx + sw && y > sy && y < sy + sh) {
	app->samplelist->currentsong = i;
      }
    }
  } else if (app->mode == fmwapp_mode_project) {

    /* project name */
    if (fstringview_isinside(app->projectnameview, x, y)) {
      fstringview_mousedown(app->projectnameview, x, y);
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_projectname;
    }

    /* project save */
    if (fbuttonview_isinside(app->saveprojectbutton, x, y)) {
      fmwapp_saveproject(app);
    }

    /* project load */
    if (fbuttonview_isinside(app->loadprojectbutton, x, y)) {
      fmwapp_loadproject(app);
    }

    /* project list */
    for (int i=0; i<app->projectlist->songcount; i++) {
      int sx = 10;
      int sy = 100+i*8;
      int sw = strlen(app->projectlist->songpaths[i]) * 8;
      int sh = 8;
      if (x > sx && x < sx + sw && y > sy && y < sy + sh) {
	app->projectlist->currentsong = i;
      }
    }
  } else if (app->mode == fmwapp_mode_song) {

    /* song loop */
    if (fnumberview_isinside(app->songloopview, x, y)) {
      fmwapp_clearfocus(app);
      app->loopview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
      fnumberview_mousedown(app->songloopview, x, y);
      app->selectedfield = fmwapp_field_songloop;
    } else {
      fmwapp_clearfocus(app);
      app->selectedfield = fmwapp_field_none;
      app->songloopview->hasfocus = 0;
      app->octaveview->hasfocus = 0;
      for (int s=0; s<FMWAPP_SONGLENGTH; s++) {
	int sx = 10;
	int sy = 100+s*8;
	int sw = 66;
	int sh = 8;
	if (x > sx && x < sx + sw && y > sy && y < sy + sh) {
	  app->cursongstep = s;
	}
      }
    }
  } else if (app->mode == fmwapp_mode_effects) {
    if (fslider_isinside(app->delayfbslider, x, y)) {
      fslider_mousedown(app->delayfbslider, x, y);
    } else if (fslider_isinside(app->delaytimeslider, x, y)) {
      fslider_mousedown(app->delaytimeslider, x, y);
    }
  } else if (app->mode == fmwapp_mode_config) {
    fmwconfigview_mousedown(app->configview, app->midiin, x, y);
  } else {
    fmwapp_clearfocus(app);
    app->selectedfield = fmwapp_field_none;
    app->tempoview->hasfocus = 0;
    app->loopview->hasfocus = 0;
    app->songloopview->hasfocus = 0;
    app->muteview->hasfocus = 0;
    app->curseqview->hasfocus = 0;
    app->projectnameview->hasfocus = 0;
    app->cutoffview->hasfocus = 0;
    app->resonanceview->hasfocus = 0;
    app->lforateview->hasfocus = 0;
    app->octaveview->hasfocus = 0;
  }


  /* track selection */
  for (int i=0; i<FMWAPP_TRACKCOUNT; i++) {
    int ssw = 100;
    int sx = 25 + i * (ssw + 21);
    int sy = 667;
    int sw = ssw;
    int sh = 75;
    if (x > sx && x < sx + sw && y > sy && y < sy + sh) {
      app->currenttrack = i;
      fsequenceview_setsequence(app->seqview, &app->sequences[app->currentsequence][app->currenttrack]);
      app->currentinstrument = app->sequences[app->currentsequence][app->currenttrack].instrument;
      return;
    } 

    /* track volume slider */
    if (fslider_isinside(app->trackvolslider[i], x, y)) {
      fslider_mousedown(app->trackvolslider[i], x, y);
      return;
    }
  }
}

void fmwapp_mouseup(void* appdata, int x, int y) {
  fmwapp* app = appdata;

  /* track volume sliders */
  for (int i=0; i<8; i++) {
    if (app->trackvolslider[i]->dragging) {
      fslider_mouseup(app->trackvolslider[i], x, y);
      return;
    }
  }

  if (app->mode == fmwapp_mode_sequence) {
    fsequenceview_mouseup(app->seqview, x, y, 25, 60, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT - 160);
  } else if (app->mode == fmwapp_mode_effects) {
    if (app->delayfbslider->dragging) {
      fslider_mouseup(app->delayfbslider, x, y);
    } else if (app->delaytimeslider->dragging) {
      fslider_mouseup(app->delaytimeslider, x, y);
    }
  }

}

void fmwapp_mousemove(void* appdata, int x, int y) {
  fmwapp* app = appdata;

  /* track volume sliders */
  for (int i=0; i<8; i++) {
    if (app->trackvolslider[i]->dragging) {
      fslider_mousemove(app->trackvolslider[i], x, y);
      app->tracklevel[i] = 1.0 - app->trackvolslider[i]->value;
      return;
    }
  }

  if (app->mode == fmwapp_mode_sequence) {
    fsequenceview_mousemove(app->seqview, x, y, 25, 60, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT - 160);
  } else if (app->mode == fmwapp_mode_effects) {
    if (app->delayfbslider->dragging) {
      fslider_mousemove(app->delayfbslider, x, y);
      app->delayfeedback = app->delayfbslider->value;
    } else if (app->delaytimeslider->dragging) {
      fslider_mousemove(app->delaytimeslider, x, y);
      app->delaytime = app->delaytimeslider->value;
    }

  }

}

void fmwapp_keypress(void* appdata, int k) {

  fmwapp* app = appdata;

  printf("key pressed: %d\n", k);

  if (app->selectedfield == fmwapp_field_projectname) {
    fstringview_keydown(app->projectnameview, k);
    return;
  }

  int note = -1;
  int gate = 0;
  switch (k) {
  case 109: /* 'm' */
    app->metro->on = ! app->metro->on;
    break;
  case 1073741906: /* up arrow */
    fmwapp_mousewheel(app, 0, 0, 1);
    break;
  case 1073741905: /* down arrow */
    fmwapp_mousewheel(app, 0, 0, -1);
    break;
  case 32: /* space bar */
    app->metro->measure = 0;
    //    app->cursongstep = 0;
    app->metro->samplecount = 0;
    if (app->mode == fmwapp_mode_song) {
      app->playsong = 1;
    }
    else app->playsong = 0;
    app->seqplaying = !app->seqplaying;
    /* turn all notes off */
    for (int i=0; i<8; i++) {
      for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {
	fmwsynth_allnotesoff(app->synth[i][l]);
      }
    }
    break;
  case 8: /* delete */
    fsequenceview_deleteselectednote(app->seqview);
    break;
  case 97:
    note = 0;
    gate = 1;
    break;
  case 119:
    note = 1;
    gate = 1;
    break;
  case 115:
    note = 2;
    gate = 1;
    break;
  case 101:
    note = 3;
    gate = 1;
  case 100:
    note = 4;
    gate = 1;
    break;
  case 102:
    note = 5;
    gate = 1;
    break;
  case 116:
    note = 6;
    gate = 1;
    break;
  case 103:
    note = 7;
    gate = 1;
    break;
  case 121:
    note = 8;
    gate = 1;
    break;
  case 104:
    note = 9;
    gate = 1;
    break;
  case 117:
    note = 10;
    gate = 1;
    break;
  case 106:
    note = 11;
    gate = 1;
    break;
  case 107:
    note = 12;
    gate = 1;
    break;
  case 111:
    note = 13;
    gate = 1;
    break;
  case 108:
    note = 14;
    gate = 1;
    break;
  case 112:
    note = 15;
    gate = 1;
    break;
  case 59:
    note = 16;
    gate = 1;
    break;
  case 91:
    note = 17;
    gate = 1;
    break;
  case 39:
    note = 18;
    gate = 1;
    break;
  default:
    break;
  }

  /* a note key was pressed */
  if (note != -1 && gate == 1) {
    if (app->mode == fmwapp_mode_sequence) {
      /* turn note on on current sequence's instrument */
      int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
      fmwsynth_noteon(app->synth[inst][app->currentlayer], 
		      note + app->octave * 12, 100);
      app->seqview->keysdown[note+app->octave*12] = 1;
    } else if (app->mode == fmwapp_mode_instrument) {
      /* turn note on on current instrument */
      fmwsynth_noteon(app->synth[app->currentinstrument][app->currentlayer], note + app->octave * 12, 100);
    }

    /* add note to sequence if it's playing and recording */
    if (!app->seqplaying || !app->srec) return;
    fsequence* seq = &app->sequences[app->currentsequence][app->currenttrack];
    seq->eventcount++;
    seq->events[seq->eventcount - 1].note = note + app->octave * 12;
    seq->events[seq->eventcount - 1].vel = 100;
    seq->events[seq->eventcount - 1].beat = app->metro->beat;
    seq->events[seq->eventcount - 1].tick = app->metro->tick;
    seq->events[seq->eventcount - 1].endbeat = -1;
    seq->events[seq->eventcount - 1].endtick = -1;
  }
}

void fmwapp_keyrelease(void* appdata, int k) {

  fmwapp* app = appdata;

  printf("key released: %d\n", k);

  int note = -1;
  switch (k) {
  case 97:
    note = 0;
    break;
  case 119:
    note = 1;
    break;
  case 115:
    note = 2;
    break;
  case 101:
    note = 3;
  case 100:
    note = 4;
    break;
  case 102:
    note = 5;
    break;
  case 116:
    note = 6;
    break;
  case 103:
    note = 7;
    break;
  case 121:
    note = 8;
    break;
  case 104:
    note = 9;
    break;
  case 117:
    note = 10;
    break;
  case 106:
    note = 11;
    break;
  case 107:
    note = 12;
    break;
  case 111:
    note = 13;
    break;
  case 108:
    note = 14;
    break;
  case 112:
    note = 15;
    break;
  case 59:
    note = 16;
    break;
  case 91:
    note = 17;
    break;
  case 39:
    note = 18;
    break;
  default:
    break;
  }
  /* note key released */
  if (note != -1) {

    /* synth note off */
    if (app->mode == fmwapp_mode_sequence) {
      int inst = app->sequences[app->currentsequence][app->currenttrack].instrument;
      fmwsynth_noteoff(app->synth[inst][app->currentlayer], 
		       note + app->octave * 12);
      app->seqview->keysdown[note+app->octave*12] = 0;
    } else if (app->mode == fmwapp_mode_instrument) {
      fmwsynth_noteoff(app->synth[app->currentinstrument][app->currentlayer], note + app->octave*12);
    }
 
    /* set note length if sequence is playing */
    if (!app->seqplaying || !app->srec) return;
    fsequence* seq = &app->sequences[app->currentsequence][app->currenttrack];
    for (int i=seq->eventcount - 1; i >=0; i--) {
      if (seq->events[i].note == note + app->octave*12 && seq->events[i].endbeat == -1) {
	seq->events[i].endbeat = app->metro->beat;
	seq->events[i].endtick = app->metro->tick;
	/* have a problem drawing if note off is after note on. fix this */
	if (seq->events[i].endbeat < seq->events[i].beat) {
	  /* set note off to last beat */
	  seq->events[i].endbeat = app->metro->timesignum - 1;
	  seq->events[i].endtick = FMWMETRO_TICKPERBEAT - 1;
	}
	printf("setting note off time: startbeat = %d, starttick = %d, endbeat = %d, endtick = %d\n",
	       seq->events[i].beat, seq->events[i].tick, seq->events[i].endbeat, seq->events[i].endtick);
      }
    }
  }
}

fmwapp* fmwapp_create(void) {

  fmwapp* app = malloc(sizeof(*app));
  app->quit = 0;
  app->update = 1;
  app->lasttick = -1;
  app->seqplaying = 0;
  app->srec = 0;
  app->currentinstrument = 0;
  app->audio = faudio_create();
  app->metro = fmwmetro_create();
  for (int i=0; i<8; i++) {
    for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {
      app->synth[i][l] = fmwsynth_create();
    }
  }

  app->delaybuffer = malloc(sizeof(float) * FAUDIO_SAMPLERATE * DELAY_MAXSECONDS);
  app->delaywritei = 0;
  app->delayreadi = 0;
  app->delaytime = 1.0;
  app->delayfeedback = 0.4;

  app->gui = fgraphics_create();
  app->font = fpixelfont_create();
  Fmwapp = app;

  app->mode = fmwapp_mode_sequence;
  app->selectedfield = fmwapp_field_count;

  app->recbutton = fbuttonview_create();
  fbuttonview_setlabel(app->recbutton, "record");
  app->recbutton->x = 300;
  app->recbutton->y = 35;

  app->tempoview = fnumberview_create();
  fnumberview_setlabel(app->tempoview, "tempo");
  app->tempoview->x = 25;
  app->tempoview->y = 35;

  app->decayview = ffloatview_create();
  ffloatview_setlabel(app->decayview, "decay");
  app->decayview->x = 25;
  app->decayview->y = 50;

  app->cutoffview = fnumberview_create();
  fnumberview_setlabel(app->cutoffview, "cutoff");
  app->cutoffview->x = 10;
  app->cutoffview->y = 60;
  app->cutoffview->value = 99;

  app->resonanceview = fnumberview_create();
  fnumberview_setlabel(app->resonanceview, "reso");
  app->resonanceview->x = 100;
  app->resonanceview->y = 60;

  app->filterlfomodview = fnumberview_create();
  fnumberview_setlabel(app->filterlfomodview, "filterlfomod");
  app->filterlfomodview->x = 190;
  app->filterlfomodview->y = 60;

  app->lforateview = fnumberview_create();
  fnumberview_setlabel(app->lforateview, "lforate");
  app->lforateview->x = 350;
  app->lforateview->y = 60;
  app->lforateview->value = 1;

  app->filterenvmodview = fnumberview_create();
  fnumberview_setlabel(app->filterenvmodview, "envmod");
  app->filterenvmodview->x = 450;
  app->filterenvmodview->y = 60;
  app->filterenvmodview->value = 99;

  app->loopview = fnumberview_create();
  fnumberview_setlabel(app->loopview, "loop");
  app->loopview->y = 100;
  app->loopview->x = 300;

  app->songloopview = fnumberview_create();
  fnumberview_setlabel(app->songloopview, "loop");
  app->songloopview->y = 100;
  app->songloopview->x = 300;

  app->muteview = fnumberview_create();
  fnumberview_setlabel(app->muteview, "mute");
  app->muteview->y = 35;
  app->muteview->x = 400;

  app->curseqview = fnumberview_create();
  fnumberview_setlabel(app->curseqview, "seq");
  app->curseqview->max = FMWAPP_SEQUENCECOUNT - 1;
  app->curseqview->y = 35;
  app->curseqview->x = 500;

  app->copyseqbutton = fbuttonview_create();
  fbuttonview_setlabel(app->copyseqbutton, "copy");
  app->copyseqbutton->x = 600;
  app->copyseqbutton->y = 35;

  app->projectbutton = fbuttonview_create();
  fbuttonview_setlabel(app->projectbutton, "project");
  app->projectbutton->y = 10;
  app->projectbutton->x = 440;

  app->songbutton = fbuttonview_create();
  fbuttonview_setlabel(app->songbutton, "song");
  app->songbutton->y = 10;
  app->songbutton->x = 540;

  app->projectnameview = fstringview_create();
  fstringview_setlabel(app->projectnameview, "name");
  app->projectnameview->x = 10;
  app->projectnameview->y = 50;

  app->saveprojectbutton = fbuttonview_create();
  fbuttonview_setlabel(app->saveprojectbutton, "save");
  app->saveprojectbutton->x = 10;
  app->saveprojectbutton->y = 58;

  app->loadprojectbutton = fbuttonview_create();
  fbuttonview_setlabel(app->loadprojectbutton, "load");
  app->loadprojectbutton->x = 10;
  app->loadprojectbutton->y = 58 + 8;

  app->octaveview = fnumberview_create();
  fnumberview_setlabel(app->octaveview, "octave");
  app->octave = 4;
  app->octaveview->value = app->octave;
  app->octaveview->y = 35;
  app->octaveview->x = 700;

  app->currentlayer = 0;

  app->waveview = fgui_waveview_create(0);
  /* set the waveview buffer */
  fgui_waveview_setbuffer(app->waveview, app->synth[app->currentinstrument][app->currentlayer]->sample, 
			  &app->synth[app->currentinstrument][app->currentlayer]->samplecount);

  /* page view */
  app->pageview = fpageview_create();
  fpageview_add(app->pageview, "sequence");
  fpageview_add(app->pageview, "instrument");
  fpageview_add(app->pageview, "song");
  fpageview_add(app->pageview, "effects");
  fpageview_add(app->pageview, "project");
  fpageview_add(app->pageview, "config");

  /* track volume sliders */
  for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
    app->trackvolslider[t] = fslider_create();
    app->trackvolslider[t]->x = 25 + t * (99 + app->trackvolslider[0]->w) + 99;
    app->trackvolslider[t]->y = 667;
  }

  for (int s=0; s<FMWAPP_SEQUENCECOUNT; s++) {
    for (int i=0; i<FMWAPP_TRACKCOUNT; i++) {
      app->sequences[s][i].eventcount = 0;
      app->sequences[s][i].instrument = i;
      app->sequences[s][i].mute = 0;
    }
  }
  app->currenttrack = 0;
  app->currentsequence = 0;

  for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
    app->tracklevel[t] = 1.0;
  }

  for (int s=0; s<FMWAPP_SONGLENGTH; s++) {
    app->song[s] = -1;
  }

  app->cursongstep = 0;
  app->playsong = 0;

  /* delay feedback slider */
  app->delayfbslider = fslider_create();
  app->delayfbslider->x = 25;
  app->delayfbslider->y = 100;

  /* delay time slider */
  app->delaytimeslider = fslider_create();
  app->delaytimeslider->x = 125;
  app->delaytimeslider->y = 100;
  fslider_setorientation(app->delaytimeslider, fslider_orientation_horizontal);

  /* delay time label */
  app->delaytimelabel = flabelview_create();
  flabelview_setlabel(app->delaytimelabel, "delaytime");
  app->delaytimelabel->x = 125;
  app->delaytimelabel->y = 90;

  /* delay feedback label */
  app->delayfblabel = flabelview_create();
  flabelview_setlabel(app->delayfblabel, "delayfb");
  app->delayfblabel->x = 25;
  app->delayfblabel->y = 90;

  /* layer control */
  app->layerview = fnumberview_create();
  fnumberview_setlabel(app->layerview, "layer");
  app->layerview->x = 400;
  app->layerview->y = 100;

  /* sample list */
  app->samplelist = fdj_songlist_create();
  fdj_songlist_setmusicdir(app->samplelist, FMWAPP_SAMPLEDIR);
  fdj_songlist_readmusicdir(app->samplelist);

  app->projectlist = fdj_songlist_create();
  fdj_songlist_setmusicdir(app->projectlist, FMWAPP_PROJECTDIR);
  fdj_songlist_readmusicdir(app->projectlist);

  app->seqview = fsequenceview_create();
  fsequenceview_setmetro(app->seqview, app->metro);
  fsequenceview_setsequence(app->seqview, &app->sequences[app->currentsequence][app->currenttrack]);

  app->midiin = fmidiin_create();
  fmidiin_setfunc(app->midiin, fmwapp_onmidiin);
  fmidiin_setfuncdata(app->midiin, app);
  fmidiin_init(app->midiin);

  faudio_setprocesscallback(app->audio, fmwapp_processaudio, app);
  faudio_init(app->audio);

  fgraphics_init(app->gui, FMWAPP_GUIWIDTH, FMWAPP_GUIHEIGHT, "FMW", FMWAPP_FULLSCREEN);
  fgraphics_setondraw(app->gui, fmwapp_draw);
  fgraphics_setfuncpdata(app->gui, app);
  fgraphics_setonmousewheel(app->gui, fmwapp_mousewheel);
  fgraphics_setonmousedown(app->gui, fmwapp_mousedown);
  fgraphics_setonmouseup(app->gui, fmwapp_mouseup);
  fgraphics_setonmousemove(app->gui, fmwapp_mousemove);
  fgraphics_setonkeypress(app->gui, fmwapp_keypress);
  fgraphics_setonkeyrelease(app->gui, fmwapp_keyrelease);

  fpixelfont_load(app->font, app->gui, "anarchistheavy.png");

  //  app->sampfiltmodslider = fslider_create();
  //  app->sampfiltmodslider->x = 400;
  //  app->sampfiltmodslider->y = 200;

  app->configview = fmwconfigview_create();
  app->configview->x = 25;
  app->configview->y = 100;

  return app;
}

void fmwapp_mainloop(fmwapp* app) {

  signal(SIGINT, fmwapp_catchsignal);

  while (!app->quit) {

    fmidiin_process(app->midiin);

    int r = fgraphics_processevents(app->gui);
    if (r) app->quit = 1;

    fgraphics_draw(app->gui);
  }
}

void fmwapp_free(fmwapp* app) {

  fmidiin_shutdown(app->midiin);
  fmidiin_free(app->midiin);

  fgraphics_shutdown(app->gui);
  fgraphics_free(app->gui);

  fmwconfigview_free(app->configview);

  fslider_free(app->delayfbslider);
  fslider_free(app->delaytimeslider);

  flabelview_free(app->delaytimelabel);
  flabelview_free(app->delayfblabel);

  fnumberview_free(app->layerview);

  fdj_songlist_free(app->samplelist);
  fdj_songlist_free(app->projectlist);

  fpixelfont_free(app->font);


  faudio_shutdown(app->audio);
  faudio_free(app->audio);

  free(app->delaybuffer);

  fsequenceview_free(app->seqview);

  for (int i=0; i<8; i++) {
    for (int l=0; l<FMWAPP_LAYERCOUNT; l++) {
      fmwsynth_free(app->synth[i][l]);
    }
  }

  fmwmetro_free(app->metro);

  fnumberview_free(app->tempoview);
  fbuttonview_free(app->loadprojectbutton);
  fbuttonview_free(app->saveprojectbutton);
  fstringview_free(app->projectnameview);
  fbuttonview_free(app->projectbutton);
  fnumberview_free(app->muteview);
  fbuttonview_free(app->copyseqbutton);
  fnumberview_free(app->curseqview);
  fnumberview_free(app->loopview);
  fnumberview_free(app->songloopview);
  fbuttonview_free(app->recbutton);

  fnumberview_free(app->cutoffview);
  fnumberview_free(app->resonanceview);
  fnumberview_free(app->filterlfomodview);
  fnumberview_free(app->lforateview);
  fnumberview_free(app->filterenvmodview);

  fnumberview_free(app->octaveview);

  fpageview_free(app->pageview);

  for (int t=0; t<FMWAPP_TRACKCOUNT; t++) {
    fslider_free(app->trackvolslider[t]);
  }

  fgui_waveview_free(app->waveview);

  //  fslider_free(app->sampfiltmodslider);

  free(app);
}

