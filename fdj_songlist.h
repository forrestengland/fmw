#ifndef H_FDJ_SONGLIST
#define H_FDJ_SONGLIST

typedef struct fdj_songlist_s {
  const char* musicdirpath;
  int songcount;
  int currentsong;
  char** songpaths;
} fdj_songlist;

fdj_songlist* fdj_songlist_create(void);
void fdj_songlist_setmusicdir(fdj_songlist *sl, const char* musicdirpath);
void fdj_songlist_readmusicdir(fdj_songlist *sl);
void fdj_songlist_printsongfilenames(fdj_songlist *sl);
void fdj_songlist_free(fdj_songlist *sl);

#endif
