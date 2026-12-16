#include "simple_logger.h"
#include "simple_json.h"

#include "gfc_config.h"
#include "gfc_audio.h"

#include "sfx.h"

#define MAX_SFX 16
#define MAX_MUSIC 4

typedef struct
{
    GFC_TextLine name;
    GFC_Sound* sound;        
}Sound;

typedef struct
{
    GFC_TextLine name;
    Mix_Music* music;         //NULL if the file failed to load
}Music;

static Sound sounds[MAX_SFX];
static int soundCount = 0;

static Music music[MAX_MUSIC];
static int musicCount = 0;
static GFC_TextLine currentMusic = { 0 };

static GFC_Sound* sfx_find(const char* name);

int sfx_init(const char* filename)
{
    SJson* json;
    SJson* sound_list;
    SJson* sound;
    GFC_TextLine file;
    float volume;
    int i, count;

    if (!filename) return 0;
    json = sj_load(filename);
    if (!json)
    {
        slog("failed to load %s", filename);
        return 0;
    }

    sound_list = sj_object_get_value(json, "sounds");
    if (!sound_list)
    {
        slog("%s has no sounds array", filename);
        sj_free(json);
        return 0;
    }

    count = sj_array_get_count(sound_list);
    if (count > MAX_SFX)
    {
        sj_free(json);
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        sound = sj_array_get_nth(sound_list, i);
        if (!sound)
        {
            slog("entry %i is not valid json", i);
            sj_free(json);
            return 0;
        }
        if (!sj_object_line_value(sound, "name", sounds[i].name))
        {
            slog("entry %i has no name", i);
            sj_free(json);
            return 0;
        }
        if (!sj_object_line_value(sound, "file", file))
        {
            slog("'%s' has no file", sounds[i].name);
            sj_free(json);
            return 0;
        }

        volume = 1.0f;
        sj_object_get_value_as_float(sound, "volume", &volume);

        sounds[i].sound = gfc_sound_load(file, volume, -1);
        if (!sounds[i].sound)
            slog("could not load '%s' from %s", sounds[i].name, file);
    }
    soundCount = count;

    sound_list = sj_object_get_value(json, "music");
    if (!sound_list)
    {
        slog("%s has no music array", filename);
        sj_free(json);
        return 0;
    }

    count = sj_array_get_count(sound_list);
    if (count > MAX_MUSIC)
    {
        slog("%s has %i music tracks, room for %i", filename, count, MAX_MUSIC);
        sj_free(json);
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        sound = sj_array_get_nth(sound_list, i);
        if (!sound)
        {
            slog("music entry %i is not valid json", i);
            sj_free(json);
            return 0;
        }
        if (!sj_object_line_value(sound, "name", music[i].name))
        {
            slog("music entry %i has no name", i);
            sj_free(json);
            return 0;
        }
        if (!sj_object_line_value(sound, "file", file))
        {
            slog("music '%s' has no file", music[i].name);
            sj_free(json);
            return 0;
        }

        music[i].music = gfc_sound_load_music(file);
        if (!music[i].music)
            slog("could not load music '%s' from %s, it will be silent", music[i].name, file);
    }
    musicCount = count;

    sj_free(json);
    slog("loaded %i sounds and %i music tracks", soundCount, musicCount);
    return 1;
}

void sfx_play(const char* name)
{
    GFC_Sound* sound = sfx_find(name);
    if (!sound) return;
    gfc_sound_play(sound, 0, 1.0f, -1);
}

void sfx_music_play(const char* name)
{
    if (!name) return;
    if (gfc_line_cmp(currentMusic, name) == 0) return;     //already on this track, dont restart it
    gfc_line_cpy(currentMusic, name);

    for (int i = 0; i < musicCount; i++)
    {
        if (gfc_line_cmp(music[i].name, name) != 0) continue;
        if (!music[i].music)
        {
            Mix_HaltMusic();
            return;
        }
        Mix_PlayMusic(music[i].music, -1);
        return;
    }
    slog("no music named %s", name);
    Mix_HaltMusic();
}

static GFC_Sound* sfx_find(const char* name)
{
    int i;
    if (!name) return NULL;
    for (i = 0; i < soundCount; i++)
    {
        if (gfc_line_cmp(sounds[i].name, name) == 0) 
            return sounds[i].sound;
    }
    return NULL;
}