#include "shared_include/def.h"
#include "shared_include/mem.h"
#include "shared_include/text.h"
#include "shared_include/disk.h"
#include "shared_include/elf.h"
#include "shared_include/debug.h"
#include "shared_include/string.h"
#include "shared_include/constants.h"

// this is defined in process.h but i dont want to expose that header to the boot code
#define ROOT_PROCESS 0

__attribute__((used, section(".stage_two_entry")))
void __attribute__((stdcall)) read_smap_init_ft_move_stack(u32 smap_addr, u32 smap_size, u32 stage_two_location, u32 stage_two_sectors, u32 gdt_location)
{
	putnum(0, NUMBER_MAX_DIGITS, 0, WHITE_TEXT);

	smap* smap = (void*) smap_addr;
	u32 end_of_smap = smap_addr + smap_size * sizeof(smap);
	u32 kernel_info_physical_location = 0;
	u8 found = 0;

	for (u16 i = 0; i < smap_size; i++)
	{
		if (smap[i].type != MEM_AVAILABLE)
		{
			continue;
		}
		if (smap[i].addr_high != 0)
		{
			continue;
		}
		if (smap[i].length_high != 0)
		{
			smap[i].length_low = MAX_ADDRESS - smap[i].addr_low;
		}

		u32 address = smap[i].addr_low;
		u32 length = smap[i].length_low;
		if (length < FRAME_SIZE)
		{
			continue;
		}
		if (address < end_of_smap)
		{
			u32 adjustment = end_of_smap - address;
			if (adjustment > length)
			{
				continue;
			}
			address += adjustment;
			length -= adjustment;
		}

		if (stage_two_sectors * SECTOR_SIZE > FRAME_SIZE)
		{
			u32 stage_two_end = stage_two_location + stage_two_sectors * SECTOR_SIZE - 1;
			if ((stage_two_location >= address && stage_two_location < address + length) || (stage_two_end >= address && stage_two_end < address + length))
			{
				u32 adjustment = address - stage_two_end + 1;
				if (adjustment > length)
				{
					continue;
				}
				address += adjustment;
				length -= adjustment;
			}
		}
		else
		{
			u32 stage_two_end = stage_two_location + stage_two_sectors * SECTOR_SIZE - 1;
			u32 frame_end = address + length - 1;
			if ((address >= stage_two_location && address <= stage_two_end) || (frame_end >= stage_two_location && frame_end <= stage_two_end))
			{
				u32 adjustment = address - stage_two_end + 1;
				if (adjustment > length)
				{
					continue;
				}
				address += adjustment;
				length -= adjustment;
			}
		}

		if (address % FRAME_SIZE != 0)
		{
			u32 adjustment = FRAME_SIZE - (address % FRAME_SIZE);
			address += adjustment;
			length -= adjustment;
			if (length < FRAME_SIZE)
			{
				continue;
			}
		}

		kernel_info_physical_location = address;
		found = 1;
		break;
	}

	if (!found)
	{
		asm("hlt");
	}

	putnum(1, NUMBER_MAX_DIGITS, 1, WHITE_TEXT);
	u8* availability_table = (void*) kernel_info_physical_location + FRAME_AVAILABILITY_TABLE_ADDRESS;
	for (u16 i = 0; i < FRAME_AVAILABILITY_TABLE_SIZE; i++)
	{
		availability_table[i] = 0;
	}
	for (u16 i = 0; i < smap_size; i++)
	{
		if (smap[i].type == MEM_AVAILABLE && smap[i].addr_high == 0)
		{
			u32 trimmed_length = smap[i].length_low;
			u16 frame_index = smap[i].addr_low / FRAME_SIZE;
			if (smap[i].addr_low % FRAME_SIZE != 0)
			{
				trimmed_length -= FRAME_SIZE - (smap[i].addr_low % FRAME_SIZE);
				frame_index++;
			}
			if ((smap[i].addr_low + smap[i].length_low) % FRAME_SIZE != 0)
			{
				trimmed_length -= (smap[i].addr_low + smap[i].length_low) % FRAME_SIZE;
			}
			u16 num_frames = smap[i].length_low / FRAME_SIZE;
			for (u16 j = 0; j < num_frames && frame_index + j < FT_NUM_ENTRIES; j++)
			{
				availability_table[(frame_index + j) / 8] |= 1 << ((frame_index + j) % 8);
			}
		}
	}

	u8* new_gdt = (void*) kernel_info_physical_location + GDT_ADDRESS;
	u8* old_gdt = (void*) gdt_location;
	for (u16 i = 0; i < GDT_SIZE; i++)
	{
		new_gdt[i] = old_gdt[i];
	}

	FrameTableEntry* frame_table = (void*) kernel_info_physical_location + FT_ADDRESS;
	for (u16 i = 1; i < FT_NUM_ENTRIES; i++)
	{
		u8 bitmap = availability_table[i / 8];
		if (bitmap & (1 << (i % 8)))
		{
			frame_table[i].pid = FRAME_AVAILABLE;
		}
		else
		{
			frame_table[i].pid = FRAME_RESERVED;
		}
	}

	frame_table[kernel_info_physical_location / FRAME_SIZE].pid = ROOT_PROCESS;
	frame_table[0].pid = FRAME_RESERVED; // frame 0 (which contains the vga text buf) has memory mapped io so we cant use it for general purpose, regardless of what bios smap says

	PageDirectoryEntry* root_pt = (void*) kernel_info_physical_location + ACTIVE_PT_ADDRESS;
	for (u32 i = 0; i < PAGING_TABLE_NUM_ENTRIES; i++)
	{
		root_pt[i].metadata = PDE_UNINITIALIZED;
	}

	u32 drive_mask = disk_init(kernel_info_physical_location + DISK_SECTORS_ADDRESS);

	u32 stack_frame = 0;
	found = 0;
	for (u32 i = 1; i < FT_NUM_ENTRIES; i++)
	{
		if (frame_table[i].pid == FRAME_AVAILABLE)
		{
			stack_frame = i;
			found = 1;
			break;
		}
	}

	putnum(2, NUMBER_MAX_DIGITS, 2, WHITE_TEXT);
	
	if (!found)
	{
		asm("hlt");
	}

	// this never returns it jumps to stage_two, had to do this because gcc assumes the stack is preserved and not moved
	move_stack((stack_frame + 1) * FRAME_SIZE, kernel_info_physical_location, gdt_location, stage_two_sectors, stack_frame, drive_mask);
}

void __attribute__((stdcall)) stage_two(u32 kernel_info_physical_location, u32 gdt_location, u32 stage_two_sectors, u32 stack_frame, u32 drive_mask)
{
	putnum(3, NUMBER_MAX_DIGITS, 3, WHITE_TEXT);
	PageDirectoryEntry* root_pt = (void*) kernel_info_physical_location + ACTIVE_PT_ADDRESS;
	FrameTableEntry* frame_table = (void*) kernel_info_physical_location + FT_ADDRESS;
	u8* old_gdt = (void*) gdt_location;

	u8 buf[SECTOR_SIZE];
	u32 err;
	if (err = disk_read_poll(drive_mask, stage_two_sectors + 1, 1, (u32) &buf[0]))
	{
		putnum(0,0,err,WHITE_TEXT);
		asm("hlt");
	}

	ELFHeader* header = (ELFHeader*) &buf[0];
	u32 elf_total_size;
	if (!elf_read_header(header, &elf_total_size))
	{
		asm("hlt");
	}

	u32 pht_buf_size = SECTOR_SIZE;
	if (SECTOR_SIZE - sizeof(ELFHeader) < header->pht_num_entries * sizeof(ELFProgramHeader))
	{
		pht_buf_size = sizeof(ELFHeader) + header->pht_num_entries * sizeof(ELFProgramHeader);
		if (pht_buf_size % SECTOR_SIZE != 0)
		{
			pht_buf_size += SECTOR_SIZE - pht_buf_size % SECTOR_SIZE;
		}
	}
	u8 pht_buf[pht_buf_size];
	for (u16 i = 0; i < SECTOR_SIZE; i++)
	{
		pht_buf[i] = buf[i];
	}
	if (pht_buf_size > SECTOR_SIZE)
	{
		u32 err;
		if (err = disk_read_poll(drive_mask, stage_two_sectors + 2, pht_buf_size / SECTOR_SIZE - 1, (u32) &pht_buf[SECTOR_SIZE]))
		{
			putnum(0,0,err,WHITE_TEXT);
			asm("hlt");
		}
	}

	ELFProgramHeader* pht = (void*) &pht_buf[header->program_header_table];

	for (u32 i = 0; i < header->pht_num_entries; i++)
	{
		// the size of this buffer does not need to be this big but the difference between this and the optimal buffer size
		// is at most 8 bytes
		u32 physical_addresses[pht[i].memory_size / FRAME_SIZE + 2];
		map_virtual_to_physical
			(
				root_pt,
				frame_table,
				pht[i].virtual_address,
				pht[i].memory_size,
				ROOT_PROCESS,
				&physical_addresses[0]
			);
		if (pht[i].file_size > 0)
		{
			u32 disk_address_bytes = (stage_two_sectors + 1) * SECTOR_SIZE + pht[i].offset;
			u32 disk_end_address_bytes = disk_address_bytes + pht[i].file_size;
			if (disk_end_address_bytes % SECTOR_SIZE != 0)
			{
				disk_end_address_bytes += SECTOR_SIZE - (disk_end_address_bytes % SECTOR_SIZE);
			}

			u32 start_offset = disk_address_bytes % SECTOR_SIZE;
			disk_address_bytes -= start_offset;
			u32 disk_address_sector = disk_address_bytes / SECTOR_SIZE;
			u32 num_sectors = disk_end_address_bytes / SECTOR_SIZE - disk_address_sector;
			u8 segment_buf[num_sectors * SECTOR_SIZE];
			u32 err;
			if (err = disk_read_poll(drive_mask, disk_address_sector, num_sectors, (u32) &segment_buf[0]))
			{
				putnum(0,0,err,WHITE_TEXT);
				asm("hlt");
			}

			u32 border_checker = pht[i].virtual_address % FRAME_SIZE;
			u32 physical_address_index = 0;
			u8* ptr = (void*) physical_addresses[physical_address_index] + (pht[i].virtual_address % FRAME_SIZE);
			for (u32 j = 0; j < pht[i].file_size; j++, border_checker++)
			{
				if (border_checker == FRAME_SIZE)
				{
					ptr = (void*) physical_addresses[physical_address_index];
					border_checker = 0;
					physical_address_index++;
				}
				ptr[j] = segment_buf[j + start_offset];
			}
		}
	}

	putnum(4, NUMBER_MAX_DIGITS, 4, WHITE_TEXT);

	u32 stack_page = KERNEL_STACK_VIRTUAL_ADDRESS / FRAME_SIZE - 1; // minus one because the address the stack starts at is the first byte in the next page
	if (root_pt[stack_page].metadata != PDE_UNINITIALIZED)
	{
		asm("hlt");
	}

	frame_table[stack_frame].pid = ROOT_PROCESS;
	frame_table[stack_frame].pde_index = stack_page;
	pde_init(&root_pt[stack_page], stack_frame);
	root_pt[stack_page].metadata |= PAGE_STACK_HEAP;

	u32 elf_sectors = elf_total_size / SECTOR_SIZE;
	if (elf_total_size % SECTOR_SIZE != 0)
	{
		elf_sectors++;
	}

	if (root_pt[FRAME_ZERO_VIRTUAL_ADDRESS / FRAME_SIZE].metadata != PDE_UNINITIALIZED)
	{
		asm("hlt");
	}
	pde_init(&root_pt[FRAME_ZERO_VIRTUAL_ADDRESS / FRAME_SIZE], 0);
	frame_table[0].pde_index = TEXT_BUF_ADDR / FRAME_SIZE;
	frame_table[0].pid = ROOT_PROCESS;

	u32 virt_equal_phys = 0;
	u8 found = 0;
	for (u32 i = 0; i < FT_NUM_ENTRIES; i++)
	{
		if (root_pt[i].metadata == PDE_UNINITIALIZED && frame_table[i].pid == FRAME_AVAILABLE)
		{
			virt_equal_phys = i;
			found = 1;
			break;
		}
	}

	if (!found)
	{
		asm("hlt");
	}

	if (err = disk_read_poll(drive_mask, stage_two_sectors + 1 + elf_sectors, 1, virt_equal_phys * FRAME_SIZE))
	{
		putnum(0,0,err,WHITE_TEXT);
		asm("hlt");
	}

	pde_init(&root_pt[virt_equal_phys], virt_equal_phys);
	frame_table[virt_equal_phys].pid = ROOT_PROCESS;
	frame_table[virt_equal_phys].pde_index = virt_equal_phys;

	u8* temp_gdt = (void*) (virt_equal_phys * FRAME_SIZE + SECTOR_SIZE);
	for (u32 i = 0; i < GDT_SIZE; i++)
	{
		temp_gdt[i] = old_gdt[i];
	}
	u32 temp_gdtr = (u32) temp_gdt + GDT_SIZE;
	*(u16*) temp_gdtr = GDT_SIZE - 1;
	*(u32*) (temp_gdtr + 2) = (u32) temp_gdt;

	if (root_pt[KERNEL_INFO_VIRTUAL_ADDRESS / FRAME_SIZE].metadata != PDE_UNINITIALIZED)
	{
		asm("hlt");
	}
	pde_init(&root_pt[KERNEL_INFO_VIRTUAL_ADDRESS / FRAME_SIZE], kernel_info_physical_location / FRAME_SIZE);
	frame_table[kernel_info_physical_location / FRAME_SIZE].pde_index = KERNEL_INFO_VIRTUAL_ADDRESS / FRAME_SIZE;

	if (!found)
	{
		asm("hlt");
	}

	putnum(5, NUMBER_MAX_DIGITS, 5, WHITE_TEXT);

	void __attribute__((stdcall)) (*enable_paging_jump_to_kernel_main)
		(
			u32 temp_gdtr,
			u32 pt_location,
			u32 perm_gdt_virtual_location,
			u32 gdt_size_minus_one,
			u32 virtual_stack,
			u32 kernel_main,
			u32 root_lba,
			u32 drive_mask
		) = (void*) (virt_equal_phys * FRAME_SIZE);
	(*enable_paging_jump_to_kernel_main)
		(
			temp_gdtr,
			kernel_info_physical_location + ACTIVE_PT_ADDRESS,
			KERNEL_INFO_VIRTUAL_ADDRESS + GDT_ADDRESS,
			GDT_SIZE - 1,
			(stack_page + 1) * FRAME_SIZE,
			header->entry_point,
			stage_two_sectors + elf_sectors + 2,
			drive_mask
		);
}
