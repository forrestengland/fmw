#ifndef H_FMWMETRO
#define H_FMWMETRO

#include "fperc.h"
#include "fosc.h"

#define FMWMETRO_LEVEL 0.1
#define FMWMETRO_ACCFREQ 440
#define FMWMETRO_FREQ 220
//#define FMWMETRO_TICKPERBEAT 96
#define FMWMETRO_TICKPERBEAT 24
#define FMWMETRO_INITTIMESIGNUM 8 /* default initial bar length in beats (seauence length) */

typedef struct {
  int timesignum;
  int timesigden;
  fperc* env;
  fosc* osc;
  unsigned long samplecount;
  float audiovalue;
  float tempo;
  int beat;
  int tick;
  int on;
  int measure;
  unsigned long measuresample; /* sample offset into measure */
  unsigned long beatsample; /* sample offset into beat */
  unsigned long ticksample;
  int spm; /* samples per minute */
  int spb; /* samples per beat */
  int spmeas; /* samples per measure */
  int spt; /* samples per tick */
} fmwmetro;

fmwmetro* fmwmetro_create(void);
void fmwmetro_process(fmwmetro* metro);
void fmwmetro_free(fmwmetro* metro);
void fmwmetro_settempo(fmwmetro* metro, float tempo);

#endif
