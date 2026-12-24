#include "shared_include/mem.h"
#include "kernel_include/process.h"
#include "kernel_include/elf.h"
#include "kernel_include/global.h"
#include "kernel_include/paging.h"

extern void __attribute__((stdcall)) goto_process(u32 stack_address, u32 entry_point);

void process_create(File* elf)
{
	PageDirectoryEntry* page_table = (void*) (KERNEL_INFO_VIRTUAL_ADDRESS + ACTIVE_PT_ADDRESS);
	u32 stack_pointer;
	u32 entry_point;
	load_elf(elf, page_table, &stack_pointer, &entry_point);

	active_process = 1;
	prep_paging_for_new_process(active_process);

	goto_process(stack_pointer, entry_point);
}
