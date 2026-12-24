#include "shared_include/constants.h"
#include "shared_include/syscall.h"

void _start(void)
{
	syscall(SYS_PUTS, 1, 0, "hooray", WHITE_TEXT);
}
