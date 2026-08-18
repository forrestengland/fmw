#ifndef H_FSEQUENCE
#define H_FSEQUENCE

#define FSEQUENCE_MAXEVENT 99

typedef struct {
  int note;
  int vel;
  int beat;
  int tick;
  //  int tlength;
  int endbeat;
  int endtick;
} fsequenceevent;

typedef struct {
  fsequenceevent events[FSEQUENCE_MAXEVENT];
  int eventcount;
  int instrument;
  int mute;
} fsequence;

#endif
