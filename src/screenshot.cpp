/* Writes the screen and the texture pages as TGA files. The heap is called "SCREENSHOT"; the other names are inferred. */
#include <windows.h>
#include <stdio.h>
#include "dd.h"
#include "sound.h"
extern "C" {
#include "car.h"
#include "file.h"
#include "mem.h"
#include "object.h"
#include "camera.h"
}
#include "race.h"

// FUNCTION: HOTWHEELS 0x0044b990
void PictureWriter::Init()
{
    heap = memHeapCreate("SCREENSHOT");
}

// FUNCTION: HOTWHEELS 0x0044b9b0
void PictureWriter::WriteTexturePages(char *name)
{
    int i, x, y;

    file = (u_char *)memAlloc(heap, 256 * 256 + 0x312);
    Delete(name);
    for (i = 0; i < MAX_TEXTURES; i++) {
        if (!textures[i])
            break;
        file[0] = 0;
        file[1] = 1;
        file[2] = 1;
        file[3] = 0;
        file[4] = 0;
        file[5] = 0;
        file[6] = 1;
        file[7] = 24;
        file[8] = 0;
        file[9] = 0;
        file[10] = 0;
        file[11] = 0;
        file[12] = 0;
        file[13] = 1;
        file[14] = 0;
        file[15] = 1;
        file[16] = 8;
        file[17] = 0x20;
        for (x = 0; x < 256; x++) {
            file[x * 3 + 18] = dd.palette[x].b;
            file[x * 3 + 19] = dd.palette[x].g;
            file[x * 3 + 20] = dd.palette[x].r;
        }
        for (y = 0; y < 256; y++) {
            for (x = 0; x < 256; x++)
                file[y * 256 + x + 0x312] = textures[i]->pixels[y * 256 + x];
        }
        Save(name, 256 * 256 + 0x312);
    }
    memFree(heap, file);
}

// FUNCTION: HOTWHEELS 0x0044bb70
void PictureWriter::WriteScreen(char *name)
{
    short w = dd.width;
    short h = dd.height;
    int x;
    u_char r, g, b;
    u_short color;

    if (dd.hardware) {
        int y;

        file = (u_char *)memAlloc(heap, (w * h + 6) * 3);
        file[0] = 0;
        file[1] = 0;
        file[2] = 2;
        file[3] = 0;
        file[4] = 0;
        file[5] = 0;
        file[6] = 0;
        file[7] = 0;
        file[8] = 0;
        file[9] = 0;
        file[10] = 0;
        file[11] = 0;
        file[12] = (u_char)w;
        file[13] = w >> 8;
        file[14] = (u_char)h;
        file[15] = h >> 8;
        file[16] = 24;
        file[17] = 0x20;
        TextureFormat format(&dd.format);
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                color = ((u_short *)dd.pixels)[y * dd.pitch / 2 + x];
                UnpackColor(&format, color, &r, &g, &b);
                file[(y * w + x) * 3 + 18] = b;
                file[(y * w + x) * 3 + 19] = g;
                file[(y * w + x) * 3 + 20] = r;
            }
        }
        Save(name, (w * h + 6) * 3);
        memFree(heap, file);
    }
    if (!dd.hardware) {
        int y;

        file = (u_char *)memAlloc(heap, w * h + 0x312);
        file[0] = 0;
        file[1] = 1;
        file[2] = 1;
        file[3] = 0;
        file[4] = 0;
        file[5] = 0;
        file[6] = 1;
        file[7] = 24;
        file[8] = 0;
        file[9] = 0;
        file[10] = 0;
        file[11] = 0;
        file[12] = (u_char)w;
        file[13] = w >> 8;
        file[14] = (u_char)h;
        file[15] = h >> 8;
        file[16] = 8;
        file[17] = 0x20;
        for (x = 0; x < 256; x++) {
            file[x * 3 + 18] = dd.palette[x].b;
            file[x * 3 + 19] = dd.palette[x].g;
            file[x * 3 + 20] = dd.palette[x].r;
        }
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++)
                file[y * w + x + 0x312] = dd.pixels[y * dd.pitch + x];
        }
        Save(name, w * h + 0x312);
        memFree(heap, file);
    }
}

// FUNCTION: HOTWHEELS 0x0044bf50
void PictureWriter::UnpackColor(TextureFormat *format, u_short color, u_char *r, u_char *g, u_char *b)
{
    if (!format->bits)
        return;
    if (format->redFirst) {
        *r = (u_char)((color & format->redMask) >> (format->blueBits + format->greenBits));
        *g = (u_char)((color & format->greenMask) >> format->blueBits);
        *b = (u_char)(color & format->blueMask);
    } else {
        *b = (u_char)((color & format->blueMask) >> (format->redBits + format->greenBits));
        *g = (u_char)((color & format->greenMask) >> format->redBits);
        *r = (u_char)(color & format->redMask);
    }
    *r = *r << (8 - format->redBits);
    *g = *g << (8 - format->greenBits);
    *b = *b << (8 - format->blueBits);
}

// FUNCTION: HOTWHEELS 0x0044c030
void PictureWriter::Save(char *name, int size)
{
    WIN32_FIND_DATA find;
    char path[260];
    HANDLE handle;
    short number = 0;

    while (1) {
        sprintf(path, "%s%d.tga", name, number);
        handle = FindFirstFile(path, &find);
        if (handle == INVALID_HANDLE_VALUE)
            break;
        FindClose(handle);
        number++;
    }
    fileSave(path, file, size);
}

// FUNCTION: HOTWHEELS 0x0044c0b0
void PictureWriter::Delete(char *name)
{
    char path[260];
    short number = 0;

    do {
        sprintf(path, "%s%d.tga", name, number);
        number++;
    } while (DeleteFile(path));
}
