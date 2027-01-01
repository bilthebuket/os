#ifndef SHARED_UTILS_H
#define SHARED_UTILS_H

#include "shared_include/def.h"

void memcp(u8* dest, u8* src, u32 num);

// return value = how much start changes
u32 pad_range(u32* start, u32* length, u32 section_size);
u32 truncate_range(u32* start, u32* length, u32 section_size);

#endif
