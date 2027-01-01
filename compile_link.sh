nasm -f bin boot_src/boot1.asm -o boot1.bin
nasm -f bin boot_src/transition.asm -o transition.bin

for file in boot_src/*.c; do
	gcc -g -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -nostdlib -nostartfiles -mno-sse -mno-sse2 -mno-mmx -I. -c "$file" -o "$(basename "${file%.c}_b.o")"
done

for file in shared_src/*.c; do
	gcc -g -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -nostdlib -nostartfiles -mno-sse -mno-sse2 -mno-mmx -I. -c "$file" -o "$(basename "${file%.c}_s.o")"
done

for file in kernel_src/*.c; do
	gcc -g -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -nostdlib -nostartfiles -mno-sse -mno-sse2 -mno-mmx -I. -c "$file" -o "$(basename "${file%.c}_k.o")"
done

nasm -f elf32 boot_src/mem.asm -o mem_asm_b.o

nasm -f elf32 shared_src/disk.asm -o disk_asm_s.o
nasm -f elf32 shared_src/debug.asm -o debug_asm.o
nasm -f elf32 shared_src/paging.asm -o paging_asm.o

nasm -f elf32 kernel_src/interrupts.asm -o interrupts_asm.o
nasm -f elf32 kernel_src/disk.asm -o disk_asm_k.o
nasm -f elf32 kernel_src/mem.asm -o mem_asm_k.o
nasm -f elf32 kernel_src/process.asm -o process_asm_k.o

ld -m elf_i386 -T boot2.ld boot2_b.o text_s.o disk_asm_s.o paging_s.o elf_s.o debug_asm.o paging_asm.o disk_s.o string_s.o mem_asm_b.o utils_s.o -o boot2.elf
ld -m elf_i386 -T kernel.ld text_s.o main_k.o paging_asm.o paging_s.o paging_k.o global_k.o file_k.o interrupts_k.o disk_asm_s.o disk_asm_k.o debug_asm.o interrupts_asm.o disk_k.o disk_s.o string_s.o mem_k.o mem_asm_k.o elf_k.o elf_s.o process_asm_k.o process_k.o utils_s.o -o main.elf

objcopy -O binary boot2.elf boot2.bin

size=$(stat -c %s main.elf)
rounded=$(( (size + 511) / 512 * 512 ))
truncate -s "$rounded" main.elf

truncate -s 8192 boot2.bin
truncate -s 512 transition.bin

gcc tools/mkfs.c -o mkfs
bash programs/shell/compile_link.sh

FILESYSTEM_SIZE=10240000
FILESYSTEM_SECTORS=$(( FILESYSTEM_SIZE / 512 ))
cat boot1.bin boot2.bin main.elf transition.bin > os.img
./mkfs disk.img "$FILESYSTEM_SECTORS" os.img
cat shell.elf >> disk.img
truncate -s "$FILESYSTEM_SIZE" disk.img

rm mkfs
#rm shell.elf
rm os.img
rm boot1.bin
rm boot2.bin
rm boot2.elf
rm debug_asm.o
rm boot2_b.o
rm text_s.o
rm interrupts_k.o
rm interrupts_asm.o
rm elf_s.o
rm paging_s.o
rm paging_k.o
rm transition.bin
#rm main.elf
rm main_k.o
rm mem_asm_b.o
rm mem_asm_k.o
rm paging_asm.o
rm file_k.o
rm disk_asm_s.o
rm disk_asm_k.o
rm global_k.o
rm disk_k.o
rm disk_s.o
rm string_s.o
rm mem_k.o
rm elf_k.o
rm process_asm_k.o
rm process_k.o
rm utils_s.o
