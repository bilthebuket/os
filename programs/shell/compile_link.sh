gcc -g -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -nostdlib -nostartfiles -mno-sse -mno-sse2 -mno-mmx -Ishared_include -I. -c "programs/shell/shell.c" -o "shell.o"
nasm -f elf32 shared_src/syscall.asm -o syscall.o
ld -m elf_i386 -T programs/shell/link.ld shell.o syscall.o -o shell.elf
rm shell.o
rm syscall.o
