#include "fadsr.h"
#include <stdlib.h>

fadsr* fadsr_create(void) {
  fadsr* fe = malloc(sizeof(*fe));
  fe->state = fadsr_state_idle;
  fe->gate = 0;
  fe->value = 0.0;
  fe->avalue = 0.0;
  fe->attack = 0.001;
  fe->decay = 0.01;
  fe->sustain = 0.5;
  fe->release = 0.1;
  return fe;
}

void fadsr_free(fadsr* fe) {
  free(fe);
}

void fadsr_setattack(fadsr* fe, float attack) {
  fe->attack = attack;
}

void fadsr_setdecay(fadsr* fe, float decay) {
  fe->decay = decay;
}

void fadsr_setsustain(fadsr* fe, float sustain) {
  fe->sustain = sustain;
}

void fadsr_setrelease(fadsr* fe, float release) {
  fe->release = release;
}

void fadsr_setgate(fadsr* fe, int gate) {
  int oldgate = fe->gate;
  fe->gate = gate;
  if (oldgate == 0 && gate == 1) {
    fe->state = fadsr_state_attack;
  } else if (oldgate == 1 && gate == 0) {
    fe->state = fadsr_state_release;
  }
}

void fadsr_compute(fadsr* fe) {

  /* compute the next value for the envelope */

  /*   during the attack phase the gate will take 
       the attack time to go from outputting 0.0 to
       outputting 1.0 linearly
       then start the decay phase taking the decay time
       setting to go from 1.0 to the sustain level setting.
       when the gate goes low it will enter the release 
       phase taking the release time to go from the
       sustain level back down to 0.0 */
  if (fe->state == fadsr_state_idle) {
    fe->value = 0.0;
  } else if (fe->state == fadsr_state_attack) {
    /* compute the envelope value at the current time
       slice for the current attack value */

    /* find out how much we need to increment the value
       when compute is called at audio rate.
       find out how many samples the attack portion
       will take based on the attack time in seconds 
       and the sample rate */
    int attacksamples = FAUDIO_SAMPLERATE * fe->attack;
    float attackinc = 1.0 / (float)attacksamples;

    /* increment the value based on the attack settings*/
    fe->value += attackinc;
    /* limit the value to a max of 1.0 */
    if (fe->value > 1.0) {
      fe->value = 1.0;
    }
    
    /* check if we have reached the end 
       of the attack phase */
    if (fe->value == 1.0) {
      fe->state = fadsr_state_decay;
    }
  } else if (fe->state == fadsr_state_decay) {
    /* compute the envelope value at the current time
       slice for the current decay value */

    /* find out how much we need to decrement the value
       when compute is called at audio rate.
       find out how many samples the decay portion
       will take based on the decay time in seconds 
       and the sample rate */
    int decaysamples = FAUDIO_SAMPLERATE * fe->decay;
    float decaydec = (1.0 - fe->sustain) /
      (float)decaysamples;

    /* decrement the value based on the decay settings*/
    fe->value -= decaydec;
    /* limit the value to minimum sustain level */
    if (fe->value < fe->sustain) {
      fe->value = fe->sustain;
    }
    
    /* check if we have reached the end 
       of the decay phase */
    if (fe->value == fe->sustain) {
      fe->state = fadsr_state_sustain;
    }
  } else if (fe->state == fadsr_state_sustain) {
    fe->value = fe->sustain;
  } else if (fe->state == fadsr_state_release) {
    /* compute the envelope value at the current time
       slice for the current release value */

    /* find out how much we need to decrement the value
       when compute is called at audio rate.
       find out how many samples the release portion
       will take based on the release time in seconds 
       and the sample rate */
    int releasesamples = FAUDIO_SAMPLERATE * fe->release;
    float releasedec = fe->value /
      (float)releasesamples;

    /* decrement the value based on the release setting */
    fe->value -= releasedec;
    /* limit the value to a max of 1.0 */
    if (fe->value < 0.0) {
      fe->value = 0.0;
    }
    
    /* check if we have reached the end 
       of the release phase */
    if (fe->value == 0.0) {
      fe->state = fadsr_state_idle;
    }
    
  }

  fe->avalue = fe->avalue * 0.99 + fe->value * 0.01;
}
