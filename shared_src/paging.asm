bits 32
%include "shared_src/constants.asm"

section .text:

	global paging_enabled_huh
	global invalidate_tlb_entry

paging_enabled_huh:
	mov eax, cr0
	and eax, CR0_PAGING_BIT
	ret

invalidate_tlb_entry:
	mov eax, [esp + 4]
	invlpg [eax]
	ret 4
