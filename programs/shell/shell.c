#include "shared_include/def.h"
#include "shared_include/syscall.h"
#include "shared_include/constants.h"

#define SCREEN_BUF_SIZE (SCREEN_HEIGHT * SCREEN_WIDTH * BYTES_PER_CELL)

u8 screen_buf[SCREEN_BUF_SIZE];

void _start(void)
{
	for (u32 i = 0; i < SCREEN_HEIGHT * SCREEN_WIDTH; i += 2)
	{
		screen_buf[i] = '\0';
		screen_buf[i + 1] = WHITE_TEXT;
	}
	const char* str = "did a thing";
	for (u32 i = 0; str[i] != '\0'; i++)
	{
		screen_buf[i * 2] = str[i];
	}

	syscall(SYS_PUTB, screen_buf);
}
