#ifndef H_FLFO
#define H_FLFO

#define flfo_init_rate 0.1

typedef struct flfo_s {
  float rate;
  int direction; /* 1 is ramp up, -1 is ramp down */
  float value;
  float arate;
} flfo;

flfo* flfo_create(void);
void flfo_free(flfo* lfo);
void flfo_setrate(flfo* lfo, float rate);
float flfo_compute(flfo* lfo);

#endif
