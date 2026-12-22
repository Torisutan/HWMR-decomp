/* Reads WAV files; from the samples of the DirectX SDK, see wavread.h. */
#include <string.h>
#include "wavread.h"

// FUNCTION: HOTWHEELS 0x0044fc60
HRESULT ReadMMIO(HMMIO file, MMCKINFO *riff, WAVEFORMATEX **format)
{
    MMCKINFO chunk;
    PCMWAVEFORMAT pcm;

    *format = NULL;
    if (mmioDescend(file, riff, NULL, 0) != 0)
        return E_FAIL;
    if (riff->ckid != FOURCC_RIFF || riff->fccType != mmioFOURCC('W', 'A', 'V', 'E'))
        return E_FAIL;
    chunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(file, &chunk, riff, MMIO_FINDCHUNK) != 0)
        return E_FAIL;
    if (chunk.cksize < sizeof(PCMWAVEFORMAT))
        return E_FAIL;
    if (mmioRead(file, (HPSTR)&pcm, sizeof(pcm)) != sizeof(pcm))
        return E_FAIL;
    if (pcm.wf.wFormatTag == WAVE_FORMAT_PCM) {
        if ((*format = new WAVEFORMATEX) == NULL)
            return E_FAIL;
        memcpy(*format, &pcm, sizeof(pcm));
        (*format)->cbSize = 0;
    } else {
        WORD extra = 0;

        if (mmioRead(file, (HPSTR)&extra, sizeof(WORD)) != sizeof(WORD))
            return E_FAIL;
        *format = (WAVEFORMATEX *)new char[sizeof(WAVEFORMATEX) + extra];
        if (*format == NULL)
            return E_FAIL;
        memcpy(*format, &pcm, sizeof(pcm));
        (*format)->cbSize = extra;
        if (mmioRead(file, (HPSTR)((BYTE *)&(*format)->cbSize + sizeof(WORD)), extra) != extra) {
            delete *format;
            *format = NULL;
            return E_FAIL;
        }
    }
    if (mmioAscend(file, &chunk, 0) != 0) {
        delete *format;
        *format = NULL;
        return E_FAIL;
    }
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044fdf0
HRESULT WaveOpenFile(char *name, HMMIO *file, WAVEFORMATEX **format, MMCKINFO *riff)
{
    HRESULT hr;
    HMMIO f = NULL;

    if ((f = mmioOpen(name, NULL, MMIO_ALLOCBUF | MMIO_READ)) == NULL)
        return E_FAIL;
    if (FAILED(hr = ReadMMIO(f, riff, format))) {
        mmioClose(f, 0);
        return hr;
    }
    *file = f;
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044fe50
HRESULT WaveStartDataRead(HMMIO *file, MMCKINFO *chunk, MMCKINFO *riff)
{
    if (mmioSeek(*file, riff->dwDataOffset + sizeof(FOURCC), SEEK_SET) == -1)
        return E_FAIL;
    chunk->ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(*file, chunk, riff, MMIO_FINDCHUNK) != 0)
        return E_FAIL;
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044fea0
HRESULT WaveReadFile(HMMIO file, UINT size, BYTE *data, MMCKINFO *chunk, UINT *sizeRead)
{
    MMIOINFO info;

    *sizeRead = 0;
    if (mmioGetInfo(file, &info, 0) != 0)
        return E_FAIL;
    UINT count = size;
    if (count > chunk->cksize)
        count = chunk->cksize;
    chunk->cksize -= count;
    for (DWORD i = 0; i < count; i++) {
        if (info.pchNext == info.pchEndRead) {
            if (mmioAdvance(file, &info, MMIO_READ) != 0)
                return E_FAIL;
            if (info.pchNext == info.pchEndRead)
                return E_FAIL;
        }
        *((BYTE *)data + i) = *((BYTE *)info.pchNext);
        info.pchNext++;
    }
    if (mmioSetInfo(file, &info, 0) != 0)
        return E_FAIL;
    *sizeRead = count;
    return S_OK;
}

// FUNCTION: HOTWHEELS 0x0044ff70
CWaveSoundRead::CWaveSoundRead()
{
    m_pwfx = NULL;
}

// FUNCTION: HOTWHEELS 0x0044ff80
CWaveSoundRead::~CWaveSoundRead()
{
    Close();
    if (m_pwfx) {
        delete m_pwfx;
        m_pwfx = NULL;
    }
}

// FUNCTION: HOTWHEELS 0x0044ffb0
HRESULT CWaveSoundRead::Open(char *file)
{
    HRESULT hr;

    if (m_pwfx) {
        delete m_pwfx;
        m_pwfx = NULL;
    }
    if (FAILED(hr = WaveOpenFile(file, &m_hmmioIn, &m_pwfx, &m_ckInRiff)))
        return hr;
    if (FAILED(hr = Reset()))
        return hr;
    return hr;
}

// FUNCTION: HOTWHEELS 0x00450070
HRESULT CWaveSoundRead::Reset()
{
    return WaveStartDataRead(&m_hmmioIn, &m_ckIn, &m_ckInRiff);
}

// FUNCTION: HOTWHEELS 0x004500c0
HRESULT CWaveSoundRead::Read(UINT size, BYTE *data, UINT *sizeRead)
{
    return WaveReadFile(m_hmmioIn, size, data, &m_ckIn, sizeRead);
}

// FUNCTION: HOTWHEELS 0x004500f0
HRESULT CWaveSoundRead::Close()
{
    mmioClose(m_hmmioIn, 0);
    return S_OK;
}
