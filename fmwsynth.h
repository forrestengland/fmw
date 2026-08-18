#ifndef H_FMWSYNTH
#define H_FMWSYNTH

#include "fosc.h"
#include "fadsr.h"
#include "frlpf.h"
#include "flfo.h"

#define FMWSYNTH_MAXPOLYPHONY 8
#define FMWSYNTH_VBUFLEN 100

typedef enum {
  fmwsynth_polyphony_mono,
  fmwsynth_polyphony_poly,
  fmwsynth_polyphony_count
} fmwsynth_polyphony;

typedef struct {
  fosc* osc;
  fadsr* oscenv;
  frlpf* filter;
  flfo* lfo;
  float samplepos;
  int sampleplaying;
  float samplepitch;
  float value;
  int vel;
  int bend;
  int note;
  int modulation;
} fmwsynth_polyvoice;

typedef struct {

  float lastsample;

  fosc* osc;
  float osclevel;
  int oscgate;
  int audiosamplecount;
  fadsr* oscenv;
  float* sample;
  char samplepath[255];
  unsigned long samplecount;
  float samplepos;
  int sampleplaying;
  float samplelevel;
  float samplepitch;
  float value;
  float values[FMWSYNTH_VBUFLEN];
  fmwsynth_polyphony polymode;

  fmwsynth_polyvoice voices[FMWSYNTH_MAXPOLYPHONY];
  int nextvoice;

  int sampleloop;

} fmwsynth;

fmwsynth* fmwsynth_create(void);
void fmwsynth_process(fmwsynth* synth);
void fmwsynth_noteon(fmwsynth* synth, int note, int vel);
void fmwsynth_setdecay(fmwsynth* synth, float decay);
void fmwsynth_noteoff(fmwsynth* synth, int note);
void fmwsynth_setattack(fmwsynth* synth, float attack);
void fmwsynth_setsustain(fmwsynth* synth, float sustain);
void fmwsynth_setrelease(fmwsynth* synth, float release);
void fmwsynth_setcutoff(fmwsynth* synth, float cutoff);
void fmwsynth_setresonance(fmwsynth* synth, float reso);
void fmwsynth_setlforate(fmwsynth* synth, float rate);
void fmwsynth_setfilterlfomod(fmwsynth* synth, float mod);
void fmwsynth_setfilterenvmod(fmwsynth* synth, float mod);
void fmwsynth_allnotesoff(fmwsynth* synth);
void fmwsynth_setpitchbend(fmwsynth* synth, int bend);
void fmwsynth_setmodulation(fmwsynth* synth, int mod);
void fmwsynth_free(fmwsynth* synth);

#endif
