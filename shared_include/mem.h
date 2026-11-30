#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <assert.h>
#include "shared_include/paging.h"

#define MEM_AVAILABLE 1

#define ACTIVE_PT_ADDRESS 0
#define ACTIVE_PT_SIZE (sizeof(PageDirectoryEntry) * PAGING_TABLE_NUM_ENTRIES)
#define GDT_ADDRESS (ACTIVE_PT_ADDRESS + ACTIVE_PT_SIZE)
#define GDT_SIZE 24
#define IDT_SIZE 2048
#define IDT_ADDRESS (GDT_ADDRESS + GDT_SIZE)
#define FT_ADDRESS (IDT_ADDRESS + IDT_SIZE)
#define FT_NUM_ENTRIES 1024
#define FT_SIZE (sizeof(FrameTableEntry) * FT_NUM_ENTRIES)
#define FRAME_AVAILABILITY_TABLE_ADDRESS (FT_ADDRESS + FT_SIZE)
#define FRAME_AVAILABILITY_TABLE_SIZE 128
#define DISK_SECTORS_ADDRESS (FRAME_AVAILABILITY_TABLE_ADDRESS + FRAME_AVAILABILITY_TABLE_SIZE)
#define DISK_SECTORS_SIZE (sizeof(u32))
#define HEAP_LOCATION_ADDRESS (DISK_SECTORS_ADDRESS + DISK_SECTORS_SIZE)
#define HEAP_LOCATION_SIZE (sizeof(u32))

#define MAX_ADDRESS 0xFFFFFFFF

typedef struct
{
	u32 addr_low;
	u32 addr_high;
	u32 length_low;
	u32 length_high;
	u32 type;
} smap;

_Static_assert(sizeof(smap) == 5 * sizeof(u32), "smap struct has been padded (big no no)");

void __attribute__((stdcall)) move_stack(u32 new_location, u32 kernel_info_physical_location, u32 gdt_location, u32 stage_two_sectors, u32 stack_frame, u32 drive_mask);
u32 __attribute__((stdcall)) get_stack_pointer(void);

#endif
