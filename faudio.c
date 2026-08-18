#include "faudio.h"
#include <stdlib.h>
#include <stdio.h>

static int faudio_pacallback(const void* inputbuffer, void* outputbuffer, 
			     unsigned long framesperbuffer,
			     const PaStreamCallbackTimeInfo* timeinfo,
			     PaStreamCallbackFlags statusFlags,
			     void* userdata) {

  faudio* fa = (faudio*)userdata;
  float* out = (float*)outputbuffer;
  float* in = (float*)inputbuffer;

  if (fa->proccbk) {
    fa->proccbk(fa->proccbkdata, in, out);
  }

  return 0;
}

void faudio_checkpaerror(PaError err) {
  if (err != paNoError) {
    printf("PortAudio error: %s\n", Pa_GetErrorText(err));
    exit(1);
  }
}

faudio* faudio_create(void) {

  faudio* fa = malloc(sizeof(*fa));

  fa->stream = NULL;
  fa->proccbk = NULL;
  fa->proccbkdata = NULL;

  fa->selectedinputdeviceid = -1;

  return fa;
}

void faudio_init(faudio* fa) {

  PaError err = Pa_Initialize();
  faudio_checkpaerror(err);

  /* set up audio input */
  if (fa->selectedinputdeviceid >= 0) {
    fa->inparms.device = fa->selectedinputdeviceid;
  } else {
    fa->inparms.device = Pa_GetDefaultInputDevice();
  }
  if (fa->inparms.device == paNoDevice) {
    fprintf(stderr, "faudio error: no default input device\n");
    exit(1);
  }
  fa->inparms.channelCount = FAUDIO_INCHANNELS;
  fa->inparms.sampleFormat = FAUDIO_SAMPLETYPE;
  const PaDeviceInfo *deviceInfo = Pa_GetDeviceInfo(fa->inparms.device);
  fa->inparms.suggestedLatency = deviceInfo->defaultLowInputLatency;
  fa->inparms.hostApiSpecificStreamInfo = NULL;

  /* set up audio output */
  fa->outparms.device = Pa_GetDefaultOutputDevice();
  if (fa->outparms.device == paNoDevice) {
    fprintf(stderr, "faudio error: no default output device\n");
    exit(1);
  }
  fa->outparms.channelCount = FAUDIO_OUTCHANNELS;
  fa->outparms.sampleFormat = FAUDIO_SAMPLETYPE;
  fa->outparms.suggestedLatency = Pa_GetDeviceInfo(fa->outparms.device)->defaultLowOutputLatency;
  fa->outparms.hostApiSpecificStreamInfo = NULL;

  /* start the audio connection
     faudio_pacallback will then be called to handle audio input/output */
  err = Pa_OpenStream(&fa->stream, &fa->inparms, &fa->outparms,
		      FAUDIO_SAMPLERATE, FAUDIO_SAMPLESPERBUFFER, 
		      paClipOff, faudio_pacallback, fa);
  faudio_checkpaerror(err);
  err = Pa_StartStream(fa->stream);
  faudio_checkpaerror(err);
}

void faudio_shutdown(faudio* fa) {

  PaError err = Pa_CloseStream(fa->stream);
  fa->stream = NULL;
  faudio_checkpaerror(err);
}

void faudio_free(faudio* fa) {

  free(fa);
}

void faudio_setprocesscallback(faudio* fa, faudio_processcallback proccbk, 
			       void* proccbkdata) {
  fa->proccbk = proccbk;
  fa->proccbkdata = proccbkdata;
}

int faudio_getdevicecount(faudio* fa) {

  return Pa_GetDeviceCount();
}

int faudio_getinputdevicecount(faudio* fa) {

  int adc = Pa_GetDeviceCount();
  int aidc = 0;
  for (int aid = 0; aid < adc; aid++) {
    const PaDeviceInfo* ainfo = Pa_GetDeviceInfo(aid);
    if (ainfo->maxInputChannels > 0) aidc++;
  }

  return aidc;
}

const char* faudio_getdeviceinfo(faudio* fa, int aid, int* aisinput) {
  const PaDeviceInfo* audioinfo = Pa_GetDeviceInfo(aid);
  const char* name = audioinfo->name;
  *aisinput = audioinfo->maxInputChannels;
  return name;
}

void faudio_setinputdevice(faudio* fa, int aindex) {
  /* find out the id of the selected audio input index */
  int ac = Pa_GetDeviceCount();
  int idc = 0;
  for (int id=0; id<ac; id++) {
    const PaDeviceInfo* ainfo = Pa_GetDeviceInfo(id);
    if (ainfo->maxInputChannels > 0) {
      if (idc == aindex) {
	fa->selectedinputdeviceid = id;
	faudio_shutdown(fa);
	faudio_init(fa);
	break;
      }
      idc++;
    }
  }
}
