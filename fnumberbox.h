#ifndef H_FNUMBERBOX
#define H_FNUMBERBOX

typedef struct {
  int value;
} fnumberbox;

fnumberbox* fnumberbox_create();
void fnumberbox_free(fnumberbox* fnb);

#endif
