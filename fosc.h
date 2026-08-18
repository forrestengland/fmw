#ifndef H_FOSC
#define H_FOSC

typedef struct {
  float freq;
  float afreq;
  float pulsevalue;
  float pulsewidth;
  float sineindex;
  float sinevalue;
  float rampvalue;
} fosc;

fosc* fosc_create(void);
void fosc_setfreq(fosc* osc, float freq);
void fosc_setpulsewidth(fosc* osc, float pulsewidth);
void fosc_compute(fosc* osc, int sample);
void fosc_free(fosc* osc);

#endif
