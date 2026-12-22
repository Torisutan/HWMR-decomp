/* DirectDraw / Direct3D wrapper classes. Only members seen in use are named. */
#ifndef DD_H
#define DD_H

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include "texture.h"

class DDraw;

class D3d;

/* A pixel format for textures, as listed by EnumTextureFormats. */
class TextureFormat {
public:
    TextureFormat(TextureFormat **list, DDPIXELFORMAT *format);
    TextureFormat(DDPIXELFORMAT *format);
    ~TextureFormat();
    u_char CountBits(DWORD mask);

    TextureFormat **list;   /* 00 */
    TextureFormat *next;
    DDPIXELFORMAT format;   /* 08 */
    u_char redBits;         /* 28 */
    u_char greenBits;
    u_char blueBits;
    u_char alphaBits;
    u_char bits;            /* 2c all of them */
    DWORD redMask;          /* 30 */
    DWORD greenMask;
    DWORD blueMask;
    DWORD alphaMask;        /* 3c */
    bool redFirst;          /* 40 red has the highest bits, then green */
    bool hasPalette;        /* 41 */
};

/* Hardware copy of a texture page. */
class D3dTexture {
public:
    D3dTexture(DDraw *owner, Texture *tex, Color *palette, bool transparent);
    ~D3dTexture();
    void Release();

    bool ready;
    DDraw *owner;                   /* 04 */
    IDirectDrawSurface4 *surface;   /* 08 */
    IDirect3DTexture2 *texture;     /* 0c */
    IDirectDrawPalette *palette;    /* 10 */
};

class Viewport {
public:
    Viewport(Viewport **list, D3d *d3d, D3DVIEWPORT2 *data);
    ~Viewport();

    bool ready;
    Viewport **list;        /* 04 */
    Viewport *next;         /* 08 */
    D3d *d3d;               /* 0c */
    IDirect3DViewport3 *viewport;   /* 10 */
    int x, y, w, h;         /* 14 */
};

class D3d {
public:
    D3d(DDraw *owner);
    ~D3d();
    bool Create(HWND window);
    bool CreateDevice();
    TextureFormat *FindFormat();
    void ReleaseDevice();
    bool BeginScene();
    bool EndScene();
    bool Clear();
    bool SetTexture(int id, D3dTexture *tex);
    D3dTexture *GetTexture(int id);
    bool FreeTexture(int id);
    void DrawPrim(void *p);
    void SetViewport(Viewport *view);

    int result;             /* 00 last HRESULT */
    DDraw *owner;           /* 04 */
    IDirect3D3 *d3d;        /* 08 */
    IDirect3DDevice3 *device;       /* 0c */
    IDirect3DViewport3 *viewport;   /* 10 the current one */
    D3dTexture *textures[MAX_TEXTURES];     /* 14 */
    Viewport *viewports;    /* 94 */
    TextureFormat *formats; /* 98 */
    TextureFormat *format;  /* 9c the one in use */
    int maxPolyW;           /* a0 larger polygons are not drawn */
    int maxPolyH;           /* a4 */
};

/* A screen mode of an adapter. */
class VideoMode {
public:
    VideoMode(VideoMode **list, DDSURFACEDESC2 *desc);
    ~VideoMode();

    DDSURFACEDESC2 desc;
    VideoMode **list;       /* 7c */
    VideoMode *next;        /* 80 */
};

/* A display adapter. */
class Adapter {
public:
    Adapter(Adapter *list, GUID *guid, char *name, char *description);
    ~Adapter();
    HRESULT Test(HWND window);
    VideoMode *FindMode(int w, int h, int bits);

    Adapter *next;
    GUID guid;              /* 04 */
    char *name;             /* 14 such as display */
    char *description;      /* 18 */
    bool isDefault;         /* 1c the one Windows uses; has no GUID */
    bool canDraw;           /* 1d DirectDraw works */
    bool can3d;             /* 1e Direct3D works */
    VideoMode *modes;       /* 20 */
};

class DDraw {
public:
    DDraw();
    ~DDraw();
    void Init();
    bool Create(bool hardware);
    void Release();
    void ReleaseSurfaces();
    bool Restore();
    VideoMode *FindMode(int size, bool hardware);
    bool SetMode(u_short w, u_short h, char bpp);
    bool SetPalette();
    void ClearPalette();
    bool Lock();
    bool Unlock();
    bool BeginDraw();
    bool EndDraw();
    bool WaitBlank();
    void Flip();
    void Show() { Copy(offscreen, backBuffer); Flip(); }
    bool OffscreenToBack();
    bool TemporaryToBack();
    bool BackToOffscreen();
    bool TemporaryToOffscreen();
    bool Copy(IDirectDrawSurface4 *src, IDirectDrawSurface4 *dst);
    void Clear();
    void UnpackColor(TextureFormat *format, DWORD color, u_char *r, u_char *g, u_char *b);
    void Error(int result, char *text);
    int PackColor(u_char r, u_char g, u_char b, TextureFormat *format, bool transparent);
    void UseSoftware() { Release(); Create(false); SetMode(width, height, 8); }

    int result;             /* 000 last HRESULT */
    IDirectDraw4 *ddraw;    /* 004 */
    D3d *d3d;               /* 008 */
    bool hardware;          /* 00c Direct3D in use, else the software renderer */
    bool active;            /* 00d the window is in front; only then Flip shows a picture */
    bool ready;             /* 00e */
    bool locked;            /* 00f */
    bool drawing;           /* 010 between BeginDraw and EndDraw */
    unsigned char *pixels;  /* 014 of the locked off-screen surface */
    unsigned char *temporaryPixels;     /* 018 */
    int width;              /* 01c */
    int height;             /* 020 */
    int pitch;              /* 024 */
    int temporaryPitch;     /* 028 */
    DDPIXELFORMAT format;   /* 02c of the screen */
    Color palette[256];     /* 04c */
    u_char blackIndex;      /* 44c last palette entry that is 0, 0, 0 */
    Adapter *adapter2d;     /* 450 for the software renderer */
    Adapter *adapter3d;     /* 454 */
    IDirectDrawSurface4 *primary;       /* 458 */
    IDirectDrawSurface4 *backBuffer;    /* 45c */
    IDirectDrawSurface4 *offscreen;     /* 460 */
    IDirectDrawSurface4 *temporary;     /* 464 */
    IDirectDrawPalette *screenPalette;  /* 468 */
    Adapter *adapters;      /* 46c */
    HWND window;            /* 470 */
};

extern HINSTANCE hInstance;
extern DDraw dd;

#endif
