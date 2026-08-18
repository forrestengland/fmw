#include "fmwmetro.h"
#include <stdlib.h>
#include <stdio.h>

fmwmetro* fmwmetro_create(void) {
  fmwmetro* metro = malloc(sizeof(*metro));
  metro->timesignum = FMWMETRO_INITTIMESIGNUM;
  metro->timesigden = 4;
  metro->env = fperc_create();
  metro->osc = fosc_create();
  metro->samplecount = 0;
  metro->audiovalue = 0.0;
  metro->beat = 0;
  metro->tick = 0;
  metro->on = 0;
  metro->measure = 0;
  metro->spm = FAUDIO_SAMPLERATE * 60;
  metro->spb = 0;
  metro->spmeas = 0;
  metro->measuresample = 0;
  metro->beatsample = 0;
  metro->spt = 0;
  metro->ticksample = 0;
  fmwmetro_settempo(metro, 80.0);
  return metro;
}

void fmwmetro_settempo(fmwmetro* metro, float tempo) {
  metro->tempo = tempo;
  metro->spb = metro->spm / metro->tempo;
  if (metro->timesigden == 8) metro->spb /= 2;
  metro->spmeas = metro->spb * metro->timesignum;
  metro->spt = metro->spb / FMWMETRO_TICKPERBEAT;
}

/* metronome audio process */
void fmwmetro_process(fmwmetro* metro) {

  /* set the osc freq for the audible metronome based on the current beat */
  if (metro->beat == 0) fosc_setfreq(metro->osc, FMWMETRO_ACCFREQ);
  else fosc_setfreq(metro->osc, FMWMETRO_FREQ);

  /* set the gate on the envelope based on the sample offset into the beat*/
  if (metro->beatsample < metro->spb / 2) fperc_setgate(metro->env, 1);
  else fperc_setgate(metro->env, 0);

  /* calculate the audio metronome */
  fosc_compute(metro->osc, metro->samplecount);
  fperc_compute(metro->env);

  /* set the output whether the metronome is muted or not */
  if (metro->on)
    metro->audiovalue = metro->osc->rampvalue * metro->env->value * FMWMETRO_LEVEL;
  else
    metro->audiovalue = 0.0;

  /* increment the sample count */
  metro->samplecount++;

  metro->ticksample++;

  if (metro->ticksample >= metro->spt) {
    metro->ticksample = 0;
    int tick = metro->tick + 1;

    if (tick >= FMWMETRO_TICKPERBEAT) {

      tick = 0;
      metro->beatsample = 0;
      metro->beat++;

      if (metro->beat >= metro->timesignum) {

	metro->measure++;
	metro->measuresample = 0;
	metro->beat = 0;
      }
      
    }
    metro->tick = tick;
  }  

  /* increment the measure sample counter */
  metro->measuresample++;
  /* check if the measure sample is greater than samples per measure*/
  //  if (metro->measuresample >= metro->spmeas) {
  //    metro->measure++; /* increment the measure */
  //    metro->measuresample = 0;
  //  }

  metro->beatsample++;
  //  if (metro->beatsample >= metro->spb) {
    /* increment the beat but keep it in the time signature range */
  //    metro->beat = (metro->beat + 1) % metro->timesignum;
  //    metro->beatsample = 0;
  //  }
}

void fmwmetro_free(fmwmetro* metro) {
  fosc_free(metro->osc);
  fperc_free(metro->env);
  free(metro);
}
