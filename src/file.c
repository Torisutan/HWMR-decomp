#include <stdio.h>
#include "file.h"
#include "libsn.h"
#include "mem.h"

// FUNCTION: HOTWHEELS 0x00410b10
int PCinit(void)
{
    return 1;
}

// FUNCTION: HOTWHEELS 0x00410b20
FILE *PCopen(char *name, int flags)
{
    FILE *fd;

    if (flags == 1)
        fd = fopen(name, "wb");
    else
        fd = fopen(name, "rb");
    if (!fd)
        return (FILE *)-1;
    return fd;
}

// FUNCTION: HOTWHEELS 0x00410b50
FILE *PCcreat(char *name, int perms)
{
    FILE *fd;

    fd = fopen(name, "wb");
    if (!fd)
        return (FILE *)-1;
    return fd;
}

// FUNCTION: HOTWHEELS 0x00410b70
int PCclose(FILE *fd)
{
    return fclose(fd);
}

// FUNCTION: HOTWHEELS 0x00410b80
int PCread(FILE *fd, char *buff, int len)
{
    return fread(buff, 1, len, fd);
}

// FUNCTION: HOTWHEELS 0x00410ba0
int PCwrite(FILE *fd, char *buff, int len)
{
    return fwrite(buff, 1, len, fd);
}

// FUNCTION: HOTWHEELS 0x00410bc0
int PClseek(FILE *fd, int offset, int mode)
{
    fseek(fd, offset, mode == 0 ? SEEK_SET : mode == 1 ? SEEK_CUR : SEEK_END);
    return ftell(fd);
}

// FUNCTION: HOTWHEELS 0x00410bf0
int fileReadPart(char *name, void *buf, int size, int offset)
{
    FILE *fp;
    fpos_t pos;

    fp = fopen(name, "rb");
    if (!fp)
        return 0;
    pos = offset;
    fsetpos(fp, &pos);
    if (fread(buf, 1, size, fp) != (size_t)size)
        return 0;
    fclose(fp);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00410c60
void *fileLoad(int heap, char *name)
{
    FILE *fp;
    fpos_t pos;
    void *buf;
    int size;

    if (!fileExists(name))
        return 0;
    size = fileSize(name);
    if (!size)
        return 0;
    buf = memAlloc(heap, size);
    if (!buf)
        return 0;
    fp = fopen(name, "rb");
    if (!fp)
        return 0;
    pos = 0;
    fsetpos(fp, &pos);
    if (fread(buf, 1, size, fp) != (size_t)size) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return buf;
}

// FUNCTION: HOTWHEELS 0x00410d60
void *fileLoadSize(int heap, char *name, int *sizeOut)
{
    FILE *fp;
    fpos_t pos;
    void *buf;
    int size;

    if (!fileExists(name)) {
        *sizeOut = 0;
        return 0;
    }
    size = fileSize(name);
    if (!size) {
        *sizeOut = 0;
        return 0;
    }
    *sizeOut = size;
    buf = memAlloc(heap, size);
    if (!buf)
        return 0;
    fp = fopen(name, "rb");
    if (!fp)
        return 0;
    pos = 0;
    fsetpos(fp, &pos);
    if (fread(buf, 1, size, fp) != (size_t)size) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return buf;
}

// FUNCTION: HOTWHEELS 0x00410e80
char *fileLoadText(int heap, char *name)
{
    FILE *fp;
    fpos_t pos;
    char *buf;
    int size;

    if (!fileExists(name))
        return 0;
    size = fileSize(name);
    if (!size)
        return 0;
    buf = memAlloc(heap, size + 1);
    if (!buf)
        return 0;
    fp = fopen(name, "rb");
    if (!fp)
        return 0;
    pos = 0;
    fsetpos(fp, &pos);
    if (fread(buf, 1, size, fp) != (size_t)size) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    buf[size] = 0;
    return buf;
}

// FUNCTION: HOTWHEELS 0x00410f90
int fileSave(char *name, void *buf, int size)
{
    FILE *fp;

    fp = fopen(name, "wb");
    if (!fp)
        return 0;
    if (fwrite(buf, 1, size, fp) != (size_t)size)
        return 0;
    fclose(fp);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00410fe0
int fileSizeFp(FILE *fp)
{
    int pos;
    int size;

    pos = ftell(fp);
    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    fseek(fp, pos, SEEK_SET);
    return size;
}

// FUNCTION: HOTWHEELS 0x00411020
int fileSize(char *name)
{
    FILE *fp;
    int size;

    fp = fopen(name, "r");
    if (!fp)
        return 0;
    size = fileSizeFp(fp);
    fclose(fp);
    return size;
}

// FUNCTION: HOTWHEELS 0x00411070
int fileDelete(char *name)
{
    return remove(name) == 0;
}

// FUNCTION: HOTWHEELS 0x00411090
int fileRename(char *oldName, char *newName)
{
    return rename(oldName, newName) == 0;
}

// FUNCTION: HOTWHEELS 0x004110b0
int fileExists(char *name)
{
    FILE *fp;

    fp = fopen(name, "r");
    if (!fp)
        return 0;
    fclose(fp);
    return 1;
}
