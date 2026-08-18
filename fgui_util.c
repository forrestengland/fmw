#include "fgui_util.h"

int fgui_is_inside(int x, int y, int guix, int guiy, int guiwidth, int guiheight) {

    if (x > guix && x < guix + guiwidth && y > guiy && y < guiy + guiheight) {

      return 1;

    }

    return 0;
}
