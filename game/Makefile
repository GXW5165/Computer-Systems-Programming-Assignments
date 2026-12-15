LIB_COMMON_DIR = ../libs
NEWLIBC_DIR = $(LIB_COMMON_DIR)/newlib

GAME ?= credits
ifeq ($(filter $(GAME),typing credits nemu-pal),)
$(error GAME must be typing, credits or nemu-pal)
endif
# Override with GAME=typing or GAME=nemu-pal.

# Match the fixed offsets in kernel/src/fs/fs.c regardless of host locale.
DATA_nemu-pal = 1.rpg 2.rpg 3.rpg 4.rpg 5.rpg abc.mkf ball.mkf data.mkf desc.dat fbp.mkf fire.mkf f.mkf gop.mkf map.mkf mgo.mkf m.msg mus.mkf pat.mkf rgm.mkf rng.mkf sss.mkf voc.mkf wor16.asc wor16.fon word.dat
DATA_credits = credits_bgm.wav
DATA = $(addprefix data/$(GAME)/,$(DATA_$(GAME)))

CC = gcc
CFLAGS = -std=gnu11 -m32 -fno-pie -MMD -Wall -Werror \
		 -fno-builtin -fno-omit-frame-pointer -fno-stack-protector \
		 -I./include -I../include -I$(NEWLIBC_DIR)/include
LDFLAGS = -melf_i386 #-Ttext=0x800000

CFLAGS += -I./src/$(GAME)/include

COMMON_FILES = $(shell find src/common -name "*.c")
GAME_FILES = $(shell find src/$(GAME) -name "*.c")
ALL_OBJS = $(patsubst %.c,%.o,$(shell find src -name "*.c"))

CFILES = $(COMMON_FILES) $(GAME_FILES)
OBJS = $(CFILES:.c=.o) 

NEWLIBC = $(NEWLIBC_DIR)/libc.a

.PHONY: game
game: $(OBJS) $(DATA) $(NEWLIBC)
	ld $(LDFLAGS) -e game_init -o game $(OBJS) $(NEWLIBC)
	@test "$$(stat -c %s game)" -le 1048576 || { echo "Game exceeds the 1 MiB program region"; exit 1; }
	truncate -s 1M game
	$(if $(DATA),cat $(DATA) >> game)
	# IDE reads full sectors, even at the end of the last resource.
	truncate -s %512 game

-include $(OBJS:.o=.d)

.PHONY: clean

clean:
	-rm -f game $(ALL_OBJS) $(ALL_OBJS:.o=.d)
