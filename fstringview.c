#include "fstringview.h"
#include <stdlib.h>
#include <string.h>

fstringview* fstringview_create() {
  fstringview* fsv = malloc(sizeof(*fsv));
  fsv->x = 0;
  fsv->y = 0;
  fsv->w = 0;
  fsv->h = 0;
  fsv->label = "";
  fsv->value[0] = '\0';
  fsv->length = 0;
  fsv->hasfocus = 0;
  return fsv;
}

void fstringview_setlabel(fstringview* fsv, char* label) {
  fsv->label = label;
  fsv->w = (strlen(label) + 1 + FSTRINGVIEW_MAXLENGTH) * 8;
  fsv->h = 8;
}

void fstringview_keydown(fstringview* fsv, int key) {
  char c = '\0';
  switch (key) {
  case 96:
    c = '`';
    break;
  case 49:
    c = '1';
    break;
  case 50:
    c = '2';
    break;
  case 51:
    c = '3';
    break;
  case 52:
    c = '4';
    break;
  case 53:
    c = '5';
    break;
  case 54:
    c = '6';
    break;
  case 55:
    c = '7';
    break;
  case 56:
    c = '8';
    break;
  case 57:
    c = '9';
    break;
  case 48:
    c = '0';
    break;
  case 45:
    c = '-';
    break;
  case 61:
    c = '=';
    break;
  case 8: /* delete */
    if (fsv->length > 0) {
      fsv->length--;
      fsv->value[fsv->length] = '\0';
    }
    break;
  case 113:
    c = 'q';
    break;
  case 119:
    c = 'w';
    break;
  case 101:
    c = 'e';
    break;
  case 114:
    c = 'r';
    break;
  case 116:
    c = 't';
    break;
  case 121:
    c = 'y';
    break;
  case 117:
    c = 'u';
    break;
  case 105:
    c = 'i';
    break;
  case 111:
    c = 'o';
    break;
  case 112:
    c = 'p';
    break;
  case 91:
    c = '[';
    break;
  case 93:
    c = ']';
    break;
  case 92:
    c = '\\';
    break;
  case 97:
    c = 'a';
    break;
  case 115:
    c = 's';
    break;
  case 100:
    c = 'd';
    break;
  case 102:
    c = 'f';
    break;
  case 103:
    c = 'g';
    break;
  case 104:
    c = 'h';
    break;
  case 106:
    c = 'j';
    break;
  case 107:
    c = 'k';
    break;
  case 108:
    c = 'l';
    break;
  case 59:
    c = ';';
    break;
  case 39:
    c = '\'';
    break;
  case 122:
    c = 'z';
    break;
  case 120:
    c = 'x';
    break;
  case 99:
    c = 'c';
    break;
  case 118:
    c = 'v';
    break;
  case 98:
    c = 'b';
    break;
  case 110:
    c = 'n';
    break;
  case 109:
    c = 'm';
    break;
  case 44:
    c = ',';
    break;
  case 46:
    c = '.';
    break;
  case 47:
    c = '/';
    break;
  default:
    break;
  }

  if (c != '\0') {
    fsv->length++;
    fsv->value[fsv->length] = '\0';
    fsv->value[fsv->length-1] = c;
  }
}

void fstringview_draw(fstringview* fsv, fgraphics* gui, fpixelfont* font) {
  if (fsv->hasfocus) fpixelfont_setcolor(font, 200, 10, 10);
  fpixelfont_print(font, gui, fsv->x, fsv->y, fsv->label);
  fpixelfont_print(font, gui, fsv->x+((strlen(fsv->label)+1)*8), fsv->y, fsv->value);
  if (fsv->hasfocus) fpixelfont_setcolor(font, 10, 10, 10);
}

int fstringview_isinside(fstringview* fsv, int x, int y) {
  if (x >= fsv->x && x <= fsv->x + fsv->w && y >= fsv->y && y <= fsv->y + fsv->h) {
    return 1;
  } else {
    return 0;
  }
}

void fstringview_mousedown(fstringview* fsv, int x, int y) {
  fsv->hasfocus = 1;
}

void fstringview_free(fstringview* fsv) {
  free(fsv);
}
