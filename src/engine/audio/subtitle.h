#ifndef REH2_SUBTITLE_H
#define REH2_SUBTITLE_H

#include <string.h>

// Sound events and dialog scripts use the suffix starting at the second slash.
static inline void GetSubtitleKey(const char* name, char* key)
{
    unsigned int length = strlen(name);
    unsigned int start = 0;
    while (start < length && name[start] != '/')
        ++start;
    ++start;
    while (start < length && name[start] != '/')
        ++start;

    strcpy(key, name + start);
    key[strlen(key) - strlen(".wav")] = 0;
}

#endif
