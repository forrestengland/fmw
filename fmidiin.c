#include "fmidiin.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

#define IN_QUEUE_SIZE 1024

fmidiin* gfmidiin = 0;

PmTimestamp midithru_time_proc(void* info) {
  assert(gfmidiin);
  return gfmidiin->current_timestamp;
}

void process_midi(PtTimestamp timestamp, void* userData) {

  PmError result;
  PmEvent buffer;

  assert(gfmidiin);

  gfmidiin->current_timestamp++;

  if (!gfmidiin->active) {
    gfmidiin->exit_flag = 1;
    return;
  }

  do {
    result = Pm_Poll(gfmidiin->pm_in);
    if (result) {
      //      int status, data1, data2;
      PmError rslt = Pm_Read(gfmidiin->pm_in, &buffer, 1);
      if (rslt == pmBufferOverflow) {
	continue;
      }
      assert(rslt == 1);

      //      status = Pm_MessageStatus(buffer.message);
      //      data1 = Pm_MessageData1(buffer.message);
      ///
      //data2 = Pm_MessageData2(buffer.message);

      //      printf("got midi message, status = 0x%02x, data1 = 0x%02x, data2 = 0x%02x\n", 
      //	     status, data1, data2);
      /*      if (gfmidiin->on_midi) {
	gfmidiin->on_midi(gfmidiin->func_data, status, data1, data2);
	} */

      Pm_Enqueue(gfmidiin->in_queue, &buffer);
    }
  } while (result);
}

fmidiin* fmidiin_create(void) {
  fmidiin* fmi = malloc(sizeof(*fmi));
  fmi->active = 0;
  fmi->exit_flag = 0;
  fmi->pm_in = 0;
  fmi->in_queue = 0;
  fmi->current_timestamp = 0;
  fmi->on_midi = 0;
  fmi->func_data = 0;
  gfmidiin = fmi;
  fmi->selectedinputdeviceid = -1;
  return fmi;
}

void fmidiin_init(fmidiin* fmi) {

  const PmDeviceInfo* info;
  int id;

  fmi->in_queue = Pm_QueueCreate(IN_QUEUE_SIZE, sizeof(PmEvent));
  assert(fmi->in_queue != NULL);

  Pt_Start(1, &process_midi, 0);

  Pm_Initialize();

  if (fmi->selectedinputdeviceid == -1) {
    id = Pm_GetDefaultInputDeviceID();
  } else {
    id = fmi->selectedinputdeviceid;
  }
  info = Pm_GetDeviceInfo(id);
  if (info == NULL) {
    printf("could not open default input device %d\n", id);
    return;
    //    exit(-1);
  }
  printf("opening input device %s %s\n", info->interf, info->name);
  Pm_OpenInput(&fmi->pm_in, id, NULL, 0, &midithru_time_proc, NULL);

  gfmidiin->active = 1;
}

void fmidiin_shutdown(fmidiin* fmi) {

  fmi->exit_flag = 0;
  fmi->active = 0;
  while (!fmi->exit_flag) {
    ;
  }
  Pt_Stop();
  Pm_QueueDestroy(fmi->in_queue);
  Pm_Close(fmi->pm_in);

  Pm_Terminate();
}

void fmidiin_free(fmidiin* fmi) {
  free(fmi);
  gfmidiin = 0;
}

void fmidiin_setfunc(fmidiin* fmi, fmidiin_func on_midi) {
  fmi->on_midi = on_midi;
}

void fmidiin_setfuncdata(fmidiin* fmi, void* func_data) {
  fmi->func_data = func_data;
}

void fmidiin_process(fmidiin* fmi) {

  PmEvent buffer;
  int status, data1, data2;
  while (Pm_Dequeue(fmi->in_queue, &buffer)) {
    if (fmi->on_midi) {
      status = Pm_MessageStatus(buffer.message);
      data1 = Pm_MessageData1(buffer.message);
      data2 = Pm_MessageData2(buffer.message);
      fmi->on_midi(gfmidiin->func_data, status, data1, data2);
    }
  }
}

int fmidiin_getdevicecount(fmidiin* fmi) {

  int dc = Pm_CountDevices();
  //  printf("%d midi devices found\n", dc);

  /*  for (int id = 0; id < dc; id++) {
    const PmDeviceInfo* midiinfo = Pm_GetDeviceInfo(id);
    printf("device %d name %s input %d\n", id, midiinfo->name, midiinfo->input);
    } */

  return dc;
}

int fmidiin_getinputdevicecount(fmidiin* fmi) {

  int dc = Pm_CountDevices();
  int idc = 0;
  for (int id = 0; id < dc; id++) {
    const PmDeviceInfo* midiinfo = Pm_GetDeviceInfo(id);
    if (midiinfo->input) idc++;
  }

  return idc;
}

const char* fmidiin_getdeviceinfo(fmidiin* fmi, int id, int* isinput) {
  const PmDeviceInfo* midiinfo = Pm_GetDeviceInfo(id);
  const char* name = midiinfo->name;
  *isinput = midiinfo->input;
  return name;
}

void fmidiin_setinputdevice(fmidiin* midiin, int mindex) {
  /* find out the id of the selected midi input index */
  int dc = Pm_CountDevices();
  int idc = 0;
  for (int id=0; id<dc; id++) {
    const PmDeviceInfo* midiinfo = Pm_GetDeviceInfo(id);
    if (midiinfo->input) {
      if (idc == mindex) {
	midiin->selectedinputdeviceid = id;
	fmidiin_shutdown(midiin);
	fmidiin_init(midiin);
	break;
      }
      idc++;
    }
  }
}
