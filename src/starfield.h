#ifndef STARFIELD_H
#define STARFIELD_H

// Two planes of stars, the near one faster: Mode 2 tile maps, scrolled.
void starfield_init(void);
void starfield_warp(void);   // speed up, for the screens between the levels
void starfield_cruise(void); // slow down to play
void starfield_update(void);
void starfield_commit(void);

#endif // STARFIELD_H
