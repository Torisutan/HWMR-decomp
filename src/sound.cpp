/* Sounds with DirectSound; louder and more to one side according to the place of the source. All names are inferred. */
#include <math.h>
#include <string.h>
#include "sound.h"
extern "C" {
#include "object.h"
}

#define SILENT -10000

/* For each kind of car: the sound when an extra push starts, and the two of the engine. */
// GLOBAL: HOTWHEELS 0x004677d8
short pushSounds[7] = {25, 28, 31, 34, 37, 40, 43};
// GLOBAL: HOTWHEELS 0x004677e8
EngineSounds engineSounds[7] = {
    {23, 24}, {26, 27}, {29, 30}, {32, 33}, {35, 36}, {38, 39}, {41, 42},
};
// GLOBAL: HOTWHEELS 0x004736f8
SoundPlayer soundPlayer;
// GLOBAL: HOTWHEELS 0x00473568
Sound *sounds[100];

// FUNCTION: HOTWHEELS 0x0044efd0
HRESULT SoundPlayer::Init(HWND window)
{
    HRESULT hr;
    DSBUFFERDESC desc;
    WAVEFORMATEX format;

    ds = NULL;
    primary = NULL;
    if (FAILED(hr = DirectSoundCreate(NULL, &ds, NULL)))
        return hr;
    if (FAILED(hr = ds->SetCooperativeLevel(window, DSSCL_EXCLUSIVE)))
        return hr;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
    desc.dwBufferBytes = 0;
    desc.lpwfxFormat = NULL;
    if (FAILED(hr = ds->CreateSoundBuffer(&desc, &primary, NULL)))
        return hr;
    ZeroMemory(&format, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 22050;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.wBitsPerSample / 8 * format.nChannels;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    if (FAILED(hr = primary->SetFormat(&format)))
        return hr;
    if (primary) {
        primary->Release();
        primary = NULL;
    }
    count = 0;
    ready = true;
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044f0d0
HRESULT SoundPlayer::Release()
{
    if (ds) {
        ds->Release();
        ds = NULL;
    }
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044f0f0
Sound *SoundPlayer::Load(char *file)
{
    IDirectSoundBuffer *buffer;
    DSBUFFERDESC desc;
    BYTE *data;
    UINT size, sizeRead;
    void *to, *to2;
    DWORD length, length2;

    if (!ready)
        return NULL;
    if (FAILED(wave.Open(file)))
        return NULL;
    wave.Reset();
    size = wave.m_ckIn.cksize;
    data = new BYTE[size];
    if (data == NULL) {
        wave.Close();
        return NULL;
    }
    if (FAILED(wave.Read(size, data, &sizeRead))) {
        wave.Close();
        return NULL;
    }
    wave.Close();
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
    desc.dwBufferBytes = sizeRead;
    desc.lpwfxFormat = wave.m_pwfx;
    if (FAILED(ds->CreateSoundBuffer(&desc, &buffer, NULL)))
        return NULL;
    to = NULL;
    to2 = NULL;
    if (FAILED(buffer->Lock(0, desc.dwBufferBytes, &to, &length, &to2, &length2, 0))) {
        buffer->Release();
        return NULL;
    }
    memcpy(to, data, desc.dwBufferBytes);
    buffer->Unlock(to, desc.dwBufferBytes, NULL, 0);
    to = NULL;
    delete data;
    return new Sound(buffer);
}

/* The same samples once more, to play them twice at a time. */
// FUNCTION: HOTWHEELS 0x0044f260
Sound *SoundPlayer::Copy(Sound *sound)
{
    IDirectSoundBuffer *buffer;

    if (ready && SUCCEEDED(ds->DuplicateSoundBuffer(sound->Buffer(), &buffer)))
        return new Sound(buffer);
    return NULL;
}

// FUNCTION: HOTWHEELS 0x0044f2d0
void SoundPlayer::StopAll()
{
    int i;

    if (ready) {
        for (i = 0; i < count; i++) {
            if (list[i]) {
                if (list[i]->copy == true)
                    Free(list[i]);
                Remove(i);
            }
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044f390
void SoundPlayer::Free(Sound *sound)
{
    if (ready) {
        sound->Stop();
        delete sound;
    }
}

// FUNCTION: HOTWHEELS 0x0044f3e0
void SoundPlayer::Exit()
{
    if (ready)
        count = 0;
}

/* Take out what has ended, work out how loud the rest is, and start what is new; if there are too many, stop the most quiet. */
// FUNCTION: HOTWHEELS 0x0044f400
void SoundPlayer::Step(short most, Object *camera, Object *camera2)
{
    short views[2][3][3];
    int i, j, x, x2, volume, volume2, pan;
    Vec3 d;                 /* from the camera to the source */
    int px, y, z;           /* the same, seen by the camera */
    short silent;
    Sound *sound;

    if (!ready)
        return;
    for (i = 0; i < count; i++) {
        if (list[i]) {
            list[i]->Buffer()->GetStatus(&list[i]->status);
            if (!(list[i]->status & DSBSTATUS_PLAYING) && !list[i]->starting && !list[i]->loop) {
                if (list[i]->copy == true)
                    Free(list[i]);
                Remove(i);
            }
        }
    }
    if (camera) {
        views[0][0][0] = camera->coord->rot.m[0][0];
        views[0][0][1] = camera->coord->rot.m[1][0];
        views[0][0][2] = camera->coord->rot.m[2][0];
        views[0][1][0] = camera->coord->rot.m[0][1];
        views[0][1][1] = camera->coord->rot.m[1][1];
        views[0][1][2] = camera->coord->rot.m[2][1];
        views[0][2][0] = camera->coord->rot.m[0][2];
        views[0][2][1] = camera->coord->rot.m[1][2];
        views[0][2][2] = camera->coord->rot.m[2][2];
    }
    if (camera2) {
        views[1][0][0] = camera2->coord->rot.m[0][0];
        views[1][0][1] = camera2->coord->rot.m[1][0];
        views[1][0][2] = camera2->coord->rot.m[2][0];
        views[1][1][0] = camera2->coord->rot.m[0][1];
        views[1][1][1] = camera2->coord->rot.m[1][1];
        views[1][1][2] = camera2->coord->rot.m[2][1];
        views[1][2][0] = camera2->coord->rot.m[0][2];
        views[1][2][1] = camera2->coord->rot.m[1][2];
        views[1][2][2] = camera2->coord->rot.m[2][2];
    }
    if (camera || camera2) {
        for (i = 0; i < count; i++) {
            sound = list[i];
            if (!sound || !sound->source)
                continue;
            volume = SILENT;
            volume2 = SILENT;
            x = 0;
            x2 = 0;
            if (camera) {
                d.vx = sound->source->coord->pos.vx - camera->coord->pos.vx;
                d.vy = sound->source->coord->pos.vy - camera->coord->pos.vy;
                d.vz = sound->source->coord->pos.vz - camera->coord->pos.vz;
                px = (views[0][0][0] * d.vx + views[0][0][1] * d.vy + views[0][0][2] * d.vz) >> 14;
                y = (views[0][1][0] * d.vx + views[0][1][1] * d.vy + views[0][1][2] * d.vz) >> 14;
                z = (views[0][2][0] * d.vx + views[0][2][1] * d.vy + views[0][2][2] * d.vz) >> 14;
                volume = (int)sqrt(z * z + y * y + px * px);
                if (volume > 0)
                    volume = -volume;
                if (volume < SILENT)
                    volume = SILENT;
                x = px;
            }
            if (camera2) {
                d.vx = sound->source->coord->pos.vx - camera2->coord->pos.vx;
                d.vy = sound->source->coord->pos.vy - camera2->coord->pos.vy;
                d.vz = sound->source->coord->pos.vz - camera2->coord->pos.vz;
                px = (views[1][0][0] * d.vx + views[1][0][1] * d.vy + views[1][0][2] * d.vz) >> 14;
                y = (views[1][1][0] * d.vx + views[1][1][1] * d.vy + views[1][1][2] * d.vz) >> 14;
                z = (views[1][2][0] * d.vx + views[1][2][1] * d.vy + views[1][2][2] * d.vz) >> 14;
                volume2 = (int)sqrt(z * z + y * y + px * px);
                if (volume2 > 0)
                    volume2 = -volume2;
                if (volume2 < SILENT)
                    volume2 = SILENT;
                x2 = px;
            }
            if (volume > volume2)
                sound->heard = sound->volume / 2 + volume;
            else
                sound->heard = sound->volume / 2 + volume2;
            if (list[i]->heard < SILENT)
                list[i]->heard = SILENT;
            if (list[i]->heard > 0)
                list[i]->heard = 0;
            list[i]->Buffer()->SetVolume(list[i]->heard);
            volume += 10000;
            volume2 += 10000;
            if (volume + volume2 > 0) {
                pan = x2 * volume2 / (volume + volume2) + x * volume / (volume + volume2);
                if (pan < -10000)
                    pan = -10000;
                else if (pan > 10000)
                    pan = 10000;
                list[i]->Buffer()->SetPan(pan);
            }
        }
    }
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (list[i]->heard > list[j]->heard) {
                sound = list[i];
                list[i] = list[j];
                list[j] = sound;
            }
        }
    }
    silent = count - most;
    if (silent < 0)
        silent = 0;
    for (i = 0; i < silent; i++) {
        list[i]->Buffer()->Stop();
        if (!list[i]->loop)
            list[i]->playing = false;
    }
    for (i = silent; i < count; i++) {
        if (list[i]->loop == 1 || list[i]->starting == true) {
            list[i]->starting = false;
            list[i]->Start();
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044f990
void SoundPlayer::Stop(Sound *sound)
{
    if (ready)
        sound->Stop();
}

// FUNCTION: HOTWHEELS 0x0044f9d0
extern "C" void soundPlay(Object *source, int number, int volume, int rate, int loop)
{
    soundPlayer.Play(source, sounds[number], volume, rate, loop);
}

// FUNCTION: HOTWHEELS 0x0044fa00
void SoundPlayer::Play(Object *source, Sound *sound, int volume, int rate, char loop)
{
    if (ready && sound && count < MAX_PLAYING) {
        if (sound->playing == true) {
            if (loop == 1)
                return;
            sound = Copy(sound);
            sound->copy = true;
        }
        list[count] = sound;
        count++;
        sound->starting = true;
        sound->playing = true;
        sound->loop = loop;
        sound->source = source;
        sound->Buffer()->SetCurrentPosition(0);
        sound->Buffer()->SetFrequency(rate);
        sound->SetVolume(volume);
        sound->SetPan(0);
    }
}

// FUNCTION: HOTWHEELS 0x0044fb30
void Sound::SetRate(int rate)
{
    if (soundPlayer.ready && buffer)
        buffer->SetFrequency(rate);
}

// FUNCTION: HOTWHEELS 0x0044fb50
void Sound::SetPan(int pan)
{
    if (soundPlayer.ready && buffer)
        buffer->SetPan(pan);
}

/* Without a source it is set at once and 3 dB lower, else with the next step. */
// FUNCTION: HOTWHEELS 0x0044fb70
void Sound::SetVolume(int volume)
{
    if (soundPlayer.ready && buffer) {
        if (!source) {
            volume -= 300;
            if (volume > 0)
                volume = 0;
            else if (volume < SILENT)
                volume = SILENT;
            buffer->SetVolume(volume);
            heard = volume;
        } else {
            if (volume > 0)
                volume = 0;
            else if (volume < SILENT)
                volume = SILENT;
            this->volume = volume;
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044fbf0
IDirectSoundBuffer *Sound::Buffer()
{
    if (!soundPlayer.ready)
        return NULL;
    return buffer;
}

// FUNCTION: HOTWHEELS 0x0044fc00
int Sound::Start()
{
    if (!soundPlayer.ready)
        return 0;
    return buffer->Play(0, 0, loop ? DSBPLAY_LOOPING : 0);
}

// FUNCTION: HOTWHEELS 0x0044fc30
SoundPlayer::~SoundPlayer()
{
}

// FUNCTION: HOTWHEELS 0x0044fc40
SoundPlayer::SoundPlayer()
{
    ready = false;
}
