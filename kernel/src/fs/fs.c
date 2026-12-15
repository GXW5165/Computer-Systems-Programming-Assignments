#include "common.h"
#include "string.h"

typedef struct
{
	char *name;
	uint32_t size;
	uint32_t disk_offset;
} file_info;

typedef struct
{
	bool used;
	uint32_t index;
	uint32_t offset;
} Fstate;

enum
{
	SEEK_SET,
	SEEK_CUR,
	SEEK_END
};

static const file_info file_table[] = {
	{"1.rpg", 188864, 1048576}, {"2.rpg", 188864, 1237440}, {"3.rpg", 188864, 1426304}, {"4.rpg", 188864, 1615168}, {"5.rpg", 188864, 1804032}, {"abc.mkf", 1022564, 1992896}, {"ball.mkf", 134704, 3015460}, {"data.mkf", 66418, 3150164}, {"desc.dat", 16027, 3216582}, {"fbp.mkf", 1128064, 3232609}, {"fire.mkf", 834728, 4360673}, {"f.mkf", 186966, 5195401}, {"gop.mkf", 11530322, 5382367}, {"map.mkf", 1496578, 16912689}, {"mgo.mkf", 1577442, 18409267}, {"m.msg", 188232, 19986709}, {"mus.mkf", 331284, 20174941}, {"pat.mkf", 8488, 20506225}, {"rgm.mkf", 453202, 20514713}, {"rng.mkf", 4546074, 20967915}, {"sss.mkf", 557004, 25513989}, {"voc.mkf", 1997044, 26070993}, {"wor16.asc", 5374, 28068037}, {"wor16.fon", 82306, 28073411}, {"word.dat", 5650, 28155717}, {"credits_bgm.wav", 6631340, 1048576},
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

Fstate files[NR_FILES + 3];

void ide_read(uint8_t *, uint32_t, uint32_t);
void ide_write(uint8_t *, uint32_t, uint32_t);

static Fstate *lookup(int fd)
{
	if (fd < 3 || fd >= NR_FILES + 3 || !files[fd].used)
		return NULL;
	return &files[fd];
}

int fs_open(const char *pathname, int flags)
{
	size_t index = 0;
	while (index < NR_FILES && strcmp(pathname, file_table[index].name) != 0)
		index++;
	assert(index < NR_FILES);

	int fd = index + 3;
	files[fd] = (Fstate){.used = true, .index = index};
	return fd;
}

/* Files occupy fixed, adjacent ranges in the game image. */
static ssize_t transfer(int fd, uint8_t *buf, size_t len, bool writing)
{
	Fstate *state = lookup(fd);
	if (!state) return -1;
	const file_info *file = &file_table[state->index];
	uint32_t remaining = file->size - state->offset;
	if (len > remaining) len = remaining;
	uint32_t pos = file->disk_offset + state->offset;
	if (writing)
		ide_write(buf, pos, len);
	else
		ide_read(buf, pos, len);
	state->offset += len;
	return len;
}

ssize_t fs_read(int fd, uint8_t *buf, uint32_t len)
{
	return transfer(fd, buf, len, false);
}

ssize_t fs_write(int fd, uint8_t *buf, uint32_t len)
{
	if (fd != 1 && fd != 2)
		return transfer(fd, buf, len, true);
#ifdef HAS_DEVICE_SERIAL
	int i;
	extern void serial_printc(char);
	for (i = 0; i < len; i++)
	{
		serial_printc(((char *)buf)[i]);
	}
#else
	asm volatile(".byte 0x82"
				 : "=a"(len)
				 : "a"(4), "b"(fd), "c"(buf), "d"(len));
#endif

	return len;
}

off_t fs_lseek(int fd, off_t offset, int whence)
{
	Fstate *state = lookup(fd);
	if (!state) return -1;
	uint32_t size = file_table[state->index].size;
	int64_t pos = offset;
	switch (whence)
	{
	case SEEK_SET: break;
	case SEEK_CUR: pos += state->offset; break;
	case SEEK_END: pos += size; break;
	default: return -1;
	}
	if (pos < 0 || pos > size) return -1;
	state->offset = pos;
	return pos;
}

int fs_close(int fd)
{
	Fstate *state = lookup(fd);
	if (!state) return -1;
	state->used = false;
	return 0;
}
