#ifndef H_FADSR
#define H_FADSR

#include "faudio.h"

typedef enum {
  fadsr_state_idle,
  fadsr_state_attack,
  fadsr_state_decay,
  fadsr_state_sustain,
  fadsr_state_release,
  fadsr_state_count
} fadsr_state;

typedef struct fadsr_s {
  fadsr_state state;
  int gate;
  float value;
  float avalue;
  float attack;
  float decay;
  float sustain;
  float release;
} fadsr;

fadsr* fadsr_create(void);
void fadsr_free(fadsr* fe);
void fadsr_setattack(fadsr* fe, float attack);
void fadsr_setdecay(fadsr* fe, float decay);
void fadsr_setsustain(fadsr* fe, float sustain);
void fadsr_setrelease(fadsr* fe, float release);
void fadsr_setgate(fadsr* fe, int gate);
void fadsr_compute(fadsr* fe);

#endif

