.PHONY: clean
.DEFAULT_GOAL := nemu

CC := gcc
LD := ld
# The teaching framework uses pre-C23 bool and function declarations.
# Inline assembly and lib-nemu-ref.a require a 32-bit, non-PIE executable.
CFLAGS := -std=gnu11 -m32 -fno-pie -ggdb3 -MMD -MP -Wall -Werror -O2 -I./include -I../include -I../libs -I../libs/nemu-ref/include
LDFLAGS := -m32 -no-pie -lreadline -lSDL

CFILES := $(shell find src/ -name "*.c")
OBJS := $(CFILES:.c=.o)
IFILES := $(CFILES:.c=.i)

nemu: $(OBJS) ../include/config.h 
	$(CC) -o nemu $(OBJS) ../libs/nemu-ref/lib-nemu-ref.a $(LDFLAGS)

$(OBJS): Makefile

-include $(OBJS:.o=.d)

%.i: %.c
	$(CC) $(CFLAGS) -E -o $@ $<

clean:
	-rm -f nemu $(OBJS) $(IFILES) $(OBJS:.o=.d)
