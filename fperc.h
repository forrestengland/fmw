#ifndef H_FPERC
#define H_FPERC

#include "faudio.h"

typedef enum {
  fperc_state_idle,
  fperc_state_decay,
  fperc_state_count
} fperc_state;

typedef struct fperc_s {
  fperc_state state;
  int gate;
  float value;
  float decay;
} fperc;

fperc* fperc_create(void);
void fperc_free(fperc* fp);
void fperc_setdecay(fperc* fp, float decay);
void fperc_setgate(fperc* fp, int gate);
void fperc_compute(fperc* fp);

#endif

