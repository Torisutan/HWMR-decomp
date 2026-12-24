#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dd.h"

extern "C" void logPrint(char *title, char *text);

struct ErrorName {
    int code;
    char *name;
};

static inline bool succeeded(HRESULT result)
{
    if (result < 0)
        return false;
    return true;
}

#define ERROR_COUNT ((int)(sizeof(errorNames) / sizeof(errorNames[0])))

// GLOBAL: HOTWHEELS 0x00462d48
static ErrorName errorNames[] = {
    {DD_OK,
     "The request completed successfully."},
    {DDERR_ALREADYINITIALIZED,
     "The object has already been initialized."},
    {DDERR_BLTFASTCANTCLIP,
     "A DirectDrawClipper object is attached to a source surface that has passed into a call to the IDirectDrawSurface4::BltFast method."},
    {DDERR_CANNOTATTACHSURFACE,
     "A surface cannot be attached to another requested surface."},
    {DDERR_CANNOTDETACHSURFACE,
     "A surface cannot be detached from another requested surface."},
    {DDERR_CANTCREATEDC,
     "Windows can not create any more device contexts (DCs), or a DC was requested for a palette-indexed surface when the surface had no palette and the display mode was not palette-indexed (in this case DirectDraw cannot select a proper palette into the DC)."},
    {DDERR_CANTDUPLICATE,
     "Primary and 3-D surfaces, or surfaces that are implicitly created, cannot be duplicated."},
    {DDERR_CANTLOCKSURFACE,
     "Access to this surface is refused because an attempt was made to lock the primary surface without DCI support."},
    {DDERR_CANTPAGELOCK,
     "An attempt to page lock a surface failed. Page lock will not work on a display-memory surface or an emulated primary surface."},
    {DDERR_CANTPAGEUNLOCK,
     "An attempt to page unlock a surface failed. Page unlock will not work on a display-memory surface or an emulated primary surface."},
    {DDERR_CLIPPERISUSINGHWND,
     "An attempt was made to set a clip list for a DirectDrawClipper object that is already monitoring a window handle."},
    {DDERR_COLORKEYNOTSET,
     "No source color key is specified for this operation."},
    {DDERR_CURRENTLYNOTAVAIL,
     "No support is currently available."},
    {DDERR_DCALREADYCREATED,
     "A device context (DC) has already been returned for this surface. Only one DC can be retrieved for each surface."},
    {DDERR_DEVICEDOESNTOWNSURFACE,
     "Surfaces created by one DirectDraw device cannot be used directly by another DirectDraw device."},
    {DDERR_DIRECTDRAWALREADYCREATED,
     "A DirectDraw object representing this driver has already been created for this process."},
    {DDERR_EXCEPTION,
     "An exception was encountered while performing the requested operation."},
    {DDERR_EXCLUSIVEMODEALREADYSET,
     "An attempt was made to set the cooperative level when it was already set to exclusive."},
    {DDERR_EXPIRED,
     "The data has expired and is therefore no longer valid."},
    {DDERR_GENERIC,
     "There is an undefined error condition."},
    {DDERR_HEIGHTALIGN,
     "The height of the provided rectangle is not a multiple of the required alignment."},
    {DDERR_HWNDALREADYSET,
     "The DirectDraw cooperative level window handle has already been set. It cannot be reset while the process has surfaces or palettes created."},
    {DDERR_HWNDSUBCLASSED,
     "DirectDraw is prevented from restoring state because the DirectDraw cooperative level window handle has been subclassed."},
    {DDERR_IMPLICITLYCREATED,
     "The surface cannot be restored because it is an implicitly created surface."},
    {DDERR_INCOMPATIBLEPRIMARY,
     "The primary surface creation request does not match with the existing primary surface."},
    {DDERR_INVALIDCAPS,
     "One or more of the capability bits passed to the callback function are incorrect."},
    {DDERR_INVALIDCLIPLIST,
     "DirectDraw does not support the provided clip list."},
    {DDERR_INVALIDDIRECTDRAWGUID,
     "The globally unique identifier (GUID) passed to the DirectDrawCreate function is not a valid DirectDraw driver identifier."},
    {DDERR_INVALIDMODE,
     "DirectDraw does not support the requested mode."},
    {DDERR_INVALIDOBJECT,
     "DirectDraw received a pointer that was an invalid DirectDraw object."},
    {DDERR_INVALIDPARAMS,
     "One or more of the parameters passed to the method are incorrect."},
    {DDERR_INVALIDPIXELFORMAT,
     "The pixel format was invalid as specified."},
    {DDERR_INVALIDPOSITION,
     "The position of the overlay on the destination is no longer legal."},
    {DDERR_INVALIDRECT,
     "The provided rectangle was invalid."},
    {DDERR_INVALIDSTREAM,
     "The specified stream contains invalid data."},
    {DDERR_INVALIDSURFACETYPE,
     "The requested operation could not be performed because the surface was of the wrong type."},
    {DDERR_LOCKEDSURFACES,
     "One or more surfaces are locked, causing the failure of the requested operation."},
    {DDERR_MOREDATA,
     "There is more data available than the specified buffer size can hold."},
    {DDERR_NO3D,
     "No 3-D hardware or emulation is present."},
    {DDERR_NOALPHAHW,
     "No alpha acceleration hardware is present or available, causing the failure of the requested operation."},
    {DDERR_NOBLTHW,
     "No blitter hardware is present."},
    {DDERR_NOCLIPLIST,
     "No clip list is available."},
    {DDERR_NOCLIPPERATTACHED,
     "No DirectDrawClipper object is attached to the surface object."},
    {DDERR_NOCOLORCONVHW,
     "The operation cannot be carried out because no color-conversion hardware is present or available."},
    {DDERR_NOCOLORKEY,
     "The surface does not currently have a color key."},
    {DDERR_NOCOLORKEYHW,
     "The operation cannot be carried out because there is no hardware support for the destination color key."},
    {DDERR_NOCOOPERATIVELEVELSET,
     "A create function is called without the IDirectDraw4::SetCooperativeLevel method being called."},
    {DDERR_NODC,
     "No DC has ever been created for this surface."},
    {DDERR_NODDROPSHW,
     "No DirectDraw raster operation (ROP) hardware is available."},
    {DDERR_NODIRECTDRAWHW,
     "Hardware-only DirectDraw object creation is not possible; the driver does not support any hardware."},
    {DDERR_NODIRECTDRAWSUPPORT,
     "DirectDraw support is not possible with the current display driver."},
    {DDERR_NOEMULATION,
     "Software emulation is not available."},
    {DDERR_NOEXCLUSIVEMODE,
     "The operation requires the application to have exclusive mode, but the application does not have exclusive mode."},
    {DDERR_NOFLIPHW,
     "Flipping visible surfaces is not supported."},
    {DDERR_NOFOCUSWINDOW,
     "An attempt was made to create or set a device window without first setting the focus window."},
    {DDERR_NOGDI,
     "No GDI is present."},
    {DDERR_NOHWND,
     "Clipper notification requires a window handle, or no window handle has been previously set as the cooperative level window handle."},
    {DDERR_NOMIPMAPHW,
     "The operation cannot be carried out because no mipmap capable texture mapping hardware is present or available."},
    {DDERR_NOMIRRORHW,
     "The operation cannot be carried out because no mirroring hardware is present or available."},
    {DDERR_NONONLOCALVIDMEM,
     "An attempt was made to allocate non-local video memory from a device that does not support non-local video memory."},
    {DDERR_NOOPTIMIZEHW,
     "The device does not support optimized surfaces."},
    {DDERR_NOOVERLAYDEST,
     "The IDirectDrawSurface4::GetOverlayPosition method is called on an overlay that the IDirectDrawSurface4::UpdateOverlay method has not been called on to establish a destination."},
    {DDERR_NOOVERLAYHW,
     "The operation cannot be carried out because no overlay hardware is present or available."},
    {DDERR_NOPALETTEATTACHED,
     "No palette object is attached to this surface."},
    {DDERR_NOPALETTEHW,
     "There is no hardware support for 16- or 256-color palettes."},
    {DDERR_NORASTEROPHW,
     "The operation cannot be carried out because no appropriate raster operation hardware is present or available."},
    {DDERR_NOROTATIONHW,
     "The operation cannot be carried out because no rotation hardware is present or available."},
    {DDERR_NOSTRETCHHW,
     "The operation cannot be carried out because there is no hardware support for stretching."},
    {DDERR_NOT4BITCOLOR,
     "The DirectDrawSurface object is not using a 4-bit color palette and the requested operation requires a 4-bit color palette."},
    {DDERR_NOT4BITCOLORINDEX,
     "The DirectDrawSurface object is not using a 4-bit color index palette and the requested operation requires a 4-bit color index palette."},
    {DDERR_NOT8BITCOLOR,
     "The DirectDrawSurface object is not using an 8-bit color palette and the requested operation requires an 8-bit color palette."},
    {DDERR_NOTAOVERLAYSURFACE,
     "An overlay component is called for a non-overlay surface."},
    {DDERR_NOTEXTUREHW,
     "The operation cannot be carried out because no texture-mapping hardware is present or available."},
    {DDERR_NOTFLIPPABLE,
     "An attempt has been made to flip a surface that cannot be flipped."},
    {DDERR_NOTFOUND,
     "The requested item was not found."},
    {DDERR_NOTINITIALIZED,
     "An attempt was made to call an interface method of a DirectDraw object created by CoCreateInstance before the object was initialized."},
    {DDERR_NOTLOADED,
     "The surface is an optimized surface, but it has not yet been allocated any memory."},
    {DDERR_NOTLOCKED,
     "An attempt is made to unlock a surface that was not locked."},
    {DDERR_NOTPAGELOCKED,
     "An attempt is made to page unlock a surface with no outstanding page locks."},
    {DDERR_NOTPALETTIZED,
     "The surface being used is not a palette-based surface."},
    {DDERR_NOVSYNCHW,
     "The operation cannot be carried out because there is no hardware support for vertical blank synchronized operations."},
    {DDERR_NOZBUFFERHW,
     "The operation to create a z-buffer in display memory or to perform a blit using a z-buffer cannot be carried out because there is no hardware support for z-buffers."},
    {DDERR_NOZOVERLAYHW,
     "The overlay surfaces cannot be z-layered based on the z-order because the hardware does not support z-ordering of overlays."},
    {DDERR_OUTOFCAPS,
     "The hardware needed for the requested operation has already been allocated."},
    {DDERR_OUTOFMEMORY,
     "DirectDraw does not have enough memory to perform the operation."},
    {DDERR_OUTOFVIDEOMEMORY,
     "DirectDraw does not have enough display memory to perform the operation."},
    {DDERR_OVERLAPPINGRECTS,
     "Operation could not be carried out because the source and destination rectangles are on the same surface and overlap each other."},
    {DDERR_OVERLAYCANTCLIP,
     "The hardware does not support clipped overlays."},
    {DDERR_OVERLAYCOLORKEYONLYONEACTIVE,
     "An attempt was made to have more than one color key active on an overlay."},
    {DDERR_OVERLAYNOTVISIBLE,
     "The IDirectDrawSurface4::GetOverlayPosition method is called on a hidden overlay."},
    {DDERR_PALETTEBUSY,
     "Access to this palette is refused because the palette is locked by another thread."},
    {DDERR_PRIMARYSURFACEALREADYEXISTS,
     "This process has already created a primary surface."},
    {DDERR_REGIONTOOSMALL,
     "The region passed to the IDirectDrawClipper::GetClipList method is too small."},
    {DDERR_SURFACEALREADYATTACHED,
     "An attempt was made to attach a surface to another surface to which it is already attached."},
    {DDERR_SURFACEALREADYDEPENDENT,
     "An attempt was made to make a surface a dependency of another surface to which it is already dependent."},
    {DDERR_SURFACEBUSY,
     "Access to the surface is refused because the surface is locked by another thread."},
    {DDERR_SURFACEISOBSCURED,
     "Access to the surface is refused because the surface is obscured."},
    {DDERR_SURFACELOST,
     "Access to the surface is refused because the surface memory is gone. Call the IDirectDrawSurface4::Restore method on this surface to restore the memory associated with it."},
    {DDERR_SURFACENOTATTACHED,
     "The requested surface is not attached."},
    {DDERR_TOOBIGHEIGHT,
     "The height requested by DirectDraw is too large."},
    {DDERR_TOOBIGSIZE,
     "The size requested by DirectDraw is too large. However, the individual height and width are valid sizes."},
    {DDERR_TOOBIGWIDTH,
     "The width requested by DirectDraw is too large."},
    {DDERR_UNSUPPORTED,
     "The operation is not supported."},
    {DDERR_UNSUPPORTEDFORMAT,
     "The pixel format requested is not supported by DirectDraw."},
    {DDERR_UNSUPPORTEDMASK,
     "The bitmask in the pixel format requested is not supported by DirectDraw."},
    {DDERR_UNSUPPORTEDMODE,
     "The display is currently in an unsupported mode."},
    {DDERR_VERTICALBLANKINPROGRESS,
     "A vertical blank is in progress."},
    {DDERR_VIDEONOTACTIVE,
     "The video port is not active."},
    {DDERR_WASSTILLDRAWING,
     "The previous blit operation that is transferring information to or from this surface is incomplete."},
    {DDERR_WRONGMODE,
     "This surface cannot be restored because it was created in a different mode."},
    {DDERR_XALIGN,
     "The provided rectangle was not horizontally aligned on a required boundary."},
    {D3DERR_BADMAJORVERSION,
     "The service you requested is unavailable in this major version of DirectX. (A \"major version\" denotes a primary release, such as DirectX 6.0.)"},
    {D3DERR_BADMINORVERSION,
     "The service you requested is available in this major version of DirectX, but not in this minor version. Get the latest version of the component runtime from Microsoft. (A \"minor version\" denotes a secondary release, such as DirectX 6.1.)"},
    {D3DERR_COLORKEYATTACHED,
     "The application attempted to create a texture with a surface that uses a color key for transparency."},
    {D3DERR_CONFLICTINGTEXTUREFILTER,
     "The current texture filters cannot be used together."},
    {D3DERR_CONFLICTINGTEXTUREPALETTE,
     "The current textures cannot be used simultaneously. This generally occurs when a multi-texture device requires that all palettized textures simultaneously enabled also share the same palette."},
    {D3DERR_CONFLICTINGRENDERSTATE,
     "The currently set render states cannot be used together."},
    {D3DERR_DEVICEAGGREGATED,
     "The IDirect3DDevice3::SetRenderTarget method was called on a device that was retrieved from the render target surface."},
    {D3DERR_EXECUTE_CLIPPED_FAILED,
     "The execute buffer could not be clipped during execution."},
    {D3DERR_EXECUTE_CREATE_FAILED,
     "The execute buffer could not be created. This typically occurs when no memory is available to allocate the execute buffer."},
    {D3DERR_EXECUTE_DESTROY_FAILED,
     "The memory for the execute buffer could not be deallocated."},
    {D3DERR_EXECUTE_FAILED,
     "The contents of the execute buffer are invalid and cannot be executed."},
    {D3DERR_EXECUTE_LOCK_FAILED,
     "The execute buffer could not be locked."},
    {D3DERR_EXECUTE_LOCKED,
     "The operation requested by the application could not be completed because the execute buffer is locked."},
    {D3DERR_EXECUTE_NOT_LOCKED,
     "The execute buffer could not be unlocked because it is not currently locked."},
    {D3DERR_EXECUTE_UNLOCK_FAILED,
     "The execute buffer could not be unlocked."},
    {D3DERR_INITFAILED,
     "A rendering device could not be created because the new device could not be initialized."},
    {D3DERR_INBEGIN,
     "The requested operation cannot be completed while scene rendering is taking place. Try again after the scene is completed and the IDirect3DDevice::EndScene method (or equivalent method) is called."},
    {D3DERR_INVALID_DEVICE,
     "The requested device type is not valid."},
    {D3DERR_INVALIDCURRENTVIEWPORT,
     "The currently selected viewport is not valid."},
    {D3DERR_INVALIDMATRIX,
     "The requested operation could not be completed because the combination of the currently set world, view, and projection matrices is invalid (the determinant of the combined matrix is zero)."},
    {D3DERR_INVALIDPALETTE,
     "The palette associated with a surface is invalid."},
    {D3DERR_INVALIDPRIMITIVETYPE,
     "The primitive type specified by the application is invalid."},
    {D3DERR_INVALIDRAMPTEXTURE,
     "Ramp mode is being used and the texture handle in the current material does not match the current texture handle that is set as a render state."},
    {D3DERR_INVALIDVERTEXFORMAT,
     "The combination of flexible vertex format flags specified by the application is not valid."},
    {D3DERR_INVALIDVERTEXTYPE,
     "The vertex type specified by the application is invalid."},
    {D3DERR_LIGHT_SET_FAILED,
     "The attempt to set lighting parameters for a light object failed."},
    {D3DERR_LIGHTHASVIEWPORT,
     "The requested operation failed because the light object is associated with another viewport."},
    {D3DERR_LIGHTNOTINTHISVIEWPORT,
     "The requested operation failed because the light object has not been associated with this viewport."},
    {D3DERR_MATERIAL_CREATE_FAILED,
     "The material could not be created. This typically occurs when no memory is available to allocate for the material."},
    {D3DERR_MATERIAL_DESTROY_FAILED,
     "The memory for the material could not be deallocated."},
    {D3DERR_MATERIAL_GETDATA_FAILED,
     "The material parameters could not be retrieved."},
    {D3DERR_MATERIAL_SETDATA_FAILED,
     "The material parameters could not be set."},
    {D3DERR_MATRIX_CREATE_FAILED,
     "The matrix could not be created. This can occur when no memory is available to allocate for the matrix."},
    {D3DERR_MATRIX_DESTROY_FAILED,
     "The memory for the matrix could not be deallocated."},
    {D3DERR_MATRIX_GETDATA_FAILED,
     "The matrix data could not be retrieved. This can occur when the matrix was not created by the current device."},
    {D3DERR_MATRIX_SETDATA_FAILED,
     "The matrix data could not be set. This can occur when the matrix was not created by the current device."},
    {D3DERR_NOCURRENTVIEWPORT,
     "The viewport parameters could not be retrieved because none have been set."},
    {D3DERR_NOTINBEGIN,
     "The requested rendering operation could not be completed because scene rendering has not begun. Call IDirect3DDevice3::BeginScene to begin rendering then try again."},
    {D3DERR_NOVIEWPORTS,
     "The requested operation failed because the device currently has no viewports associated with it."},
    {D3DERR_SCENE_BEGIN_FAILED,
     "Scene rendering could not begin."},
    {D3DERR_SCENE_END_FAILED,
     "Scene rendering could not be completed."},
    {D3DERR_SCENE_IN_SCENE,
     "Scene rendering could not begin because a previous scene was not completed by a call to the IDirect3DDevice3::EndScene method."},
    {D3DERR_SCENE_NOT_IN_SCENE,
     "Scene rendering could not be completed because a scene was not started by a previous call to the IDirect3DDevice3::BeginScene method."},
    {D3DERR_SETVIEWPORTDATA_FAILED,
     "The viewport parameters could not be set."},
    {D3DERR_STENCILBUFFER_NOTPRESENT,
     "The requested stencil buffer operation could not be completed because there is no stencil buffer attached to the render target surface."},
    {D3DERR_SURFACENOTINVIDMEM,
     "The device could not be created because the render target surface is not located in video-memory. (Hardware-accelerated devices require video-memory render target surfaces.)"},
    {D3DERR_TEXTURE_BADSIZE,
     "The dimensions of a current texture are invalid. This can occur when an application attempts to use a texture that has non-power-of-two dimensions with a device that requires them."},
    {D3DERR_TEXTURE_CREATE_FAILED,
     "The texture handle for the texture could not be retrieved from the driver."},
    {D3DERR_TEXTURE_DESTROY_FAILED,
     "The device was unable to deallocate the texture memory."},
    {D3DERR_TEXTURE_GETSURF_FAILED,
     "The DirectDraw surface used to create the texture could not be retrieved."},
    {D3DERR_TEXTURE_LOAD_FAILED,
     "The texture could not be loaded."},
    {D3DERR_TEXTURE_LOCK_FAILED,
     "The texture could not be locked."},
    {D3DERR_TEXTURE_LOCKED,
     "The requested operation could not be completed because the texture surface is currently locked."},
    {D3DERR_TEXTURE_NO_SUPPORT,
     "The device does not support texture mapping."},
    {D3DERR_TEXTURE_NOT_LOCKED,
     "The requested operation could not be completed because the texture surface is not locked."},
    {D3DERR_TEXTURE_SWAP_FAILED,
     "The texture handles could not be swapped."},
    {D3DERR_TEXTURE_UNLOCK_FAILED,
     "The texture surface could not be unlocked."},
    {D3DERR_TOOMANYOPERATIONS,
     "The application is requesting more texture filtering operations than the device supports."},
    {D3DERR_TOOMANYPRIMITIVES,
     "The device is unable to render the provided quantity of primitives in a single pass."},
    {D3DERR_UNSUPPORTEDALPHAARG,
     "The device does not support one of the specified texture blending arguments for the alpha channel."},
    {D3DERR_UNSUPPORTEDALPHAOPERATION,
     "The device does not support one of the specified texture blending operations for the alpha channel."},
    {D3DERR_UNSUPPORTEDCOLORARG,
     "The device does not support the one of the specified texture blending arguments for color values."},
    {D3DERR_UNSUPPORTEDCOLOROPERATION,
     "The device does not support the one of the specified texture blending operations for color values."},
    {D3DERR_UNSUPPORTEDFACTORVALUE,
     "The specified texture factor value is not supported by the device."},
    {D3DERR_UNSUPPORTEDTEXTUREFILTER,
     "The specified texture filter is not supported by the device."},
    {D3DERR_VBUF_CREATE_FAILED,
     "The vertex buffer could not be created. This can happen when there is insufficient memory to allocate a vertex buffer."},
    {D3DERR_VERTEXBUFFERLOCKED,
     "The requested operation could not be completed because the vertex buffer is locked."},
    {D3DERR_VERTEXBUFFEROPTIMIZED,
     "The requested operation could not be completed because the vertex buffer is optimized. (The contents of optimized vertex buffers are driver specific, and considered private.)"},
    {D3DERR_VIEWPORTDATANOTSET,
     "The requested operation could not be completed because viewport parameters have not yet been set. Set the viewport parameters by calling IDirect3DViewport3::SetViewport method and try again."},
    {D3DERR_VIEWPORTHASNODEVICE,
     "The requested operation could not be completed because the viewport has not yet been associated with a device. Associate the viewport with a rendering device by calling IDirect3DDevice3::AddViewport and try again."},
    {D3DERR_WRONGTEXTUREFORMAT,
     "The pixel format of the texture surface is not valid."},
    {D3DERR_ZBUFF_NEEDS_SYSTEMMEMORY,
     "The requested operation could not be completed because the specified device requires system-memory depth-buffer surfaces. (Software rendering devices require system-memory depth buffers.)"},
    {D3DERR_ZBUFF_NEEDS_VIDEOMEMORY,
     "The requested operation could not be completed because the specified device requires video-memory depth-buffer surfaces. (Hardware-accelerated devices require video-memory depth buffers.)"},
    {D3DERR_ZBUFFER_NOTPRESENT,
     "The requested operation could not be completed because the render target surface does not have an attached depth buffer."},
};

// FUNCTION: HOTWHEELS 0x00446810
Adapter::Adapter(Adapter *list, GUID *guid, char *name, char *description)
{
    next = 0;
    while (list) {
        if (!list->next)
            break;
        list = list->next;
    }
    if (list)
        list->next = this;
    modes = 0;
    canDraw = false;
    can3d = false;
    isDefault = false;
    this->name = strdup(name);
    this->description = strdup(description);
    logPrint("DXdevice     ", description);
    if (!guid)
        isDefault = true;
    else
        this->guid = *guid;
}

// FUNCTION: HOTWHEELS 0x004468a0
Adapter::~Adapter()
{
    if (next)
        delete next;
    while (modes)
        delete modes;
    free(name);
    name = 0;
    free(description);
    description = 0;
}

HRESULT CALLBACK modeFound(DDSURFACEDESC2 *desc, void *adapter);

/* Find out what the adapter can do. */
// FUNCTION: HOTWHEELS 0x00446910
HRESULT Adapter::Test(HWND window)
{
    IDirectDraw *base = 0;
    IDirectDraw4 *ddraw = 0;
    IDirect3D3 *d3d = 0;
    IDirectDrawSurface4 *surface;
    IDirect3DDevice3 *device;
    DDSURFACEDESC2 desc;
    HRESULT result;

    result = DirectDrawCreate(isDefault ? 0 : &guid, &base, 0);
    if (result < 0)
        return result;
    result = base->QueryInterface(IID_IDirectDraw4, (void **)&ddraw);
    base->Release();
    base = 0;
    if (result < 0)
        return result;
    result = ddraw->SetCooperativeLevel(window, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT);
    if (result < 0) {
        ddraw->Release();
        return result;
    }
    canDraw = true;
    ddraw->EnumDisplayModes(0, 0, this, modeFound);
    result = ddraw->QueryInterface(IID_IDirect3D3, (void **)&d3d);
    if (result < 0) {
        ddraw->Release();
        return result;
    }
    result = ddraw->SetDisplayMode(640, 480, 16, 0, 0);
    if (result < 0) {
        d3d->Release();
        ddraw->Release();
        return result;
    }
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS;
    desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_3DDEVICE;
    result = ddraw->CreateSurface(&desc, &surface, 0);
    if (result < 0) {
        d3d->Release();
        ddraw->Release();
        return result;
    }
    result = d3d->CreateDevice(IID_IDirect3DHALDevice, surface, &device, 0);
    if (result < 0) {
        surface->Release();
        d3d->Release();
        ddraw->Release();
        return result;
    }
    device->Release();
    surface->Release();
    d3d->Release();
    result = ddraw->Release();
    can3d = true;
    return result;
}

// FUNCTION: HOTWHEELS 0x00446b00
HRESULT CALLBACK modeFound(DDSURFACEDESC2 *desc, void *adapter)
{
    new VideoMode(&((Adapter *)adapter)->modes, desc);
    return DDENUMRET_OK;
}

/* The mode closest to a size, a shape and a number of bits. 8 bits must be 8 bits. */
// FUNCTION: HOTWHEELS 0x00446b70
VideoMode *Adapter::FindMode(int w, int h, int bits)
{
    VideoMode *mode;
    int bestDistance = 0x7fffffff;
    VideoMode *best = 0;
    int ratio = w * 1000 / h;

    for (mode = modes; mode; mode = mode->next) {
        int dw = w - mode->desc.dwWidth;
        int dh = h - mode->desc.dwHeight;
        int dr = ratio - mode->desc.dwWidth * 1000 / mode->desc.dwHeight;
        int db = bits - mode->desc.ddpfPixelFormat.dwRGBBitCount;

        if (bits == 8) {
            if (dr * dr + dh * dh + dw * dw < bestDistance && mode->desc.ddpfPixelFormat.dwRGBBitCount == bits) {
                best = mode;
                bestDistance = dr * dr + dh * dh + dw * dw;
            }
        } else {
            if (db * db + dr * dr + dh * dh + dw * dw < bestDistance && mode->desc.ddpfPixelFormat.dwRGBBitCount != 8) {
                best = mode;
                bestDistance = db * db + dr * dr + dh * dh + dw * dw;
            }
        }
    }
    return best;
}

// FUNCTION: HOTWHEELS 0x00446c60
VideoMode::VideoMode(VideoMode **list, DDSURFACEDESC2 *desc)
{
    VideoMode *entry = *list;
    VideoMode *last = 0;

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
    this->desc = *desc;
}

// FUNCTION: HOTWHEELS 0x00446cc0
VideoMode::~VideoMode()
{
    if (list)
        *list = next;
}

BOOL CALLBACK adapterFound(GUID *guid, char *description, char *name, void *owner, HMONITOR monitor);

// FUNCTION: HOTWHEELS 0x00446cd0
DDraw::DDraw()
{
    ddraw = 0;
    adapters = 0;
    primary = 0;
    backBuffer = 0;
    offscreen = 0;
    temporary = 0;
    screenPalette = 0;
    adapter2d = 0;
    adapter3d = 0;
    active = false;
    hardware = false;
    locked = false;
    drawing = false;
    ready = false;
    height = 0;
    width = 0;
    memset(palette, 0, sizeof(palette));
    blackIndex = 0;
    DirectDrawEnumerateEx(adapterFound, this, DDENUM_NONDISPLAYDEVICES);
}

// FUNCTION: HOTWHEELS 0x00446d50
BOOL CALLBACK adapterFound(GUID *guid, char *description, char *name, void *owner, HMONITOR monitor)
{
    Adapter *adapter = new Adapter(((DDraw *)owner)->adapters, guid, name, description);

    if (!((DDraw *)owner)->adapters)
        ((DDraw *)owner)->adapters = adapter;
    return TRUE;
}

// FUNCTION: HOTWHEELS 0x00446e10
DDraw::~DDraw()
{
    Release();
    if (adapters)
        delete adapters;
}

/* Test all adapters and choose one for each renderer. */
// FUNCTION: HOTWHEELS 0x00446eb0
void DDraw::Init()
{
    Adapter *adapter;

    for (adapter = adapters; adapter; adapter = adapter->next) {
        HRESULT result = adapter->Test(dd.window);
        if (result < 0)
            Error(result, "DXdraw (init) ");
        if (adapter->canDraw) {
            if (!adapter2d && adapter->isDefault)
                adapter2d = adapter;
            if (adapter->can3d)
                adapter3d = adapter;
        }
    }
}

// FUNCTION: HOTWHEELS 0x00446f40
bool DDraw::Create(bool hardware)
{
    IDirectDraw *base = 0;
    Adapter *adapter;

    this->hardware = hardware;
    if (hardware)
        adapter = adapter3d;
    else
        adapter = adapter2d;
    if (adapter) {
        logPrint("DXdraw (init)", adapter->description);
        result = DirectDrawCreate(adapter->isDefault ? 0 : &adapter->guid, &base, 0);
        if (result < 0) {
            Error(result, "DXdraw (init)");
        } else {
            result = base->QueryInterface(IID_IDirectDraw4, (void **)&ddraw);
            base->Release();
            base = 0;
            if (result < 0) {
                Error(result, "DXdraw (init)");
            } else {
                if (this->hardware) {
                    logPrint("DXdraw (init)", "Direct3D requested.");
                    d3d = new D3d(this);
                    if (!d3d->Create(dd.window)) {
                        ddraw->Release();
                        ddraw = 0;
                        delete d3d;
                        d3d = 0;
                        return false;
                    }
                    logPrint("DXdraw (init)", "Direct3D found.");
                } else {
                    logPrint("DXdraw (init)", "Software rendering.");
                }
                if (ddraw && (!this->hardware || d3d)) {
                    result = ddraw->SetCooperativeLevel(dd.window, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT);
                    if (result < 0) {
                        Error(result, "DXdraw (init)");
                        if (ddraw) {
                            ddraw->Release();
                            ddraw = 0;
                        }
                        if (d3d) {
                            d3d->ReleaseDevice();
                            d3d = 0;
                        }
                    } else {
                        ready = true;
                        return true;
                    }
                } else if (ddraw) {
                    ddraw->Release();
                    ddraw = 0;
                }
            }
        }
    }
    return false;
}

// FUNCTION: HOTWHEELS 0x004471c0
void DDraw::Release()
{
    ready = false;
    if (ddraw) {
        ReleaseSurfaces();
        delete d3d;
        d3d = 0;
        ddraw->Release();
        ddraw = 0;
    }
}

// FUNCTION: HOTWHEELS 0x00447210
void DDraw::ReleaseSurfaces()
{
    if (screenPalette) {
        screenPalette->Release();
        screenPalette = 0;
    }
    if (hardware && d3d)
        d3d->ReleaseDevice();
    if (temporary) {
        temporary->Release();
        temporary = 0;
    }
    if (offscreen) {
        offscreen->Release();
        offscreen = 0;
    }
    if (backBuffer) {
        backBuffer->Release();
        backBuffer = 0;
    }
    if (primary) {
        primary->Release();
        primary = 0;
    }
}

/* Get lost surfaces back. */
// FUNCTION: HOTWHEELS 0x004472a0
bool DDraw::Restore()
{
    if (primary) {
        result = primary->Restore();
        if (result < 0)
            return false;
    }
    if (offscreen) {
        result = offscreen->Restore();
        if (result < 0)
            return false;
    }
    return SetPalette();
}

// FUNCTION: HOTWHEELS 0x004472e0
VideoMode *DDraw::FindMode(int size, bool hardware)
{
    Adapter *adapter;

    if (hardware || this->hardware)
        adapter = adapter3d;
    else
        adapter = adapter2d;
    if (!adapter)
        return 0;
    switch (size) {
    case 0:
        return adapter->FindMode(320, 240, hardware || this->hardware ? 16 : 8);
    case 1:
        return adapter->FindMode(640, 480, hardware || this->hardware ? 16 : 8);
    case 2:
        return adapter->FindMode(800, 600, hardware || this->hardware ? 16 : 8);
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x004473a0
bool DDraw::SetMode(u_short w, u_short h, char bpp)
{
    DDSURFACEDESC2 desc;
    DDSCAPS2 caps;
    char text[100];

    if (offscreen && temporary && w == width && h == height && bpp == format.dwRGBBitCount) {
        Clear();
        Show();
        Show();
        return true;
    }
    width = w;
    height = h;
    ReleaseSurfaces();
    result = ddraw->SetDisplayMode(w, h, bpp, 0, 0);
    if (result < 0) {
        Error(result, "Set Display : ");
        sprintf(text, " ( %ix%ix%i ) ", w, h, bpp);
        logPrint("Set Display Failed!!", text);
        return false;
    }
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
    if (hardware)
        desc.ddsCaps.dwCaps |= DDSCAPS_3DDEVICE;
    desc.dwBackBufferCount = 1;
    result = ddraw->CreateSurface(&desc, &primary, 0);
    if (result < 0) {
        Error(result, "Primary Surface : ");
        return false;
    }
    caps.dwCaps = DDSCAPS_BACKBUFFER;
    result = primary->GetAttachedSurface(&caps, &backBuffer);
    if (result < 0) {
        Error(result, "Back Buffer : ");
        return false;
    }
    memset(&format, 0, sizeof(format));
    format.dwSize = sizeof(format);
    if (primary->GetPixelFormat(&format) < 0) {
        Error(result, "PixFormat : ");
        return false;
    }
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    desc.dwWidth = w;
    desc.dwHeight = h;
    desc.ddpfPixelFormat = format;
    result = ddraw->CreateSurface(&desc, &offscreen, 0);
    if (result < 0) {
        Error(result, "OffScreen Surface : ");
        offscreen = 0;
        return false;
    }
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    desc.dwWidth = w;
    desc.dwHeight = h;
    desc.ddpfPixelFormat = format;
    result = ddraw->CreateSurface(&desc, &temporary, 0);
    if (result < 0) {
        Error(result, "Temporary Surface : ");
        temporary = 0;
        return false;
    }
    if (hardware && d3d && !d3d->CreateDevice())
        return false;
    Clear();
    OffscreenToBack();
    Flip();
    OffscreenToBack();
    Flip();
    if (!hardware) {
        for (int i = 0; i < 256; i++)
            palette[i].r = palette[i].g = palette[i].b = 0;
        SetPalette();
    }
    return true;
}

// FUNCTION: HOTWHEELS 0x00447a30
bool DDraw::SetPalette()
{
    if (!hardware) {
        if (screenPalette) {
            result = screenPalette->SetEntries(0, 0, 256, (PALETTEENTRY *)palette);
            if (result < 0) {
                logPrint("FATAL ERROR!", "Palette set error");
                Error(result, "Palette   ");
                return false;
            }
        } else {
            result = ddraw->CreatePalette(DDPCAPS_8BIT | DDPCAPS_ALLOW256, (PALETTEENTRY *)palette, &screenPalette, 0);
            if (result < 0) {
                logPrint("FATAL ERROR!", "Palette creation error");
                Error(result, "Palette   ");
                return false;
            }
            if (primary)
                primary->SetPalette(screenPalette);
        }
    }
    return true;
}

// FUNCTION: HOTWHEELS 0x00447b40
void DDraw::ClearPalette()
{
    int i;

    for (i = 0; i < 256; i++)
        palette[i].r = palette[i].g = palette[i].b = 0;
}

/* Get at the pixels of the off-screen and the temporary surface. */
// FUNCTION: HOTWHEELS 0x00447b60
bool DDraw::Lock()
{
    DDSURFACEDESC2 desc;

    if (locked)
        return true;
    if (!primary || !temporary || !offscreen)
        return false;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    result = offscreen->Lock(0, &desc, 0, 0);
    if (result < 0)
        return false;
    pixels = (u_char *)desc.lpSurface;
    width = desc.dwWidth;
    height = desc.dwHeight;
    pitch = desc.lPitch;
    result = temporary->Lock(0, &desc, 0, 0);
    if (result < 0) {
        offscreen->Unlock(0);
        return false;
    }
    temporaryPixels = (u_char *)desc.lpSurface;
    temporaryPitch = desc.lPitch;
    locked = true;
    return true;
}

// FUNCTION: HOTWHEELS 0x00447c40
bool DDraw::Unlock()
{
    if (locked) {
        locked = false;
        result = offscreen->Unlock(0);
        if (result < 0)
            return false;
        result = temporary->Unlock(0);
        if (result < 0)
            return false;
        temporaryPixels = 0;
        pixels = 0;
    }
    return true;
}

// FUNCTION: HOTWHEELS 0x00447ca0
bool DDraw::BeginDraw()
{
    if (drawing)
        return true;
    if (dd.hardware && dd.d3d)
        return d3d->Clear() && (drawing = d3d->BeginScene());
    if (!locked) {
        if (!Lock())
            return false;
        locked = false;
    }
    drawing = true;
    return true;
}

// FUNCTION: HOTWHEELS 0x00447d10
bool DDraw::EndDraw()
{
    if (drawing) {
        drawing = false;
        if (dd.hardware && dd.d3d)
            return d3d->EndScene();
        if (locked) {
            drawing = false;
            return true;
        }
        locked = true;
        return Unlock();
    }
    return true;
}

// FUNCTION: HOTWHEELS 0x00447d90
bool DDraw::WaitBlank()
{
    result = ddraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, 0);
    return succeeded(result);
}

// FUNCTION: HOTWHEELS 0x00447db0
void DDraw::Flip()
{
    if (active) {
        result = primary->Flip(0, DDFLIP_WAIT);
        if (result < 0)
            Error(result, "Flip : ");
    }
}

// FUNCTION: HOTWHEELS 0x00447e10
bool DDraw::OffscreenToBack()
{
    return Copy(offscreen, backBuffer);
}

// FUNCTION: HOTWHEELS 0x00447ec0
bool DDraw::TemporaryToBack()
{
    return Copy(temporary, backBuffer);
}

// FUNCTION: HOTWHEELS 0x00447f70
bool DDraw::BackToOffscreen()
{
    return Copy(backBuffer, offscreen);
}

// FUNCTION: HOTWHEELS 0x00448020
bool DDraw::TemporaryToOffscreen()
{
    return Copy(temporary, offscreen);
}

// FUNCTION: HOTWHEELS 0x004480d0
bool DDraw::Copy(IDirectDrawSurface4 *src, IDirectDrawSurface4 *dst)
{
    RECT rect;
    bool ok;

    rect.left = 0;
    rect.top = 0;
    rect.right = width;
    rect.bottom = height;
    while (1) {
        result = dst->BltFast(0, 0, src, &rect, 0);
        switch (result) {
        case DDERR_SURFACELOST:
            ok = Restore();
            if (!ok)
                return ok;
            break;
        case DDERR_WASSTILLDRAWING:
            break;
        default:
            ok = result == DD_OK;
            return ok;
        }
    }
}

/* Make the off-screen surface black. */
// FUNCTION: HOTWHEELS 0x00448180
void DDraw::Clear()
{
    if (Lock()) {
        int size = (format.dwRGBBitCount >> 3) * width;

        if (size == pitch) {
            memset(pixels, 0, height * size);
        } else {
            for (int y = 0; y < height; y++)
                memset(pixels + pitch * y, 0, size);
        }
        Unlock();
    }
}

/* One pixel in a format, -1 for a format without bits. Green is see-through if that is wanted. */
// FUNCTION: HOTWHEELS 0x00448230
int DDraw::PackColor(u_char r, u_char g, u_char b, TextureFormat *format, bool transparent)
{
    int redBits, greenBits, blueBits;
    int color;

    if (!format->bits)
        return -1;
    if (transparent) {
        if (r < 0x20 && g > 0xfa && b < 0x20)
            return format->alphaMask;
    } else {
        if (!r && !g && !b)
            return format->alphaMask;
    }
    redBits = format->redBits;
    r >>= 8 - redBits;
    greenBits = format->greenBits;
    g >>= 8 - greenBits;
    blueBits = format->blueBits;
    b >>= 8 - blueBits;
    if (format->redFirst)
        color = (r << (greenBits + blueBits)) | (g << blueBits) | b;
    else
        color = (b << (greenBits + redBits)) | (g << redBits) | r;
    if (transparent && !color)
        color = 1;
    return color;
}

// FUNCTION: HOTWHEELS 0x00448340
void DDraw::UnpackColor(TextureFormat *format, DWORD color, u_char *r, u_char *g, u_char *b)
{
    if (format->bits) {
        DWORD red = format->redMask & color;
        DWORD green = format->greenMask & color;
        DWORD blue = format->blueMask & color;

        if (format->redFirst) {
            *r = red >> (format->redBits + format->blueBits + format->greenBits - 8);
            *g = green >> (format->blueBits + format->greenBits - 8);
            *b = blue << (format->blueBits - 8);
        } else {
            *b = blue >> (format->blueBits + format->redBits + format->greenBits - 8);
            *g = green >> (format->redBits + format->greenBits - 8);
            *r = red >> (format->redBits - 8);
        }
    }
}

/* Print a text and the description of a DirectX error. */
// FUNCTION: HOTWHEELS 0x004483f0
void DDraw::Error(int result, char *text)
{
    char *name = 0;

    for (int i = 0; i < ERROR_COUNT; i++) {
        if (errorNames[i].code == result) {
            name = errorNames[i].name;
            if (name)
                break;
        }
    }
    if (text)
        OutputDebugString(text);
    if (name)
        OutputDebugString(name);
}
