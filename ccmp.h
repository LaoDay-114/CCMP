#ifndef _CCMP_H_
#define _CCMP_H_

#include <stdio.h>
#include <string.h>
#include "./library/iniparser.h"

#define CCMP_VERSION "1.0.0"
#define DEFAULT_CONFIG "defaultfig.ini"

#ifdef _WIN32
    #define STRCASECMP _stricmp
#else
    #define STRCASECMP strcasecmp
#endif

void ccmp_init(void);
int ccmp_load_default_config(void);
int ccmp_build(const char *source_file, const char *gccargs);

#endif
