#ifndef H_FAUDIO
#define H_FAUDIO

#include "portaudio.h"

#define FAUDIO_DEBUG 1
#define FAUDIO_SAMPLERATE 48000
#define FAUDIO_SAMPLESPERBUFFER 1024
#define FAUDIO_INCHANNELS 1
#define FAUDIO_OUTCHANNELS 1
#define FAUDIO_SAMPLETYPE paFloat32

typedef void (*faudio_processcallback)(void*, float*, float*);

typedef struct faudio_s {

  PaStreamParameters inparms;
  PaStreamParameters outparms;

  PaStream *stream;

  faudio_processcallback proccbk;
  void* proccbkdata;

  int selectedinputdeviceid;

} faudio;

faudio* faudio_create(void);
void faudio_setprocesscallback(faudio* fa, faudio_processcallback proccbk, 
			       void* proccbkdata);
void faudio_init(faudio* fa);
void faudio_shutdown(faudio* fa);
void faudio_free(faudio* fa);
int faudio_getdevicecount(faudio* fa);
int faudio_getinputdevicecount(faudio* fa);
const char* faudio_getdeviceinfo(faudio* fa, int aid, int* aisinput);
void faudio_setinputdevice(faudio* fa, int aindex);

#endif
