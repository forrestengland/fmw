#ifndef H_FRLPF
#define H_FRLPF

#define FRLPF_INIT_CUTOFF 1.0
#define FRLPF_INIT_RESONANCE 0.0

typedef struct frlpf_s {
  float cutoff;
  float resonance;
  float envmodamt;
  float lfomodamt;
  float lastoutput;
  float momentum;
} frlpf;

frlpf* frlpf_create(void);
void frlpf_free(frlpf* ff);
void frlpf_setcutoff(frlpf* ff, float cutoff);
void frlpf_setresonance(frlpf* ff, float resonance);
void frlpf_setenvmodamt(frlpf* ff, float modamt);
void frlpf_setlfomodamt(frlpf* ff, float modamt);
float frlpf_compute(frlpf* ff, float input, float env,
		    float lfo);

#endif
