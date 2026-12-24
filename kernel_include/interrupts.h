#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include "shared_include/def.h"
#include "shared_include/mem.h"

typedef struct
{
	u16 offset_low;
	u16 segment_selector;
	u8 reserved;
	u8 attributes;
	u16 offset_high;
} InterruptDescriptor;

_Static_assert(sizeof(InterruptDescriptor) == 8, "interrupt descriptor struct has been padded (big no no)");

void setup_interrupts(u32 idt_address);
void __attribute__((stdcall)) ata_disable_interrupts(void);

#endif
