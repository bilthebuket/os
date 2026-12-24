#include "shared_include/text.h"
#include "shared_include/disk.h"
#include "shared_include/mem.h"
#include "shared_include/constants.h"
#include "kernel_include/global.h"
#include "kernel_include/interrupts.h"
#include "kernel_include/disk.h"
#include "kernel_include/file.h"
#include "kernel_include/mem.h"
#include "kernel_include/process.h"

void _start(u32 root_lba, u32 __drive_mask)
{
	clear_screen();
	puts(0,0,"reached kernel main",WHITE_TEXT);
	init_heap();
	setup_interrupts(KERNEL_INFO_VIRTUAL_ADDRESS + IDT_ADDRESS);
	ata_disable_interrupts();
	drive_mask = __drive_mask;
	init_root_lba(root_lba);
	u32 root_directory_lba = find_available_sectors(SECTOR_SIZE);
	if (!root_directory_lba)
	{
		puts(0,0,"couldnt find a sector to put the root directory",WHITE_TEXT);
		asm("hlt");
	}
	if (init_root_directory(root_directory_lba))
	{
		puts(0,0,"couldnt init root directory",WHITE_TEXT);
		asm("hlt");
	}

	File f;
	file_open(&f, &root_directory, "test");
	process_create(&f);
spin_lock:
	asm("hlt");
	goto spin_lock;
}
