#ifndef KERNEL_ELF_H
#define KERNEL_ELF_H

#include "kernel_include/file.h"
#include "shared_include/paging.h"

u32 load_elf(File* f, PageDirectoryEntry* page_table, u32* stack_pointer, u32* entry_point);

#endif
