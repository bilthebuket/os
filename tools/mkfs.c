#include <stdio.h>
#include <stdlib.h>

#define SECTOR_SIZE 512

// has memory leaks and no error handling because if anything goes wrong theres not much the program can do
int main(int argc, char* argv[])
{
	if (argc != 4)
	{
		printf("usage: ./mkfs <output file name> <disk size in sectors> <kernel file name>\n");
		return 1;
	}

	FILE* output = fopen(argv[1], "w");

	FILE* f = fopen(argv[3], "r");
	fseek(f, 0, SEEK_END);
	size_t size = ftell(f);
	rewind(f);
	char* buf = malloc(size);
	fread(buf, 1, size, f);
	fwrite(buf, 1, size, output);
	free(buf);

	size_t output_sectors = atoi(argv[2]);
	size_t sector_table_sectors = output_sectors / (SECTOR_SIZE * 8);
	if (output_sectors % (SECTOR_SIZE * 8))
	{
		sector_table_sectors++;
	}
	buf = malloc(sector_table_sectors * SECTOR_SIZE);
	for (size_t i = 0; i < sector_table_sectors * SECTOR_SIZE; i++)
	{
		buf[i] = 0;
	}
	for (size_t i = 0; i < size / SECTOR_SIZE + sector_table_sectors; i++)
	{
		buf[i / 8] |= 0x80 >> (i % 8);
	}

	fwrite(buf, 1, sector_table_sectors * SECTOR_SIZE, output);
	fclose(f);
	free(buf);
	fclose(output);
}
