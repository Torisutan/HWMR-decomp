#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libgpu.h"
#include "dd.h"

#define BLEND_NONE 3

extern u_char *rgbTable;
extern "C" void logPrint(char *title, char *text);

// GLOBAL: HOTWHEELS 0x00462b20
static int blendMode = -1;
// GLOBAL: HOTWHEELS 0x004727ec
static float texCoord[256];     /* 0 to 255 as 0 to 1 */
// GLOBAL: HOTWHEELS 0x00472bec
static bool texCoordReady;

// FUNCTION: HOTWHEELS 0x00444970 ??0TextureFormat@@QAE@PAPAV0@PAU_DDPIXELFORMAT@@@Z
TextureFormat::TextureFormat(TextureFormat **list, DDPIXELFORMAT *format)
{
    TextureFormat *entry = *list;
    TextureFormat *last = 0;

    next = 0;
    this->list = list;
    if (!list)
        return;
    while (entry) {
        last = entry;
        entry = entry->next;
    }
    if (last)
        last->next = this;
    else
        *list = this;
    this->format = *format;
    redMask = format->dwRBitMask;
    greenMask = format->dwGBitMask;
    blueMask = format->dwBBitMask;
    alphaMask = format->dwRGBAlphaBitMask;
    bits = (u_char)format->dwRGBBitCount;
    redBits = CountBits(redMask);
    greenBits = CountBits(greenMask);
    blueBits = CountBits(blueMask);
    alphaBits = CountBits(alphaMask);
    hasPalette = (format->dwFlags & DDPF_PALETTEINDEXED8) != 0;
    if (redMask > greenMask && greenMask > blueMask)
        redFirst = true;
    else
        redFirst = false;
}

/* The same without a list. */
// FUNCTION: HOTWHEELS 0x004448a0 ??0TextureFormat@@QAE@PAU_DDPIXELFORMAT@@@Z
TextureFormat::TextureFormat(DDPIXELFORMAT *format)
{
    next = 0;
    list = 0;
    this->format = *format;
    redMask = format->dwRBitMask;
    greenMask = format->dwGBitMask;
    blueMask = format->dwBBitMask;
    alphaMask = format->dwRGBAlphaBitMask;
    bits = (u_char)format->dwRGBBitCount;
    redBits = CountBits(redMask);
    greenBits = CountBits(greenMask);
    blueBits = CountBits(blueMask);
    alphaBits = CountBits(alphaMask);
    hasPalette = (format->dwFlags & DDPF_PALETTEINDEXEDTO8) != 0;
    if (redMask > greenMask && greenMask > blueMask)
        redFirst = true;
    else
        redFirst = false;
}

// FUNCTION: HOTWHEELS 0x00444a60
TextureFormat::~TextureFormat()
{
    if (list)
        *list = next;
}

// FUNCTION: HOTWHEELS 0x00444a70
u_char TextureFormat::CountBits(DWORD mask)
{
    u_char count = 0;

    while (mask) {
        mask &= mask - 1;
        count++;
    }
    return count;
}

// FUNCTION: HOTWHEELS 0x00444a90
Viewport::Viewport(Viewport **list, D3d *d3d, D3DVIEWPORT2 *data)
{
    Viewport *entry;
    Viewport *last = 0;

    ready = false;
    this->d3d = d3d;
    viewport = 0;
    entry = *list;
    next = 0;
    this->list = list;
    if (!list)
        return;
    while (entry) {
        last = entry;
        entry = entry->next;
    }
    if (last)
        last->next = this;
    else
        *list = this;
    x = data->dwX;
    y = data->dwY;
    w = data->dwWidth;
    h = data->dwHeight;
    int result = d3d->d3d->CreateViewport(&viewport, 0);
    if (result < 0) {
        d3d->owner->Error(result, "Viewport(new)");
        return;
    }
    result = d3d->device->AddViewport(viewport);
    if (result < 0) {
        d3d->owner->Error(result, "Viewport(add)");
        return;
    }
    result = viewport->SetViewport2(data);
    if (result < 0) {
        d3d->owner->Error(result, "Viewport(set)");
        return;
    }
    ready = true;
}

// FUNCTION: HOTWHEELS 0x00444b80
Viewport::~Viewport()
{
    ready = false;
    if (list)
        *list = next;
    if (viewport) {
        d3d->device->DeleteViewport(viewport);
        viewport->Release();
        viewport = 0;
    }
}

// FUNCTION: HOTWHEELS 0x00444bc0
D3d::D3d(DDraw *owner)
{
    this->owner = owner;
    d3d = 0;
    device = 0;
    viewport = 0;
    viewports = 0;
    formats = 0;
    memset(textures, 0, sizeof(textures));
}

// FUNCTION: HOTWHEELS 0x00444c00
D3d::~D3d()
{
    if (d3d) {
        ReleaseDevice();
        d3d->Release();
        d3d = 0;
    }
}

// FUNCTION: HOTWHEELS 0x00444cc0
bool D3d::Create(HWND window)
{
    result = owner->ddraw->QueryInterface(IID_IDirect3D3, (void **)&d3d);
    if (result < 0) {
        owner->Error(result, "DX3d Query3D3");
        return false;
    }
    return true;
}

HRESULT CALLBACK formatFound(DDPIXELFORMAT *format, void *d3d);

/* Make the device for the current screen mode. */
// FUNCTION: HOTWHEELS 0x00444d00
bool D3d::CreateDevice()
{
    char text[1024];
    D3DVIEWPORT2 data;
    float ratio;

    result = d3d->CreateDevice(IID_IDirect3DHALDevice, owner->backBuffer, &device, 0);
    if (result < 0) {
        owner->Error(result, "DX3d InitDev.");
        return false;
    }
    result = device->EnumTextureFormats(formatFound, this);
    if (result < 0) {
        owner->Error(result, "DX3d EnumTxt.");
        return false;
    }
    format = FindFormat();
    if (!format)
        return false;
    if (!format->hasPalette)
        sprintf(text, "Using %i bits textures (%i%i%i%i)", format->bits, format->alphaBits, format->blueBits, format->greenBits,
            format->blueBits);
    else
        sprintf(text, "Using %i bits textures (palette)", format->bits);
    logPrint("DX3d   (init)", text);
    result = device->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
    if (result < 0) {
        owner->Error(result, "DX3d CullMode");
        return false;
    }
    if (!format->alphaBits) {
        result = device->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 1);
        if (result < 0) {
            owner->Error(result, "DX3d ColorKey");
            return false;
        }
    }
    result = device->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
    if (result < 0)
        owner->Error(result, "DX3d Bilerp  ");
    result = device->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);
    if (result < 0)
        owner->Error(result, "DX3d Bilerp  ");

    memset(&data, 0, sizeof(data));
    data.dwSize = sizeof(data);
    data.dwWidth = owner->width;
    data.dwHeight = owner->height;
    ratio = (float)data.dwWidth / data.dwHeight;
    data.dvClipX = -1.0f;
    data.dvClipY = ratio;
    data.dvClipWidth = 2.0f;
    data.dvClipHeight = ratio * 2;
    data.dvMaxZ = 1.0f;
    Viewport *view = new Viewport(&viewports, this, &data);
    if (!view->ready) {
        owner->Error(result, "DX3d Viewport");
        return false;
    }
    return true;
}

// FUNCTION: HOTWHEELS 0x00444fe0
HRESULT CALLBACK formatFound(DDPIXELFORMAT *format, void *d3d)
{
    new TextureFormat(&((D3d *)d3d)->formats, format);
    return D3DENUMRET_OK;
}

/* Choose the texture format: the first of the wishes below that exists. */
// FUNCTION: HOTWHEELS 0x00445010
TextureFormat *D3d::FindFormat()
{
    DDSCAPS2 caps;
    DWORD total, available;
    char text[1024];
    int wish;
    TextureFormat *entry;

    memset(&caps, 0, sizeof(caps));
    caps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_3DDEVICE;
    result = owner->ddraw->GetAvailableVidMem(&caps, &total, &available);
    if (result < 0) {
        owner->Error(result, "GetAvailableVidMem");
        return 0;
    }
    wish = available >= 4 * 1024 * 1024;
    sprintf(text, "Available texture memory : %.1f Mb", available / 1048576.0f);
    if (!wish)
        strcat(text, ", not enough for 16/32bit textures");
    logPrint("GetTxtFormat ", text);
    while (wish++ < 9) {
        for (entry = formats; entry; entry = entry->next) {
            switch (wish - 1) {
            case 0:
                if (entry->bits == 8 && entry->hasPalette)
                    return entry;
                break;
            case 1:
                if (entry->bits == 16 && entry->alphaBits == 1 && entry->redBits == 5 && entry->greenBits == 5 && entry->blueBits == 5)
                    return entry;
                break;
            case 2:
                if (entry->bits == 32 && entry->alphaBits == 8 && entry->redBits == 8 && entry->greenBits == 8 && entry->blueBits == 8)
                    return entry;
                break;
            case 3:
                if (entry->bits == 16 && entry->alphaBits == 4 && entry->redBits == 4 && entry->greenBits == 4 && entry->blueBits == 4)
                    return entry;
                break;
            case 4:
                if (entry->bits == 16 && entry->alphaBits)
                    return entry;
                break;
            case 5:
                if (entry->bits == 32 && entry->alphaBits)
                    return entry;
                break;
            case 6:
                if (entry->bits == 16 && !entry->alphaBits && entry->redBits == 5 && entry->greenBits == 6 && entry->blueBits == 5)
                    return entry;
                break;
            case 7:
                if (entry->bits == 16 && !entry->alphaBits && entry->redBits == 8 && entry->greenBits == 8 && entry->blueBits == 8)
                    return entry;
                break;
            }
        }
    }
    return 0;
}

/* Everything that depends on the screen mode. */
// FUNCTION: HOTWHEELS 0x00445230
void D3d::ReleaseDevice()
{
    viewport = 0;
    if (viewports) {
        device->SetCurrentViewport(0);
        while (viewports)
            delete viewports;
    }
    while (formats)
        delete formats;
    if (device) {
        device->Release();
        device = 0;
    }
}

// FUNCTION: HOTWHEELS 0x004452e0
bool D3d::BeginScene()
{
    if (device) {
        result = device->BeginScene();
        if (result >= 0)
            return true;
        owner->Error(result, "BeginScene   ");
    }
    return false;
}

// FUNCTION: HOTWHEELS 0x00445310
bool D3d::EndScene()
{
    result = device->EndScene();
    if (result >= 0)
        return true;
    owner->Error(result, "EndScene     ");
    return false;
}

// FUNCTION: HOTWHEELS 0x00445340
bool D3d::Clear()
{
    if (!viewports)
        return false;
    result = device->SetCurrentViewport(viewports->viewport);
    if (result < 0) {
        owner->Error(result, "SetClearVP   ");
        return false;
    }
    result = viewports->viewport->Clear(0, 0, D3DCLEAR_TARGET);
    if (result < 0) {
        owner->Error(result, "Clear        ");
        return false;
    }
    return true;
}

/* Use a texture for a page. A texture that failed to load is deleted. */
// FUNCTION: HOTWHEELS 0x004453b0
bool D3d::SetTexture(int id, D3dTexture *tex)
{
    if (!tex)
        return false;
    if (!tex->ready) {
        delete tex;
        return false;
    }
    if (id < 0 || id >= MAX_TEXTURES)
        return false;
    if (textures[id])
        delete textures[id];
    textures[id] = tex;
    return true;
}

// FUNCTION: HOTWHEELS 0x00445480
D3dTexture *D3d::GetTexture(int id)
{
    if (id < 0 || id >= MAX_TEXTURES)
        return 0;
    return textures[id];
}

// FUNCTION: HOTWHEELS 0x004454a0
bool D3d::FreeTexture(int id)
{
    if (id >= 0 && id < MAX_TEXTURES && textures[id]) {
        delete textures[id];
        textures[id] = 0;
        return true;
    }
    return false;
}

/* Extent covered by 0, a and b. */
static __inline int Span(int a, int b)
{
    int span;

    if (a < 0) {
        if (b < 0) {
            if (a < b)
                span = -a;
            else
                span = -b;
        } else
            span = b - a;
    } else {
        if (b > 0) {
            if (a > b)
                span = a;
            else
                span = b;
        } else
            span = a - b;
    }
    return span;
}

inline void D3d::SetViewport(Viewport *view)
{
    if (viewport == view->viewport)
        return;
    result = device->SetCurrentViewport(view->viewport);
    if (result < 0) {
        owner->Error(result, "SetRenderVP  ");
        return;
    }
    viewport = view->viewport;
}

#define setTexture(p) \
    device->SetTexture(0, GetTexture((p)->tpage & 0x1f)->texture); \
    if ((p)->code & 2) \
        blend = ((p)->tpage >> 5) & 3; \
    else \
        blend = BLEND_NONE

#define tooLarge3(p) \
    (Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x2) > maxPolyW || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y2) > maxPolyH)

#define tooLarge4(p) \
    (Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x2) > maxPolyW || \
     Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x3) > maxPolyW || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y2) > maxPolyH || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y3) > maxPolyH)

/* The texture coordinates of corners 0 and 2 are swapped, like in the software renderer. */
#define setVertices3(p) \
    v[0].x = (p)->x0; \
    v[0].y = (p)->y0; \
    v[1].x = (p)->x1; \
    v[1].y = (p)->y1; \
    v[2].x = (p)->x2; \
    v[2].y = (p)->y2; \
    v[0].u = texCoord[(p)->u2]; \
    v[0].v = texCoord[(p)->v2]; \
    v[1].u = texCoord[(p)->u1]; \
    v[1].v = texCoord[(p)->v1]; \
    v[2].u = texCoord[(p)->u0]; \
    v[2].v = texCoord[(p)->v0]

/* A strip: corners 2, 0, 1, 3. */
#define setVertices4(p) \
    v[0].x = (p)->x2; \
    v[0].y = (p)->y2; \
    v[1].x = (p)->x0; \
    v[1].y = (p)->y0; \
    v[2].x = (p)->x1; \
    v[2].y = (p)->y1; \
    v[3].x = (p)->x3; \
    v[3].y = (p)->y3; \
    v[0].u = texCoord[(p)->u0]; \
    v[0].v = texCoord[(p)->v0]; \
    v[1].u = texCoord[(p)->u2]; \
    v[1].v = texCoord[(p)->v2]; \
    v[2].u = texCoord[(p)->u1]; \
    v[2].v = texCoord[(p)->v1]; \
    v[3].u = texCoord[(p)->u3]; \
    v[3].v = texCoord[(p)->v3]

struct ScreenVertex {
    float x, y, z;
    float rhw;              /* 0c */
    float u, v;             /* 10 */
};

/* Draw one primitive with Direct3D. */
// FUNCTION: HOTWHEELS 0x00445520
void D3d::DrawPrim(void *prim)
{
    ScreenVertex v[4];
    int count = 0;
    int blend;
    int i;

    if (!texCoordReady) {
        for (i = 0; i < 256; i++)
            texCoord[i] = i * (1.0f / 255);
        texCoordReady = true;
    }
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);

    switch (((P_TAG *)prim)->code) {
    case 0x0f: {
        DR_AREA *p = (DR_AREA *)prim;
        int x = (p->code[0] >> 12) & 0xfff;
        int y = p->code[0] & 0xfff;
        int w = (p->code[1] >> 12) & 0xfff;
        int h = p->code[1] & 0xfff;
        Viewport *view;

        maxPolyW = w * 2100 / 320;
        maxPolyH = h * 1000 / 240;
        for (view = viewports; view; view = view->next)
            if (view->ready && view->x == x && view->y == y && view->w == w && view->h == h)
                break;
        if (!view) {
            D3DVIEWPORT2 data;
            float ratio = (float)w / h;

            memset(&data, 0, sizeof(data));
            data.dwSize = sizeof(data);
            data.dwX = x;
            data.dwY = y;
            data.dwWidth = w;
            data.dwHeight = h;
            data.dvClipX = -1.0f;
            data.dvClipY = ratio;
            data.dvClipWidth = 2.0f;
            data.dvClipHeight = ratio * 2;
            data.dvMaxZ = 1.0f;
            view = new Viewport(&viewports, this, &data);
            if (!view->ready)
                return;
        }
        SetViewport(view);
        return;
    }
    case 0x24:
    case 0x26: {
        POLY_FT3 *p = (POLY_FT3 *)prim;

        count = 3;
        setTexture(p);
        if (tooLarge3(p))
            return;
        setVertices3(p);
        break;
    }
    case 0x34:
    case 0x36: {
        POLY_GT3 *p = (POLY_GT3 *)prim;

        count = 3;
        setTexture(p);
        if (tooLarge3(p))
            return;
        setVertices3(p);
        break;
    }
    case 0x2c:
    case 0x2e: {
        POLY_FT4 *p = (POLY_FT4 *)prim;

        count = 4;
        setTexture(p);
        if (tooLarge4(p))
            return;
        setVertices4(p);
        break;
    }
    case 0x3c:
    case 0x3e: {
        POLY_GT4 *p = (POLY_GT4 *)prim;

        count = 4;
        setTexture(p);
        if (tooLarge4(p))
            return;
        setVertices4(p);
        break;
    }
    default:
        return;
    }

    if (abs((int)v[0].x) > 0x1000)
        return;
    if (abs((int)v[0].y) > 0x1000)
        return;
    if (abs((int)v[1].x) > 0x1000)
        return;
    if (abs((int)v[1].y) > 0x1000)
        return;
    if (abs((int)v[2].x) > 0x1000)
        return;
    if (abs((int)v[2].y) > 0x1000)
        return;
    if (count == 4) {
        if (abs((int)v[3].x) > 0x1000)
            return;
        if (abs((int)v[3].y) > 0x1000)
            return;
    }
    v[0].rhw = 1.0f;
    v[1].rhw = 1.0f;
    v[2].rhw = 1.0f;
    v[3].rhw = 1.0f;

    if (blendMode != blend) {
        if (blend == 0) {
            device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_DESTCOLOR);
            device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCCOLOR);
        } else if (blend == 1) {
            device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_INVDESTCOLOR);
            device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
        } else if (blend == 2) {
            device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ZERO);
            device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCCOLOR);
        }
        if (format->alphaBits) {
            if (blend == BLEND_NONE) {
                device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_INVSRCALPHA);
                device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCALPHA);
            }
            device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        } else if (blend == BLEND_NONE) {
            device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
        } else {
            device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        }
        blendMode = blend;
    }
    if (count) {
        result = device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_XYZRHW | D3DFVF_TEX1, v, count, D3DDP_DONOTLIGHT);
        if (result < 0)
            owner->Error(result, "DrawPrim     ");
    }
}

/* Copy a texture page to the hardware. If that fails, the game goes on with the software renderer. */
// FUNCTION: HOTWHEELS 0x00446110
D3dTexture::D3dTexture(DDraw *owner, Texture *tex, Color *colors, bool transparent)
{
    DDSURFACEDESC2 desc;
    TextureFormat *format;
    int result;

    texture = 0;
    palette = 0;
    this->owner = owner;
    surface = 0;
    ready = false;
    format = owner->d3d->format;
    if (!format) {
        owner->UseSoftware();
        return;
    }
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    desc.dwWidth = 256;
    desc.dwHeight = 256;
    desc.ddpfPixelFormat = format->format;
    desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    desc.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    if (!format->alphaBits) {
        desc.dwFlags |= DDSD_CKSRCBLT;
        desc.ddckCKSrcBlt.dwColorSpaceLowValue = desc.ddckCKSrcBlt.dwColorSpaceHighValue = owner->blackIndex;
    }
    result = owner->ddraw->CreateSurface(&desc, &surface, 0);
    if (result < 0) {
        owner->Error(result, "DXsurf Create");
        owner->UseSoftware();
        return;
    }
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    result = surface->Lock(0, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY | DDLOCK_NOSYSLOCK, 0);
    if (result < 0) {
        owner->Error(result, "DXsurf Lock  ");
        Release();
        owner->UseSoftware();
        return;
    }
    if (format->bits == 8 && !format->hasPalette) {
        u_char *src, *dst;
        DWORD x, y;

        src = tex->pixels;
        dst = (u_char *)desc.lpSurface;
        for (y = 0; y < desc.dwHeight; y++) {
            for (x = 0; x < desc.dwWidth; x++)
                dst[x] = (u_char)owner->PackColor(colors[src[x]].r, colors[src[x]].g, colors[src[x]].b, format, transparent);
            src += desc.dwWidth;
            dst += desc.lPitch;
        }
    } else if (format->bits == 8 && format->hasPalette) {
        u_char *src, *dst;
        DWORD x, y;

        src = tex->pixels;
        dst = (u_char *)desc.lpSurface;
        for (y = 0; y < desc.dwHeight; y++) {
            for (x = 0; x < desc.dwWidth; x++) {
                if (transparent) {
                    if (colors[src[x]].r < 0x20 && colors[src[x]].g > 0xfa && colors[src[x]].b < 0x20) {
                        dst[x] = owner->blackIndex;
                        continue;
                    }
                    if (!colors[src[x]].r && !colors[src[x]].g && !colors[src[x]].b) {
                        dst[x] = rgbTable[(1 << 10) | (1 << 5) | 1];
                        continue;
                    }
                }
                dst[x] = src[x];
            }
            src += desc.dwWidth;
            dst += desc.lPitch;
        }
    } else if (format->bits == 16) {
        u_char *src;
        u_short *dst;
        DWORD x, y;

        src = tex->pixels;
        dst = (u_short *)desc.lpSurface;
        for (y = 0; y < desc.dwHeight; y++) {
            for (x = 0; x < desc.dwWidth; x++)
                dst[x] = (u_short)owner->PackColor(colors[src[x]].r, colors[src[x]].g, colors[src[x]].b, format, transparent);
            src += desc.dwWidth;
            dst = (u_short *)((u_char *)dst + desc.lPitch);
        }
    } else if (format->bits == 32) {
        u_char *src;
        u_long *dst;
        DWORD x, y;

        src = tex->pixels;
        dst = (u_long *)desc.lpSurface;
        for (y = 0; y < desc.dwHeight; y++) {
            for (x = 0; x < desc.dwWidth; x++)
                dst[x] = (u_long)owner->PackColor(colors[src[x]].r, colors[src[x]].g, colors[src[x]].b, format, transparent);
            src += desc.dwWidth;
            dst = (u_long *)((u_char *)dst + desc.lPitch);
        }
    }
    surface->Unlock(0);
    if (format->hasPalette) {
        result = owner->ddraw->CreatePalette(DDPCAPS_8BIT | DDPCAPS_ALLOW256, (PALETTEENTRY *)owner->palette, &palette, 0);
        if (result < 0) {
            owner->Error(result, "DXsurf DoPal ");
            Release();
            owner->UseSoftware();
            return;
        }
        result = surface->SetPalette(palette);
        if (result < 0) {
            owner->Error(result, "DXsurf SetPal");
            Release();
            owner->UseSoftware();
            return;
        }
    }
    result = surface->QueryInterface(IID_IDirect3DTexture2, (void **)&texture);
    if (result < 0) {
        owner->Error(result, "DXsurf QueryT");
        Release();
        owner->UseSoftware();
        return;
    }
    ready = true;
}

// FUNCTION: HOTWHEELS 0x00446770
D3dTexture::~D3dTexture()
{
    Release();
}

// FUNCTION: HOTWHEELS 0x004467c0
void D3dTexture::Release()
{
    if (texture) {
        texture->Release();
        texture = 0;
    }
    if (palette) {
        palette->Release();
        palette = 0;
    }
    if (surface) {
        surface->SetPalette(0);
        surface->Release();
        surface = 0;
    }
}
