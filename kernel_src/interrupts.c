#include "kernel_include/interrupts.h"
#include "shared_include/text.h"

extern void default_isr(void);
extern void disk_isr(void);
extern void slave_isr_handle_spurious(void);
extern void page_fault_isr(void);
extern void syscall_isr(void);
extern void __attribute__((stdcall)) call_lidt(u32);
extern void __attribute__((stdcall)) pic_init(void);
extern void __attribute__((stdcall)) ata_enable_interrupts(void);
extern void __attribute__((stdcall)) ata_disable_interrupts(void);

void setup_interrupts(u32 idt_address)
{
	InterruptDescriptor* table = (void*) idt_address;
	u32 num_entries = IDT_SIZE / sizeof(InterruptDescriptor);

	InterruptDescriptor id;
	id.offset_low = ((u32) &default_isr) & 0xFFFF;
	id.offset_high = ((u32) &default_isr) >> 16;
	id.segment_selector = 0x0008; // code segment, use gdt instead of ldt, ring 0 privilege level
	id.attributes = (1 << 7) + 0xE; // sets present bit, only ring 0 can access interrupt, sets gate type to 32 bit interrupt gate
	id.reserved = 0;

	for (u32 i = 0; i < num_entries; i++)
	{
		table[i] = id;
	}

	id.offset_low = ((u32) &disk_isr) & 0xFFFF;
	id.offset_high = ((u32) &disk_isr) >> 16;
	table[0x2E] = id;

	id.offset_low = ((u32) &slave_isr_handle_spurious) & 0xFFFF;
	id.offset_high = ((u32) &slave_isr_handle_spurious) >> 16;
	table[0x2F] = id;

	id.offset_low = ((u32) &page_fault_isr) & 0xFFFF;
	id.offset_high = ((u32) &page_fault_isr) >> 16;
	table[0xE] = id;

	id.offset_low = ((u32) &syscall_isr) & 0xFFFF;
	id.offset_high = ((u32) &syscall_isr) >> 16;
	table[0x80] = id;

	call_lidt(idt_address);
	pic_init();
	ata_enable_interrupts();
	asm("sti");
}
