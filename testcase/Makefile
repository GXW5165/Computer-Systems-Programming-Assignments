.PHONY: testcase clean
.DEFAULT_GOAL := testcase

CC := gcc
LD := ld
CFLAGS := -std=gnu11 -ggdb3 -MMD -MP -Wall -m32 -march=i386 -fno-pic -fno-builtin -fno-stack-protector -I../include -I../libs/newlib/include


# PA 2-2: leave 0x30000 onward for the kernel and load testcases at 0x100000.
LDFLAGS := -m elf_i386 -e start -Ttext=0x100000
#LDFLAGS := -m elf_i386 -e start

SFILES := $(shell find src/ -name "*.S")
CFILES := $(shell find src/ -name "*.c")

SOBJS := $(SFILES:.S=.o)
COBJS := $(CFILES:.c=.o)

SBINS := $(SFILES:.S=)
CBINS := $(CFILES:.c=)

testcase: $(SBINS) $(CBINS)

$(SOBJS) $(COBJS) src/start.o: Makefile
$(SBINS) $(CBINS): src/start.o ../libs/newlib/libc.a | bin

bin:
	mkdir -p $@

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.S
	$(CC) $(CFLAGS) -c -o $@ $<

%: %.o
	$(LD) $(LDFLAGS) -o $@ src/start.o $< ../libs/newlib/libc.a
	objcopy --remove-section .note.gnu.property $@
	cp $@ $(addprefix bin/,$(notdir $@))
	objcopy -S -O binary -B i386 $(addprefix bin/,$(notdir $@)) $(addprefix bin/,$(notdir $@)).img

src/start.o: start.S
	$(CC) $(CFLAGS) -c -o src/start.o start.S	

-include $(SOBJS:.o=.d) $(COBJS:.o=.d) src/start.d

clean:
	-rm -f $(SOBJS) $(SOBJS:.o=.d) src/start.o src/start.d
	-rm -f $(COBJS) $(COBJS:.o=.d)
	-rm -f $(SBINS) 
	-rm -f $(CBINS)
	-rm -f -r bin/
	mkdir bin/
	
	
