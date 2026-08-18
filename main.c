#include <stdio.h>
#include "fmwapp.h"

int main(int argc, char* argv[]) {

  fmwapp* app = fmwapp_create();

  printf("it works!\n");

  fmwapp_mainloop(app);

  fmwapp_free(app);

  return 0;
}
