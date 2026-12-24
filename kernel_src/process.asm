bits 32

section .text:

global goto_process

goto_process:
	mov eax, [esp + 4]
	mov ebx, [esp + 8]
	mov esp, eax
	call ebx
	ret 8
