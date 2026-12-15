.PHONY: testcase clean
.DEFAULT_GOAL := testcase

CC := gcc
LD := ld
CFLAGS := -std=gnu11 -ggdb3 -MMD -MP -Wall -m32 -march=i386 -fno-pic -fno-builtin -fno-stack-protector -I../include -I../libs/newlib/include


# Use the standard i386 ELF virtual addresses for user programs.
LDFLAGS := -m elf_i386 -e start

SFILES := $(shell find src/ -name "*.S")
CFILES := $(shell find src/ -name "*.c")

SOBJS := $(SFILES:.S=.o)
COBJS := $(CFILES:.c=.o)

BINS := $(patsubst src/%.o,bin/%,$(SOBJS) $(COBJS))
OBJS := $(SOBJS) $(COBJS) src/start.o

testcase: $(BINS) $(addsuffix .img,$(BINS))

$(OBJS): Makefile
bin:
	mkdir -p $@

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

src/%.o: src/%.S
	$(CC) $(CFLAGS) -c -o $@ $<

src/start.o: start.S
	$(CC) $(CFLAGS) -c -o $@ $<

# Kernel loads a paged ELF. Bare-metal execution needs matching physical symbols.
bin/mov bin/mov-cmp: private EXTRA_LDFLAGS := -T mov-scratch.ld
bin/mov bin/mov-cmp: mov-scratch.ld
$(BINS): bin/%: src/%.o src/start.o ../libs/newlib/libc.a Makefile | bin
	$(LD) $(LDFLAGS) $(EXTRA_LDFLAGS) -o $@ src/start.o src/$(@F).o ../libs/newlib/libc.a
	objcopy --remove-section .note.gnu.property $@

bin/%.flat: src/%.o src/start.o ../libs/newlib/libc.a Makefile | bin
	$(LD) $(LDFLAGS) -Ttext=0x30000 -o $@ src/start.o $< ../libs/newlib/libc.a

.SECONDARY: $(addsuffix .flat,$(BINS))
bin/%.img: bin/%.flat
	objcopy -S -O binary --remove-section .note.gnu.property $< $@

-include $(OBJS:.o=.d)

clean:
	rm -f $(OBJS) $(OBJS:.o=.d)
	rm -rf bin
