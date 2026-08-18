#ifndef H_FMIDIIN
#define H_FMIDIIN

#include <portmidi.h>
#include <porttime.h>
#include <pmutil.h>

typedef void (*fmidiin_func)(void*, int, int, int);

typedef struct fmidiin_s {
  int active;
  int exit_flag;
  PmStream* pm_in;
  PmTimestamp current_timestamp;
  PmQueue* in_queue;
  fmidiin_func on_midi;
  void* func_data;
  int selectedinputdeviceid;
} fmidiin;

fmidiin* fmidiin_create(void);
void fmidiin_init(fmidiin* fmi);
void fmidiin_shutdown(fmidiin* fmi);
void fmidiin_free(fmidiin* fmi);
void fmidiin_setfunc(fmidiin* fmi, fmidiin_func on_midi);
void fmidiin_setfuncdata(fmidiin* fmi, void* func_data);
void fmidiin_process(fmidiin* fmi);
int fmidiin_getdevicecount(fmidiin* fmi);
int fmidiin_getinputdevicecount(fmidiin* fmi);
const char* fmidiin_getdeviceinfo(fmidiin* fmi, int id, int* isinput);
void fmidiin_setinputdevice(fmidiin* midiin, int mindex);

#endif
