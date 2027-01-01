bits 32
%include "shared_src/constants.asm"

section .text:

global syscall

syscall:
	mov eax, [esp + 4]
	cmp eax, NUM_SYSCALLS
	jge error
	mov ebx, eax
	shl ebx, 2
	jmp [jmp_table + ebx]

four_arg:
	mov ebx, [esp + 8]
	mov ecx, [esp + 0xC]
	mov edx, [esp + 0x10]
	mov esi, [esp + 0x14]
	int 0x80
	ret 0x14

two_arg:
	mov ebx, [esp + 8]
	mov ecx, [esp + 0xC]
	int 0x80
	ret 0xC

one_arg:
	mov ebx, [esp + 8]
	int 0x80
	ret 8

error:
	mov eax, 1
	ret

section .data:

jmp_table:
	dd four_arg ; puts
	dd one_arg ; putb
	dd two_arg ; get text dimensions
