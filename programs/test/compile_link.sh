gcc -g -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -nostdlib -nostartfiles -Ishared_include -I. -c "programs/test/test.c" -o "test.o"
nasm -f elf32 shared_src/syscall.asm -o syscall.o
ld -m elf_i386 -T programs/test/link.ld test.o syscall.o -o programs/test/test.elf
rm test.o
rm syscall.o
