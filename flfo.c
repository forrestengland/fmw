#include "flfo.h"
#include "faudio.h"
#include <stdlib.h>

flfo* flfo_create(void) {
  flfo* lfo = malloc(sizeof(*lfo));
  lfo->rate = flfo_init_rate;
  lfo->arate = lfo->rate;
  lfo->direction = 1;
  lfo->value = 0.0;
  return lfo;
}

void flfo_free(flfo* lfo) {
  free(lfo);
}

void flfo_setrate(flfo* lfo, float rate) {
  lfo->rate = rate;
}

float flfo_compute(flfo* lfo) {
  int samplespercycle = FAUDIO_SAMPLERATE / lfo->arate;
  int rampsamples = samplespercycle / 2;
  /* find out how much to inc/dec each sample */
  float rampinc = 1.0 / (float)rampsamples;
  lfo->value += rampinc * (float)lfo->direction;
  if (lfo->value >= 1.0 && lfo->direction == 1) {
    lfo->direction = -1;
  } else if (lfo->value <= 0.0 && lfo->direction == -1) {
    lfo->direction = 1;
  }

  lfo->arate = lfo->arate * 0.99 + lfo->rate * 0.01;

  return lfo->value;
}
