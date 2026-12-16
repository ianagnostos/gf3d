#ifndef __SFX_H__
#define __SFX_H__


//load sounds from def file
int sfx_init(const char* filename);

//play a sound once by its name
void sfx_play(const char* name);

//loop music track by name
void sfx_music_play(const char* name);

#endif