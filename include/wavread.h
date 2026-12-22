/* Reads WAV files. The class is from the samples of the DirectX SDK (wavread.cpp, "PlaySound" and others); its names are Microsoft's. */
#ifndef WAVREAD_H
#define WAVREAD_H

#include <windows.h>
#include <mmsystem.h>

class CWaveSoundRead {
public:
    CWaveSoundRead();
    ~CWaveSoundRead();
    HRESULT Open(char *file);
    HRESULT Reset();
    HRESULT Read(UINT size, BYTE *data, UINT *sizeRead);
    HRESULT Close();

    WAVEFORMATEX *m_pwfx;
    HMMIO m_hmmioIn;
    MMCKINFO m_ckIn;            /* 08 the chunk with the samples */
    MMCKINFO m_ckInRiff;        /* 1c */
};

#endif
