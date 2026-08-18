#include "fmwsynth.h"
#include "fmidicps.h"
#include <stdlib.h>
#include <stdio.h>

fmwsynth* fmwsynth_create(void) {

  fmwsynth* synth = malloc(sizeof(*synth));
  synth->sampleloop = 0;
  synth->lastsample = 0.0;
  synth->osc = fosc_create();
  synth->osclevel = 0.2;
  synth->oscgate = 0;
  synth->audiosamplecount = 0;
  synth->oscenv = fadsr_create();
  synth->sample = 0;
  synth->samplepath[0] = '\0';
  synth->samplecount = 0;
  synth->samplepos = 0.0;
  synth->sampleplaying = 0;
  synth->samplelevel = 0.2;
  synth->samplepitch = 1.0;
  synth->value = 0.0;
  synth->polymode = fmwsynth_polyphony_poly;
  synth->nextvoice = 0;

  for (int i=0; i<FMWSYNTH_VBUFLEN; i++) {
    synth->values[i] = 0.0;
  }

  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    synth->voices[i].osc = fosc_create();
    //    fosc_setfreq(synth->voices[i].osc, midifreqs[i+24]);
    synth->voices[i].oscenv = fadsr_create();
    synth->voices[i].samplepos = 0.0;
    synth->voices[i].sampleplaying = 0;
    synth->voices[i].value = 0.0;
    synth->voices[i].filter = frlpf_create();
    synth->voices[i].lfo = flfo_create();
    synth->voices[i].vel = 0;
    synth->voices[i].bend = 8192;
    synth->voices[i].note = 0;
    synth->voices[i].modulation = 0;
    //    synth->voices[i].samplepitch = synth->voices[i].osc->freq / midifreqs[88];
  }

  return synth;
}

void fmwsynth_noteon(fmwsynth* synth, int note, int vel) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setgate(synth->oscenv, 0);
    //    synth->note = note;
    fosc_setfreq(synth->osc, midifreqs[note]);
    fadsr_setgate(synth->oscenv, 1);
    synth->sampleplaying = 1;
    synth->samplepos = 0.0;
    synth->samplepitch = synth->osc->freq / midifreqs[88];
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    fadsr_setgate(synth->voices[synth->nextvoice].oscenv, 0);
    synth->voices[synth->nextvoice].note = note;
    //    fosc_setfreq(synth->voices[synth->nextvoice].osc, midifreqs[note]);
    //    synth->voices[synth->nextvoice].samplepitch = synth->voices[synth->nextvoice].osc->freq / midifreqs[48];
    fadsr_setgate(synth->voices[synth->nextvoice].oscenv, 1);
    synth->voices[synth->nextvoice].sampleplaying = 1;
    synth->voices[synth->nextvoice].samplepos = 0.0;
    synth->voices[synth->nextvoice].vel = vel;
    synth->nextvoice = (synth->nextvoice + 1) % FMWSYNTH_MAXPOLYPHONY;
    //    printf("setting nextvoice to %d\n", synth->nextvoice);
  }
}

void fmwsynth_noteoff(fmwsynth* synth, int note) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setgate(synth->oscenv, 0);
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    for (int i=0; i<8; i++) {
      if (synth->voices[i].note == note) {
	fadsr_setgate(synth->voices[i].oscenv, 0);
      }
    }
  }
}

void fmwsynth_allnotesoff(fmwsynth* synth) {
  fadsr_setgate(synth->oscenv, 0);
  for (int i=0; i<8; i++) {
    fadsr_setgate(synth->voices[i].oscenv, 0);
  }
}

void fmwsynth_process(fmwsynth* synth) {

  /* clear current synth value for recomputation */
  synth->value = 0.0;

  /* process all polyphonic voices */
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {

    float lfo = flfo_compute(synth->voices[i].lfo);
    float freq = 0.0;
    /* compute oscillator frequency */
    if (synth->voices[i].bend > 8192) { /* pitch bend up */
      int note = synth->voices[i].note;
      int fromfreq = midifreqs[note];
      int tofreq = midifreqs[note + 12];
      float howfar = (float)(synth->voices[i].bend - 8192) / 8192.0;
      freq = fromfreq * (1.0 - howfar) + howfar * tofreq;
      //      fosc_setfreq(synth->voices[i].osc, freq);
    } else if (synth->voices[i].bend < 8192) { /* pitch bend down */
      int note = synth->voices[i].note;
      int fromfreq = midifreqs[note];
      int tofreq = midifreqs[note - 12];
      float howfar = (float)(8192 - synth->voices[i].bend) / 8192.0;
      freq = fromfreq * (1.0 - howfar) + howfar * tofreq;
    } else {
      freq = midifreqs[synth->voices[i].note];
    }
    /* modulation */
    float modn = (float)synth->voices[i].modulation / 127.0;
    freq += modn * lfo * 100.0;
    fosc_setfreq(synth->voices[i].osc, freq);

    fosc_compute(synth->voices[i].osc, synth->audiosamplecount);
    /* compute envelope */
    fadsr_compute(synth->voices[i].oscenv);

    synth->voices[i].samplepitch = synth->voices[i].osc->freq / midifreqs[48];

    /* calculate sample value if it's loaded and playing with linear interpolation for repitching */
    float sout = 0.0;
    if (synth->voices[i].sampleplaying && synth->sample != 0) {
      unsigned long pi1 = synth->voices[i].samplepos;
      unsigned long pi2 = pi1 + 1;
      float pinterp = synth->voices[i].samplepos - pi1;

      if (pi2 < synth->samplecount) {

	float sample1 = synth->sample[pi1];
	float sample2 = synth->sample[pi2];
	float outval = sample1 * pinterp + sample2 * (1.0 - pinterp);

	sout += outval * synth->samplelevel;
	synth->voices[i].samplepos += synth->voices[i].samplepitch;
      } else if (synth->sampleloop == 1) {
	synth->voices[i].samplepos = 0.0;
      }
    }

    /* calculate pre filter voice value */
    float val = (synth->voices[i].osc->sinevalue * synth->osclevel + sout) * synth->voices[i].oscenv->value;
    /* apply filter */
    float pfval = frlpf_compute(synth->voices[i].filter, val, synth->voices[i].oscenv->value, lfo);
    //    synth->voices[i].value = pfval * ((float)synth->voices[i].vel / 127.0);
    float amp = 0.0;
    if (synth->voices[i].vel > -1) amp = synth->voices[i].vel / 127.0;
    //    float amp = 1.0;
    synth->voices[i].value = pfval * amp;
    //    synth->voices[i].value = pfval;
    synth->value += synth->voices[i].value; 
  }
    //  }
  synth->values[synth->audiosamplecount % FMWSYNTH_VBUFLEN] = synth->value;
  synth->audiosamplecount++;
}

void fmwsynth_setdecay(fmwsynth* synth, float decay) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setdecay(synth->oscenv, decay);
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
      fadsr_setdecay(synth->voices[i].oscenv, decay);
      fadsr_setdecay(synth->oscenv, decay);
    }
  }
}

void fmwsynth_setattack(fmwsynth* synth, float attack) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setattack(synth->oscenv, attack);
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
      fadsr_setattack(synth->voices[i].oscenv, attack);
      fadsr_setattack(synth->oscenv, attack);
    }
  }
}

void fmwsynth_setsustain(fmwsynth* synth, float sustain) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setsustain(synth->oscenv, sustain);
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
      fadsr_setsustain(synth->voices[i].oscenv, sustain);
      fadsr_setsustain(synth->oscenv, sustain);
    }
  }
}

void fmwsynth_setrelease(fmwsynth* synth, float release) {
  if (synth->polymode == fmwsynth_polyphony_mono) {
    fadsr_setrelease(synth->oscenv, release);
  } else if (synth->polymode == fmwsynth_polyphony_poly) {
    for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
      fadsr_setrelease(synth->voices[i].oscenv, release);
      fadsr_setrelease(synth->oscenv, release);
    }
  }
}

void fmwsynth_setcutoff(fmwsynth* synth, float cutoff) {
  printf("setting filter cutoff to %f\n", cutoff);
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    frlpf_setcutoff(synth->voices[i].filter, cutoff);
  }
}

void fmwsynth_setresonance(fmwsynth* synth, float reso) {
  printf("setting filter resonance to %f\n", reso);
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    frlpf_setresonance(synth->voices[i].filter, reso);
  }
}

void fmwsynth_setlforate(fmwsynth* synth, float rate) {
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    flfo_setrate(synth->voices[i].lfo, rate);
  }
}

void fmwsynth_setfilterlfomod(fmwsynth* synth, float mod) {
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    frlpf_setlfomodamt(synth->voices[i].filter, mod);
  }
}

void fmwsynth_setfilterenvmod(fmwsynth* synth, float mod) {
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    frlpf_setenvmodamt(synth->voices[i].filter, mod);
  }
}

void fmwsynth_setpitchbend(fmwsynth* synth, int bend) {
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    synth->voices[i].bend = bend;
  }
}

void fmwsynth_setmodulation(fmwsynth* synth, int mod) {
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    synth->voices[i].modulation = mod;
  }
}

void fmwsynth_free(fmwsynth* synth) {
  fadsr_free(synth->oscenv);
  fosc_free(synth->osc);
  for (int i=0; i<FMWSYNTH_MAXPOLYPHONY; i++) {
    fadsr_free(synth->voices[i].oscenv);
    fosc_free(synth->voices[i].osc);
    frlpf_free(synth->voices[i].filter);
    flfo_free(synth->voices[i].lfo);
  }
  free(synth);
}
