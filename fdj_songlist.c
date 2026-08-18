#include "fdj_songlist.h"
#include <stdlib.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

// #define NAME_MAX 4096
#ifndef NAME_MAX
#define NAME_MAX 1016
#endif

fdj_songlist* fdj_songlist_create(void) {
  fdj_songlist* sl = malloc(sizeof(*sl));
  sl->musicdirpath = "";
  sl->songcount = 0;
  sl->currentsong = 0;
  sl->songpaths = NULL;
  return sl;
}

void fdj_songlist_setmusicdir(fdj_songlist *sl, const char* musicdirpath) {
  sl->musicdirpath = musicdirpath;
}

static int fdj_songlist_sort(const void* p1, const void* p2) {
  return strcmp(*(const char **)p1, *(const char **)p2);
}

void fdj_songlist_readmusicdir(fdj_songlist *sl) {

  struct dirent *entry;
  DIR* dp;

  for (int i=0; i<sl->songcount; i++) {
    free(sl->songpaths[i]);
  }
  if (sl->songcount > 0) {
    free(sl->songpaths);
    sl->songcount = 0;
  }

  /* find out how many entries the directory contains so we can allocate memory for the
     song file names */
  dp = opendir(sl->musicdirpath);
  if (dp == NULL) {
    perror("opendir");
    return;
  }

  while ((entry = readdir(dp))) {
    /* ignore "." and ".." */
    if (strncmp(".", entry->d_name, NAME_MAX) == 0 || 
	strncmp("..", entry->d_name, NAME_MAX) == 0) {
      continue;
    }
    sl->songcount++;
  }

  /* now we have the number of songs in the directory, we can allocate memory for their file names */
  /* allocate the array */
  sl->songpaths = malloc(sizeof(const char*) * sl->songcount);
  /* rewind the directory so we can copy the song file names */
  rewinddir(dp);

  /* step through the directory entries again */
  int i=0;
  while ((entry = readdir(dp))) {
    /* ignore "." and ".." (again) */
    if (strncmp(".", entry->d_name, NAME_MAX) == 0 ||
	strncmp("..", entry->d_name, NAME_MAX) == 0) {
      continue;
    }
    sl->songpaths[i] = malloc(sizeof(char) * NAME_MAX);
    strncpy(sl->songpaths[i], entry->d_name, NAME_MAX);
    i++;
  }

  closedir(dp);

  /* sort the list */
  qsort(sl->songpaths, i, sizeof(char *), fdj_songlist_sort);
}

void fdj_songlist_printsongfilenames(fdj_songlist *sl) {
  for (int i=0; i<sl->songcount; i++) {
    printf("%s\n", sl->songpaths[i]);
  }
}

void fdj_songlist_free(fdj_songlist *sl) {
  if (sl->songpaths) {
    /* free the song filename strings */
    for (int i=0; i<sl->songcount; i++) {
      free(sl->songpaths[i]);
      sl->songpaths[i] = NULL;
    }
    /* free the array of pointers to the song filename strings */
    free(sl->songpaths);
  }
  free(sl);
}
