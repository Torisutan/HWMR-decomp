/* Sounds. All names are inferred. */
#ifndef SOUND_H
#define SOUND_H

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "wavread.h"

/* A sound that is loaded, or a copy of it that shares the samples. */
class Sound {
public:
    Sound(IDirectSoundBuffer *b) { status = 0; copy = false; playing = false; starting = false; loop = 0; source = 0; buffer = b; }
    ~Sound() { if (buffer) { buffer->Release(); buffer = 0; } }
    void SetRate(int rate);                 /* samples in a second */
    void SetPan(int pan);                   /* 0.01 dB, below 0 = left */
    void SetVolume(int volume);             /* 0.01 dB, 0 = loudest, as DirectSound has it */
    IDirectSoundBuffer *Buffer();
    int Start();
    void Stop() { Buffer()->Stop(); loop = 0; playing = false; }

    DWORD status;           /* of the buffer */
    bool copy;              /* 04 is deleted when it ends */
    bool playing;
    bool starting;          /* 06 begins with the next step */
    char loop;
    struct Object *source;  /* 08 where it comes from; 0 = the same everywhere */
    int volume;             /* 0c of the source */
    int heard;              /* 10 at the camera */
    IDirectSoundBuffer *buffer;     /* 14 */
};

#define MAX_PLAYING 100

class SoundPlayer {
public:
    SoundPlayer();
    ~SoundPlayer();
    HRESULT Init(HWND window);
    HRESULT Release();
    Sound *Load(char *file);
    Sound *Copy(Sound *sound);
    void StopAll();
    void Free(Sound *sound);
    void Exit();
    void Step(short most, struct Object *camera, struct Object *camera2);      /* camera2 = 0: one player */
    void Stop(Sound *sound);
    void Play(struct Object *source, Sound *sound, int volume, int rate, char loop);     /* source 0 = the same everywhere */
    void Remove(int i) { count--; for (int j = i; j < count; j++) list[j] = list[j + 1]; }

    IDirectSound *ds;
    IDirectSoundBuffer *primary;    /* 04 only while it starts */
    CWaveSoundRead wave;            /* 08 */
    bool ready;                     /* 38 */
    Sound *list[MAX_PLAYING];       /* 3c being played */
    int count;                      /* 1cc */
};

extern Sound *sounds[];
extern SoundPlayer soundPlayer;

/* Which two sounds the engine of a kind of car has. */
typedef struct {
    short low;
    short high;
} EngineSounds;

extern short pushSounds[7];
extern EngineSounds engineSounds[7];

#endif
