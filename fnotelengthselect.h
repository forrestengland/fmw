#ifndef H_FNOTELENGTHSELECT
#define H_FNOTELENGTHSELECT

typedef enum {
  fnotelength_whole,
  fnotelength_half,
  fnotelength_quarter,
  fnotelength_eighth,
  fnotelength_sixteenth,
  fnotelength_thirtysecond,
  fnotelength_count
} fnotelength;

typedef struct {
  fnotelength value;
} fnotelengthselect;



#endif
