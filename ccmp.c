#include "ccmp.h"
#include <stdlib.h>

/* Initialize the Concept Code Mapping Program */
void ccmp_init(void) {
    printf("Initializing Concept Code Mapping Program version %s\n\n", CCMP_VERSION);
}

/* Build */
int ccmp_build(const char *gccargs, const char *outname) {
    const char *source_file = "buildmap.c";
    if (source_file == NULL || source_file[0] == '\0') {
        printf("Build source file is missing.\n");
        return 1;
    }

    char command[2048];
    if (gccargs && STRCASECMP(gccargs, "FALSE") == 0) {
        gccargs = NULL;
    }

    if (gccargs && gccargs[0] != '\0') {
        snprintf(command, sizeof(command), "gcc \"%s\" %s -o \"%s\"", source_file, gccargs, outname);
    } else {
        snprintf(command, sizeof(command), "gcc \"%s\" -o \"%s\"", source_file, outname);
    }

    printf("Building with command: %s\n", command);
    int status = system(command);
    if (status != 0) {
        printf("Build failed with status %d\n", status);
        return status;
    }
    remove(source_file);
    printf("Build succeeded: %s\n", outname);
    return 0;
}

/* Simple struct to hold offline mappings read from the ini */
typedef struct {
    char *key;
    char *val;
} offline_entry;

static offline_entry *offline_map = NULL;
static int offline_map_count = 0;

/* Load Default ini Config File */
int ccmp_load_default_config(void) {
    dictionary *ini = iniparser_load(DEFAULT_CONFIG);
    if (ini == NULL) {
        printf("Stop. Can't find config file.\n");
        return 1;
    }
    const char *BaseName = iniparser_getstring(ini, "CCMP:BaseName", NULL);
    const char *Author = iniparser_getstring(ini, "CCMP:Author", NULL);
    const char *edate = iniparser_getstring(ini, "CCMP:EditDate", NULL);
    const char *Version = iniparser_getstring(ini, "CCMP:Version", NULL);
    const char *MainFile = iniparser_getstring(ini, "CCMP:MainFile", NULL);
    const char *umu = iniparser_getstring(ini, "CCMP:UnmappingURL", NULL);

    printf("----------- Config Info -----------\n");
    printf("BaseName: %s\n", BaseName ? BaseName : "N/A");
    printf("Author: %s\n", Author ? Author : "N/A");
    printf("EditDate: %s\n", edate ? edate : "N/A");
    printf("Version: %s\n", Version ? Version : "N/A");
    printf("MainFile: %s\n", MainFile ? MainFile : "N/A");
    if (umu == NULL) {
        printf("UnmappingURL: N/A\n");
    } else {
        printf("UnmappingURL: %s\n", umu);
    }

    if (BaseName == NULL || Author == NULL || edate == NULL || Version == NULL) {
        printf("Stop. Config file is missing required fields.\n");
        iniparser_freedict(ini);
        return 1;
    }

    /* If UnmappingURL == FALSE, read Offline section mappings */
    if (umu && STRCASECMP(umu, "FALSE") == 0) {
        int n = iniparser_getsecnkeys(ini, "Offline");
        if (n > 0) {
            const char **keys = malloc(sizeof(const char*) * n);
            if (keys) {
                const char **found = iniparser_getseckeys(ini, "Offline", keys);
                if (found) {
                    offline_map = malloc(sizeof(offline_entry) * n);
                    if (offline_map) {
                        for (int i = 0; i < n; ++i) {
                            const char *full = keys[i];
                            /* keys[i] may be "Offline:token" or just "token" depending on ini parser; use it directly to get value */
                            const char *v = iniparser_getstring(ini, full, NULL);
                            /* extract token name after ':' if present */
                            const char *colon = strchr(full, ':');
                            const char *token = colon ? colon + 1 : full;
                            offline_map[i].key = token ? strdup(token) : strdup("");
                            offline_map[i].val = v ? strdup(v) : strdup("");
                        }
                        offline_map_count = n;
                        printf("Loaded %d offline mapping(s):\n", offline_map_count);
                        for (int i = 0; i < offline_map_count; ++i) {
                            printf("  %s = %s\n", offline_map[i].key, offline_map[i].val);
                        }
                        /* Generate mapping file buildmap.c */
                        FILE *out = fopen("buildmap.c", "w");
                        if (out) {
                            fprintf(out, "#include <stdio.h>\n");
                            for (int j = 0; j < offline_map_count; ++j) {
                                fprintf(out, "#define %s %s\n", offline_map[j].key, offline_map[j].val);
                            }
                            fprintf(out, "#include \"%s\"\n", MainFile ? MainFile : "main.c");
                            fclose(out);
                            printf("Generated mapping file: buildmap.c\n");
                        } else {
                            perror("Failed to write buildmap.c");
                        }
                    }
                }
                free(keys);
            }
        } else {
            printf("Offline section present but empty or not found.\n");
        }
    }

    const char *gccargs = iniparser_getstring(ini, "CCMP:GCCArgs", NULL);
    printf("GCCArgs: %s\n", gccargs ? gccargs : "");
    printf("Now Build.");
    ccmp_build(gccargs, BaseName);
    iniparser_freedict(ini);
    return 0;
}

