#include "shared_include/utils.h"

void memcp(u8* dest, u8* src, u32 num)
{
	for (u32 i = 0; i < num; i++)
	{
		dest[i] = src[i];
	}
}

u32 pad_range(u32* start, u32* length, u32 section_size)
{
	u32 end = *start + *length;
	if (end % section_size)
	{
		*length += section_size - end % section_size;
		end += section_size - end % section_size;
	}

	u32 r = *start % section_size;
	*start -= r;
	*length += r;
	return r;
}

u32 truncate_range(u32* start, u32* length, u32 section_size)
{
	if ((*start + *length) % section_size)
	{
		*length -= (*start + *length) % section_size;
	}

	u32 r;
	if (*start % section_size)
	{
		r = section_size - *start % section_size;
		*length -= section_size - *start % section_size;
		*start += section_size - *start % section_size;
	}
	else
	{
		r = 0;
	}
	return r;
}
