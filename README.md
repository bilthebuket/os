# Bill's OS

## File Structure

- boot\_src -> bootloader
- shared\_src, shared\_include -> anything shared between bootloader, kernel, and userland code
- kernel\_src, kernel\_include -> kernel
- tools -> things that assist in preparing the os for running/testing
- programs -> userland programs

## Scripts

- compile\_link.sh -> compiles and links code, creates either an elf or raw bytes
- launch.sh -> launches qemu

At this time there's no tools to replace the kernel code in the disk image while preserving the filesystem.
As of writing the kernel's main execution relies on a clean slate for the filesystem, so compile\_link.sh must be run before every launch to ensure this.
