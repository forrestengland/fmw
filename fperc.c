#include "fperc.h"
#include <stdlib.h>

fperc* fperc_create(void) {
  fperc* fp = malloc(sizeof(*fp));
  fp->state = fperc_state_idle;
  fp->gate = 0;
  fp->value = 0.0;
  fp->decay = 0.1;
  return fp;
}

void fperc_free(fperc* fp) {
  free(fp);
}

void fperc_setdecay(fperc* fp, float decay) {
  fp->decay = decay;
}

void fperc_setgate(fperc* fp, int gate) {
  int oldgate = fp->gate;
  fp->gate = gate;
  if (oldgate == 0 && gate == 1) {
    fp->value = 1.0;
    fp->state = fperc_state_decay;
  }
}

void fperc_compute(fperc* fp) {

  /* compute the next value for the envelope */

  /* start the decay phase taking the decay time
     setting to go from 1.0 to 0.0 */
  if (fp->state == fperc_state_idle) {
    fp->value = 0.0;
  } else if (fp->state == fperc_state_decay) {
    /* compute the envelope value at the current time
       slice for the current decay value */

    /* find out how much we need to decrement the value
       when compute is called at audio rate.
       find out how many samples the decay portion
       will take based on the decay time in seconds 
       and the sample rate */
    int decaysamples = FAUDIO_SAMPLERATE * fp->decay;
    float decaydec = 1.0 / (float)decaysamples;

    /* decrement the value based on the decay settings*/
    fp->value -= decaydec;
    /* limit the value to minimum sustain level */
    if (fp->value < 0.0) {
      fp->value = 0.0;
    }
    
    /* check if we have reached the end 
       of the decay phase */
    if (fp->value == 0.0) {
      fp->state = fperc_state_idle;
    }
  }
}
