#include "shared_include/elf.h"
#include "shared_include/mem.h"
#include "shared_include/paging.h"
#include "kernel_include/paging.h"
#include "kernel_include/file.h"
#include "kernel_include/elf.h"
#include "kernel_include/global.h"
#include "kernel_include/mem.h"

u32 load_elf(File* f, PageDirectoryEntry* page_table, u32* stack_pointer, u32* entry_point)
{
	u32 buf_size = file_get_size(f);
	if (!buf_size)
	{
		return 1;
	}

	u8 buf[buf_size];
	if (file_read(f, buf, buf_size) != buf_size)
	{
		return 1;
	}

	ELFHeader* header = (ELFHeader*) &buf[0];
	u32 elf_total_size;
	if (!elf_read_header(header, &elf_total_size))
	{
		return 1;
	}

	*entry_point = header->entry_point;
	u32 phts_size = header->pht_num_entries * sizeof(ELFProgramHeader);
	ELFProgramHeader* pht = (ELFProgramHeader*) &buf[header->program_header_table];
	u32 stack_page = (KERNEL_VIRTUAL_ADDRESS / FRAME_SIZE) - 1;

	for (u32 i = 0; i < header->pht_num_entries; i++)
	{
		if ((pht[i].virtual_address + pht[i].memory_size) / FRAME_SIZE >= stack_page)
		{
			return 1;
		}
		if (pht[i].type != PHT_LOAD || pht[i].memory_size == 0)
		{
			continue;
		}

		// the size of this buffer does not need to be this big but the difference between this and the optimal buffer size
		// is at most 8 bytes
		u32 physical_addresses[pht[i].memory_size / FRAME_SIZE + 2];
		map_virtual_to_physical_with_replacement
			(
				page_table,
				pht[i].virtual_address,
				pht[i].memory_size,
				active_process,
				&physical_addresses[0]
			);

		u8* ptr = (u8*) pht[i].virtual_address;
		for (u32 j = 0; j < pht[i].file_size; j++)
		{
			ptr[j] = buf[j + pht[i].offset];
		}
	}

	u32 unused;
	map_virtual_to_physical_with_replacement
		(
			page_table,
			stack_page * FRAME_SIZE,
			FRAME_SIZE,
			active_process,
			&unused
		);
	page_table[stack_page].metadata |= PAGE_STACK_HEAP;
	if (stack_pointer != NULL)
	{
		*stack_pointer = (stack_page + 1) * FRAME_SIZE;
	}
	return 0;
}
