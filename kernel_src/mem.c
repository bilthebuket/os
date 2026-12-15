#include "shared_include/mem.h"
#include "kernel_include/mem.h"
#include "kernel_include/paging.h"
#include "kernel_include/process.h"

void init_heap(void)
{
	u8 found = 0;
	PageDirectoryEntry* page_table = (void*) (KERNEL_INFO_VIRTUAL_ADDRESS + ACTIVE_PT_ADDRESS);
	FrameTableEntry* frame_table = (void*) (KERNEL_INFO_VIRTUAL_ADDRESS + FT_ADDRESS);
	for (u32 i = KERNEL_VIRTUAL_ADDRESS / FRAME_SIZE; i < PAGING_TABLE_NUM_ENTRIES - 1; i++)
	{
		if (page_table[i].metadata == PDE_UNINITIALIZED)
		{
			page_table[i].metadata = PAGE_STACK_HEAP;
			if (!found)
			{
				found = 1;
				*(u32*) (KERNEL_INFO_VIRTUAL_ADDRESS + HEAP_LOCATION_ADDRESS) = i * FRAME_SIZE;
				u32 physical_address;
				map_virtual_to_physical(page_table, frame_table, i * FRAME_SIZE, FRAME_SIZE, ROOT_PROCESS, &physical_address);
			}
		}
	}
}

void* kmalloc_helper(MemoryNode* node, u32 num_bytes)
{
	u32 end_of_current_node = (u32) node + sizeof(MemoryNode) + node->size;
	if (end_of_current_node + num_bytes >= get_stack_pointer())
	{
		return NULL;
	}

	if ((void*) node->next_address == NULL || node->next_address - end_of_current_node >= num_bytes)
	{
		u32 store = node->next_address;
		node->next_address = end_of_current_node;
		node = (void*) end_of_current_node;
		node->next_address = store;
		node->size = num_bytes;
		return (void*) (end_of_current_node + sizeof(MemoryNode));
	}

	return kmalloc_helper((void*) node->next_address, num_bytes);
}

void* kmalloc(u32 num_bytes)
{
	return kmalloc_helper((void*) (*(u32*) KERNEL_INFO_VIRTUAL_ADDRESS + HEAP_LOCATION_ADDRESS), num_bytes);
}

void kfree(void* ptr)
{
	if (ptr == NULL || (u32) ptr < KERNEL_VIRTUAL_ADDRESS)
	{
		return;
	}

	MemoryNode* node = (void*) (*(u32*) KERNEL_INFO_VIRTUAL_ADDRESS + HEAP_LOCATION_ADDRESS);
	for (; node->next_address + sizeof(MemoryNode) != (u32) ptr; node = (void*) node->next_address) {}
	MemoryNode* next = (void*) node->next_address;
	node->next_address = next->next_address;
}
