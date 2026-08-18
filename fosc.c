#include "fosc.h"
#include "faudio.h"
#include <stdlib.h>
#include <math.h>

#define F_PI 3.14159265

fosc* fosc_create(void) {
  fosc* osc = malloc(sizeof(*osc));
  osc->freq = 440.0;
  osc->pulsevalue = 0.0;
  osc->pulsewidth = 0.5;
  osc->sineindex = 0.0;
  osc->sinevalue = 0.0;
  osc->rampvalue = 0.0;
  return osc;
}

void fosc_setfreq(fosc* osc, float freq) {
  osc->freq = freq;
}

void fosc_setpulsewidth(fosc* osc, float pulsewidth) {
  osc->pulsewidth = pulsewidth;
}

void fosc_compute(fosc* osc, int sample) {

  int samplespercycle = FAUDIO_SAMPLERATE / osc->freq;
  int phase = sample % samplespercycle;

  if (phase >= samplespercycle * osc->pulsewidth) {
    osc->pulsevalue = 1.0;
  } else {
    osc->pulsevalue = -1.0;
  }

  int rampsamples = (float)samplespercycle * osc->pulsewidth;
  if (osc->pulsevalue < 0) {
    rampsamples = samplespercycle - rampsamples;
  }
  float rampinc = 1.0 / (float)rampsamples;
  osc->rampvalue += rampinc * (float)osc->pulsevalue;

  float inc = osc->afreq / (float)FAUDIO_SAMPLERATE;
  osc->sinevalue = (float)sin(osc->sineindex * 2.0 * F_PI);
  osc->sineindex += inc;
  if (osc->sineindex > 1.0f) osc->sineindex -= 1.0f;

  //  osc->afreq = osc->afreq * 0.99999 + osc->freq * 0.00001;
  osc->afreq = osc->freq;
}

void fosc_free(fosc* osc) {
  free(osc);
}
