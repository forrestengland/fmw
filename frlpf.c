#include "frlpf.h"
#include <stdlib.h>

frlpf* frlpf_create(void) {
  frlpf* ff = malloc(sizeof(*ff));
  ff->cutoff = FRLPF_INIT_CUTOFF;
  ff->resonance = FRLPF_INIT_RESONANCE;
  ff->envmodamt = 0.0;
  ff->lfomodamt = 0.0;
  ff->lastoutput = 0.0;
  ff->momentum = 0.0;
  return ff;
}

void frlpf_free(frlpf* ff) {
  free(ff);
}

void frlpf_setcutoff(frlpf* ff, float cutoff) {
  ff->cutoff = cutoff;
}

void frlpf_setresonance(frlpf* ff, float resonance) {
  if (resonance > 1.0) resonance = 1.0;
  if (resonance < 0.0) resonance = 0.0;
  ff->resonance = resonance;
}

void frlpf_setenvmodamt(frlpf* ff, float modamt) {
  if (modamt > 1.0) modamt = 1.0;
  if (modamt < 0.0) modamt = 0.0;
  ff->envmodamt = modamt;
}

void frlpf_setlfomodamt(frlpf* ff, float modamt) {
  if (modamt > 1.0) modamt = 1.0;
  if (modamt < 0.0) modamt = 0.0;
  ff->lfomodamt = modamt;
}

float frlpf_computeonce(frlpf* ff, float input, float env, float lfo) {

  float distance = input - ff->lastoutput;
  float envmod = env * ff->envmodamt;
  float lfomod = lfo * ff->lfomodamt;
  ff->momentum += distance *
    (ff->cutoff + envmod + lfomod);
  float val = ff->lastoutput += ff->momentum + distance *
    (1.0 - ff->resonance);
  ff->lastoutput = val;
  return val;
  
}

float frlpf_compute(frlpf* ff, float input, float env,
		    float lfo) {
  float val = frlpf_computeonce(ff, input, env, lfo);
  val = frlpf_computeonce(ff, input, env, lfo);  
  return val;
}
