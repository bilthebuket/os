#ifndef TEXT_H
#define TEXT_H

#include "shared_include/def.h"

#define TEXT_BUF_ADDR 0xB8000

void putc(u32 y, u32 x, u8 c, u8 attributes);
void __attribute__((stdcall)) puts(u32 y, u32 x, u8* str, u8 attributes);
void __attribute__((stdcall)) putnum(u32 y, u32 x, u32 num, u8 attributes);
void __attribute__((stdcall)) putb(u8* buf);
void clear_screen(void);
void get_text_dimensions(u32* height, u32* width);

#endif
