bits 32

section .text:

global get_stack_pointer

get_stack_pointer:
	mov eax, esp
	add eax, 4
	ret
