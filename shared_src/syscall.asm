bits 32
%include "shared_src/constants.asm"

section .text:

global syscall

syscall:
	mov eax, [esp + 4]
	cmp eax, SYS_PUTS
	jne error

	mov ebx, [esp + 8]
	mov ecx, [esp + 0xC]
	mov edx, [esp + 0x10]
	mov esi, [esp + 0x14]
	int 0x80
	ret 0x14

error:
	mov eax, 1
	ret 0x14
