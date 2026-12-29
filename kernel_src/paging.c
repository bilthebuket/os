#include "shared_include/paging.h"
#include "shared_include/mem.h"
#include "shared_include/string.h"
#include "kernel_include/paging.h"
#include "kernel_include/global.h"
#include "kernel_include/file.h"
#include "kernel_include/process.h"

// directory with all the page tables and pages not in memory
File paging;

extern void __attribute__((stdcall)) invalidate_tlb_entry(void* addr);

u32 init_process_page_table_directory(void)
{
	u32 err;
	if (err = file_create(&root_directory, "paging", DIRECTORY_FLAG))
	{
		return err;
	}
	if (err = file_open(&paging, &root_directory, "paging"))
	{
		return err;
	}
	return 0;
}

u32 prep_paging_for_new_process(s16 pid)
{
	for (u32 i = 0; i < KERNEL_VIRTUAL_ADDRESS / FRAME_SIZE; i++)
	{
		invalidate_tlb_entry((void*) (i * FRAME_SIZE));
	}

	File f;
	u8 str[NUMBER_MAX_DIGITS];
	int_to_str(pid, str);
	u32 err;
	if (err = file_open(&f, &paging, str))
	{
		return err;
	}
	if (err = file_create(&paging, str, DIRECTORY_FLAG))
	{
		return err;
	}
	if (err = file_open(&f, &paging, str))
	{
		return err;
	}
	if (err = file_create(&f, "page_table", 0))
	{
		return err;
	}
	for (u32 i = 0; i < KERNEL_VIRTUAL_ADDRESS / FRAME_SIZE; i++)
	{
		int_to_str(i * FRAME_SIZE, str);
		if (err = file_create(&f, str, 0))
		{
			return err;
		}
	}

	return 0;
}

u32 free_frame(FrameTableEntry* frame, u32 physical_address)
{
	File f;
	u8 str[NUMBER_MAX_DIGITS];
	int_to_str(frame->pid, str);
	file_open(&f, &paging, str);

	PageDirectoryEntry* page_table = (PageDirectoryEntry*) (KERNEL_INFO_VIRTUAL_ADDRESS + ACTIVE_PT_ADDRESS);

	if (frame->pid == active_process || frame->pid == ROOT_PROCESS)
	{
		page_table[frame->pde_index].metadata &= ~PAGE_PRESENT;
		invalidate_tlb_entry((void*) (frame->pde_index * FRAME_SIZE));
	}
	else
	{
		File f2;
		file_open(&f2, &f, "page_table");

		PageDirectoryEntry buf[PAGING_TABLE_NUM_ENTRIES];
		u32 err = file_read(&f2, (u8*) buf, sizeof(buf));
		if (err)
		{
			return err;
		}
		buf[frame->pde_index].metadata &= ~PAGE_PRESENT;
		err = file_write(&f2, (u8*) buf, sizeof(buf));
		if (err)
		{
			return err;
		}
	}

	File f2;
	int_to_str(frame->pde_index, str);
	file_open(&f2, &f, str);

	u32 store = page_table[PAGING_TABLE_NUM_ENTRIES - 1].combined;
	pde_init(&page_table[PAGING_TABLE_NUM_ENTRIES - 1], physical_address / FRAME_SIZE);
	invalidate_tlb_entry((void*) ((u32) (PAGING_TABLE_NUM_ENTRIES - 1) * FRAME_SIZE));

	u32 err = file_write(&f2, (u8*) ((u32) (PAGING_TABLE_NUM_ENTRIES - 1) * FRAME_SIZE), FRAME_SIZE);
	page_table[PAGING_TABLE_NUM_ENTRIES - 1].combined = store;
	invalidate_tlb_entry((void*) ((u32) (PAGING_TABLE_NUM_ENTRIES - 1) * FRAME_SIZE));

	return err;
}

void map_virtual_to_physical_with_replacement
(
	PageDirectoryEntry* page_table,
	u32 virtual_address,
	u32 size,
	s16 pid,
	u32* physical_addresses
)
{
	FrameTableEntry* frame_table = (FrameTableEntry*) (KERNEL_INFO_VIRTUAL_ADDRESS + FT_ADDRESS);

	u32 pages_needed = 0;
	u32 trimmed_start = virtual_address;
	u32 trimmed_end = virtual_address + size;
	if (trimmed_start % FRAME_SIZE)
	{
		trimmed_start += FRAME_SIZE - trimmed_start % FRAME_SIZE;
		pages_needed++;
	}
	if (trimmed_end % FRAME_SIZE)
	{
		trimmed_end -= trimmed_end % FRAME_SIZE;
		pages_needed++;
	}
	pages_needed += (trimmed_end - trimmed_start) / FRAME_SIZE;

	u32 pages_free = 0;
	for (u32 i = 0; i < PAGING_TABLE_NUM_ENTRIES; i++)
	{
		if (frame_table[i].pid == FRAME_AVAILABLE)
		{
			pages_free++;
		}
	}
	
	for (u32 i = 0; i < PAGING_TABLE_NUM_ENTRIES && pages_needed > pages_free; i++)
	{
		if (frame_table[i].pid != pid && frame_table[i].pid != FRAME_RESERVED && frame_table[i].pid != ROOT_PROCESS)
		{
			if (free_frame(&frame_table[i], i * FRAME_SIZE))
			{
				return;
			}
			frame_table[i].pid = FRAME_AVAILABLE;
			pages_free++;
		}
	}
	for (u32 i = 0; i < PAGING_TABLE_NUM_ENTRIES && pages_needed > pages_free; i++)
	{
		if (frame_table[i].pid != FRAME_RESERVED && frame_table[i].pid != ROOT_PROCESS)
		{
			if (free_frame(&frame_table[i], i * FRAME_SIZE))
			{
				return;
			}
			frame_table[i].pid = FRAME_AVAILABLE;
			pages_free++;
		}
	}

	map_virtual_to_physical(page_table, frame_table, virtual_address, size, pid, physical_addresses);
}

// PFEC = page fault error code
#define PFEC_PRESENT 1

void __attribute__((stdcall)) page_fault_handler(u32 address, u32 error_code)
{
	if (!(error_code & PFEC_PRESENT))
	{
		u32 physical_address;
		map_virtual_to_physical_with_replacement((void*) KERNEL_INFO_VIRTUAL_ADDRESS + ACTIVE_PT_ADDRESS, address, FRAME_SIZE, active_process, &physical_address);
		invalidate_tlb_entry((void*) address);

		File f;
		u8 str[NUMBER_MAX_DIGITS];
		int_to_str(active_process, str);
		file_open(&f, &paging, str);

		File f2;
		int_to_str(address / FRAME_SIZE, str);
		file_open(&f2, &f, str);
		file_read(&f2, (u8*) address, FRAME_SIZE);
	}
}
