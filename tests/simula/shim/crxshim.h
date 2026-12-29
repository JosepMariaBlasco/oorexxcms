#ifndef CRXSHIM_H
#define CRXSHIM_H
#include <time.h>
extern char *tzname[2]; extern long timezone; extern int daylight; void tzset(void);
#endif
#include <unistd.h>
#define isatty(f) ((void)(f), 0)
