#ifndef SHARED_SYSCALL_H
#define SHARED_SYSCALL_H

#include "shared_include/def.h"

void __attribute__((stdcall)) syscall(u32 call, ...);

#endif
