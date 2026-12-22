#ifndef FILE_H
#define FILE_H

int fileReadPart(char *name, void *buf, int size, int offset);
void *fileLoad(int heap, char *name);
void *fileLoadSize(int heap, char *name, int *sizeOut);
char *fileLoadText(int heap, char *name);
int fileSave(char *name, void *buf, int size);
int fileSizeFp(FILE *fp);
int fileSize(char *name);
int fileDelete(char *name);
int fileRename(char *oldName, char *newName);
int fileExists(char *name);

#endif
