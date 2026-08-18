#ifndef H_FMWAPP
#define H_FMWAPP

#include "fmwsynth.h"
#include "fmwmetro.h"
#include "fgraphics.h"
#include "fpixelfont.h"
#include "fsequenceview.h"
#include "fdj_songlist.h"
#include "fbuttonview.h"
#include "fnumberview.h"
#include "fstringview.h"
#include "fmidiin.h"
#include "fgui_waveview.h"
#include "fpageview.h"
#include "fslider.h"
#include "flabelview.h"
#include "fmwconfigview.h"
#include "ffloatview.h"

/* window attributes */
#define FMWAPP_GUIWIDTH 1024
#define FMWAPP_GUIHEIGHT 768
//#define FMWAPP_GUIHEIGHT 600
#define FMWAPP_FULLSCREEN 0

/* data directories */
#define FMWAPP_SAMPLEDIR "./samples/"
//#define FMWAPP_SAMPLEDIR "/home/robotics/fmw.newest/samples/"
#define FMWAPP_PROJECTDIR "./projects/"

/* project structure */
#define FMWAPP_INSTRUMENTCOUNT 8
#define FMWAPP_LAYERCOUNT 1
#define FMWAPP_TRACKCOUNT 8
#define FMWAPP_SEQUENCECOUNT 64
#define FMWAPP_SONGLENGTH 32

/* background color */
#define FMWA_BG_R 230
#define FMWA_BG_G 200
#define FMWA_BG_B 200

/* ui mode / page */
typedef enum {
  fmwapp_mode_sequence,
  fmwapp_mode_instrument,
  fmwapp_mode_song,
  fmwapp_mode_effects,
  fmwapp_mode_project,
  fmwapp_mode_config,
  fmwapp_mode_count
} fmwapp_mode;

/* active field - ui input focus */
typedef enum {
  fmwapp_field_none,
  fmwapp_field_tempo,
  fmwapp_field_decay,
  fmwapp_field_osclevel,
  fmwapp_field_samplelevel,
  fmwapp_field_instrument,
  fmwapp_field_attack,
  fmwapp_field_sustain,
  fmwapp_field_release,
  fmwapp_field_loop,
  fmwapp_field_songloop,
  fmwapp_field_mute,
  fmwapp_field_curseq,
  fmwapp_field_projectname,
  fmwapp_field_cutoff,
  fmwapp_field_resonance,
  fmwapp_field_filterlfomod,
  fmwapp_field_lforate,
  fmwapp_field_filterenvmod,
  fmwapp_field_octave,
  fmwapp_field_layer,
  fmwapp_field_count
} fmwapp_field;

/* fmwapp */
typedef struct {
  
  faudio* audio;
  fgraphics* gui;
  fpixelfont* font;

  fsequenceview* seqview;
  fdj_songlist* samplelist;
  fdj_songlist* projectlist;

  fmwmetro* metro;
  fmwsynth* synth[FMWAPP_INSTRUMENTCOUNT][FMWAPP_LAYERCOUNT];

  float* delaybuffer;
  long delaywritei;
  long delayreadi;
  float delaytime;
  float delayfeedback;

  int quit;
  int update;

  fmwapp_mode mode;
  fmwapp_field selectedfield;

  int currenttrack;
  int currentsequence;
  fsequence sequences[FMWAPP_SEQUENCECOUNT][FMWAPP_TRACKCOUNT];
  int song[FMWAPP_SONGLENGTH];
  int cursongstep;
  int playsong;

  int currentinstrument;
  int lasttick;
  int seqplaying;
  fbuttonview* recbutton;
  int srec;

  int octave;

  int currentlayer;

  fnumberview* tempoview;
  fnumberview* loopview;
  fnumberview* songloopview;
  fnumberview* muteview;
  fnumberview* curseqview;
  fbuttonview* copyseqbutton;
  fbuttonview* projectbutton;
  fbuttonview* songbutton;
  fstringview* projectnameview;
  fbuttonview* saveprojectbutton;
  fbuttonview* loadprojectbutton;
  fbuttonview* metromutebutton;

  ffloatview* decayview;

  fnumberview* cutoffview;
  fnumberview* resonanceview;
  fnumberview* filterlfomodview;
  fnumberview* lforateview;
  fnumberview* filterenvmodview;

  fnumberview* octaveview;

  fgui_waveview* waveview;

  fslider* sampfiltmodslider;

  fpageview* pageview;

  fslider* trackvolslider[FMWAPP_TRACKCOUNT];

  fslider* delayfbslider;
  fslider* delaytimeslider;
  flabelview* delaytimelabel;
  flabelview* delayfblabel;

  fnumberview* layerview;

  fmwconfigview* configview;

  fmidiin* midiin;

  float tracklevel[FMWAPP_TRACKCOUNT];

} fmwapp;

fmwapp* fmwapp_create(void);
void fmwapp_mainloop(fmwapp* app);
void fmwapp_free(fmwapp* app);

#endif
