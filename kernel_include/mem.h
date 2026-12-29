#ifndef KERNEL_MEM_H
#define KERNEL_MEM_H

#include "shared_include/def.h"

#define NULL ((void*) 0xFFFFFFFF)

typedef struct
{
	u32 size;
	u32 next_address;
} MemoryNode;

void init_heap(void);
void* kmalloc(u32 num_bytes);
void kfree(void* ptr);

u32 __attribute__((stdcall)) get_stack_pointer(void);

#endif
