/* PC replacement for the PsyQ libsn host file functions, on top of stdio. */
#ifndef LIBSN_H
#define LIBSN_H

#include <stdio.h>

int PCinit(void);
FILE *PCopen(char *name, int flags); /* PsyQ has a third argument, perms */
FILE *PCcreat(char *name, int perms);
int PCclose(FILE *fd);
int PCread(FILE *fd, char *buff, int len);
int PCwrite(FILE *fd, char *buff, int len);
int PClseek(FILE *fd, int offset, int mode);

#endif
