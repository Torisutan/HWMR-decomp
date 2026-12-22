/* Music from the CD, with MCI. All names are inferred. */
#include <windows.h>
#include <mmsystem.h>
#include "sound.h"
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
}
#include "race.h"

#define FRAMES(m, s, f) (((m) * 60 + (s)) * 75 + (f))
#define TRACK_START(t) FRAMES(tracks[t].minute, tracks[t].second, tracks[t].frame)

// GLOBAL: HOTWHEELS 0x004739d8
CdPlayer cdPlayer;

// FUNCTION: HOTWHEELS 0x0044e690
bool CdPlayer::Open(char *drive)
{
    open.lpstrDeviceType = "cdaudio";
    open.lpstrElementName = drive;
    if (mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD)&open))
        return false;
    device = open.wDeviceID;
    set.dwTimeFormat = MCI_FORMAT_MSF;
    mciSendCommand(device, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set);
    time = 0;
    return true;
}

// FUNCTION: HOTWHEELS 0x0044e710
bool CdPlayer::Close()
{
    Stop();
    mciSendCommand(device, MCI_CLOSE, 0, 0);
    return true;
}

// FUNCTION: HOTWHEELS 0x0044e750
bool CdPlayer::Play(short number)
{
    int from, to;

    if (!paused)
        track = number;
    if (track == -1)
        return false;
    play.dwFrom = 0;
    play.dwTo = 0;
    from = TRACK_START(track);
    to = TRACK_START(track + 1) - 1;
    play.dwFrom = MCI_MAKE_MSF(Minutes(from), Seconds(from), Frames(from));
    play.dwTo = MCI_MAKE_MSF(Minutes(to), Seconds(to), Frames(to));
    if (paused == true) {
        mciSendCommand(device, MCI_PLAY, MCI_TO, (DWORD)&play);
        paused = false;
        return true;
    }
    mciSendCommand(device, MCI_PLAY, MCI_FROM | MCI_TO, (DWORD)&play);
    return true;
}

// FUNCTION: HOTWHEELS 0x0044e8d0
bool CdPlayer::Pause()
{
    mciSendCommand(device, MCI_PAUSE, 0, (DWORD)&generic);
    paused = true;
    return true;
}

// FUNCTION: HOTWHEELS 0x0044e900
bool CdPlayer::Stop()
{
    mciSendCommand(device, MCI_STOP, 0, (DWORD)&generic);
    paused = false;
    return true;
}

/* Three seconds after the last time: start the track again when it has ended. */
// FUNCTION: HOTWHEELS 0x0044e930
bool CdPlayer::Step(int step)
{
    int number;

    time += step;
    if (time < 0x78000)
        return false;
    time = 0;
    status.dwItem = MCI_STATUS_POSITION;
    mciSendCommand(device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
    number = track;
    if (FRAMES(MCI_MSF_MINUTE(status.dwReturn), MCI_MSF_SECOND(status.dwReturn), MCI_MSF_FRAME(status.dwReturn)) >= TRACK_START(number + 1) - 1)
        Play(number);
    return true;
}

// FUNCTION: HOTWHEELS 0x0044ea00
bool CdPlayer::ReadTracks()
{
    int i, end;

    status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    mciSendCommand(device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
    trackCount = (short)status.dwReturn;
    for (i = 1; i <= trackCount; i++) {
        status.dwItem = MCI_STATUS_POSITION;
        status.dwTrack = i;
        if (mciSendCommand(device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status)) {
            mciSendCommand(device, MCI_CLOSE, 0, 0);
            return false;
        }
        tracks[i - 1].minute = MCI_MSF_MINUTE(status.dwReturn);
        tracks[i - 1].second = MCI_MSF_SECOND(status.dwReturn);
        tracks[i - 1].frame = MCI_MSF_FRAME(status.dwReturn);
    }
    status.dwItem = MCI_STATUS_LENGTH;
    status.dwTrack = trackCount;
    if (mciSendCommand(device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status)) {
        mciSendCommand(device, MCI_CLOSE, 0, 0);
        return false;
    }
    end = FRAMES(tracks[trackCount - 1].minute + MCI_MSF_MINUTE(status.dwReturn), MCI_MSF_SECOND(status.dwReturn) + tracks[trackCount - 1].second,
                 MCI_MSF_FRAME(status.dwReturn)) + tracks[trackCount - 1].frame + 1;
    tracks[trackCount].minute = Minutes(end);
    tracks[trackCount].second = Seconds(end);
    tracks[trackCount].frame = Frames(end);
    return true;
}

// FUNCTION: HOTWHEELS 0x0044ebc0
short CdPlayer::Minutes(int frames)
{
    return frames / (75 * 60);
}

// FUNCTION: HOTWHEELS 0x0044ebe0
short CdPlayer::Seconds(int frames)
{
    return frames / 75 % 60;
}

// FUNCTION: HOTWHEELS 0x0044ec10
short CdPlayer::Frames(int frames)
{
    return frames % 75;
}
